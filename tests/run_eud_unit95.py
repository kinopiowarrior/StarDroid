#!/usr/bin/env python3
"""Compile and test virtual CUnit memory against caller-owned game data."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, subprocess, sys

ROOT = Path(__file__).resolve().parents[1]

def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, required=True)
    parser.add_argument('--output', type=Path, default=ROOT/'build-native/eud95-unit-final')
    parser.add_argument('--report', type=Path, default=ROOT/'validation/eud-unit95.json')
    args = parser.parse_args()
    out = args.output.resolve(); out.mkdir(parents=True, exist_ok=True)
    data = args.data.resolve()
    paths = [*sorted((ROOT/'native').rglob('*.h')), *sorted((ROOT/'native').rglob('*.cpp')),
             *sorted((ROOT/'native-engine').rglob('*.h')), *sorted((ROOT/'native-engine/web').glob('*.cpp')),
             Path(__file__), ROOT/'tests/native_eud_unit95.cpp', ROOT/'tests/native_ums_integration89.cpp',
             ROOT/'tests/create_ums_fixtures89.py', ROOT/'tests/create_eud_unit95.py', ROOT/'vendor/libsmacker/smacker.c']
    sources = {str(p.relative_to(ROOT)): digest(p) for p in paths}
    inputs = {str(data/n): digest(data/n) for n in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']}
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
    binary = out/'native-eud-unit95'
    try:
        run('fixtures', [sys.executable, ROOT/'tests/create_ums_fixtures89.py', '--output-dir', out/'fixtures'])
        run('eud-fixture', [sys.executable, ROOT/'tests/create_eud_unit95.py', '--output-dir', out/'fixtures'])
        run('smacker', ['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
        run('compile', [os.environ.get('CXX','g++'), '-std=c++17','-O1','-g1','-rdynamic','-pthread',
             '-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
             *['-I'+str(ROOT/'native-engine'/n) for n in ('','ui','web')],
             ROOT/'tests/native_eud_unit95.cpp', ROOT/'native/generated/wasm_backend.cpp', out/'smacker.o','-o',binary])
        run('native', [binary, data, out/'fixtures/ums89-settings.scx', out/'fixtures/eud95-units.scx',
                       out/'fixtures/eud95-owner-base.scx', out/'fixtures/eud95-owners.scx'])
        complete = True
    except Exception as exc:
        failure = str(exc)
    stable = all(digest(p) == sources[str(p.relative_to(ROOT))] for p in paths)
    unchanged = all(digest(Path(p)) == value for p, value in inputs.items())
    report = dict(build=95, createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
        passed=complete and stable and unchanged, complete=complete, failure=failure,
        sourceSha256=sources, sourceUnchangedDuringRun=stable, callerInputSha256=inputs,
        callerInputsUnchangedDuringRun=unchanged, binarySha256=digest(binary) if binary.exists() else None,
        results=results, limits=[
            'This suite exercises the classic 1700-slot CUnit and original 2500-slot CSprite address ranges. EUD CUnit allocation remains classic; verified replacement sprite/image/order/bullet pools are covered by the separate pool suite.',
            'Extended-player support is the bounded zero-HP Command Center supply-counter form, not general EUP memory corruption.',
            'Inactive slots expose deterministic zero fields plus virtual free links; inactive writes are rejected.',
            'Structural unit changes, arbitrary sprite/image/list-pointer writes and machine-code payloads are unsupported.',
            'Host native tests use original freely redistributable fixtures; no physical Android run.'])
    args.report.parent.mkdir(parents=True, exist_ok=True); args.report.write_text(json.dumps(report, indent=2)+'\n')
    if failure: print(failure, file=sys.stderr)
    return 0 if report['passed'] else 1

if __name__ == '__main__':
    raise SystemExit(main())
