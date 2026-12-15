#!/usr/bin/env python3
"""Windows resource generation, deterministic packaging and offline checks."""
import hashlib
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
import zipfile

BUILD = Path("build-windows").resolve()
CACHE = Path("raw/windows").resolve()
ARCHIVE = Path("dist/Harbour-Windows-x64.zip").resolve()
EXE = "Harbour.exe"
MANIFEST = "SHA256SUMS.txt"


def icon():
    # PNG-in-ICO supports alpha edges and large Explorer thumbnails.
    sizes = [16, 20, 24, 32, 40, 48, 64, 96, 128, 256]
    table = bytearray(struct.pack("<HHH", 0, 1, len(sizes)))
    images = bytearray()
    for size in sizes:
        image = subprocess.check_output(
            ["rsvg-convert", "-w", str(size), "-h", str(size), "assets/icon.svg"])
        offset = 6 + 16 * len(sizes) + len(images)
        table.extend(struct.pack("<BBBBHHII", size % 256, size % 256, 0, 0,
                                 1, 32, len(image), offset))
        images.extend(image)
    (BUILD / "Harbour.ico").write_bytes(table + images)


# Static linking should leave only imports provided by Windows itself.
SYSTEM = set("""advapi32.dll gdi32.dll imm32.dll kernel32.dll msvcrt.dll
ole32.dll oleaut32.dll opengl32.dll setupapi.dll shell32.dll user32.dll
version.dll winmm.dll""".split())


def check_exe(path):
    report = subprocess.check_output(
        ["x86_64-w64-mingw32-objdump", "-p", path], text=True, errors="replace")
    for marker in ("file format pei-x86-64", "(Windows GUI)", "GLFW_ICON",
                   "NvOptimusEnablement", "AmdPowerXpressRequestHighPerformance"):
        if marker not in report:
            raise SystemExit(f"Invalid PE executable, missing {marker}")
    imports = {dll.lower() for dll in re.findall(r"DLL Name:\s+(\S+)", report)}
    if not {"kernel32.dll", "opengl32.dll", "user32.dll"} <= imports:
        raise SystemExit(f"Expected Windows/OpenGL imports, found {sorted(imports)}")
    if imports - SYSTEM:
        raise SystemExit(f"Unresolved package dependencies: {sorted(imports - SYSTEM)}")
    print("Windows x64 GUI, GLFW icon. System imports:", ", ".join(sorted(imports)))


def inputs():
    files = {
        EXE: BUILD / EXE,
        "licenses/GLFW.txt": CACHE / "glfw-3.4/LICENSE.md",
        "licenses/GLM.txt": CACHE / "glm-1.0.1/copying.txt",
        "licenses/GLEW.txt": CACHE / "glew-2.2.0/LICENSE.txt",
        "licenses/SDL2.txt": CACHE / "SDL2-2.32.10/LICENSE.txt",
        "licenses/MinGW-w64.txt": Path("/usr/share/doc/mingw-w64-common/copyright"),
        "licenses/GCC.txt": Path("/usr/share/doc/gcc-mingw-w64-x86-64-posix/copyright"),
        "licenses/GPL-3.txt": Path("/usr/share/common-licenses/GPL-3"),
        "third_party/earcut.LICENSE": Path("third_party/earcut.LICENSE"),
    }
    for pattern in ("data/**/*", "docs/*.md", "licenses/*.txt", "LICENSE*"):
        for path in Path().glob(pattern):
            if path.is_symlink():
                raise SystemExit(f"Refusing symlink {path}")
            if path.is_file():
                if path.parts[0] == "data" and path.suffix not in {
                        ".hk", ".txt", ".json", ".png", ".jpg", ".frag", ".vert", ".glsl"}:
                    raise SystemExit(f"Check unexpected data file before packaging: {path}")
                files[path.as_posix()] = path
    for name in ("stb_image", "stb_image_write"):
        text = Path(f"third_party/{name}.h").read_bytes()
        files[f"licenses/{name}.txt"] = text[text.index(b"ALTERNATIVE A - MIT License"):].split(b"*/")[0]
    intro = Path("docs/windows.md").read_text(encoding="utf-8").split("## Build on Linux")[0]
    files["PLAY.txt"] = intro.strip().replace("\n", "\r\n").encode("utf-8-sig")
    return files


def checksum(name, data):
    return f"{hashlib.sha256(data).hexdigest()}  {name}\n"


def verify(path):
    required = {EXE, MANIFEST, "PLAY.txt", "docs/sources.md", "docs/windows.md",
                "third_party/earcut.LICENSE"}
    # Guard against building from a partial checkout, even when the missing
    # files are absent on both sides of the archive comparison.
    required.update("data/" + name for name in """
        terrain.hk grade.hk blocks.hk streets.hk paths.hk metro.hk structures.hk traffic.hk
        access.hk exits.txt atlas.hk atlas.jpg routes.hk stops.hk contours.hk letters.hk letters.png lines.txt stations.txt
        rail.hk citizens.hk sound.hk nature.hk indoor.hk landmarks.hk skyline.hk
        addresses.hk baristas.hk estates.hk facade_edges.hk facade_types.hk fitout.hk
        gardens.hk mobility.hk parks.hk quays.hk roofs.hk streetscape.hk scenery.hk traffic_controls.hk
        vehicles.hk luminaires.hk harbour_marks.png lamps.jpg storeys.txt landmarks.txt
        nature.jpg land.jpg shops.jpg windows.jpg posters.jpg packaging.jpg relief.jpg places.jpg
        trails.glsl nature.glsl fitout.glsl station_mask.glsl facade.glsl shaders/common.glsl
        shaders/atmosphere.glsl shaders/waves.glsl shaders/city_surfaces.glsl shaders/shore.glsl
        shaders/world.vert shaders/world.frag shaders/ozone.frag shaders/full.vert shaders/lite.frag
        shaders/sky.frag shaders/post.frag shaders/ui.vert shaders/ui.frag shaders/optics.frag shaders/bloom.frag shaders/meter.frag shaders/street_mist.glsl shaders/harbour_signs.glsl shaders/city_lights.glsl shaders/ferry.glsl shaders/citizens.glsl
        shaders/cafe.frag shaders/cafe_depth.frag shaders/distant.frag shaders/present.frag
        shaders/rain.frag shaders/rain.vert shaders/solar.frag shaders/solar.vert shaders/temporal.frag
    """.split())
    required.update(f"data/sky{i}.jpg" for i in range(5))
    required.update(f"data/basin/{i}.jpg" for i in range(8))
    required.update(f"data/materials/{prefix}{i}.jpg" for prefix in ("", "n") for i in range(26))
    required.update(f"licenses/{lib}.txt" for lib in (
        "GLFW", "GLM", "SDL2", "GLEW", "GCC", "GPL-3", "MinGW-w64",
        "Lato", "Noto", "stb_image", "stb_image_write"))
    with zipfile.ZipFile(path) as archive:
        names = archive.namelist()
        if required.difference(names):
            raise SystemExit(f"Missing package files: {sorted(required.difference(names))}")
        if len(set(name.casefold() for name in names)) != len(names):
            raise SystemExit("Duplicate Windows filenames in archive")
        data_files = {p.as_posix() for p in Path("data").rglob("*") if p.is_file()}
        packed = {name for name in names if name.startswith("data/")}
        if packed != data_files:
            raise SystemExit(f"Data file list mismatch: {sorted(packed ^ data_files)}")
        sums = []
        for name in sorted(names):
            if name == MANIFEST:
                continue
            data = archive.read(name)  # Also checks CRC before hashing.
            if not data:
                raise SystemExit(f"Empty package file: {name}")
            sums.append(checksum(name, data))
            if name in packed and Path(name).read_bytes() != data:
                raise SystemExit(f"Package differs from working tree: {name}")
        if archive.read(MANIFEST) != "".join(sums).encode():
            raise SystemExit("Package SHA-256 manifest mismatch")
        with tempfile.TemporaryDirectory(dir=BUILD) as tmp:
            binary = Path(tmp) / EXE
            binary.write_bytes(archive.read(EXE))
            check_exe(binary)
        print(f"Verified {len(sums)} payload files and SHA-256 manifest")


def package():
    files = inputs()
    ARCHIVE.parent.mkdir(exist_ok=True)
    # Keep any previous working ZIP until all smoke checks have passed.
    with tempfile.TemporaryDirectory(dir=BUILD) as tmp:
        path = Path(tmp) / ARCHIVE.name
        sums = []
        with zipfile.ZipFile(path, "w") as archive:
            for name in sorted(files):
                source = files[name]
                data = source.read_bytes() if isinstance(source, Path) else source
                sums.append(checksum(name, data))
                # ZipInfo's fixed epoch prevents build time or file mtime leakage.
                archive.writestr(zipfile.ZipInfo(name), data, zipfile.ZIP_DEFLATED, 6)
            archive.writestr(zipfile.ZipInfo(MANIFEST), "".join(sums), zipfile.ZIP_DEFLATED, 6)
        verify(path)
        path.replace(ARCHIVE)
    print(f"Wrote {ARCHIVE} ({ARCHIVE.stat().st_size:,} bytes)")


def main():
    BUILD.mkdir(exist_ok=True)
    if sys.argv[1:] == ["icon"]:
        icon()
    elif len(sys.argv) == 3 and sys.argv[1] == "package":
        os.chdir(sys.argv[2])
        package()
    elif sys.argv[1:] == ["verify"]:
        verify(ARCHIVE)
    else:
        raise SystemExit("usage: package-windows.py {icon|package INPUT_DIR|verify}")


if __name__ == "__main__":
    try:
        main()
    except (OSError, zipfile.BadZipFile) as error:
        raise SystemExit(str(error))
