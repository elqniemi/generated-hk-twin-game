"""Bake Harbour's citizens.hk. Run from the project root. See docs/citizens.md.

The source rigs are authored adult MakeHuman meshes released by Innerscene
under CC0. We use the bind geometry and skin, not the bundled walk clips.
All sizes are metres, +Y up, +Z forward. No Blender or network at runtime.
"""
from pathlib import Path
from hashlib import sha256
from io import BytesIO
import json
import struct
import zlib

import fast_simplification
import numpy as np
from embreex import rtcore_scene
from embreex.mesh_construction import TriangleMesh
from PIL import Image
from scipy.spatial import cKDTree
from scipy.spatial.transform import Rotation
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components

SOURCES = {
    'sam': 'fbf6558ff408b6c5d12c82a5aaa506e07ec796f963a9ac1d4b9c88a39b0fd429',
    'maya': '3c22e60a599526d264f7cbb744e5bc1f6b1e93a79daade322942c49e7aac6ab3'
}

X, Y, Z = np.eye(3)
PI = np.pi
# Order shared with citizens.hpp
PLAIN, SKIN, HAIR, TOP, PANTS, SHOES, TRIM, BAG, STRAP, COVER, RIM, OUTER, LINING, EYE = range(14)
BASE, TAIL, BUN, FRINGE, SPECS, PACK, TOTE, PHONE, UMBRELLA, COLLAR, LAP, JACKET, BOB, TIE, SHORT, LONG, CROP, SCALP = range(18)
PELVIS, SPINE, CHEST, NECK, HEAD = range(5)
UPPER, FORE, HAND, CURL, THIGH, CALF, FOOT = range(5, 12)  # +7 for right
DEVICE, CANOPY, HANDLE = range(19, 22)
TIPS = 22
THUMB = 24
BONES = 25
CLIPS = ('walk', 'walk-bag', 'walk-phone', 'walk-rain', 'idle', 'idle-phone',
         'seat', 'seat-phone', 'seat-bag', 'grip', 'grip-phone')


def unit(v):
    return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1.e-10)


def basis(a, b):
    """Orthonormal axes with first direction fixed."""
    x = unit(a)
    z = unit(np.cross(x, b))
    return np.column_stack((x, np.cross(z, x), z))


def rx(angle):
    return Rotation.from_rotvec(X * angle).as_matrix()


def ry(angle):
    return Rotation.from_rotvec(Y * angle).as_matrix()


def rz(angle):
    return Rotation.from_rotvec(Z * angle).as_matrix()


def transform(r, origin, target):
    return np.column_stack((r, target - r @ origin))


def point(m, p):
    return m[:, :3] @ p + m[:, 3]


def bend(a, b, c, start, end, pole):
    """Two-link IK. Preserve the bind plane, including forearm roll."""
    u, v = b - a, c - b
    axis = unit(end - start)
    d = np.linalg.norm(end - start)
    x = (u @ u - v @ v + d*d) / (2*d)
    y = np.sqrt(max(.000025, u @ u - x*x))
    mid = start + x*axis + y*unit(pole - axis*(pole @ axis))
    d1, d2 = mid - start, end - mid
    return (transform(basis(d1, d2) @ basis(u, v).T, a, start),
            transform(basis(d2, -d1) @ basis(v, -u).T, b, mid))


def smooth(x):
    x = np.clip(x, 0, 1)
    return x*x*(3 - 2*x)


class Rig:
    def __init__(self, name):
        raw = Path(f'raw/{name}.glb').read_bytes()
        if sha256(raw).hexdigest() != SOURCES[name]:
            raise ValueError(f'Unexpected revision of {name}.glb')
        size = struct.unpack_from('<I', raw, 12)[0]
        self.g = g = json.loads(raw[20:20+size])
        self.buf = raw[28+size:]
        skin = g['skins'][0]
        self.names = [g['nodes'][i]['name'] for i in skin['joints']]
        self.bind = np.linalg.inv(self.read(skin['inverseBindMatrices']).reshape(-1, 4, 4)
                                  .transpose(0, 2, 1).astype(float))[:, :3, 3]
        self.parts = {}
        for m in g['meshes']:
            for p in m['primitives']:
                label = g['materials'][p['material']]['name'].lower()
                attrs = {k: self.read(v) for k, v in p['attributes'].items()}
                self.parts.setdefault(label, []).append(
                    (attrs, self.read(p['indices']).reshape(-1, 3)))
        self.female = name == 'maya'
        self.eye = 1.553 if self.female else 1.657
        self.depth = .133 if self.female else .146
        self.sole = self.get('shoes')[0]['POSITION']
        self.sole = self.sole[self.sole[:, 0] > 0] - self.bind[0]
        self.map = np.array([self.joint(n) for n in self.names])
        skin = next(i for i in g['images'] if 'light' in i['name'])
        view = g['bufferViews'][skin['bufferView']]
        k = view['byteOffset']
        self.skin = np.array(Image.open(BytesIO(self.buf[k:k+view['byteLength']])).convert('RGB'))

    def read(self, i):
        a = self.g['accessors'][i]
        b = self.g['bufferViews'][a['bufferView']]
        dim = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}[a['type']]
        dtype = {5126: '<f4', 5123: '<u2', 5125: '<u4', 5121: 'u1'}[a['componentType']]
        return np.frombuffer(self.buf, dtype, a['count']*dim,
                             b['byteOffset'] + a.get('byteOffset', 0)).reshape(-1, dim)

    def get(self, word, side=0):
        return next(v[side] for k, v in self.parts.items() if word in k)

    @staticmethod
    def joint(name):
        core = {'pelvis': PELVIS, 'Root': PELVIS, 'spine_01': SPINE, 'spine_02': SPINE,
                'spine_03': CHEST, 'neck_01': NECK, 'head': HEAD, 'held_accessory': DEVICE}
        if name in core:
            return core[name]
        if name.startswith('clavicle'):
            return CHEST
        if name.startswith('thumb') and name.endswith('_l'):
            return THUMB
        if '_02_' in name or '_03_' in name:
            if not name.startswith('thumb'):
                return TIPS + int(name.endswith('_r'))
        limb = {'foot': FOOT, 'ball': FOOT, 'thigh': THIGH, 'calf': CALF,
                'upperarm': UPPER, 'lowerarm': FORE, 'hand': HAND, 'thumb': HAND}
        return limb.get(name.split('_')[0], CURL) + (7 if name.endswith('_r') else 0)

    def step(self, t, s):
        # A stride is 1.30 m. The ankle moves backwards at walking speed
        # through contact, pivoting first on the heel and then on the toe.
        angle = (-.19*(1-smooth(t/.095)) + .815*smooth((t-.387)/.265)
                 - 1.005*smooth((t-.65)/.276))
        rot = ry(.082*s) @ rx(angle)
        y = -(self.sole @ rx(angle)[1]).min() + .001
        if t > .60:
            y += .064*np.sin(PI*(t-.60)/.4)**2
        toe = .168*(1-np.cos(angle)) + .065*np.sin(angle)
        z = .31 - 1.30*t + toe + (1.30-toe)*smooth((t-.60)/.40)
        return np.array([s*(.074+.014*smooth((t-.55)/.2)*(1-smooth((t-.75)/.22))), y, z]), rot

    def pose(self, clip, t):
        b = self.bind
        m = np.zeros((BONES, 3, 4))
        seat = clip.startswith('seat')
        walk = clip.startswith('walk')
        phone = clip.endswith('phone')
        a = t*2*PI
        k = .91 if self.female else 1.
        if walk:
            stride = np.cos(a-.10)
            pelvis = b[5] + np.array([.019*np.sin(a), -.039-.022*np.cos(2*a-.34), 0])
            hip = ry(-.142*stride) @ rz(-.035*np.sin(a))
            chest = ry(.103*stride) @ rx(.04) @ rz(.021*np.sin(a))
            glance = -.042*stride
        else:
            stride = 0.
            pelvis = np.array([.0, .551 if seat else b[5, 1]-.016, 0.])
            if not seat:
                pelvis[0] += .018*np.sin(a)
            hip = np.eye(3)
            chest = rz(.014*np.sin(2*a)) @ ry(.041*np.sin(a)) @ rx(
                (.153 if phone else .055) + .008*np.sin(3*a))
            glance = .29*smooth((t-.35)/.09)*(1-smooth((t-.57)/.105)) - .109*np.sin(a)
        bar = clip == 'barista'
        if bar:
            # One pour, ease up, settle, check the cup. Two held props share
            # the same rig space as the hands and therefore never interpolate
            # independently of the character's motion.
            lift = .5-.5*np.cos(a)
            pour = smooth((lift-.28)/.56)
            chest = ry(-.142+.176*np.sin(a)) @ rx(.103+.051*lift)
            cup = np.array([.055+.018*np.sin(2*a), 1.17+.083*lift, .421+.041*lift])
            pitch = rz(-.93*pour-.075) @ ry(-.083)
            jug = cup+np.array([-.235+.102*pour, .032+.153*lift, -.031+.036*lift])
            m[DEVICE] = transform(np.eye(3), np.zeros(3), cup)
            m[HANDLE] = transform(pitch, np.zeros(3), jug)
        m[PELVIS] = transform(hip, b[5], pelvis)
        m[SPINE] = transform((hip+chest)*.5, b[5], pelvis)
        m[CHEST] = transform(chest, b[5], pelvis)
        look = ry(.111 if phone else glance) @ rx((.558 if phone else .052)
                                                  + (.015 if walk else .034)*np.sin(2*a))
        if bar:
            look = ry(-.104*np.sin(a)-.055) @ rx(.179+.383*lift)
        m[NECK] = transform((chest+look)*.5, b[50], point(m[CHEST], b[50]))
        m[HEAD] = transform(look, b[51], point(m[NECK], b[51]))
        if clip == 'seat-bag':
            m[HANDLE] = transform(ry(.038*np.sin(a)) @ rx(-.075), np.zeros(3),
                                  np.array([0., .642, .295*k]))
        for side, s in enumerate((1, -1)):
            off = side*7
            leg = 52+2*side
            ankle = 2*side
            start = point(m[PELVIS], b[leg])
            if seat:
                foot = np.array([s*.127, b[ankle, 1], .395*k + s*.023])
                fr = ry(.108*s)
                # The seat fixes the hip height. Set the knee explicitly so
                # neither the back of the thigh nor the sole can float.
                knee = np.array([s*.115, .535 if self.female else .547, .421*k])
                h, j, f = b[leg], b[leg+1], b[ankle]
                m[THIGH+off] = transform(basis(knee-start, X) @ basis(j-h, X).T, h, start)
                m[CALF+off] = transform(basis(foot-knee, X) @ basis(f-j, X).T, j, knee)
                m[CALF+off, :, :3] += np.outer(foot-point(m[CALF+off], f), f-j) / ((f-j)@(f-j))
                m[CALF+off, :, 3] = knee-m[CALF+off, :, :3] @ j
            else:
                if walk:
                    foot, fr = self.step((t+side*.5) % 1., s)
                else:
                    foot = np.array([.119*s, b[ankle, 1], .076*s])
                    fr = ry(.15*s)
                m[THIGH+off], m[CALF+off] = bend(b[leg], b[leg+1], b[ankle],
                                                 start, foot, Z+X*(.12*s))
            m[FOOT+off] = transform(fr, b[ankle], foot)
            # Wrist targets are defined beside the torso, above a knee, or
            # around an actual grip. The fingers curl about the knuckles.
            arm = 10+side*20
            wrist = arm+2
            first = wrist+1+side
            shoulder = point(m[CHEST], b[arm])
            span = np.linalg.norm(b[arm+1]-b[arm]) + np.linalg.norm(b[wrist]-b[arm+1])
            curl, fold = .21, .41
            swing = -s*stride
            if bar:
                if not side:
                    hand = cup+np.array([.096, .018, -.087])
                    width, fingers = Y, Z-.22*X
                else:
                    hand = jug+pitch @ np.array([-.098, .007, -.081])
                    width, fingers = pitch @ Y, pitch @ (Z+.19*X)
                curl, fold = .984, 1.09
            elif phone and not side:
                adjust = 0. if walk else .017*np.sin(2*a)
                hand = shoulder + np.array([-.075, -.122+adjust, .304-adjust*.5])*k
                device = rx(.65-adjust*2.7) @ ry(.13)
                width, fingers = device @ Y, device @ (-X+.168*Y+.04*Z)
                curl, fold = .34, .71
                m[DEVICE] = transform(device, np.zeros(3),
                                      hand+device @ np.array([-.079, .044, -.024])*k)
            elif clip.startswith('grip') and side:
                # The nearest vertical pole is 475 mm along the car.
                # Keep the palm fixed while the shoulders shift and turn.
                hand = np.array([-.247, 1.263*k, .40573]) - np.array([.032, 0., .084])*k
                width, fingers = Y, Z
                curl, fold = .83, 1.06
            elif clip == 'walk-rain' and not side:
                hand = shoulder + np.array([.023, -.239, .231])*k
                width, fingers = Y, Z
                curl, fold = .88, .91
                m[CANOPY] = transform(ry(.04*stride) @ rx(-.129) @ rz(.182), np.zeros(3),
                                      hand+np.array([-.031, .0, .085])*k)
            elif clip == 'seat-bag':
                hand = np.array([s*.138, .892, .292*k])
                width, fingers = -s*X-.51*Z, Z-.42*Y-.48*s*X
                curl, fold = .23, .41
            elif seat:
                hand = np.array([s*.126, .683 if phone else .675, .264*k])
                width, fingers = -s*X, Z-.154*Y-.15*s*X
                curl, fold = .045, .141
            else:
                bag = side and clip == 'walk-bag'
                swing *= .44 if bag else 1.
                delta = np.array([s*(.086 if bag else .049), 0, (.041+.214*swing)*k])
                delta[1] = -np.sqrt(max(.001, (span-.019)**2-delta@delta))
                hand = shoulder+delta
                width, fingers = Z, -Y+(.055+.33*swing)*Z
                if bag:
                    curl, fold = .96, 1.34
                    m[HANDLE] = transform(rx(.09*stride) @ rz(-.072), np.zeros(3),
                                          hand+np.array([.022, -.102, .006])*k)
            pole = np.array([s*.22, -.43, -1.])
            if seat or (phone and not side):
                pole = np.array([s*.35, -.8, -1.])
            m[UPPER+off], m[FORE+off] = bend(b[arm], b[arm+1], b[wrist], shoulder, hand, pole)
            knuckles = b[first]-b[first+6]
            middle = b[first+3]
            rot = basis(fingers, width) @ np.diag([.927, .883, 1.]) @ basis(middle-b[wrist], knuckles).T
            m[HAND+off] = transform(rot, b[wrist], hand)
            turn = Rotation.from_rotvec(-unit(width)*s*curl).as_matrix()
            m[CURL+off] = transform(turn @ rot, middle, point(m[HAND+off], middle))
            tip = b[first+4]
            turn2 = Rotation.from_rotvec(-unit(width)*s*fold).as_matrix()
            m[TIPS+side] = transform(turn2 @ turn @ rot, tip, point(m[CURL+off], tip))
            if not side:
                m[THUMB] = m[HAND]
                if phone:
                    thumb = b[first+12]
                    tap = .107*np.sin(2*a) if walk else .24*np.sin(5*a)*smooth(np.sin(a)+.21)
                    roll = Rotation.from_rotvec(device[:, 2]*(.15+tap)).as_matrix()
                    m[THUMB] = transform(roll @ rot, thumb, point(m[HAND], thumb))
        return m


def normals(p, f):
    a, b, c = p[f].transpose(1, 0, 2)
    face = np.cross(b-a, c-a)
    n = np.zeros_like(p)
    for k in f.T:
        np.add.at(n, k, face)
    return unit(n)


def occlusion(p, n, f):
    """Cosine-weighted hemisphere, fixed Fibonacci lattice. Short rays only."""
    scene = rtcore_scene.EmbreeScene()
    geometry = TriangleMesh(scene, p.astype('f'), f.astype('i'))
    origin = (p+n*.0014).astype('f')
    total, blocked = np.zeros(len(p)), np.zeros(len(p))
    count = 112
    for i in range(count):
        y = (2*i+1)/count - 1
        a = i*PI*(3-np.sqrt(5))
        d = np.array([np.sqrt(1-y*y)*np.cos(a), y, np.sqrt(1-y*y)*np.sin(a)])
        cos = np.maximum(0, n @ d)
        dist = scene.run(origin, np.broadcast_to(d, p.shape).astype('f'), query='DISTANCE')
        total += cos
        blocked += cos * np.maximum(0, 1-dist/.17)
    del geometry
    return 1-.64*np.divide(blocked, total, out=np.zeros_like(total), where=total > 0)


class Model:
    def __init__(self, rig, lod, jacket):
        self.jacket = jacket
        self.rig, self.lod = rig, lod
        self.mesh = []
        self.clothes()
        self.shade()
        self.face()
        self.accessories()

    def add(self, p, f, material, color, bone, part=BASE, n=None):
        p, f = np.array(p, float), np.array(f, int)
        if n is None:
            n = normals(p, f)
        n[np.linalg.norm(n, axis=1) < .1] = Z
        if np.isscalar(bone):
            w = np.zeros((len(p), BONES))
            w[:, bone] = 1.
        else:
            w = bone
        rgb = np.broadcast_to(color, p.shape).astype(float)
        slots = np.broadcast_to(material, len(p)).copy()
        self.mesh.append((part, p, f, n, rgb, slots, w))

    def source(self, name, targets, material, color=255, part=BASE, side=0, component=None):
        attrs, idx = self.rig.get(name, side)
        p0 = attrs['POSITION'].astype(float)
        p, i, inv = np.unique(p0.round(6), axis=0, return_index=True, return_inverse=True)
        f = inv[idx]
        if component is not None:
            a = coo_matrix((np.ones(f.size), (f.ravel(), np.roll(f, 1, 1).ravel())),
                           shape=(len(p), len(p)))
            _, labels = connected_components(a, directed=False)
            selection = np.argsort(-np.bincount(labels))[component]
            f = f[np.isin(labels[f[:, 0]], selection)]
            ids, f = np.unique(f, return_inverse=True)
            p, i = p[ids], i[ids]
        # Weld UV seams first. Transfer skin and the original smooth normals
        # from nearby samples after the quadric edge collapses.
        target = targets[self.lod]
        if not target:
            return
        if len(f) > target:
            p, f = fast_simplification.simplify(p, f.astype('i'), target_count=target, agg=6)
        tree = cKDTree(p0[i])
        if name == 'body.body' and self.lod < 2:
            # Even out thin triangles left by simplification. Slide along the
            # skin tangent so the nose, lips and eyelids keep their profile.
            edges = coo_matrix((np.ones(f.size), (f.ravel(), np.roll(f, 1, 1).ravel())),
                               shape=(len(p), len(p))).tocsr()
            edges += edges.T
            count = np.maximum(1, edges.sum(1).A)
            for _ in range(2):
                normal = attrs['NORMAL'][i[tree.query(p)[1]]]
                delta = (edges @ p)/count-p
                tangent = delta - normal*(normal*delta).sum(1, keepdims=True)*.96
                p += tangent*np.minimum(.39, .0014/np.maximum(np.linalg.norm(tangent, axis=1), 1.e-7))[:, None]
        dist, ix = tree.query(p, k=3)
        ix = i[ix]
        strength = 1 / (.00024 + dist)**2
        strength /= strength.sum(1, keepdims=True)
        w = np.zeros((len(p), BONES))
        for j in range(3):
            b = self.rig.map[attrs['JOINTS_0'][ix[:, j]]]
            np.add.at(w, (np.arange(len(p))[:, None], b),
                      attrs['WEIGHTS_0'][ix[:, j]] * strength[:, j, None])
        n = unit((attrs['NORMAL'][ix]*strength[:, :, None]).sum(1))
        if material == SKIN:
            im = self.rig.skin
            uv = np.floor(attrs['TEXCOORD_0'][ix] * im.shape[0]).astype(int) % im.shape[0]
            color = (im[uv[:, :, 1], uv[:, :, 0]]*strength[:, :, None]).sum(1)
            # Normalize both diffuse maps to one reference complexion.
            color *= [.96, .91, .88] if self.rig.female else [1.01, 1.03, 1.05]
        if material == HAIR and name.startswith(('short', 'ponytail')):
            # Strand roots are darker than the crown.
            color = (157 + 76*smooth((p[:, 1]-self.rig.eye+.07)/.18)
                     + 18*np.cos(p[:, 0]*711+p[:, 2]*83))[:, None]
        if name.startswith('eyebrow'):
            p[:, 1] = (p[:, 1]-self.rig.eye)*.78 + self.rig.eye + .004
            p[:, 2] += .0013
            color = 218
        if material == SHOES:
            if self.rig.female:
                p[:, 1] -= .39*np.maximum(0, p[:, 1]-.079)
            material = np.where(p[:, 1] < .019, TRIM, SHOES)
            color = (196+43*smooth(p[:, 1]/.081))[:, None]
        if name == 'body.body':
            # Relax the spread fingers of the A-pose. Preserve the palm and wrist.
            for j in (0, 1):
                wrist = self.rig.bind[12+j*20]
                first = 13+j*21
                middle = self.rig.bind[first+3]
                axis = basis(middle-wrist, self.rig.bind[first]-self.rig.bind[first+6])[:, 1]
                spread = (p-middle) @ axis
                hand = w[:, HAND+j*7]+w[:, CURL+j*7]+w[:, TIPS+j]
                pull = hand*smooth(((p-wrist) @ unit(middle-wrist)-.047)/.115)
                p -= np.outer(.48*spread*pull, axis)
            # Relax the upper lids and corners of the mouth.
            # Keep the decimated scalp underneath thicker and thinner
            # hairstyles, even when the head turns at close range.
            top = smooth((p[:, 1]-self.rig.eye-.025)/.056)
            p -= (p-[0., self.rig.eye+.014, .04])*(.103*top)[:, None]
            x, y, z = p.T
            front = smooth((z-.084)/.048)
            eye = y-self.rig.eye
            lid = np.exp(-((abs(x)-.032)/.019)**4-(eye/.014)**2)*front
            p[:, 1] -= lid*(.225*eye + .0013)
            lip = self.rig.eye - (.067 if self.rig.female else .078)
            p[:, 1] += .0017*np.exp(-((abs(x)-.024)/.014)**2 - ((y-lip)/.013)**2)*front
            color *= (1-.25*lid*smooth(eye/.003))[:, None]
        if name == 'top' or name in ('trousers', 'bottom'):
            # Soft creases are part of the actual cloth silhouette. Use a
            # different wavelength for falls, elbows and gathered cuffs.
            x, y, z = p.T
            if name == 'top':
                gather = .3 + .7*np.exp(-((y-1.026)/.143)**2) + .4*smooth((abs(x)-.2)/.14)
                phase = 69*y+23*x+11*z+1.6*np.sin(x*25+y*6)
            else:
                gather = .22 + .73*np.exp(-((y-.477)/.086)**2)+.84*np.exp(-((y-.163)/.117)**2)
                phase = 74*y+18*abs(x)+21*z+1.71*np.sin(23*x+y*7)
            fold = np.sin(phase)+.42*np.sin(1.63*phase)
            p += n*(.0054*fold*gather)[:, None]
            n = unit(n + (.186*gather)[:, None]*(normals(p, f)-n))
            color = (color*(.96+.094*fold*gather))[:, None]
            if name == 'trousers':
                p[:, 0] *= 1-.059*smooth((y-.57)/.26)
            if name == 'top' and self.rig.female:
                p[:, 2] -= .019*smooth((.994-y)/.063)*smooth(z/.095)
        self.add(p, f, material, color, w, part, n)

    def clothes(self):
        female = self.rig.female
        body = 'body.body'
        if female:
            self.source(body, [5050, 1570, 370], SKIN)
            self.source('ponytail', [780, 170, 90], HAIR, part=SCALP, component=1)
            self.scalp = self.mesh[-1]
            self.source('ponytail', [420, 72, 26], HAIR, part=TAIL, component=0)
        else:
            self.source(body, [3900, 1080, 245], SKIN, component=0)
            self.source(body, [840, 130, 48], SKIN, component=slice(1, 3))
            self.source('short01', [690, 155, 75], HAIR, part=CROP, component=0)
            self.crop = self.mesh[-1]
        self.source('top', [1760, 510, 202], TOP, 241, BASE if female else LONG)
        self.shirt = self.mesh[-1]
        self.source('trousers' if female else 'bottom', [1540, 408, 134], PANTS, 238)
        self.source('shoes', [705, 182, 91], SHOES)
        for side in range(2):
            self.source('ankle lining', [60, 28, 12], PLAIN, (35, 36, 41), side=side)

    def shade(self):
        offset, faces = 0, []
        for _, p, f, *_ in self.mesh:
            faces.append(f+offset)
            offset += len(p)
        pts = np.concatenate([a[1] for a in self.mesh])
        n = np.concatenate([a[3] for a in self.mesh])
        ao = occlusion(pts, n, np.concatenate(faces))
        offset = 0
        for _, p, _, n, c, slot, _ in self.mesh:
            # Add a soft fill from above even under flat interior lighting.
            light = (.911+.089*n[:, 1]) * ao[offset:offset+len(p)]
            light = np.where(slot == SKIN, .19+.81*light, light)
            # The cuff may be absent on the short-sleeve variant.
            bare = (slot == SKIN) & (np.abs(p[:, 0]) > .38)
            light[bare] = .57+.43*light[bare]
            c *= light[:, None]
            offset += len(p)

    def face(self):
        self.source('eyebrow', [108, 24, 0], HAIR, 187)
        rig = self.rig
        if self.lod == 2:
            return
        # Concentric cornea rings. The surrounding eyelids mask the globe.
        for s in (-1, 1):
            eye = np.array([s*.0315, rig.eye-.0005, rig.depth-.015])
            p, f, c = [], [], []
            steps = 16 if not self.lod else 7
            rings = [(0., (29, 21, 17)), (.0027, (29, 21, 17)), (.0043, (87, 53, 33)),
                     (.0057, (40, 28, 22)), (.0062, (198, 180, 161)),
                     (.009, (182, 170, 158)), (.015, (111, 84, 69))]
            if self.lod:
                rings = [rings[i] for i in (0, 3, 5, 6)]
            for j, (r, color) in enumerate(rings):
                for i in range(steps):
                    a = 2*PI*i/steps
                    p.append(eye + [r*np.cos(a), r*np.sin(a), np.sqrt(.0151**2-r*r)])
                    c.append(color)
                    if j:
                        u, v = steps*j+i, steps*j+(i+1) % steps
                        f.append([u-steps, u, v])
                        if j > 1:
                            f.append([u-steps, v, v-steps])
            self.add(p, f, EYE, c, HEAD, n=unit(np.array(p)-eye))
            if not self.lod:
                q = eye + [-.0014, .0011, .0155]
                self.add([q-X*.0009, q+Y*.0009, q+X*.0009, q-Y*.0009],
                         [[0, 1, 2], [2, 3, 0]], EYE, (234, 224, 210), HEAD)

    def strips(self, rings, slot, color, bone, part, loop=True, caps=False):
        rows, cols, _ = np.shape(rings)
        faces = []
        for j in range(1, rows):
            for i in range(cols if loop else cols-1):
                u, v = j*cols+i, j*cols+(i+1) % cols
                faces.extend([[u-cols, u, v], [u-cols, v, v-cols]])
        if caps:
            for i in range(1, cols-1):
                last = (rows-1)*cols
                faces.extend([[0, i, i+1], [last, last+i+1, last+i]])
        self.add(np.reshape(rings, (-1, 3)), faces, slot, color, bone, part)

    def loft(self, center, rings, slot, bone, part, exponent=.48, count=None):
        """Rounded cross-sections, from bottom to top. Last column is value."""
        sides = count or (14, 8, 6)[self.lod]
        def power(x):
            return np.sign(x)*abs(x)**exponent
        a = (np.arange(sides)+.5)*2*PI/sides
        section = np.column_stack((power(np.cos(a)), np.zeros(sides), power(np.sin(a))))
        p, shades = [], []
        for y, rx, rz, color in rings:
            p.append(center + y*Y + section*[rx, 0, rz])
            shades.extend([color]*sides)
        self.strips(p, slot, np.array(shades)[:, None], bone, part, caps=True)

    def cord(self, pts, radius, slot, color, bone, part, wide=None, sides=None):
        n = sides or (6, 4, 3)[self.lod]
        p = np.array(pts)
        a = np.arange(n)*2*PI/n
        rings = []
        for i, t in enumerate(np.gradient(p, axis=0)):
            r = basis(t, wide if wide is not None else X if abs(unit(t)[0]) < .91 else Z)
            w = np.broadcast_to(radius, 2)
            rings.append(p[i]+np.outer(np.cos(a)*w[0], r[:, 1])+np.outer(np.sin(a)*w[1], r[:, 2]))
        self.strips(rings, slot, color, bone, part, caps=True)

    def panel(self, center, w, h, slot, color, bone, part):
        a = center-.5*w-.5*h
        self.add([a, a+w, a+w+h, a+h], [[0, 1, 2], [0, 2, 3]], slot, color, bone, part)

    def glasses(self):
        if self.lod == 2:
            return
        y, z = self.rig.eye, self.rig.depth+.017
        for s in (-1, 1):
            # Thin acetate frames follow the curve of the cheek; no opaque
            # lens cards or alpha sorting through train windows.
            points = []
            n = 16 if not self.lod else 8
            for i in range(n+1):
                a = 2*PI*i/n
                x = .035+.026*np.sign(np.cos(a))*abs(np.cos(a))**.67
                v = y-.002+.018*np.sign(np.sin(a))*abs(np.sin(a))**.72
                points.append([x*s, v, z+.004-.012*(x/.062)**2])
            self.cord(points, .00165, RIM, 232, HEAD, SPECS, wide=Z, sides=4)
            self.cord([[s*.06, y+.005, z-.006], [s*.071, y+.006, z-.014],
                       [s*.078, y+.001, .039], [s*.076, y-.016, .008]],
                      .00185, RIM, 223, HEAD, SPECS, sides=4)
        self.cord([[-.011, y+.002, z+.003], [0, y+.005, z+.004], [.011, y+.002, z+.003]],
                  .00165, RIM, 255, HEAD, SPECS, sides=4)

    def hair(self):
        if self.rig.female:
            self.loft(np.array([0., 1.574, -.082]),
                      [(-.047, .025, .02, 151), (-.025, .049, .041, 207),
                       (.012, .054, .047, 230), (.044, .034, .032, 242),
                       (.051, .012, .012, 199)], HAIR, HEAD, BUN, 1.)
            # Lower the fringe on the loose hairstyle. Keep a high side
            # part and push the strands gently away from the forehead.
            _, p, f, n, c, _, w = self.scalp
            p = p.copy()
            x, y, z = p.T.copy()
            front = smooth((z-.066)/.053)*smooth((y-1.566)/.041)
            ends = front*smooth((1.673-y)/.047)
            sweep = np.exp(-((x+.036)/.029)**2)
            p[:, 2] += front*.014+ends*.014
            p[:, 1] += .006*front-ends*(.05-.016*sweep+.0025*np.sin(71*x))
            p[:, 0] *= 1+.08*front
            p[:, 0] += .003*ends
            self.add(p, f, HAIR, c*(1-.185*ends[:, None]), w, BOB, n)
            # Graduated bob. Open at the front for the face and neck.
            n = (26, 13, 7)[self.lod]
            p, colors = [], []
            for h, width, length, fringe, value in [
                    (1.383, .096, .113, 1.03, 130), (1.427, .102, .124, 1.01, 196),
                    (1.498, .104, .122, .904, 211), (1.572, .097, .112, .85, 210),
                    (1.632, .073, .082, .55, 231), (1.657, .021, .04, .34, 192)]:
                ring = []
                for i, a in enumerate(np.linspace(-PI+fringe, PI-fringe, n)):
                    u = np.sin(a)
                    ring.append([width*u, h+.008*u+.003*np.cos(23*a), .031-length*np.cos(a)])
                    colors.append(value+19*np.cos(i*13.9))
                p.append(ring)
            self.strips(p, HAIR, np.array(colors)[:, None], HEAD, BOB, loop=False)
        else:
            # A side-swept fringe from the same scalp. Deform the hairline
            # and crown together so there is no seam where the two meet.
            _, p, f, n, c, _, w = self.crop
            p = p.copy()
            x, y, z = p.T.copy()
            front = smooth((z-.045)/.08)*smooth((y-1.648)/.065)
            ends = front*smooth((1.779-y)/.051)
            p[:, 2] += front*.009+ends*.018
            p[:, 1] += front*.008-ends*(.049+.013*np.sin(29*x+.82)+.003*np.cos(264*x))
            p[:, 0] *= 1+.067*front
            p[:, 0] -= .009*ends
            self.add(p, f, HAIR, c*(1-.18*ends[:, None]), w, FRINGE, n)

    def backpack(self):
        female = self.rig.female
        y = 1.18 if female else 1.248
        z = -.144 if female else -.173
        center = np.array([0., y, z])
        rings = [(-.246, .118, .068, 119), (-.22, .149, .087, 171), (-.157, .155, .09, 207),
                 (.115, .151, .083, 222), (.161, .137, .074, 245), (.191, .109, .057, 220),
                 (.197, .066, .035, 194)]
        self.loft(center, rings if not self.lod else [rings[i] for i in (0, 1, 3, 5)],
                  BAG, CHEST, PACK, .62)
        if female:
            path = [[.106, 1.318, -.109], [.101, 1.386, -.048], [.115, 1.405, .008],
                    [.128, 1.383, .079], [.132, 1.31, .132], [.124, 1.234, .166],
                    [.128, 1.17, .145], [.142, 1.091, .074], [.147, 1.035, -.061],
                    [.131, .998, -.162]]
        else:
            path = [[.103, 1.407, -.143], [.12, 1.489, -.061], [.128, 1.512, .004],
                    [.133, 1.479, .076], [.135, 1.411, .118], [.15, 1.32, .142],
                    [.16, 1.25, .125], [.176, 1.18, .076], [.183, 1.097, -.063],
                    [.134, 1.056, -.19]]
        for s in (-1, 1):
            strap = np.array(path)*[s, 1, 1]
            self.cord(strap if not self.lod else strap[[0, 2, 4, 5, 7, 9]],
                      (.024, .008), STRAP, 242, CHEST, PACK, wide=X, sides=5 if not self.lod else 3)
            if not self.lod:
                self.cord(strap[4:6]+Z*.007, (.016, .003), BAG, 213, CHEST, PACK, wide=X, sides=4)
                self.cord([strap[5]-X*.022+Z*.009, strap[5]+X*.022+Z*.009], .005,
                          PLAIN, (51, 52, 48), CHEST, PACK, sides=4)
        if self.lod == 2:
            return
        self.loft(center-.083*Z, [(-.207, .093, .015, 121), (-.183, .133, .036, 189),
                  (-.035, .126, .033, 239), (-.012, .102, .015, 216)], BAG, CHEST, PACK)
        self.cord([center+[-.058, .151, 0], center+[-.042, .238, 0],
                   center+[.042, .238, 0], center+[.058, .151, 0]], .01, STRAP, 243, CHEST, PACK)
        self.panel(center-.054*Y-.118*Z, X*.207, Y*.009, STRAP, 212, CHEST, PACK)
        self.panel(center+.068*Y-.087*Z, X*.039, Y*.018, PLAIN, (166, 139, 107), CHEST, PACK)
        if not self.lod:
            for depth in (.0, -.046):
                self.cord([center+[x, h, depth] for x, h in (
                    (-.152, -.11), (-.152, .116), (-.135, .166), (-.089, .195), (.089, .195),
                    (.135, .166), (.152, .116), (.152, -.11))], .004, STRAP, 227, CHEST, PACK)
            self.panel(center-.082*X-.071*Y-.119*Z, X*.009, Y*.038, PLAIN, (162, 162, 158), CHEST, PACK)

    def shopping(self):
        self.loft(-X*.064, [(-.49, .063, .154, 143), (-.465, .077, .161, 197),
                  (-.213, .071, .164, 233), (-.171, .059, .161, 184),
                  (-.161, .062, .157, 241)], BAG, HANDLE, TOTE, .38, (12, 8, 6)[self.lod])
        for s in (-1., 1.):
            self.cord([[s*.047-.064, -.182, -.097], [0, -.023, -.042], [0, 0, 0],
                       [0, -.023, .042], [s*.047-.064, -.182, .097]], .0065,
                      STRAP, 238, HANDLE, TOTE, sides=4)
        if self.lod<2:
            self.panel([-.144, -.294, 0], Z*.13, Y*.048, PLAIN, (206, 189, 161), HANDLE, TOTE)
            self.panel([-.145, -.297, 0], Z*.071, Y*.009, STRAP, 191, HANDLE, TOTE)
            self.panel([-.14, -.434, 0], Z*.267, Y*.008, STRAP, 220, HANDLE, TOTE)

        self.loft(np.zeros(3), [(0, .13, .064, 149), (.016, .156, .073, 182),
                  (.173, .146, .068, 211), (.207, .132, .055, 235),
                  (.218, .124, .041, 202)], BAG, HANDLE, LAP, .40)
        if self.lod < 2:
            self.loft(Z*.064, [(.041, .116, .012, 150), (.131, .129, .014, 214),
                      (.148, .132, .011, 223)], STRAP, HANDLE, LAP)
            self.cord([[-.064, .213, 0], [-.053, .257, 0], [.052, .257, 0], [.064, .213, 0]],
                      .009, STRAP, 236, HANDLE, LAP)
            self.panel(.08*Z+.131*Y, X*.035, Y*.041, PLAIN, (162, 142, 106), HANDLE, LAP)

    def phone(self):
        self.loft(np.zeros(3), [(-.074, .032, .005, 123), (-.069, .037, .006, 204),
                  (.069, .037, .006, 242), (.074, .032, .005, 180)], RIM, DEVICE, PHONE, .23, 8)
        self.panel(-.0065*Z, X*.067, Y*.138, PLAIN, (83, 110, 142), DEVICE, PHONE)
        if not self.lod:
            self.panel(.0065*Z+.047*Y-.014*X, X*.025, Y*.038, PLAIN, (42, 44, 49), DEVICE, PHONE)
            for y in (.04, .055):
                self.cord([[-.014, y, .006], [-.014, y, .009]], .006, PLAIN,
                          (14, 18, 30), DEVICE, PHONE)
            self.panel(-.007*Z+.033*Y, X*.053, Y*.047, PLAIN, (177, 188, 193), DEVICE, PHONE)
            for y in np.arange(-.055, .0, .011):
                self.panel(-.007*Z+y*Y, X*.046, Y*.004, PLAIN, (209, 211, 218), DEVICE, PHONE)

    def umbrella(self):
        self.cord([-.069*Y, .916*Y], .006, PLAIN, (127, 131, 135), CANOPY, UMBRELLA)
        self.cord([-.091*Y, .078*Y], .016, STRAP, 216, CANOPY, UMBRELLA)
        self.cord([.887*Y, .946*Y], .009, STRAP, 237, CANOPY, UMBRELLA)
        steps = (4, 2, 1)[self.lod]
        for j in range(8):
            panel, color, rib = [], [], []
            for r, h in [(.003, .905), (.215, .882), (.414, .814), (.568, .694)]:
                row = []
                for i in range(steps+1):
                    a = (j+i/steps)*PI/4
                    tension = np.sin(PI*i/steps)
                    length = r-.038*tension*(r/.568)**4
                    row.append(np.array([length*np.sin(a), h+.016*tension*r/.568, length*np.cos(a)]))
                    color.append(244-19*(j % 2)-24*r-22*tension)
                panel.append(row)
                rib.append(row[0]-.005*Y)
            self.strips(panel, COVER, np.array(color)[:, None], CANOPY, UMBRELLA, loop=False)
            if not self.lod:
                self.cord(rib, .0037, STRAP, 188, CANOPY, UMBRELLA, sides=4)
                self.cord([.649*Y, rib[1]], .0025, PLAIN, (109, 113, 117), CANOPY, UMBRELLA, sides=3)
                self.cord([rib[-2]*.08+rib[-1]*.92, rib[-1]-.014*Y], .005,
                          STRAP, 209, CANOPY, UMBRELLA, sides=4)

    def short_sleeves(self, p, f, n, c, w):
        """Cut both sleeves square to the upper arm, keeping shared edges."""
        shoulder, elbow, wrist = self.rig.bind[10:13]
        axis = unit(elbow-shoulder)
        d = np.minimum(abs(p[:, 0])-shoulder[0]-.028,
                       (p-shoulder) @ axis-.167)
        left = p[:, 0] < 0
        d[left] = np.minimum(abs(p[left, 0])-shoulder[0]-.028,
                             (p[left]*[-1, 1, 1]-shoulder) @ axis-.167)
        # Keep torso points that also project below the sleeve plane.
        d[w[:, [UPPER, FORE, UPPER+7, FORE+7]].sum(1)<.25] = -.12
        vals = np.column_stack((p, n, c, w))
        verts, faces, shared = [], [], {}
        def index(i, j):
            key = (min(i, j), max(i, j))
            if key not in shared:
                shared[key] = len(verts)
                if i == j:
                    verts.append(vals[i])
                else:
                    v = vals[i]+(vals[j]-vals[i])*(d[i]/(d[i]-d[j]))
                    v[6:9] *= .76
                    verts.append(v)
            return shared[key]
        for tri in f:
            corners = []
            for i, j in zip(tri, (tri[1], tri[2], tri[0])):
                if d[i]<=0:
                    corners.append(index(i, i))
                if (d[i]<=0) != (d[j]<=0):
                    corners.append(index(i, j))
            for j in range(2, len(corners)):
                faces.append([corners[0], corners[j-1], corners[j]])
        v = np.array(verts)
        self.add(v[:, :3], faces, TOP, v[:, 6:9], v[:, 9:], SHORT, unit(v[:, 3:6]))
        if self.rig.female:
            return
        sides = (14, 8, 5)[self.lod]
        theta = np.arange(sides)*2*PI/sides
        lower = unit(wrist-elbow)
        # The source mesh beneath the long sleeves is culled. Bridge from
        # inside each cuff to the existing wrist, tapering past the elbow.
        for side in range(2):
            rings, weights, shade = [], [], []
            cross = unit(np.cross(axis, lower))
            for t, size, weight, tint in [
                    (-.128, .039, 0., .61), (-.096, .043, 0., .69),
                    (-.07, .044, .02, .9), (-.031, .041, .18, .89),
                    (0., .04, .5, .82), (.039, .041, .84, .9),
                    (.074, .043, 1., .96), (.115, .041, 1., .96),
                    (.177, .034, 1., .93), (.228, .027, 1., .89),
                    (.255, .018, 1., .86)]:
                center = elbow + (axis if t < 0 else lower)*t
                tangent = unit(axis*(1-weight)+lower*weight)
                ring = center + size*(np.outer(np.cos(theta), cross) +
                                      np.outer(np.sin(theta), np.cross(tangent, cross))*.918)
                rings.append(ring*([-1, 1, 1] if side else [1, 1, 1]))
                w = np.zeros((sides, BONES))
                w[:, UPPER+side*7] = 1-weight
                w[:, FORE+side*7] = weight
                weights.extend(w)
                shade.extend([tint]*sides)
            self.strips(rings, SKIN, np.outer(shade, [211, 165, 136]), np.array(weights), SHORT)

    def tailoring(self):
        female = self.rig.female
        if female:
            # Grade the other rig's long sleeves to these shoulders, elbows
            # and wrists. Keep the high-neck blouse as a separate base.
            _, p, f, n, c, _, w = self.jacket
            p = p.copy()
            arms = w[:, [UPPER, FORE, HAND, UPPER+7, FORE+7, HAND+7]].sum(1)
            x, y, z = p.T.copy()
            waist = smooth((1.274-y)/.375)*(1-arms)
            p[:, 0] *= .88+.123*waist
            p[:, 1] += -.091+.127*waist+.024*arms*smooth((abs(x)-.27)/.195)
            p[:, 2] += (.039*smooth(z/.121)-.012)*(1-arms) - .035*arms*smooth((x*x-.115)/.087)
            p += n * (.009-.006*arms)[:, None]
            self.add(p, f, OUTER, c, w, JACKET, n)
        else:
            _, p, f, n, c, _, w = self.shirt
        self.short_sleeves(p, f, n, c, w)
        # Project the placket, lapels and pockets onto the cloth. Interpolate
        # its skin weights at the same time so that details stay attached.
        a, b, d = p[f].transpose(1, 0, 2)
        u, v = b-a, d-a
        det = u[:, 0]*v[:, 1]-u[:, 1]*v[:, 0]
        inv = np.divide(1., det, out=np.zeros_like(det), where=abs(det)>1.e-10)
        def surface(x, y, offset):
            y += -.091+.127*smooth((1.274-y)/.375) if female else 0
            dx, dy = x-a[:, 0], y-a[:, 1]
            r = (dx*v[:, 1]-dy*v[:, 0])*inv
            s = (u[:, 0]*dy-u[:, 1]*dx)*inv
            z = a[:, 2]+r*u[:, 2]+s*v[:, 2]
            j = np.argmax(np.where((inv!=0)&(r>=0)&(s>=0)&(r+s<=1), z, -1))
            wz = np.array([1-r[j]-s[j], r[j], s[j]])
            if wz.min() < -.001 or z[j]<.044:
                return [x, y, .092+offset], np.eye(BONES)[CHEST]
            return [x, y, z[j]+offset], wz @ w[f[j]]
        def patch(rows, slot, colors, group, offset=.007):
            rings, weights = [], []
            for h, left, right in rows:
                points = []
                for x in np.linspace(left, right, len(colors)):
                    q, weight = surface(x, h, offset)
                    points.append(q)
                    weights.append(weight)
                rings.append(points)
            self.strips(rings, slot, np.tile(colors, len(rows))[:, None], np.array(weights), group, loop=False)

        # The opening narrows towards the waist, with a folded facing.
        opening = [(.933, .048), (.978, .045), (1.031, .031), (1.092, .026),
                   (1.148, .023), (1.22, .029), (1.26, .032), (1.30, .036),
                   (1.34, .041), (1.385, .048), (1.421, .053), (1.465, .063)]
        if self.lod == 2:
            opening = opening[::3]+opening[-1:]
        patch([(y, -x, x) for y, x in opening], TOP if female else OUTER, [182, 214, 214, 212, 182], JACKET, .009)
        for side in (-1, 1):
            patch([(y, x*side, (x+.012)*side) for y, x in opening], LINING, [138, 241], JACKET, .011)
            if self.lod == 2:
                continue
            patch([(h, left*side, right*side) for h, left, right in
                  [(1.188, .028, .03), (1.267, .034, .065), (1.316, .04, .084),
                   (1.37, .046, .111), (1.39, .049, .08), (1.401, .052, .111),
                   (1.443, .061, .104), (1.48, .072, .091)]],
                  OUTER if female else TOP, [171, 247, 215], JACKET, .017)
        if female or self.lod == 2:
            return
        patch([(h, -.013, .013) for h, _ in opening], TOP, [171, 224, 214, 211], COLLAR)
        for side in (-1, 1):
            # Collar stand and two folded points.
            self.strips([[[x*side, y, z] for x, y, z in row] for row in [
                [(.004, 1.466, .095), (.056, 1.417, .117), (.093, 1.47, .061)],
                [(.018, 1.501, .081), (.058, 1.518, .047), (.082, 1.519, .011)],
                [(.017, 1.485, .067), (.06, 1.49, .063), (.086, 1.48, .011)]]],
                TOP, np.array([172, 243, 181, 249, 253, 225, 163, 159, 147])[:, None],
                CHEST, COLLAR, loop=False)
        necktie = [(1.029, .001), (1.061, .031), (1.118, .031), (1.211, .027),
                   (1.255, .024), (1.302, .021), (1.36, .018), (1.408, .015),
                   (1.435, .014), (1.443, .018), (1.472, .022)]
        patch([(h, -r, r) for h, r in necktie], BAG, [156, 217, 237, 199], TIE, .026)
        patch([(1.187, .078, .094), (1.214, .041, .132), (1.306, .041, .132),
               (1.317, .041, .132)], TOP, [175, 227, 204], COLLAR)
        patch([(1.307, .041, .132), (1.317, .041, .132)], TOP, [167, 193, 157], COLLAR, .012)
        for h in np.arange(1., 1.445, .079):
            patch([(h-.004, -.004, .004), (h+.004, -.004, .004)], PLAIN,
                  [155, 232], COLLAR, .014)

    def accessories(self):
        self.tailoring()
        self.glasses()
        self.hair()
        self.backpack()
        self.shopping()
        self.phone()
        self.umbrella()


    def pack(self):
        data = bytearray()
        for part in range(18):
            vertices, idx = [], []
            offset = 0
            for group, p, f, n, rgb, slots, w in self.mesh:
                if part != group:
                    continue
                joints = np.argsort(-w, axis=1, kind='stable')[:, :2]
                weights = np.take_along_axis(w, joints, axis=1)
                blend = weights[:, 1] / weights.sum(1)
                xyz = np.round(p*16384).astype('<i2').view('u1').reshape(-1, 6)
                vertices.append(np.column_stack((xyz, np.round(n*127), rgb.clip(0, 255),
                                                slots, joints, np.round(blend*255))).astype('u1'))
                idx.append(f+offset)
                offset += len(p)
            indices = np.concatenate(idx) if idx else np.empty((0, 3))
            data += struct.pack('<HH', offset, len(indices))
            if offset:
                assert offset < 65535 and indices.max() < offset
                data += np.concatenate(vertices).tobytes()
                data += indices.astype('<u2').tobytes()
        return data


def export():
    data = bytearray(b'CTZ1')
    jackets = [None]*3
    for name in SOURCES:
        rig = Rig(name)
        for clip in CLIPS:
            frames = 32 if clip.startswith('walk') else 16
            motions = np.stack([rig.pose(clip, t/frames) for t in range(frames)])
            assert np.max(abs(motions)) < 4.
            data += struct.pack('<H', frames)
            data += np.round(motions*8192).astype('<i2').tobytes()
        for lod in range(3):
            model = Model(rig, lod, jackets[lod])
            jackets[lod] = model.shirt
            data += model.pack()
            print(name, lod, sum(len(q[1]) for q in model.mesh), 'vertices,',
                  sum(len(q[2]) for q in model.mesh), 'triangles', flush=True)
    pack = zlib.compress(data, 9)
    print(len(data), 'bytes,', len(pack), 'compressed')
    Path('data/citizens.hk').write_bytes(pack)


def baristas():
    data = bytearray(b'BR01')
    for name in SOURCES:
        rig = Rig(name)
        poses = np.stack([rig.pose('barista', i/40) for i in range(40)])
        assert np.isfinite(poses).all() and np.max(abs(poses)) < 4.
        data += np.round(poses*8192).astype('<i2').tobytes()
    Path('data/baristas.hk').write_bytes(data)


if __name__ == '__main__':
    import sys
    if '--baristas' not in sys.argv:
        export()
    baristas()
