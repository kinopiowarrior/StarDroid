#!/usr/bin/env python3
"""Verify actual zerg04 save/fog routing against the published 1.9.4 baseline."""
from pathlib import Path
import argparse
import hashlib
import json
import os
import struct
import subprocess
import time
import zipfile

ROOT = Path(__file__).resolve().parents[1]


def sha(path):
    value = hashlib.sha256()
    with Path(path).open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            value.update(block)
    return value.hexdigest()


def inspect_chk(path, viewer=3):
    raw = path.read_bytes()
    sections, offset = {}, 0
    while offset < len(raw):
        assert offset + 8 <= len(raw), 'Truncated CHK section header'
        tag, size = struct.unpack_from('<4sI', raw, offset)
        offset += 8
        assert offset + size <= len(raw), 'Truncated CHK section'
        sections[tag.decode('ascii')] = raw[offset:offset+size]
        offset += size
    width, height = struct.unpack_from('<HH', sections['DIM '])
    mask = sections.get('MASK', b'')
    assert len(mask) in (0, width * height), 'Unexpected MASK size'
    unit_bytes = sections['UNIT']
    assert len(unit_bytes) % 36 == 0
    units = []
    for at in range(0, len(unit_bytes), 36):
        x, y, kind = struct.unpack_from('<HHH', unit_bytes, at+4)
        owner = unit_bytes[at+16]
        explored = bool(mask) and not (mask[(y//32)*width+x//32] & (1 << viewer))
        units.append(dict(type=kind, owner=owner, x=x, y=y, initiallyExplored=explored))
    # Raw trigger create/remove references are recorded without pretending that
    # a static reference means the trigger actually runs in this scenario.
    trig = sections.get('TRIG', b'')
    assert len(trig) % 2400 == 0
    revealer_actions = []
    for index in range(len(trig)//2400):
        for slot in range(64):
            at = index*2400+320+slot*32
            unit = struct.unpack_from('<H', trig, at+24)[0]
            action = trig[at+26]
            if unit == 101 and action in (11, 22, 23, 24, 25, 44):
                revealer_actions.append(dict(trigger=index, actionSlot=slot, actionType=action,
                                             unitType=unit, location=struct.unpack_from('<I', trig, at)[0]))
    return dict(sha256=sha(path), bytes=len(raw), width=width, height=height,
                maskBytes=len(mask), initiallyExploredTiles=sum(not (v & (1<<viewer)) for v in mask),
                placedRecords=len(units), placedRevealers=[u for u in units if u['type']==101],
                initiallyExploredPlacedUnits=[u for u in units if u['initiallyExplored']],
                triggerCount=len(trig)//2400, mapRevealerActionReferences=revealer_actions)


BASE_SHA = '89ae6812c635a7485254ef88f6d4410ca3768b27a8adbf371c4e8939adce5535'
CHK_SHA = '535c6d75f4225224abf36965627d7e7889c3e3b245a97d95843933d5cfb9de2a'


def native_inputs(source):
    return {str(p.relative_to(source)): sha(p)
            for folder in ('native', 'native-engine', 'vendor/libsmacker')
            for p in (source/folder).rglob('*')
            if p.is_file() and p.suffix in ('.h', '.hpp', '.cpp', '.c')}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-root', type=Path, required=True)
    parser.add_argument('--baseline-source', type=Path, required=True)
    for name in ('stardat', 'broodat', 'patch', 'starcraft'):
        parser.add_argument('--'+name, type=Path, required=True)
    parser.add_argument('--assets-output', type=Path, required=True,
                        help='External directory for extracted original CHK; keep outside source')
    args = parser.parse_args()
    baseline = args.baseline_root.resolve()
    assets = args.assets_output.resolve()
    assert not assets.is_relative_to(ROOT), 'Original assets must remain outside source'
    assert sha(args.baseline_source) == BASE_SHA, 'Wrong published baseline source'
    with zipfile.ZipFile(args.baseline_source) as archive:
        manifest = json.loads(archive.read('StarDroid-1.9.4/NATIVE-BUILD.json'))
    assert (manifest['version'], manifest['versionCode']) == ('1.9.4', 183)
    baseline_inputs = native_inputs(baseline)
    for rel, expected in baseline_inputs.items():
        if rel.startswith('native-engine/'):
            assert expected == manifest['preparedEngineSources'][rel.removeprefix('native-engine/')]
        else:
            assert expected == manifest['sources'][rel], ('Baseline compiled input differs', rel)
    assets.mkdir(parents=True, exist_ok=True)
    work = ROOT/'build-native/normal195-mission'
    work.mkdir(parents=True, exist_ok=True)
    report_path = ROOT/'validation/normal195-mission.json'
    report_path.unlink(missing_ok=True)
    unit = ROOT/'tests/native_normal195_mission.cpp'
    test_sources = {str(p.relative_to(ROOT)): sha(p) for p in (unit, Path(__file__).resolve())}
    before = native_inputs(ROOT)
    before.update(test_sources)
    archives = [getattr(args, name).resolve() for name in ('stardat', 'broodat', 'patch', 'starcraft')]
    archive_hashes = {name: sha(path) for name, path in zip(('stardat', 'broodat', 'patch', 'starcraft'), archives)}
    compiler = os.environ.get('CXX', 'g++')
    runs = {}
    for name, source, api in (('baseline', baseline, 0), ('candidate', ROOT, 1)):
        stage = work/name
        stage.mkdir(parents=True, exist_ok=True)
        probe = stage/'probe'
        compile_command = [compiler, '-std=c++17', '-O0', '-g0', '-pthread', '-DOPENBW_ENABLE_UI',
                           '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
                           '-DNORMAL195_SHADOW_API='+str(api),
                           *['-I'+str(source/p) for p in ('native', 'native-engine', 'native-engine/ui', 'native-engine/web')],
                           str(unit), str(source/'native/generated/wasm_backend.cpp'), str(stage/'smacker.o'), '-o', str(probe)]
        subprocess.run(['gcc','-O2','-c',str(source/'vendor/libsmacker/smacker.c'),'-o',str(stage/'smacker.o')], check=True)
        with (stage/'compile.log').open('w') as log:
            subprocess.run(compile_command, check=True, stdout=log, stderr=subprocess.STDOUT)
        start = time.monotonic()
        chk = assets/('zerg04-'+name+'.chk')
        run = subprocess.run([str(probe), *map(str, archives), str(chk)], capture_output=True, text=True, timeout=180)
        (stage/'run.log').write_text(run.stdout+run.stderr)
        assert run.returncode == 0, run.stderr[-3000:]
        samples = [json.loads(line[7:]) for line in run.stdout.splitlines() if line.startswith('SAMPLE ')]
        routes = [json.loads(line[6:]) for line in run.stdout.splitlines() if line.startswith('ROUTE ')]
        tables = [json.loads(line[6:]) for line in run.stdout.splitlines() if line.startswith('TABLE ')]
        result = next(json.loads(line[7:]) for line in run.stdout.splitlines() if line.startswith('RESULT '))
        assert result['passed'] and len(samples) == 5 and len(routes) == 15 and len(tables) == 8
        assert all(t['row0Uniform'] and t['row0Index'] == 0 and t['row0Black'] for t in tables)
        inspected = inspect_chk(chk)
        assert inspected['sha256'] == CHK_SHA and inspected['initiallyExploredTiles'] == 0
        assert samples[-1]['overlappingUntrustedShadowImages'] == 12
        for row in routes:
            accelerated = name == 'candidate' and row['accepted'] and not row['customNonuniformFog']
            assert row['gpuShadows'] == (12 if accelerated else 0)
            assert row['syncRequests'] == (0 if accelerated else 12)
        runs[name] = dict(samples=samples, routes=routes, retailDarkTables=tables, result=result, originalChk=inspected,
                          serializedMissionSha256=sha(Path(str(chk)+'.save')),
                          elapsedSeconds=time.monotonic()-start, binarySha256=sha(probe),
                          compileCommand=compile_command, compileLogSha256=sha(stage/'compile.log'),
                          runLogSha256=sha(stage/'run.log'))
        print(json.dumps({'variant':name,'passed':True,'routes':routes}), flush=True)
    assert runs['baseline']['samples'] == runs['candidate']['samples'], 'Fog or mission state changed'
    assert runs['baseline']['retailDarkTables'] == runs['candidate']['retailDarkTables'], 'Retail darkness tables changed'
    assert runs['baseline']['serializedMissionSha256'] == runs['candidate']['serializedMissionSha256'], 'Serialized mission state changed'
    assert native_inputs(baseline) == baseline_inputs, 'Baseline source changed during validation'
    assert sha(args.baseline_source) == BASE_SHA, 'Baseline archive changed during validation'
    assert archive_hashes == {name: sha(path) for name, path in zip(('stardat', 'broodat', 'patch', 'starcraft'), archives)}, 'Game archives changed during validation'
    after = native_inputs(ROOT)
    after.update({str(p.relative_to(ROOT)): sha(p) for p in (unit, Path(__file__).resolve())})
    assert before == after, 'Candidate source changed during validation'
    report = dict(passed=True, version='1.9.5', build=184, mission='Agent of the Swarm', code=104,
                  baselineSourceSha256=BASE_SHA, sourceSha256=before,
                  sourcesUnchangedDuringRun=True, baselineNativeInputsSha256=baseline_inputs,
                  archiveSha256=archive_hashes, originalChkSha256=CHK_SHA, runs=runs,
                  missionStateAndFogSnapshotsPreserved=True,
                  overlappingRealShadowImages=12, baselineSyncRequestsPerFrame=12,
                  candidateSyncRequestsPerFrame=0, candidateGpuShadowDrawsPerFrame=12,
                  nonuniformDarknessPreservesOriginalFallback=True,
                  measuredFramesPerRoute=5, physicalDeviceTested=False,
                  limitations=[
                      'Actual original mission and owner-supplied core archives; no physical Android test.',
                      'Actual mission visibility, GRP shadow masks, snapshot rendering and save/restore run unchanged.',
                      'A recording SceneSink consumes GPU shadow requests; this gate measures routing, not GLES pixels or GPU speed.',
                      'No Remastered pack or rendered HD scene is used. The real mission palette is activated only for controlled routing checks.',
                      'Separate fog GLES validation proves shader pixels and hardware readback calls on a software driver.'
                  ])
    report_path.write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps({'passed':True,'mission':'zerg04','unchangedMissionState':True,
                      'baselineSyncs':12,'candidateSyncs':0,'candidateGpuShadows':12,
                      'report':str(report_path.relative_to(ROOT))}))


if __name__ == '__main__':
    main()
