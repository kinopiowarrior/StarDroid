#!/usr/bin/env python3
"""Recover independently verified values from pinned SC4J-SCR for native replay diagnosis.

Requires a JDK 25, an existing built SC4J-SCR classpath including annotations,
and readable installed game data. Supply a storage adapter on the classpath and
--asset-directory only for installations split between MPQs and extracted CASC.
No runtime component or game content is included.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import tempfile

from compare_values203 import read_observations

PIN = 'e7bbdc79f995dbec0dd1da5e634983cca6f2b830'
DRIVER = Path(__file__).with_name('WindowsValues203.java')


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--scr', type=Path, required=True, help='SC4J-SCR Git checkout')
    parser.add_argument('--classpath', required=True, help='JDK 25 runtime classpath including SC4J and SC4J-SCR')
    parser.add_argument('--jdk', type=Path, required=True)
    parser.add_argument('--install', type=Path, required=True)
    parser.add_argument('--asset-directory', type=Path)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--pair', choices=['1','2','3','4'], required=True)
    parser.add_argument('--frames', default='first', help='Comma-separated marker-stable frame numbers or first')
    args = parser.parse_args()
    scr = args.scr.resolve()
    root = Path('scr-game/src')
    golden = root / 'test/java/org/fogofwarlabs/sc4j/scr/game/golden/GameSampleCheck.java'
    utils = root / 'main/java/org/fogofwarlabs/sc4j/scr/game/recording/RecorderStateUtils.java'
    rec = Path('sc-recorder/src/main/java')
    name = f'INTERNAL_{int(args.pair):08d}'
    common = root / 'test/resources/replays/native/internal' / name
    replay, recording = common.with_suffix('.rep'), common.with_suffix('.screc')
    commit = subprocess.check_output(['git', '-C', scr, 'rev-parse', 'HEAD'], text=True).strip()
    if commit != PIN:
        raise ValueError(f'Expected SC4J-SCR {PIN}, got {commit}')
    subprocess.run(['git', '-C', scr, 'diff', '--quiet', PIN, '--',
                    rec, golden, utils, replay, recording], check=True)
    args.output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=args.output) as temp:
        work = Path(temp).resolve()
        classes = work / 'classes'
        classes.mkdir()
        javac = args.jdk / 'bin/javac'
        # Source path picks up the other canonical encoders/readers the golden
        # projector references. Do not substitute a hand-built projection.
        subprocess.run([javac, '-cp', args.classpath, '-sourcepath', scr / rec, '-d', classes,
                        scr / golden, scr / utils, DRIVER], check=True)
        options = [] if args.asset_directory is None else ['-Doracle.officialInputs=' + str(args.asset_directory.resolve())]
        cmd = [args.jdk / 'bin/java', '-Xmx700m', *options, '-cp', str(classes) + os.pathsep + args.classpath,
               'org.fogofwarlabs.sc4j.scr.game.golden.WindowsValues203', args.install.resolve(),
               scr / replay, scr / recording, args.frames, work / 'values.bin']
        with (args.output / (name + '.log')).open('w') as log:
            subprocess.run(cmd, stdout=log, stderr=subprocess.STDOUT, check=True)
        lines = (args.output / (name + '.log')).read_text().splitlines()
        records = {}
        for line in lines:
            if line.startswith('SAMPLE\t'):
                _, frame, kind, label, status, digest = line.split('\t')
                records[(int(frame),int(kind))] = (label,status,digest)
        matched = set()
        for frame, samples in read_observations(work / 'values.bin'):
            for kind, raw in samples.items():
                _, status, digest = records[frame, kind]
                computed = hashlib.sha256(b'SCREC-STATE' + struct.pack('<HHI',0,1,kind) + raw).hexdigest()
                if status != 'verified' or computed != digest:
                    raise ValueError('Independent hash verification failed')
                matched.add((frame, kind))
        if matched != {key for key, (_, status, _) in records.items() if status == 'verified'} or not matched:
            raise ValueError('Output contains no verified values or omits a verified sample')
        raw_path = args.output / (name + '.bin')
        (work / 'values.bin').replace(raw_path)
        report = {
            'pair': name, 'commit': commit, 'replaySha256': sha(scr / replay), 'recordingSha256': sha(scr / recording),
            'sourceProjectorSha256': sha(scr / golden), 'rawSha256': sha(raw_path),
            'observations': len(records), 'verifiedObservations': len(matched),
            'frames': sorted({frame for frame, _ in matched}),
            'unverified': [dict(frame=f, sample=kind, name=label)
                           for (f,kind),(label,status,_) in records.items() if status != 'verified'],
        }
        (args.output / (name + '.json')).write_text(json.dumps(report, indent=2) + '\n')
        print(json.dumps(report))


if __name__ == '__main__':
    main()
