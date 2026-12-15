#!/usr/bin/env python3
"""Test authored button callbacks and native actions, costs and visibility."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, subprocess

ROOT = Path(__file__).resolve().parents[1]

def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def sources():
    paths = sorted((ROOT/'native-engine').rglob('*.h'))
    paths += sorted((ROOT/'native').rglob('*.h')) + sorted((ROOT/'native').rglob('*.cpp'))
    paths += sorted((ROOT/'vendor/libsmacker').rglob('*.h')) + sorted((ROOT/'vendor/libsmacker').rglob('*.c'))
    paths += [Path(__file__), ROOT/'tests/native_eud_commands98.cpp', ROOT/'tests/native_eud_commands97.cpp', ROOT/'tests/native_eud_callbacks96.cpp', ROOT/'tests/native_eud_camera95.cpp', ROOT/'tests/native_ums_integration89.cpp']
    return {str(path.relative_to(ROOT)): sha(path) for path in paths}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, required=True)
    parser.add_argument('--map', type=Path, required=True, help='An unchanged EUD map with a human slot')
    parser.add_argument('--output', type=Path, default=ROOT/'build-native/eud-commands102')
    parser.add_argument('--report', type=Path, default=ROOT/'validation/eud-commands102.json')
    args = parser.parse_args()
    output = args.output.resolve(); output.mkdir(parents=True, exist_ok=True)
    binary = output/'native-eud-commands102'
    data = args.data.resolve(); fixture = args.map.resolve()
    inputs = {str(path): sha(path) for path in [fixture, *[data/name for name in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')]]}
    before = sources(); results = []; commands = []; complete = False

    def run(name, command):
        command = list(map(str, command)); commands.append(command)
        result = subprocess.run(command, cwd=ROOT, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=900)
        log = output/(name+'.log'); log.write_text(result.stdout)
        results.append(dict(name=name, passed=result.returncode==0, log=str(log), logSha256=sha(log), output=result.stdout.strip()))
        print(result.stdout, end='', flush=True)
        if result.returncode: raise RuntimeError(name+' failed')

    try:
        run('build-smacker', ['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',output/'smacker.o'])
        run('build-native', [os.environ.get('CXX','g++'),'-std=c++17','-O1','-g1','-rdynamic','-pthread',
            '-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
            *['-I'+str(ROOT/'native-engine'/part) for part in ('','ui','web')], ROOT/'tests/native_eud_commands98.cpp',
            ROOT/'native/generated/wasm_backend.cpp',output/'smacker.o','-o',binary])
        if before != sources(): raise RuntimeError('Sources changed while compiling; rebuild the fixture')
        run('callbacks', [binary,data,fixture]); complete = True
    finally:
        stable = before == sources()
        unchanged = all(sha(path)==digest for path,digest in inputs.items())
        report = dict(build=102,retainedSuiteBuild=98,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
            passed=complete and stable and unchanged,complete=complete,sourcesUnchangedDuringRun=stable,
            originalInputsUnchangedDuringRun=unchanged,sourceSha256=before,inputSha256=inputs,
            binarySha256=sha(binary) if binary.exists() else None,commands=commands,results=results,
            limits=['Focused native host regression; controlled live-memory changes are separate from original-map gameplay.',
                    'Only verified native command callback identities are implemented; no executable callbacks run.',
                    'No completed map playthrough or physical Android test is implied.'])
        args.report.parent.mkdir(parents=True,exist_ok=True)
        args.report.write_text(json.dumps(report,indent=2)+'\n')
    return 0 if report['passed'] else 1


# Candidate102 retains prior assertions and records all transitive native inputs.
from retained_sources102 import augment_sources102
_historical_sources102=sources
def sources(*args,**kwargs):
    return augment_sources102(ROOT,_historical_sources102(*args,**kwargs),__file__)

if __name__ == '__main__':
    raise SystemExit(main())
