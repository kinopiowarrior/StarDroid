#!/usr/bin/env python3
"""Check selector panel alpha through CASC extraction, HD decode, and optional SD conversion."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile

from PIL import Image
from run_connection_ui155 import block

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'app/src/main/java/org/openbw/androidtest'
PANEL = Path('hd2/glue/selconn/plistsml.dds')

IMPORT_DRIVER = r'''
#include "adapter.h"
int main(int argc, char** argv) {
    if (argc != 3) return 1;
    const fs::path output = argv[1];
    const std::string data = read(argv[2]);
    check(!data.empty(), "panel input");
    assets = base();
    assets.push_back({"HD2/Glue/SelConn/pListSml.dds", data});
    auto result = run(output, "pack");
    check(result.success, result.error);
    check(read(output/"pack/hd2/glue/selconn/plistsml.dds") == data, "import changed panel");
}
'''

JAVA_DRIVER = '''
import java.io.*;
import java.nio.file.*;
import java.util.Arrays;
final class SelectorAlpha202 {
  static class Bitmap {
    enum Config {ARGB_8888}
    final int[] pixels;
    Bitmap(int[] pixels) { this.pixels = pixels; }
    static Bitmap createBitmap(int[] p, int w, int h, Config config) {
      if (p.length != w*h) throw new AssertionError("size");
      return new Bitmap(p);
    }
  }
  static class Color { static int rgb(int r,int g,int b) { return 0xff000000 | r<<16 | g<<8 | b; } }
  /* production PCX */
  /* production decoder */
  public static void main(String[] args) throws IOException {
    byte[] dds = Files.readAllBytes(Paths.get(args[0]));
    int[] pixels = decodeDds(dds).pixels;
    try (DataOutputStream out = new DataOutputStream(new FileOutputStream(args[1]))) {
      for (int pixel : pixels) out.writeInt(pixel);
    }
    if (args.length > 2) {
      byte[] palette = ClassicImages140.palette(new File(args[2]));
      byte[] pcx = ClassicImages140.pcx(ClassicImages140.decodeDds(dds), palette);
      PCX converted = new PCX(pcx, true, 254);
      int glass = 0;
      for (int i=0; i<pixels.length; ++i) {
        if (pixels[i] == 0x99000000) {
          if (converted.image.pixels[i] != pixels[i]) throw new AssertionError("SD glass alpha");
          ++glass;
        }
      }
      if (glass == 0) throw new AssertionError("Missing stock black glass");
      Files.write(Paths.get(args[3]), Integer.toString(glass).getBytes("UTF-8"));
    }
  }
}
'''

def save_dds(image):
    data = io.BytesIO()
    image.save(data, format='DDS')
    return data.getvalue()


def codecs():
    gradient = Image.new('RGBA', (16, 16))
    gradient.putdata([(20, 40, 60, i) for i in range(256)])
    yield 'bgra', save_dds(gradient)
    for fourcc in (b'DXT1', b'DXT3', b'DXT5'):
        header = bytearray(save_dds(Image.new('RGBA', (4, 4)))[:128])
        struct.pack_into('<I', header, 80, 4)
        header[84:88] = fourcc
        header[88:108] = bytes(20)
        # The colors are black and white, so the independent decoder agrees exactly.
        colors = struct.pack('<HHI', 0, 65535, 0xe4e4e4e4)
        if fourcc == b'DXT1':
            alpha = b''
        elif fourcc == b'DXT3':
            alpha = sum(i << (4*i) for i in range(16)).to_bytes(8, 'little')
        else:
            alpha = bytes([204, 51]) + sum((i%8) << (3*i) for i in range(16)).to_bytes(6, 'little')
        yield fourcc.decode(), bytes(header) + alpha + colors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--panel', type=Path, help='Optional user-owned or diagnostic 2x DDS')
    parser.add_argument('--palette', type=Path, help='Optional matching stock PalNl indexed PCX')
    args = parser.parse_args()
    if args.palette and not args.panel:
        parser.error('--palette requires --panel')
    with tempfile.TemporaryDirectory(prefix='selector-alpha202-') as tmp:
        work = Path(tmp)
        adapter = (ROOT/'tests/casc_conflicts169.cpp').read_text().split('int main(')[0]
        (work/'adapter.h').write_text(adapter.replace('../native/remastered/casc_import.h', 'casc_import.h'))
        cpp = work/'import.cpp'
        cpp.write_text(IMPORT_DRIVER)
        subprocess.run(['c++', '-std=c++17', '-O2', '-I'+str(ROOT/'native/remastered'),
                        '-I'+str(ROOT/'third_party/casclib/src'), cpp,
                        ROOT/'native/remastered/casc_import.cpp', '-o', work/'import'], check=True)
        renderer = (SRC/'RemasteredArt.java').read_text()
        methods = ['static int u16(', 'static long u32(', 'private static int color565(',
                   'private static int mix(', 'private static int channel(', 'static Bitmap decodeDds(']
        driver = JAVA_DRIVER.replace('/* production decoder */', '\n'.join(block(renderer, m) for m in methods))
        pcx_class = block((SRC/'NativeArt.java').read_text(), 'static final class PCX')
        (work/'SelectorAlpha202.java').write_text(driver.replace('/* production PCX */', pcx_class))
        (work/'ClassicImages140.java').write_text((SRC/'ClassicImages140.java').read_text().replace('package org.openbw.androidtest;', ''))
        (work/'dependencies.java').write_text('''
class NativeData { static long u32(byte[] data, int at) { return SelectorAlpha202.u32(data,at); } }
class RemasteredPack { interface Progress {} static void check(Progress p,String name,int n,int size) {} }
''')
        jdk = ROOT/'.tools/jdk-17.0.21+9/bin'
        javac = jdk/'javac' if (jdk/'javac').is_file() else Path(shutil.which('javac'))
        subprocess.run([javac, '--release', '8', *work.glob('*.java')], check=True)
        cases = list(codecs())
        if args.panel:
            cases.append(('panel', args.panel.read_bytes()))
        results = {}
        for name, data in cases:
            case = work/name
            case.mkdir()
            (case/'input.dds').write_bytes(data)
            subprocess.run([work/'import', case, case/'input.dds'], check=True)
            imported = case/'pack'/PANEL
            assert imported.read_bytes() == data
            command = [javac.with_name('java'), '-cp', work, 'SelectorAlpha202', imported, case/'pixels']
            if name == 'panel' and args.palette:
                command += [args.palette.resolve(), case/'glass-count']
            subprocess.run(command, check=True)
            expected = Image.open(io.BytesIO(data)).convert('RGBA')
            actual = Image.frombytes('RGBA', expected.size, (case/'pixels').read_bytes(), 'raw', 'ARGB')
            assert actual.tobytes() == expected.tobytes(), name
            alpha = expected.getchannel('A')
            histogram = alpha.histogram()
            rec = {'pixels': expected.width*expected.height, 'alphaLevels': sum(n>0 for n in histogram),
                   'partialAlphaPixels': sum(histogram[1:255]), 'sha256': hashlib.sha256(data).hexdigest()}
            if name == 'panel' and args.palette:
                # Compare the game-decoded result to the independent source-pixel count.
                glass = int((case/'glass-count').read_text())
                assert glass == sum(n for n, color in expected.getcolors(maxcolors=expected.width*expected.height)
                                    if color == (0,0,0,153))
                rec['classicGlassIndex254Pixels'] = glass
            results[name] = rec
        print(json.dumps(results, indent=2))


if __name__ == '__main__':
    main()
