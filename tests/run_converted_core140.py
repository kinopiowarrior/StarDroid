#!/usr/bin/env python3
"""Smoke-test converted CASC core: native initialization, both renderers, and lockstep hashes."""
from pathlib import Path
import argparse, hashlib, json, os, shlex, subprocess, time

ROOT = Path(__file__).resolve().parents[1]


def sha(path):
    h = hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(4 * 1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ['include', 'pack', 'data', 'music', 'work']:
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--report', type=Path,
                        default=ROOT / 'validation/converted-core140.json')
    args = parser.parse_args()
    work = args.work.resolve()
    assert not work.is_relative_to(ROOT), 'Keep compiled tests outside source'
    work.mkdir(parents=True, exist_ok=True)
    cxx = os.environ.get('CXX', 'g++')
    flags = ['-std=c++17', '-O0', '-g0', '-rdynamic', '-pthread',
             '-DUSE_OZONE', '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE',
             '-DOPENBW_NO_SDL_MIXER', '-I' + str(args.include.resolve())]
    flags += ['-I' + str(ROOT / 'native-engine' / part) for part in ['', 'ui', 'web']]
    units = [ROOT / path for path in ['tests/native_mixed_graphics139.cpp',
             'native/generated/wasm_backend.cpp', 'native/gpu_renderer.cpp']]
    dependencies = {Path(__file__).resolve(), ROOT / 'vendor/libsmacker/smacker.c'}
    audio_unit = ROOT / 'tests/native_converted_audio140.cpp'
    raw = subprocess.check_output([cxx, *flags, '-MM', '-MT', 'deps', *units, audio_unit],
                                  text=True, cwd=ROOT)
    for line in raw.replace('\\\n', ' ').splitlines():
        for path in shlex.split(line.partition(':')[2]):
            dependencies.add((ROOT / path).resolve())

    def binding():
        local, external = {}, {}
        for path in sorted(dependencies):
            target = local if path.is_relative_to(ROOT) else external
            name = str(path.relative_to(ROOT)) if path.is_relative_to(ROOT) else str(path)
            target[name] = sha(path)
        return {'sourceSha256': local, 'externalHeaderSha256': external}

    def inputs():
        files = {'core/' + name: args.data / name
                 for name in ['StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq']}
        files['map'] = ROOT / 'app/src/main/assets/native/weave.scx'
        files.update({'music/' + path.name: path for path in sorted(args.music.glob('*.wav'))})
        files.update({'graphics/' + str(path.relative_to(args.pack)): path
                      for path in sorted(args.pack.rglob('*')) if path.is_file()})
        return {name: sha(path) for name, path in files.items()}

    before, assets = binding(), inputs()
    smacker = work / 'smacker.o'
    subprocess.run(['gcc', '-O2', '-c', ROOT / 'vendor/libsmacker/smacker.c',
                    '-o', smacker], check=True)
    executable = work / 'converted-core140'
    started = time.monotonic()
    command = [cxx, *flags, *units, smacker, '-l:libGL.so.1', '-l:libEGL.so.1',
               '-o', executable]
    with (work / 'compile.log').open('w') as log:
        compiled = subprocess.run(command, cwd=ROOT, stdout=log, stderr=subprocess.STDOUT)
    assert compiled.returncode == 0, 'Compilation failed: ' + str(work / 'compile.log')
    compile_seconds = time.monotonic() - started
    started = time.monotonic()
    result = subprocess.run([executable, args.data.resolve(), args.pack.resolve(),
                             ROOT / 'app/src/main/assets/native/weave.scx'],
                            cwd=ROOT, capture_output=True, text=True, timeout=600,
                            env=dict(os.environ, LIBGL_ALWAYS_SOFTWARE='1'))
    log = work / 'run.log'
    log.write_text(result.stdout + result.stderr)
    print(result.stdout, flush=True)
    assert result.returncode == 0, 'Native test failed: ' + str(log)
    data = json.loads(next(line[7:] for line in result.stdout.splitlines()
                           if line.startswith('RESULT ')))
    assert data['passed'] and data['cases'] == 8 and data['renderedFrames'] == 96
    audio_binary = work / 'converted-audio140'
    with (work / 'audio-compile.log').open('w') as stream:
        subprocess.run([cxx, '-std=c++17', '-O2', '-pthread', str(audio_unit),
                        '-o', str(audio_binary)], stdout=stream, stderr=subprocess.STDOUT, check=True)
    audio_result = subprocess.run([audio_binary, args.music.resolve()], capture_output=True,
                                  text=True, timeout=600)
    audio_log = work / 'audio.log'; audio_log.write_text(audio_result.stdout + audio_result.stderr)
    assert audio_result.returncode == 0, 'Audio decode/playback failed: ' + str(audio_log)
    audio = json.loads(next(line[7:] for line in audio_result.stdout.splitlines()
                            if line.startswith('RESULT ')))
    assert audio['passed'] and audio['files'] >= 22
    assert before == binding(), 'Sources changed during verification'
    assert assets == inputs(), 'Assets changed during verification'
    report = {'passed': True, 'testedBuild': 140, **before, 'assetSha256': assets,
              'sourcesUnchangedDuringRun': True, 'assetsUnchangedDuringRun': True,
              'result': data, 'audio': audio, 'audioLogSha256': sha(audio_log),
              'audioExecutableSha256': sha(audio_binary),
              'cases': [line for line in result.stdout.splitlines() if line.startswith('CASE ')],
              'compileSeconds': compile_seconds, 'runSeconds': time.monotonic() - started,
              'executableSha256': sha(executable), 'runLogSha256': sha(log),
              'physicalAndroidTested': False,
              'scope': 'Fresh generated CASC core archives, with no legacy MPQs mounted. Full native engine: one ordinary two-player map, Classic/HD, CPU/software GLES, both local player slots, 640/1040 logical viewport and 100%/50% zoom. Core-file and initial-state hashes match; each render preserves the synchronization hash; all48 simulation frames per case have equal sampled four-frame-turn hashes. All converted Ogg music (legacy WAV lookup names) also decodes fully through native/audio.h; beginning/middle/end mixer samples match decoded PCM and EOF completes. Menu/portrait owners and HUD are covered by separate classic-webm140 and graphics-controls140 gates. No physical Android/network or all-map claim.'}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(args.report)


if __name__ == '__main__':
    main()
