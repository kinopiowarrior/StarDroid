#!/usr/bin/env python3
"""Retain unchanged archive/CASC evidence and run the current pack validator.

Rendering headers changed for the GPU backend. They are not import extractors:
prove that separation from compiler dependencies, then build and execute the
current validator rather than claiming its old run covers the new headers.
"""
import argparse
import hashlib
import json
import shlex
import subprocess
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = 'd77ab8ec3e1b5893f4b3a06b95dd2247cea7ed09abf8f8ce731c4fd108d77a34'
PREFIX = 'StarDroid-1.7.0/'
HISTORICAL = 'validation/remastered-rar-live130.json'


def sha(path):
    digest = hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda: stream.read(1 << 20), b''):
            digest.update(block)
    return digest.hexdigest()


def need(value, message):
    if not value:
        raise RuntimeError(message)


def run(command):
    result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True, timeout=120)
    need(result.returncode == 0, result.stdout + result.stderr)
    return result.stdout


def dependencies(text):
    paths = set()
    for line in text.replace('\\\n', ' ').splitlines():
        for name in shlex.split(line.split(':', 1)[1]):
            path = (ROOT / name).resolve()
            need(path.is_relative_to(ROOT), 'Unexpected external project dependency: ' + name)
            paths.add(path.relative_to(ROOT).as_posix())
    return paths


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-source', type=Path, required=True)
    parser.add_argument('--pack', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/remastered-import-compat133.json')
    args = parser.parse_args()
    output = args.output.resolve()
    need(not output.is_relative_to(ROOT), 'Keep private build output outside the source tree')
    output.mkdir(parents=True, exist_ok=True)
    need(sha(args.baseline_source) == BASE_SHA, 'Wrong delivered source baseline')

    historical_bytes = (ROOT / HISTORICAL).read_bytes()
    historical = json.loads(historical_bytes)
    need(historical['passed'], 'Historical full import did not pass')
    previous = json.loads((ROOT / 'validation/remastered-import-compat132.json').read_text())
    need(previous['passed'], 'Delivered source lacks passing import continuity')
    original_sources = historical['sourceSha256']
    before = {name: sha(ROOT / name) for name in original_sources}
    changed = {name for name in before if before[name] != original_sources[name]}
    rendering_headers = {
        'native/remastered/compositor.h', 'native/remastered/terrain.h',
        'native/remastered/lighting.h', 'native/remastered/runtime.h',
        'native/remastered/terrain_foliage.h',
    }
    need(changed.issubset(rendering_headers), 'Archive/CASC source changed: ' + str(sorted(changed)))

    # Include every project header used by the CASC importer. The old runner
    # globbed rendering headers too; dependency output identifies actual inputs.
    casclib = ROOT / 'third_party/casclib'
    plan = json.loads((casclib / 'BUILD.json').read_text())
    extraction_dependencies = set()
    extraction_sources = ['native/remastered/casc_import.cpp', 'tests/remastered_casc_import126.cpp']
    extraction_sources += ['third_party/casclib/' + name for name in plan['sources']]
    common = ['g++', '-std=c++17', '-MM', '-Ithird_party/casclib/src']
    common += ['-D' + define for define in plan['defines']]
    for source in extraction_sources:
        extraction_dependencies.update(dependencies(run(common + [source])))
    need(changed.isdisjoint(extraction_dependencies), 'Changed rendering header affects the extractor')

    with zipfile.ZipFile(args.baseline_source) as archive:
        need(archive.read(PREFIX + HISTORICAL) == historical_bytes, 'Historical receipt was edited')
        need(archive.read(PREFIX + 'validation/remastered-import-compat132.json') ==
             (ROOT / 'validation/remastered-import-compat132.json').read_bytes(),
             'Delivered continuity receipt was edited')
        for name, digest in original_sources.items():
            if name not in rendering_headers:
                need(hashlib.sha256(archive.read(PREFIX + name)).hexdigest() == digest,
                     'Historical extractor provenance mismatch: ' + name)
        for name in extraction_dependencies:
            need(hashlib.sha256(archive.read(PREFIX + name)).hexdigest() == sha(ROOT / name),
                 'Extractor dependency changed from delivered source: ' + name)

    expected_validator_dependencies = dependencies(run(
        ['g++', '-std=c++17', '-MM', 'tests/remastered_pack_validate128.cpp']))
    binding_names = set(original_sources) | extraction_dependencies | expected_validator_dependencies | {
        Path(__file__).relative_to(ROOT).as_posix(), HISTORICAL,
        'validation/remastered-import-compat132.json',
    }
    binding = {name: sha(ROOT / name) for name in sorted(binding_names)}
    binary = output / 'validate-pack'
    depfile = output / 'validator.d'
    command = ['g++', '-std=c++17', '-O2', '-MMD', '-MF', str(depfile),
               'tests/remastered_pack_validate128.cpp', '-o', str(binary)]
    run(command)
    validator_dependencies = dependencies(depfile.read_text())
    need('native/remastered/runtime.h' in validator_dependencies, 'Missing validator runtime dependency')
    need(validator_dependencies == expected_validator_dependencies,
         'Validator dependencies changed during compilation')
    # The importer writes this status label after its 4,237 asset comparisons.
    # Raw extractor output has no label; an activated generation has one.
    metadata_count = int((args.pack / 'pack-info.txt').is_file())
    file_count = sum(1 for path in args.pack.rglob('*') if path.is_file()) - metadata_count
    need(file_count == 4237, 'Unexpected imported generation file count')
    result = run([str(binary), str(args.pack.resolve())]).strip()
    need(result == '999', 'Current imported pack validator failed: ' + result)
    need(binding == {name: sha(ROOT / name) for name in binding}, 'Import source changed during verification')
    need(before == {name: sha(ROOT / name) for name in before}, 'Original import input changed during verification')

    report = {
        'passed': True, 'sourceSha256': binding,
        'historicalEvidence': {
            'report': HISTORICAL, 'sha256': hashlib.sha256(historical_bytes).hexdigest(),
            'deliveredSourceArchiveSha256': BASE_SHA, 'fullImportRerun': False,
            'unchangedBoundInputCount': len(original_sources) - len(changed),
            'changedRenderingHeaders': sorted(changed),
            'compilerProvenExtractorDependencies': sorted(extraction_dependencies),
            'changedRenderingHeadersUsedByExtractor': [],
        },
        'currentValidator': {
            'passed': True, 'spriteTypes': 999, 'generationFiles': file_count,
            'activationMetadataFiles': metadata_count,
            'compilerDependencies': sorted(validator_dependencies),
            'compilerVersion': subprocess.check_output(['g++', '--version'], text=True).splitlines()[0],
            'binarySha256': sha(binary), 'result': result,
        },
        'scope': 'The archive/CASC extraction implementation and its compiler dependencies match the exact delivered 1.7.0 source, which retains the successful 54-part import evidence. Changed rendering headers are not extractor dependencies. The current native pack validator is rebuilt and executed against the existing 4,237-file imported generation; no complete extraction is repeated.',
        'limits': ['Historical file/hash comparisons retain their original host-only scope. This is extraction source continuity plus a current validator run, not a new full import, Android picker test or import-performance measurement.'],
    }
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({'passed': True, 'report': str(args.report),
                      'extractorDependencies': len(extraction_dependencies),
                      'validatorDependencies': len(validator_dependencies),
                      'spriteTypes': 999, 'fullImportRerun': False}))


if __name__ == '__main__':
    main()
