#!/usr/bin/env python3
"""Execute the production replay original-archive validation branch with allocation tracking."""
from pathlib import Path
import argparse, hashlib, json, re, struct, subprocess, zipfile
from run_single_unit_audit146 import single, cipher, hash_name, sectors

ROOT = Path(__file__).resolve().parents[1]
def sha(p): return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def branch(text):
    start = text.index('   bwgame::data_loading::mpq_data archive(r.original_archive101.data()')
    return text[start:text.index('\n  }\n } else if', start)]
def declared(data, size):
    b = bytearray(data)
    block = bytearray(cipher(b[160:176], hash_name('(block table)', 3), False))
    struct.pack_into('<I', block, 8, size)
    b[160:176] = cipher(block, hash_name('(block table)', 3), True)
    return bytes(b)
def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--baseline-source', type=Path, required=True)
    a = p.parse_args()
    out = ROOT / 'build-native/replay-single-unit-guard146'; out.mkdir(parents=True, exist_ok=True)
    current = ROOT / 'native/replay.h'
    with zipfile.ZipFile(a.baseline_source) as z:
        baseline = z.read('StarDroid-1.8.3/native/replay.h').decode()
    template = ROOT / 'tests/ReplaySingleUnitGuard146.cpp.in'
    generated = out / 'audit.cpp'
    generated.write_text(template.read_text().replace('/* CANDIDATE_BRANCH */', branch(current.read_text()))
                         .replace('/* BASELINE_BRANCH */', branch(baseline)))
    deps = set()
    def dependency(path):
        path = path.resolve()
        if path in deps: return
        deps.add(path)
        for name in re.findall(r'^#include "([^\"]+)"', path.read_text(), re.M): dependency(path.parent / name)
    dependency(ROOT / 'native-engine/data_loading.h')
    dependency(ROOT / 'native-engine/web/eud_archive95.h')
    tracked = sorted(deps) + [current, template, Path(__file__), ROOT / 'tests/run_single_unit_audit146.py',
        ROOT / 'tests/create_mpq_zlib100.py', ROOT / 'tests/create_mpq_empty102.py',
        ROOT / 'tests/create_eud_save95.py', ROOT / 'tests/create_ums_fixtures89.py', ROOT / 'scripts/rebuild_mission_mpq.py']
    before = {str(f.relative_to(ROOT)): sha(f) for f in tracked}
    binary = out / 'audit'
    subprocess.run(['g++', '-std=c++17', '-O1', '-g', '-I'+str(ROOT/'native-engine'), str(generated), '-o', str(binary)], check=True)
    results = []
    def run(label, archive, expected, outcome='accept'):
        ap, ep = out / 'fixture.mpq', out / 'scenario.chk'
        ap.write_bytes(archive); ep.write_bytes(expected)
        r = subprocess.run([str(binary), str(ap), str(ep), outcome], capture_output=True, text=True, timeout=10)
        if r.returncode: raise AssertionError(label + ': ' + r.stdout + r.stderr)
        results.append({'case': label, 'expected': outcome, 'passed': True, 'allocationTrace': r.stdout.strip(),
                        'fixtureSha256': hashlib.sha256(archive).hexdigest()})
    for size in (16, 4095, 4096, 4097, 70003):
        data = (b'Replay scenario comparison.\0' * (size // 27 + 1))[:size]
        for mode in ('raw', 'stored', 'zlib'):
            run(f'valid-{mode}-{size}', single(data, mode), data)
        run(f'valid-encrypted-{size}', single(data, 'zlib', encrypted=True, fix=True, pad=True), data)
        run(f'valid-sector-{size}', sectors(data), data)
        run(f'reject-size-mismatch-{size}', single(data, 'zlib'), data + b'x', 'reject')
    data = b'Valid bounded replay scenario.' * 4
    for size in (64 * 1024 * 1024 + 1, 0x7fffffff, 0xfffffff0):
        run(f'reject-forged-single-unit-size-{size}', declared(single(data, 'zlib'), size), data, 'oversized')
    assert before == {str(f.relative_to(ROOT)): sha(f) for f in tracked}, 'Sources changed during run'
    report = {'passed': True, 'build': 146, 'checks': len(results), 'results': results,
              'sourceSha256': before, 'baselineArchiveSha256': sha(a.baseline_source),
              'baselineBranchSha256': hashlib.sha256(branch(baseline).encode()).hexdigest(),
              'binarySha256': sha(binary), 'sourcesUnchangedDuringRun': True,
              'scope': 'Actual production original-archive replay validation branch, native MPQ reader and EUD metadata builder. Allocation tracking throws before any allocation above 1 MiB, proving the new mismatch guard rejects forged decoded lengths before file-open allocation. Exact released validation branch is the regression control. Valid raw, sector, encrypted and single-unit decoded bytes remain accepted and inputs remain unchanged.',
              'limitation': 'Focused replay archive-validation branch; no full replay UI or physical Android session.',
              'physicalAndroid': False}
    (ROOT / 'validation/replay-single-unit-guard146.json').write_text(json.dumps(report, indent=2)+'\n')
    print(f'PASS {len(results)} replay archive guard cases; released validation attempts oversized allocation')
if __name__ == '__main__': main()
