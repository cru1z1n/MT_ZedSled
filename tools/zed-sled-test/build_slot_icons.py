"""Paint and pack the sled's empty-slot glyphs for DayZ's ImageSet loader."""

from io import BytesIO
from pathlib import Path
import struct
import subprocess
import tempfile

import lz4.block
from PIL import Image
from PyQt5.QtCore import QByteArray, QBuffer, QIODevice
from PyQt5.QtGui import QImage, QPainter
from PyQt5.QtSvg import QSvgRenderer


ROOT = Path(__file__).resolve().parents[2]
DATA = ROOT / "MT_ZedSled/data"
RESOURCE = "AMTMods/MT_ZedSled/data"
GUID = "89BC7D6487632DE1"
CELL = 128
SIDE = 512

# White is ink. Black carves transparent detail back out of each silhouette.
# Each design uses the same square, preserving its shape in a 32px inventory cell.
ART = {
    "pipe": """
        <g transform="rotate(-38 64 64)">
          <path d="M13 51 Q10 62 13 74 L104 74 C111 75 116 69 116 63
                   C116 56 111 50 104 50 Z"/>
          <ellipse cx="104" cy="62.5" rx="8" ry="9.6" fill="black"/>
          <path d="M100 57 Q105 52 111 58 Q107 57 103 61 Z"/>
          <path d="M17 55 L87 54 L86 57 L17 59 Z" fill="black"/>
          <path d="M15 72 L82 69 L87 71 L16 73 Z" fill="black"/>
        </g>""",
    "chair": """
        <path d="M31 15 Q32 9 40 11 L77 17 Q83 18 84 23 L91 60 L102 64
                 Q106 66 105 74 L100 81 L103 108 Q104 112 98 113 L93 111
                 L88 84 L83 85 L77 106 L70 107 L73 84 L49 80 L42 111 L34 112
                 L38 80 L28 76 L24 98 L18 97 L22 71 L18 61 Q17 56 23 55 L35 57 Z"/>
        <path fill="black" d="M40 20 L45 21 L50 51 L45 50 Z M51 22 L56 23 L62 52 L57 52 Z
                 M63 24 L68 25 L75 55 L69 54 Z M75 26 L78 27 L84 56 L80 56 Z"/>
        <path fill="black" d="M26 61 L51 66 L52 70 L28 66 Z M54 69 L92 60 L96 62 L57 74 Z
                 M36 74 L75 79 L90 75 L76 82 L41 78 Z"/>
      """,
    "winch": """
        <path d="M15 83 L68 96 L89 86 L91 93 L69 104 L12 90 Z"/>
        <path d="M23 72 L24 82 L35 84 L35 71 Z M64 79 L65 92 L75 92 L75 77 Z"/>
        <ellipse cx="37" cy="58" rx="20" ry="29" transform="rotate(-12 37 58)"/>
        <path d="M36 34 L69 41 C78 43 83 53 81 67 L70 87 L37 80 C49 68 46 46 36 34 Z"/>
        <ellipse cx="69" cy="64" rx="19" ry="27" transform="rotate(-13 69 64)"/>
        <g fill="none" stroke="black" stroke-width="3.3">
          <path d="M33 34 C49 46 52 68 40 82 M41 36 C54 47 57 67 48 82
                   M48 38 C62 50 63 69 55 84 M56 40 C68 51 70 68 63 84"/>
          <ellipse cx="69" cy="64" rx="13" ry="19" transform="rotate(-13 69 64)"/>
        </g>
        <path d="M68 59 Q72 58 75 62 L95 53 L100 35 L106 36 L102 56
                 L75 70 Q68 71 66 65 Z" stroke="black" stroke-width="1.7"/>
        <path d="M97 31 Q97 27 101 27 L110 30 Q114 31 113 36 L111 40 L97 36 Z"/>
        <circle cx="71" cy="64" r="2.3" fill="black"/>""",
    "harpoon": """
        <g transform="rotate(-29 64 64)">
          <path d="M14 52 L26 50 L30 45 L72 45 L84 50 L94 53 L94 73 L83 76
                   L75 80 L34 80 L25 75 L15 75 Z"/>
          <path d="M31 75 L36 88 L70 88 L73 78 L79 76 L76 93 L31 93 L24 75 Z"/>
          <path d="M91 56 L103 56 L103 53 L112 63 L103 72 L103 68 L91 68 Z"/>
          <path d="M28 50 L30 74 M76 49 L77 75 M33 51 L66 51" fill="none" stroke="black" stroke-width="3.8"/>
          <path d="M13 58 L22 57 L22 70 L13 70 Z" fill="black"/>
          <path d="M41 45 Q42 35 50 35 L63 35 Q67 35 67 41 L66 45 L62 45
                   L62 41 Q63 39 59 39 L51 39 Q47 39 46 45 Z"/>
        </g>""",
    "flashlight": """
        <g transform="rotate(-41 64 64)">
          <path d="M15 53 L62 53 L72 51 L85 40 L99 40 Q104 47 104 61
                   Q104 75 100 83 L85 83 L72 73 L63 71 L15 71
                   Q11 66 12 60 Q12 55 15 53 Z"/>
          <path d="M18 55 L21 55 L21 69 L18 69 Z M25 56 L28 56 L28 69 L25 69 Z
                   M67 54 L70 54 L70 70 L67 69 Z M85 45 L88 43 L89 79 L86 78 Z" fill="black"/>
          <path d="M34 56 L58 56 L56 59 L34 59 Z" fill="black"/>
          <ellipse cx="99" cy="61.5" rx="2.3" ry="14.8" fill="black"/>
          <path d="M109 50 L116 46 M110 62 L119 62 M109 74 L116 78" fill="none" stroke="white" stroke-width="3.3" stroke-linecap="round"/>
        </g>""",
    "drybag": """
        <g transform="rotate(5 64 64)">
          <path d="M34 23 Q34 18 41 17 L84 16 Q90 16 95 21 L100 29 L95 35
                   L91 37 Q94 47 95 62 L98 91 Q99 102 90 108
                   Q78 115 60 114 Q41 113 33 106 Q28 102 29 93 L32 61
                   Q33 46 38 36 L31 32 Z"/>
          <path d="M37 25 Q60 20 90 23 L94 27 Q62 25 37 30 Z M39 34 L91 32
                   L88 36 L42 39 Z" fill="black"/>
          <rect x="58" y="29" width="14" height="10" rx="2" stroke="black" stroke-width="2"/>
          <path d="M61 32 L69 32 L68 35 L61 35 Z" fill="black"/>
          <path d="M43 44 Q38 59 39 70 L36 90 Q32 77 35 59 Q37 49 43 44 Z
                   M87 53 Q90 69 88 93 L84 100 Q87 84 85 72 Z
                   M38 102 Q60 111 88 103 Q69 119 43 108 Z" fill="black"/>
        </g>""",
    "toolcase": """
        <g transform="rotate(-7 64 69)">
          <path d="M45 42 L46 30 Q47 24 53 24 L76 24 Q83 24 84 30 L85 42
                   L77 42 L77 33 Q77 31 74 31 L56 31 Q53 31 53 34 L53 42 Z"/>
          <path d="M18 44 L97 40 L109 48 L111 91 L102 101 L22 105 L14 96 L13 53 Z"/>
          <path d="M19 49 L96 45 L101 49 L24 54 Z M104 53 L107 51 L108 89 L103 95 Z
                   M18 64 L100 60 L100 64 L18 68 Z" fill="black"/>
          <rect x="31" y="57" width="12" height="17" rx="2" stroke="black" stroke-width="2.5"/>
          <rect x="77" y="55" width="12" height="17" rx="2" stroke="black" stroke-width="2.5"/>
          <path d="M48 82 L71 81 L71 85 L48 86 Z M25 96 L90 93 L84 96 L27 100 Z" fill="black"/>
        </g>""",
    "sparegas": """
        <path d="M51 24 L52 18 Q64 13 76 18 L77 25 Q89 27 94 35
                 Q102 42 102 51 L103 94 Q101 105 86 110 Q63 117 40 110
                 Q26 106 25 96 L26 53 Q27 42 34 35 Q40 29 51 25 Z"/>
        <path d="M54 21 Q64 18 74 21 Q66 25 55 23 Z M50 28 Q64 33 79 27
                 Q77 35 65 35 Q52 35 50 28 Z M31 48 Q63 60 96 46 L97 50
                 Q66 64 31 52 Z M31 95 Q60 108 96 94 L96 98 Q65 113 31 99 Z" fill="black"/>
        <path d="M78 62 L91 58 L91 74 L80 78 Z" fill="black"/>
        <path d="M50 64 C52 68 55 70 55 74 Q61 69 60 65 C68 72 71 82 64 89
                 C58 95 47 92 45 85 C43 78 49 72 50 64 Z" fill="black"/>
      """,
    "bait": """
        <g transform="rotate(-16 64 64)">
          <path d="M17 72 Q14 58 28 48 Q36 42 50 40 Q64 37 74 28 Q82 22 92 25
                   Q109 29 114 45 Q117 56 106 68 Q95 79 80 84
                   Q57 95 37 98 Q24 99 19 89 Q16 84 17 72 Z"/>
          <path d="M22 76 Q26 85 39 86 Q58 87 85 73 Q103 65 111 51
                   Q112 62 95 74 Q76 87 51 93 Q28 99 22 84 Z" fill="black"/>
          <path d="M27 68 Q32 59 43 55 Q58 53 75 43 Q61 56 48 59
                   Q37 61 32 68 Z M52 71 Q63 61 77 61 Q87 63 92 56
                   Q89 68 77 66 Q65 65 59 73 Z" fill="black"/>
          <path d="M78 39 C79 34 86 30 91 31 Q100 33 99 39 Q98 46 89 48
                   Q77 49 78 39 Z" fill="black"/>
          <ellipse cx="89" cy="40" rx="5" ry="3.5"/>
        </g>""",
    "baitpole": """
        <g transform="rotate(-41 64 64)">
          <path d="M5 65 L28 64 L40 62 L60 62 L75 65 L76 71 L60 69 L41 70
                   L27 72 L8 74 L4 72 Z M31 65 L23 58 L22 54 L27 55 L39 62 Z"/>
          <path d="M48 55 L66 54 L84 57 L107 55 L121 57 L122 61 L105 61
                   L83 63 L65 60 L47 61 Z M88 58 L94 50 L97 50 L94 57 Z"/>
          <path d="M50 54 L55 54 L60 70 L55 72 Z M55 53 L59 53 L65 70 L61 71 Z
                   M66 53 L71 54 L77 71 L72 72 Z" stroke="black" stroke-width="1.4"/>
          <path d="M73 70 Q79 79 84 75 Q82 82 78 81 L71 74 Z"/>
        </g>""",
}


def draw_icon(markup):
    source = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 128 128"><g fill="white">' + markup + '</g></svg>'
    image = QImage(CELL*4,CELL*4,QImage.Format_RGB32)
    image.fill(0)
    painter = QPainter(image)
    QSvgRenderer(QByteArray(source.encode())).render(painter)
    painter.end()
    buffer = QBuffer()
    buffer.open(QIODevice.WriteOnly)
    image.save(buffer,"PNG")
    alpha = Image.open(BytesIO(bytes(buffer.data()))).getchannel("R").resize((CELL,CELL),Image.Resampling.LANCZOS)
    result = Image.new("RGBA",alpha.size,"white")
    result.putalpha(alpha)
    return result


def encode_edds(image):
    # Native DayZ ENF1 stores standard BC3 DDS mips in ascending dimensions.
    # Each LZ4 block is at most 64 KiB, with bit 31 marking the last block.
    chunks, table = [], []
    width = 1
    while width <= image.width:
        level = image.resize((width,width),Image.Resampling.LANCZOS)
        stream = BytesIO()
        level.save(stream,format="DDS",pixel_format="DXT5")
        dds = stream.getvalue()
        raw = dds[128:]
        compressed = bytearray(struct.pack("<I",len(raw)))
        for start in range(0,len(raw),65536):
            block = lz4.block.compress(raw[start:start+65536],store_size=False)
            last = start + 65536 >= len(raw)
            compressed.extend(struct.pack("<I",len(block) | (0x80000000 if last else 0)) + block)
        content,kind = (compressed,b"LZ4 ") if len(compressed)<len(raw) else (raw,b"COPY")
        table.append(struct.pack("<4sI",kind,len(content)))
        chunks.append(content)
        width *= 2
    header = bytearray(dds[:128])
    assert header[84:88] == b"DXT5"
    struct.pack_into("<I",header,8,0x000A1007)
    struct.pack_into("<I",header,20,image.width*image.height)
    struct.pack_into("<I",header,28,len(chunks))
    header[36:40] = b"ENF1"
    struct.pack_into("<I",header,108,0x00401008)
    return header + b"".join(table) + b"".join(chunks)


def generate():
    atlas = Image.new("RGBA",(SIDE,SIDE),(255,255,255,0))
    definitions = []
    for i,(name,markup) in enumerate(ART.items()):
        x,y = (i%4)*CELL,(i//4)*CELL
        atlas.paste(draw_icon(markup),(x,y))
        definitions.append(f'''  ImageSetDefClass {name} {{
   Name "{name}"
   Pos {x} {y}
   Size {CELL} {CELL}
   Flags 0
  }}''')
    name = "sled_inventory"
    (DATA/(name+".edds")).write_bytes(encode_edds(atlas))
    (DATA/(name+".imageset")).write_text(
        f'ImageSetClass {{\n Name "mtzs_inventory"\n RefSize {SIDE} {SIDE}\n Textures {{\n'
        f'  ImageSetTextureClass {{\n   mpix 1\n   path "{{{GUID}}}{RESOURCE}/{name}.edds"\n  }}\n }}\n'
        + ' Images {\n' + '\n'.join(definitions) + '\n }\n Groups {\n }\n}\n',encoding="ascii")
    (DATA/(name+".edds.meta")).write_text(f'''MetaFileClass {{
 Name "{{{GUID}}}{RESOURCE}/{name}.tga"
 Configurations {{
  TGAResourceClass PC {{
   SourceFile "{name}.tga"
   Conversion DXTCompression
  }}
  TGAResourceClass XBOX_ONE : PC {{}}
  TGAResourceClass PS4 : PC {{}}
  TGAResourceClass LINUX : PC {{}}
 }}
}}
''',encoding="ascii")
    return atlas


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--paa",type=Path,help="Also export a native PAA art proof outside the client UI assets.")
    parser.add_argument("--converter",type=Path,default=Path("D:/games/steamapps/common/DayZ Tools/Bin/ImageToPAA/ImageToPAA.exe"))
    args=parser.parse_args()
    image=generate()
    if args.paa:
        args.paa.parent.mkdir(exist_ok=True,parents=True)
        with tempfile.TemporaryDirectory() as scratch:
            source=Path(scratch)/"sled_inventory_ca.tga"
            image.save(source)
            subprocess.run([str(args.converter),str(source),str(args.paa.resolve())],check=True)
