"""Offline level of detail for the LandsD photographic meshes.

UV islands on a single wall may be disconnected, defeating a conventional
edge collapse. For a distant view, weld the *positions*, reduce the mesh,
and reproject the survey image onto its new triangles. The small atlas has
four elevations and a roof, each with a gutter for filtered texture lookups.
"""
import ctypes as c
from functools import lru_cache

import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage


@lru_cache(None)
def optimizer():
    lib = c.CDLL('libmeshoptimizer.so')
    fn = lib.meshopt_simplify
    fn.argtypes = [c.c_void_p, c.c_void_p, c.c_size_t, c.c_void_p, c.c_size_t,
                   c.c_size_t, c.c_size_t, c.c_float, c.c_uint, c.c_void_p]
    fn.restype = c.c_size_t
    return fn


def simplify(v, f, triangles, err):
    if len(f) <= triangles:
        return f
    v = np.ascontiguousarray(v, '<f4')
    f = np.ascontiguousarray(f, '<u4')
    out = np.empty_like(f)
    count = optimizer()(out.ctypes.data, f.ctypes.data, f.size, v.ctypes.data,
                        len(v), v.strides[0], triangles * 3, err, 0, None)
    return out.reshape(-1)[:count].reshape(-1, 3)


def normals(v, f):
    p = v[f]
    return np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0])


def compact(v, uv, f):
    used, remap = np.unique(f, return_inverse=True)
    return v[used], uv[used], remap.reshape(-1, 3)


def dilate(image, uv, faces):
    """Pad used texels into unused parts of multi-building photo sheets.

    The cropped rectangle can still be over 90% irrelevant imagery. Replace
    this with a smooth field to save JPEG bytes and keep unrelated windows
    out of the texture mips. Leave the original samples inside the mask.
    """
    mask = Image.new('L', image.size, 0)
    draw = ImageDraw.Draw(mask)
    points = np.minimum(np.floor(uv * image.size), np.array(image.size) - 1).astype(int)
    for tri in points[faces].reshape(-1, 6).tolist():
        draw.polygon(tri, 255)
    blank = np.asarray(mask) == 0
    if blank.mean() < .47:
        return image
    d, nearest = ndimage.distance_transform_edt(blank, return_indices=True)
    rgb = np.asarray(image)
    fade = np.clip((d - 4.) / 10., 0, 1).astype('f4')[:, :, None]
    fill = rgb[~blank].mean(0).astype('f4')
    bleed = rgb[nearest[0], nearest[1]]
    out = np.uint8(bleed * (1 - fade) + fill * fade)
    return Image.fromarray(out)


def coarse(v, f):
    # Allow a small metric error, regardless of a tower's aspect ratio.
    # Preserve narrow spires when reducing a disconnected crown.
    extent = np.ptp(v, axis=0).max()
    _, keep, remap = np.unique(np.round(v * 16), axis=0, return_index=True, return_inverse=True)
    f = keep[remap[f].reshape(-1, 3)]
    f = f[np.linalg.norm(normals(v, f), axis=1) > .001]
    f = f[np.unique(np.sort(f, axis=1), axis=0, return_index=True)[1]]
    err = min(.016, 1.2 / extent)
    used, local = np.unique(f, return_inverse=True)
    g = used[simplify(v[used], local.reshape(-1, 3), 140, err)]
    if not len(g):
        return f
    top = v[g, 1].max()
    if v[:, 1].max() - top > 1:
        # Keep the struts meeting the highest surviving ring as well.
        g = np.vstack([g, f[v[f, 1].max(1) > top + .01]])
    return g


def basis(v, f):
    # Area-weighted fit modulo 90 degrees. This keeps glass corners sharp
    # even on a diagonal street and avoids unstable principal axes on squares.
    n = normals(v, f)
    a = 4 * np.arctan2(n[:, 2], n[:, 0])
    w = np.hypot(n[:, 0], n[:, 2])
    t = np.arctan2(w @ np.sin(a), w @ np.cos(a)) / 4
    x = np.array([np.cos(t), 0, np.sin(t)], 'f4')
    y = np.array([0, 1, 0], 'f4')
    z = np.cross(x, y)
    return [(x, -y, z), (-x, -y, -z), (-z, -y, x), (z, -y, -x), (x, z, y)]


def elevation(pos, faces, uv, photo, w, h):
    """Orthographic z buffer, with 2x2 samples per output texel."""
    w, h = 2 * w, 2 * h
    depth = np.full((h, w), -np.inf, 'f4')
    tex = np.zeros((h, w, 2), 'f4')
    pos = pos.copy()
    pos[:, :2] *= (w, h)
    p = pos[faces]
    a, b, d = p[:, 0], p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]
    det = b[:, 0] * d[:, 1] - b[:, 1] * d[:, 0]
    x0, y0 = np.floor(p[:, :, :2].min(1)).astype(int).T
    x1, y1 = np.ceil(p[:, :, :2].max(1)).astype(int).T
    xx = np.arange(w, dtype='f4') + .5
    yy = np.arange(h, dtype='f4') + .5
    for i in np.flatnonzero(abs(det) > .075):
        roi = np.s_[y0[i]:y1[i], x0[i]:x1[i]]
        x = xx[x0[i]:x1[i]] - a[i, 0]
        y = yy[y0[i]:y1[i], None] - a[i, 1]
        s = (x * d[i, 1] - y * d[i, 0]) / det[i]
        t = (y * b[i, 0] - x * b[i, 1]) / det[i]
        z = a[i, 2] + s * b[i, 2] + t * d[i, 2]
        ok = (s >= -1e-5) & (t >= -1e-5) & (s + t <= 1.00001) & (z > depth[roi])
        if ok.any():
            u, v, r = uv[faces[i]]
            depth[roi][ok] = z[ok]
            tex[roi][ok] = u + s[ok, None] * (v - u) + t[ok, None] * (r - u)
    # Pull valid colour beyond the silhouette before generating mip levels.
    missing = ~np.isfinite(depth)
    if missing.all():
        return Image.new('RGB', (w // 2, h // 2), (121, 127, 133))
    indices = ndimage.distance_transform_edt(missing, return_distances=False, return_indices=True)
    tex[missing] = tex[indices[0][missing], indices[1][missing]]
    xy = tex[:, :, ::-1].transpose(2, 0, 1) * np.array(photo.shape[:2], 'f4')[:, None, None] - .5
    rgb = np.stack([ndimage.map_coordinates(ch, xy, order=1, mode='nearest')
                    for ch in photo.transpose(2, 0, 1)], axis=2)
    return Image.fromarray(rgb).resize((w // 2, h // 2), Image.Resampling.LANCZOS)


def reproject(v, uv, f, image, density):
    g = coarse(v, f)
    axes = basis(v, f)
    views = [v @ np.array(axis).T for axis in axes]
    extents = np.array([np.ptp(p[:, :2], axis=0) for p in views])
    density = min(density, 768 / extents.max())
    sizes = np.maximum(12, np.ceil(extents * density / 4).astype(int) * 4)
    # Tall buildings go in a strip. For podiums put the four short walls
    # under the roof, with enough edge extension for minification.
    pad = 6
    cols = 5 if sizes[0, 1] > sizes[0, 0] * 1.25 else 2
    offsets, width, height = [], 0, 0
    for i in range(0, len(sizes), cols):
        row = sizes[i:i + cols]
        x = 0
        for w, h in row:
            offsets.append((x + pad, height + pad))
            x += w + 2 * pad
        width = max(x, width)
        height += row[:, 1].max() + 2 * pad
    atlas = Image.new('RGB', (width, height), (117, 124, 132))
    photo = np.asarray(image)
    n = normals(v, g)
    scores = n @ np.array([axis[2] for axis in axes]).T
    scores[:, -1] = abs(scores[:, -1])
    selected = scores.argmax(1)
    coords = np.empty((len(g), 3, 2), 'f4')
    for i, (p, size, offset) in enumerate(zip(views, sizes, offsets)):
        p[:, :2] = np.clip((p[:, :2] - p[:, :2].min(0)) / np.maximum(.001, extents[i]), 0, 1)
        patch = elevation(p, f, uv, photo, *size)
        patch = np.pad(np.asarray(patch), ((pad, pad), (pad, pad), (0, 0)), mode='edge')
        atlas.paste(Image.fromarray(patch), (offset[0] - pad, offset[1] - pad))
        mask = selected == i
        coords[mask] = (p[g[mask], :2] * size + offset) / (width, height)
    # A vertex on an edge belongs to different photographic elevations.
    keys, remap = np.unique(np.stack([g.ravel(), np.repeat(selected, 3)], axis=1),
                            axis=0, return_inverse=True)
    tc = np.empty((len(keys), 2), 'f4')
    tc[remap] = coords.reshape(-1, 2)
    return v[keys[:, 0]], tc, remap.reshape(-1, 3), atlas
