#!/usr/bin/env python3
"""Compile and test custom EUD buttons against caller-owned game data."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, subprocess, sys

ROOT = Path(__file__).resolve().parents[1]

def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, required=True)
    parser.add_argument('--g4-chk', type=Path, default=ROOT/'build-native/eud95-audit/G4Dqc2dr.chk')
    parser.add_argument('--output', type=Path, default=ROOT/'build-native/eud95-buttons')
    parser.add_argument('--report', type=Path, default=ROOT/'validation/eud-buttons95.json')
    args = parser.parse_args()
    out = args.output.resolve(); out.mkdir(parents=True, exist_ok=True)
    data = args.data.resolve()
    paths = [*sorted((ROOT/'native').rglob('*.h')), *sorted((ROOT/'native').rglob('*.cpp')),
             *sorted((ROOT/'native-engine').rglob('*.h')), *sorted((ROOT/'native-engine/web').glob('*.cpp')),
             Path(__file__), ROOT/'tests/native_eud_buttons95.cpp', ROOT/'tests/native_ums_integration89.cpp',
             ROOT/'tests/create_ums_fixtures89.py', ROOT/'tests/create_eud_vm95.py', ROOT/'tests/scan_ums_corpus90.py', ROOT/'vendor/libsmacker/smacker.c']
    sources = {str(p.relative_to(ROOT)): digest(p) for p in paths}
    inputs = {str(data/n): digest(data/n) for n in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']}
    inputs[str(args.g4_chk.resolve())]=digest(args.g4_chk)
    import struct
    from scan_ums_corpus90 import sections
    source=sections(args.g4_chk.read_bytes())['STR '][0]
    # G4's legacy payload begins at STR+0x1C598; pairs below are independently
    # authored SetMemory(pointer/count), not production decoded metadata.
    entries=[(9,8,0x27a7d8),(22,8,0x24fe50),(51,10,0x25a4c0),(71,7,0x25f188),(86,7,0x248010),(155,6,0x2681cc),(160,9,0x25a7a8),(167,9,0x261810),(173,3,0x24c47c),(242,7,0x2787a0)]
    authored=bytearray(struct.pack('<I',len(entries)))
    for id,count,pointer in entries:
        start=0x1c598+pointer; block=source[start:start+count*20]
        assert len(block)==count*20
        authored.extend(struct.pack('<II',id,count));authored.extend(block)
    (out/'authored-buttons.bin').write_bytes(authored)
    results = []; complete = False; failure = None
    def run(name, command):
        command = list(map(str, command))
        executable = Path(command[0])
        if executable.is_file() and not os.access(executable, os.X_OK): executable.chmod(executable.stat().st_mode | 0o111)
        result = subprocess.run(command, cwd=ROOT, text=True, capture_output=True, timeout=900)
        log = out/(name+'.log'); log.write_text(result.stdout+result.stderr)
        results.append(dict(name=name, command=command, exitCode=result.returncode,
                            passed=result.returncode == 0, log=str(log),
                            summary=[line for line in (result.stdout+result.stderr).splitlines() if line.startswith(('PASS ','FAIL '))]))
        print(('PASS ' if result.returncode == 0 else 'FAIL ') + name, flush=True)
        if result.returncode: raise RuntimeError((result.stdout+result.stderr)[-5000:])
    binary = out/'native-eud-buttons95'
    try:
        run('fixtures', [sys.executable, ROOT/'tests/create_ums_fixtures89.py', '--output-dir', out/'fixtures'])
        run('eud-fixture', [sys.executable, ROOT/'tests/create_eud_vm95.py', '--output-dir', out/'fixtures'])
        from create_eud_vm95 import scenario
        from create_ums_fixtures89 import chunk,mpq
        reserved=sections(scenario('ordinary-eud'));reserved['STR '][0]+=bytes(4096-len(reserved['STR '][0]))
        fixture=b''.join(chunk(k,b) for k,blocks in reserved.items() for b in blocks)
        (out/'fixtures/eud95-buttons.scx').write_bytes(mpq(fixture))
        run('smacker', ['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
        run('compile', [os.environ.get('CXX','g++'), '-std=c++17','-O1','-g1','-rdynamic','-pthread',
             '-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
             *['-I'+str(ROOT/'native-engine'/n) for n in ('','ui','web')],
             ROOT/'tests/native_eud_buttons95.cpp', ROOT/'native/generated/wasm_backend.cpp', out/'smacker.o','-o',binary])
        run('native', [binary, data, out/'fixtures/eud95-buttons.scx',out/'authored-buttons.bin'])
        complete = True
    except Exception as exc:
        failure = str(exc)
    stable = all(digest(p) == sources[str(p.relative_to(ROOT))] for p in paths)
    unchanged = all(digest(Path(p)) == value for p, value in inputs.items())
    report = dict(build=95, createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
        passed=complete and stable and unchanged, complete=complete, failure=failure,
        sourceSha256=sources, sourceUnchangedDuringRun=stable, callerInputSha256=inputs,
        callerInputsUnchangedDuringRun=unchanged, binarySha256=digest(binary) if binary.exists() else None,
        results=results, authoredButtonSets=10, authoredButtonRows=74, limits=[
            'Original G4 button bytes exercised with an independent native fixture, not a full G4 playthrough.',
            'Known native callbacks only; arbitrary function pointers and connected sets explicitly rejected.',
            'Host native tests with caller-owned archives; physical Android remains untested.'])
    args.report.parent.mkdir(parents=True, exist_ok=True); args.report.write_text(json.dumps(report, indent=2)+'\n')
    if failure: print(failure, file=sys.stderr)
    return 0 if report['passed'] else 1

if __name__ == '__main__':
    raise SystemExit(main())
