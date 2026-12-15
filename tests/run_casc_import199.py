#!/usr/bin/env python3
"""Validate Classic precedence and import a complete, separately supplied CASC install.

No game assets are bundled. The exact reporter's RAR and phone are not available.
"""
from pathlib import Path
import argparse, hashlib, json, os, shutil, subprocess, zipfile

ROOT = Path(__file__).resolve().parents[1]

def sha(path):
    digest = hashlib.sha256()
    with Path(path).open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''): digest.update(block)
    return digest.hexdigest()

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('installation', type=Path)
    p.add_argument('--baseline-source', required=True, type=Path)
    p.add_argument('--work', required=True, type=Path)
    args = p.parse_args()
    work = args.work.resolve(); work.mkdir(parents=True, exist_ok=True)
    if any(work.iterdir()): raise SystemExit('--work must be empty')
    source = args.installation.resolve()
    vendor = ROOT/'third_party/casclib'
    config = json.loads((vendor/'BUILD.json').read_text())
    paths = [ROOT/x for x in ('native/remastered/casc_import.cpp', 'native/remastered/casc_import.h',
        'tests/casc_precedence199.cpp', 'tests/casc_conflicts169.cpp', 'tests/remastered_casc_import126.cpp',
        'tests/run_casc_import199.py', 'third_party/casclib/BUILD.json')]
    paths += [vendor/x for x in config['sources']]
    paths += list((vendor/'src').rglob('*.h'))
    bound = {str(x.relative_to(ROOT)): sha(x) for x in paths}
    results = []
    def compile_program(implementation, test, target, real=False):
        flags = ['g++', '-std=c++17', '-O2', '-I'+str(vendor/'src')]
        if real: flags += ['-D'+x for x in config['defines']] + [str(vendor/x) for x in config['sources']]
        subprocess.run(flags + [str(implementation), str(test)] + (['-lz'] if real else []) + ['-o', str(target)], check=True)
    def run(label, command, expected=0, contains=None, env=None):
        result = subprocess.run(list(map(str, command)), capture_output=True, text=True, env=env)
        ok = result.returncode == expected and (contains is None or contains in result.stdout)
        if not ok: raise AssertionError((label, result.returncode, result.stdout, result.stderr))
        record = {'name':label, 'passed':True, 'exitCode':result.returncode, 'output':result.stdout.strip()}
        results.append(record)
        return record
    before = work/'baseline'; before.mkdir()
    with zipfile.ZipFile(args.baseline_source) as archive:
        for name in ('casc_import.cpp', 'casc_import.h'):
            matches = [n for n in archive.namelist() if n.endswith('/native/remastered/'+name)]
            assert len(matches) == 1, matches
            (before/name).write_bytes(archive.read(matches[0]))
    compile_program(before/'casc_import.cpp', ROOT/'tests/casc_precedence199.cpp', before/'precedence')
    baseline_probe = run('released baseline rejects superseded fallback conflicts by enumeration order',
        [before/'precedence', before/'cases', '--probe'], 4)
    baseline_counts = json.loads(baseline_probe['output'])
    assert baseline_counts == {'validOrders':18, 'rejectedValidOrders':6}, baseline_counts
    compile_program(ROOT/'native/remastered/casc_import.cpp', ROOT/'tests/casc_precedence199.cpp', work/'precedence')
    focused = run('current final-winner precedence and selected conflict regressions', [work/'precedence', work/'focused'])
    assert json.loads(focused['output'])['passed']
    compile_program(ROOT/'native/remastered/casc_import.cpp', ROOT/'tests/casc_conflicts169.cpp', work/'retained')
    retained = run('retained identity, locale, traversal, cancellation and strict-read regressions', [work/'retained', work/'retained-cases'])
    assert json.loads(retained['output'])['passed']
    compile_program(ROOT/'native/remastered/casc_import.cpp', ROOT/'tests/remastered_casc_import126.cpp', work/'import', True)
    real = run('complete supplied official installation imports with strict CASC checks',
        [work/'import', source, work/'generation'], contains='success=1')
    run('missing metadata rejected', [work/'import', work/'missing', work/'out-missing'], 1, 'missing .build.info')
    run('cancel before opening storage', [work/'import', source, work/'out-cancel-start', '0'], 3, 'cancelled=1')
    run('cancel during copying', [work/'import', source, work/'out-cancel-copy', '1048576'], 3, 'cancelled=1')
    existing = work/'existing'; existing.mkdir(); (existing/'keep').write_text('unchanged')
    run('nonempty output preserved', [work/'import', source, existing], 1, 'not empty')
    assert (existing/'keep').read_text() == 'unchanged'
    link = work/'linked'; link.symlink_to(existing)
    run('output symlink rejected', [work/'import', source, link], 1, 'not empty')
    run('fsync failure prevents successful import', [work/'import', source, work/'out-fsync'], 1,
        'finish saving', {**os.environ, 'STARDROID_TEST_FSYNC_FAIL':'1'})
    # Enumerate with every supported installed-text preference. Data bytes stay
    # untouched, and each run cancels at its first data block after selection.
    headers, row, *_ = (source/'.build.info').read_text().splitlines()
    names = headers.split('|'); fields = row.split('|')
    tags_index = next(i for i, name in enumerate(names) if name.startswith('Tags!'))
    for tag in ('enUS','koKR','deDE','esES','esMX','frFR','itIT','plPL','ptBR','ruRU','jaJP','zhCN','zhTW'):
        install = work/('locale-'+tag); install.mkdir(); (install/'Data').symlink_to(source/'Data')
        localized = list(fields); localized[tags_index] = tag+' text '+tag+' speech'
        (install/'.build.info').write_text(headers+'\n'+'|'.join(localized)+'\n')
        run('real namespace selection with '+tag+' preference',
            [work/'import', install, work/('locale-out-'+tag), '1'], 3, 'cancelled=1')
    # Corrupt only a private copy of one physical segment. All other source
    # files are hard-linked read-only; the original installation is untouched.
    location = subprocess.check_output([str(work/'import'), '--locate', str(source), 'HD2/anim/main_122.anim'], text=True).strip().split('\t')
    segment, offset, size = location[0], int(location[1]), int(location[2])
    assert '/' not in segment and size > 1000
    corrupt = work/'corrupt-install'
    try:
        for f in source.rglob('*'):
            target = corrupt/f.relative_to(source)
            if f.is_dir(): target.mkdir(parents=True, exist_ok=True)
            elif f.is_file():
                target.parent.mkdir(parents=True, exist_ok=True)
                if f.name == segment: shutil.copyfile(f, target)
                else: os.link(f, target)
        payload = corrupt/'Data/data'/segment
        with payload.open('r+b') as stream:
            stream.seek(offset+1000); value=stream.read(1); assert len(value)==1
            stream.seek(-1,1); stream.write(bytes([value[0]^128]))
        run('damaged BLTE payload rejected', [work/'import', corrupt, work/'out-corrupt'], 1, 'damaged or incomplete')
        payload.unlink()
        run('missing segment rejected', [work/'import', corrupt, work/'out-incomplete'], 1, 'graphics file')
    finally: shutil.rmtree(corrupt, ignore_errors=True)
    generation = work/'generation'
    required = ('images.rel', 'main_037.anim', 'classic/arr/units.dat', 'classic/scripts/iscript.bin',
        'classic/rez/network.json', 'classic/parallax/star.spk', 'classic/music/terran4.wav',
        'classic-webm/smk/starintr.webm', 'locale-info149.json')
    output_hashes = {name:sha(generation/name) for name in required}
    for tile in ('badlands','platform','install','ashworld','jungle','desert','ice','twilight'):
        assert (generation/('hd2/tileset/'+tile+'.dds.vr4')).is_file()
    assert bound == {str(x.relative_to(ROOT)):sha(x) for x in paths}, 'Sources changed during validation'
    report = {'passed':True, 'testedVersion':'1.9.9', 'sourceSha256':bound,
        'baselineSourceZipSha256':sha(args.baseline_source), 'baselineImporterSha256':sha(before/'casc_import.cpp'),
        'installationBuildInfoSha256':sha(source/'.build.info'), 'baselinePermutationResults':baseline_counts,
        'focusedResults':json.loads(focused['output']), 'retainedResults':json.loads(retained['output']),
        'checks':results, 'selectedImportedFileSha256':output_hashes,
        'limits':['The exact reporter RAR was not supplied; its particular conflicting path is unknown.',
            'The official supplied installation did not reproduce the reported conflict on the unchanged baseline.',
            'The new collision permutations use synthetic case aliases at the CASC API boundary. The current TVFS backend deduplicates case-insensitive names, so these permutations are not evidence of a reachable collision in that real installation.',
            'The fix addresses a separately reproduced enumeration-order failure; it does not ignore genuinely conflicting selected payloads.',
            'Host tests exercised the production native importer and actual CASC decompression; no physical Android import was run.']}
    (ROOT/'validation/casc-import199.json').write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps({'passed':True, 'focused':report['focusedResults'], 'retained':report['retainedResults'],
        'checks':len(results), 'realImport':real['output']}, indent=2))

if __name__ == '__main__': main()
