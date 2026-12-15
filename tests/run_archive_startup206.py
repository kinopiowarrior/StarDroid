#!/usr/bin/env python3
"""Exercise startup archive cache events and on-demand movie availability on a host JVM."""
import argparse
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zipfile
from run_room_picker199 import method

ROOT = Path(__file__).resolve().parents[1]
JAVA = ROOT / 'app/src/main/java/org/openbw/androidtest'
sys.path.insert(0, str(ROOT / 'scripts'))
from rebuild_mission_mpq import cipher, hash_name

def bundle(path):
    name = 'test/menu.bin'
    data = b'Hello from a compact archive.'
    ht = 32 + len(data)
    bt = ht + 64
    header = struct.pack('<IIIHHIIII', 0x1a51504d, 32, bt + 16, 0, 3, ht, bt, 4, 1)
    hashes = bytearray(b'\xff' * 64)
    slot = hash_name(name, 0) & 3
    struct.pack_into('<IIII', hashes, slot * 16, hash_name(name, 1), hash_name(name, 2), 0, 0)
    blocks = struct.pack('<IIII', 32, len(data), len(data), 0x80000000)
    entry = dict(name=name, block=0, offset=32, packedSize=len(data), hashSlots=[slot])
    with zipfile.ZipFile(path, 'w', zipfile.ZIP_DEFLATED) as archive:
        archive.writestr('manifest.json', json.dumps(dict(entries=[entry])))
        archive.writestr('header.bin', header)
        archive.writestr('hash-table.bin', cipher(hashes, hash_name('(hash table)', 3), True))
        archive.writestr('block-table.bin', cipher(blocks, hash_name('(block table)', 3), True))
        archive.writestr('blocks/0.bin', data)
    return len(data)

def main():
    args = argparse.ArgumentParser()
    args.add_argument('--json-jar', type=Path, default=ROOT/'build-native/json-20240303.jar')
    args = args.parse_args()
    surface = (JAVA/'NativeSurface.java').read_text()
    load = method(surface, 'private void loadArchives(')
    select = method(surface, 'private void applyHd2Selection(boolean')
    assert 'refreshCascCinematics144();' not in load + select
    assert 'cinematicCatalogPending206 = true;' in load and 'cinematicCatalogPending206 = true;' in select
    assert 'cinematicAvailable206(' in method(surface, 'private boolean playCinematic(')
    assert 'cinematicAvailable206(' in method(surface, 'private boolean installed(')
    for handler in ('void reopenStorage(', 'void returnToMain199('):
        assert 'loadArchives();' in method(surface, handler)
    code = '''package org.openbw.androidtest;
import java.io.*;
import java.nio.file.*;
import java.util.*;
class ArchiveStartup206 implements NativeData.CacheTrace {
  String outcome; int blocks; long bytes; List<String> stages = new ArrayList<>();
  public void stage(String name){stages.add(name);}
  public void outcome(String name){outcome=name;}
  public void payload(int count,long packed){blocks=count;bytes=packed;}
  static void check(boolean value){if(!value)throw new AssertionError();}
  static class CinematicCatalog {static List<String> names(){return Arrays.asList("smk/a", "smk/b", "smk/c");}}
  static class NativeArt {static String normal(String s){return s;}}
  static class ClassicMovies140 {
    static String available; static int probes;
    static File file(String path){probes++;return path.equals(available)?new File("test"):null;}
  }
  boolean cinematicCatalogPending206=true;
  Set<String> availableSmkMovies144=new HashSet<>(), availableMovies=new HashSet<>();
''' + method(surface, 'private boolean cinematicAvailable206(') + '\n' + method(surface, 'private void refreshCascCinematics144(') + '''
  public static void main(String[] args) throws Exception {
    File bundle=new File(args[0]), cache=new File(args[1]);
    ArchiveStartup206 trace=new ArchiveStartup206();
    File result=NativeData.prepare(bundle,cache,"example",trace);
    check(result.isFile() && trace.blocks==1 && trace.bytes==Integer.parseInt(args[2]));
    check(trace.outcome.contains("rebuild") && trace.stages.size()==5);
    byte[] first=Files.readAllBytes(result.toPath());
    trace=new ArchiveStartup206();
    check(NativeData.prepare(bundle,cache,"example",trace).equals(result));
    check(trace.outcome.contains("reused") && trace.blocks==0 && trace.stages.size()==1);
    check(Arrays.equals(first,Files.readAllBytes(result.toPath())));
    trace=new ArchiveStartup206();
    File withoutTrace=NativeData.prepare(bundle,cache,"other");
    check(Arrays.equals(first,Files.readAllBytes(withoutTrace.toPath())));
    check(bundle.setLastModified(bundle.lastModified()+8000));
    NativeData.prepare(bundle,cache,"example",trace);
    check(trace.outcome.contains("rebuild") && trace.blocks==1);
    check(bundle.delete());
    trace=new ArchiveStartup206();
    check(NativeData.prepare(bundle,cache,"example",trace)==null && !result.exists());
    check(trace.outcome.contains("absent") && trace.bytes==0 && trace.stages.size()==1);
    ClassicMovies140.available="smk/b";
    trace.availableSmkMovies144.add("smk/a");trace.availableMovies.add("smk/a");
    check(trace.cinematicAvailable206("smk/a") && ClassicMovies140.probes==0);
    check(trace.cinematicAvailable206("smk/b") && !trace.cinematicAvailable206("smk/c") && ClassicMovies140.probes==3);
    ClassicMovies140.available="smk/c"; trace.cinematicCatalogPending206=true;
    check(!trace.cinematicAvailable206("smk/b") && trace.cinematicAvailable206("smk/c") && ClassicMovies140.probes==6);
    ClassicMovies140.available=null; trace.cinematicCatalogPending206=true;
    check(!trace.cinematicAvailable206("smk/c") && trace.cinematicAvailable206("smk/a") && ClassicMovies140.probes==9);
    System.out.println("PASS compact archive miss/hit/changed/absent, identical output, and deferred cinematic catalog reads and invalidation");
  }
}
'''
    with tempfile.TemporaryDirectory() as folder:
        tmp = Path(folder)
        fixture = tmp/'assets.zip'
        size = bundle(fixture)
        harness = tmp/'ArchiveStartup206.java'
        harness.write_text(code)
        build = [JAVA/(name+'.java') for name in ('NativeData', 'NativeMapArchive', 'NearbyProtocol')]
        subprocess.run(['javac', '-cp', str(args.json_jar), '-d', tmp, *build, harness], check=True)
        subprocess.run(['java', '-cp', os.pathsep.join(map(str, (tmp, args.json_jar))),
                        'org.openbw.androidtest.ArchiveStartup206', fixture, tmp/'cache', str(size)], check=True)
if __name__ == '__main__':
    main()
