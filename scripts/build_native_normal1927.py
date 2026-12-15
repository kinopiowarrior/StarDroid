#!/usr/bin/env python3
"""Rebuild both Android ABIs from frozen 1.9.27 gameplay and import sources."""
from pathlib import Path
import argparse, concurrent.futures, datetime, hashlib, json, os, subprocess, time

ROOT = Path(__file__).resolve().parents[1]
ABIS = ('arm64-v8a', 'x86_64')

def sha(path, algorithm='sha256'):
    digest = hashlib.new(algorithm)
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            digest.update(block)
    return digest.hexdigest()

def inputs():
    files = set()
    for folder in ('native', 'native-engine', 'vendor', 'third_party', 'patches'):
        files.update(p for p in (ROOT / folder).rglob('*') if p.is_file())
    files.update(ROOT / name for name in (
        'UPSTREAM.json', 'CAMPAIGN-BUILD.json', 'scripts/prepare_native.py',
        'scripts/prepare_presentation.py', 'scripts/prepare_feedback.py',
        'scripts/build_native_engine.py', 'scripts/build_vpx.py',
        'scripts/build_unrar.py', 'scripts/build_native_normal1927.py'))
    return {str(p.relative_to(ROOT)): sha(p) for p in sorted(files)}

def library_hashes():
    return {abi: {name: sha(ROOT/'native-libs'/abi/name)
                  for name in ('libopenbw.so', 'libsmacker.so', 'libstardroid_archive.so')}
            for abi in ABIS}

def verified_native_inputs():
    report = json.loads((ROOT/'validation/normal1927-android-build.json').read_text())
    if (not report['passed'] or report['build'] != 208 or report['version'] != '1.9.27'
            or not report['sourceStableDuringBuild'] or report['sourceSha256'] != inputs()
            or report['libraries'] != library_hashes()):
        raise ValueError('Prepared native sources must match the compiled libraries')
    return {'version': report['version'], 'build': report['build'], 'libraries': report['libraries'],
            'nativeReceiptSha256': sha(ROOT/'validation/normal1927-android-build.json')}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--jobs', type=int, choices=(1, 2), default=1,
                        help='Number of Android architectures to compile concurrently (default 1)')
    jobs = parser.parse_args().jobs
    tool_archive = ROOT / '.tools/android-ndk-r27d-linux.zip'
    compiler = ROOT / '.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++'
    assert tool_archive.is_file() and compiler.is_file(), 'Restore the pinned Android toolchain first'
    assert sha(tool_archive, 'sha1') == '22105e410cf29afcf163760cc95522b9fb981121', 'NDK pin mismatch'
    toolchain = {'archiveSha256': sha(tool_archive), 'compilerSha256': sha(compiler),
                 'version': subprocess.check_output([str(compiler), '--version'], text=True).splitlines()[0]}
    # Reproduce the generated engine from shipped archives and patches before freezing inputs.
    subprocess.run(['python3', 'scripts/prepare_native.py'], cwd=ROOT, check=True, capture_output=True)
    before = inputs()
    env = dict(os.environ, STARDROID_ANDROID_TOOLS=str(ROOT / '.tools'),
               OPENBW_ANDROID_TOOLS=str(ROOT / '.tools'))
    work = ROOT / 'build-native/android-normal1927'
    work.mkdir(parents=True, exist_ok=True)
    def build(abi):
        start = time.monotonic()
        log = work / (abi + '.log')
        with log.open('w') as stream:
            subprocess.run(['python3', 'scripts/build_native_engine.py', abi, '--skip-prepare'],
                           cwd=ROOT, env=env, stdout=stream, stderr=subprocess.STDOUT, check=True)
        return {'abi': abi, 'seconds': time.monotonic() - start, 'logSha256': sha(log)}
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as pool:
        results = list(pool.map(build, ABIS))
    assert inputs() == before, 'Native inputs changed while compiling'
    assert sha(compiler) == toolchain['compilerSha256'], 'Native compiler changed during build'
    libraries = library_hashes()
    report = {'passed': True, 'build': 208, 'version': '1.9.27', 'createdUtc': datetime.datetime.now(datetime.timezone.utc).isoformat(),
              'sourceSha256': before, 'libraries': libraries, 'abis': results,
              'sourceStableDuringBuild': True, 'ndk': 'r27d', 'api': 26,
              'toolchain': toolchain,
              'method': 'Both ABIs compiled by scripts/build_native_engine.py from the frozen prepared tree; all native inputs hashed before and after.'}
    (ROOT / 'validation/normal1927-android-build.json').write_text(json.dumps(report, indent=2) + '\n')
    (ROOT / 'build-native/native-inputs-normal1927.json').write_text(json.dumps(before, indent=2) + '\n')
    print(json.dumps({'passed': True, 'inputFiles': len(before), 'libraries': libraries, 'abis': results}))

if __name__ == '__main__':
    main()
