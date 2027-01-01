"""Puts the port's own pictures from Art/ into the core, which reads no files of its own.

    python Scripts/embed_art.py

Each picture is a PNG with a palette. In the sheets of the bonus stages the number of a colour is what counts: 0 is see-through,
0x01 to 0x4f are the greys, greens, reds, yellows and blues that every stage has, and 0xd0 to 0xdf are the sheet's own, taken from
its palette. The planets have 0x01 to 0x7f for colours of their own, and 0 for the black around them. The editor's letters and icons
share a palette, whose numbers Editor/Ui/Shade.h names. The port's marks for the games' titles have up to 63 colours of their own, and 0
for what is clear.
"""

import struct
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SHEETS = {"BonusSpaz": "Art/BonusSpaz.png", "BonusLori": "Art/BonusLori.png"}
TARGET = ROOT / "Source/CarrotusCore/Private/Guests/BonusArt.cpp"
SIZE = (592, 528)
SHARED = range(0x00, 0x50)
OWN = range(0xD0, 0xE0)
PLANETS = "Art/Planets"
PLANET_TARGET = ROOT / "Source/CarrotusCore/Private/Guests/PlanetArt.cpp"
PLANET_SIZE = (64, 55)
PLANET_COLOURS = range(0x00, 0x80)
EDITOR_TARGET = ROOT / "Source/CarrotusCore/Private/Editor/Ui/EditorArt.cpp"
EDITOR_SHEETS = {"Letters": (128, 60), "Icons": (128, 80)}
EDITOR_COLOURS = range(0x00, 0x24)
MARKS = {"FirstGameMark": "Art/Mark/Jazz1.png", "SecondGameMark": "Art/Mark/Jazz2.png"}
MARK_TARGET = ROOT / "Source/CarrotusCore/Private/Shell/PortMarkArt.cpp"
MARK_COLOURS = range(0x00, 0x40)


def chunks(data: bytes):
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("not a PNG")
    at = 8
    while at < len(data):
        length, kind = struct.unpack_from(">I4s", data, at)
        yield kind, data[at + 8 : at + 8 + length]
        at += length + 12


def unfilter(raw: bytes, width: int, height: int) -> bytes:
    """A PNG's rows as they were before each was written as what differs from its neighbours."""
    out = bytearray()
    above = bytes(width)
    for row in range(height):
        start = row * (width + 1)
        kind, line = raw[start], bytearray(raw[start + 1 : start + 1 + width])
        for x in range(width):
            left = line[x - 1] if x else 0
            corner = above[x - 1] if x else 0
            guess = left + above[x] - corner
            nearest = min((left, above[x], corner), key=lambda value: abs(guess - value))
            line[x] = line[x] + (0, left, above[x], (left + above[x]) // 2, nearest)[kind] & 0xFF
        out += line
        above = bytes(line)
    return bytes(out)


def size_of(path: Path) -> tuple[int, int]:
    return struct.unpack(">II", next(data for kind, data in chunks(path.read_bytes()) if kind == b"IHDR")[:8])


def read_picture(path: Path, size: tuple[int, int], known: set[int]) -> tuple[bytes, bytes]:
    """The numbers of its pixels, and its palette."""
    parts: dict[bytes, bytes] = {}
    for kind, data in chunks(path.read_bytes()):
        parts[kind] = parts.get(kind, b"") + data
    width, height, depth, colour, _, _, interlaced = struct.unpack(">IIBBBBB", parts[b"IHDR"])
    if (width, height) != size or (depth, colour, interlaced) != (8, 3, 0):
        raise ValueError(f"{path.name} has to be {size[0]} x {size[1]} with a palette of 256 colours")
    pixels = unfilter(zlib.decompress(parts[b"IDAT"]), width, height)
    strange = sorted(set(pixels) - known)
    if strange:
        raise ValueError(f"{path.name} is painted with colours it cannot have: {[hex(number) for number in strange]}")
    return pixels, parts[b"PLTE"]


def table(name: str, data: bytes) -> str:
    rows = [", ".join(map(str, data[at : at + 40])) for at in range(0, len(data), 40)]
    return f"\t\tconstexpr uint8 {name}[] = {{\n" + "".join(f"\t\t\t{row},\n" for row in rows) + "\t\t};\n"


def write(target: Path, header: str, tables: str, pictures: str, space: str = "::Guests") -> None:
    target.write_text(
        "// Written by Scripts/embed_art.py from the pictures in Art/: change those, not this.\n"
        f'#include "{header}"\n\nnamespace Carrotus{space}\n{{\n\tnamespace\n\t{{\n'
        f"{tables}\t}}\n{pictures}\n}}\n",
        encoding="utf-8",
        newline="\n",
    )
    print(f"Wrote {target.relative_to(ROOT)}")


def main() -> int:
    tables, sheets = "", ""
    for name, path in SHEETS.items():
        pixels, palette = read_picture(ROOT / path, SIZE, set(SHARED) | set(OWN))
        tables += table(f"{name}Colours", palette[OWN.start * 3 : OWN.stop * 3]) + table(f"{name}Pixels", zlib.compress(pixels, 9))
        sheets += f"\n\tconst FBonusArt {name}{{{name}Colours, {name}Pixels}};"
    write(TARGET, "BonusArt.h", tables, sheets)

    tables, planets = "", ""
    for path in sorted((ROOT / PLANETS).glob("*.png")):
        pixels, palette = read_picture(path, PLANET_SIZE, set(PLANET_COLOURS))
        shades = bytes((shade * 63 + 127) // 255 for shade in palette[: PLANET_COLOURS.stop * 3])
        name = path.stem
        tables += table(f"{name}Colours", shades) + table(f"{name}Pixels", zlib.compress(pixels, 9))
        planets += f'\n\tconst FPlanetArt {name}Planet{{"{name.upper()}", {name}Colours, {name}Pixels}};'
    write(PLANET_TARGET, "PlanetArt.h", tables, planets)

    tables, palettes = "", set()
    for name, size in EDITOR_SHEETS.items():
        pixels, palette = read_picture(ROOT / f"Art/Editor/{name}.png", size, set(EDITOR_COLOURS))
        palettes.add(palette[: EDITOR_COLOURS.stop * 3])
        tables += table(f"{name}Pixels", zlib.compress(pixels, 9))
    if len(palettes) != 1:
        raise ValueError("the editor's pictures have to have the same palette")
    tables += table("Colours", palettes.pop())
    write(EDITOR_TARGET, "Editor/Ui/EditorArt.h", tables, "\n\tconst FEditorArt EditorArt{Colours, LettersPixels, IconsPixels};", "::Editor")

    tables, marks = "", ""
    for name, path in MARKS.items():
        size = size_of(ROOT / path)
        pixels, palette = read_picture(ROOT / path, size, set(MARK_COLOURS))
        tables += table(f"{name}Colours", palette[: MARK_COLOURS.stop * 3]) + table(f"{name}Pixels", zlib.compress(pixels, 9))
        marks += f"\n\tconst FPortMarkArt {name}{{{size[0]}, {size[1]}, {name}Colours, {name}Pixels}};"
    write(MARK_TARGET, "PortMarkArt.h", tables, marks, "")
    return 0


if __name__ == "__main__":
    sys.exit(main())
