#!/usr/bin/env python3
"""Independent source-scope and historical-evidence audit for build161."""
from pathlib import Path
import argparse
import hashlib
import json
import zipfile
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
EXPECTED = 'f73caaffb94970bb30df3eff83907e95767b432407c60c9c9846dceff885ccc0'


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--baseline-archive', type=Path, required=True)
    parser.add_argument('--prepared-baseline', type=Path, required=True)
    args = parser.parse_args()
    archive = args.baseline_archive.resolve()
    baseline = args.prepared_baseline.resolve()
    assert sha(archive) == EXPECTED, 'Expected exact delivered160 source archive'
    source_hashes = {str(Path(__file__).relative_to(ROOT)): sha(Path(__file__))}
    allowed = {"native/save_state.h", "native/multiplayer.h", "native/replay.h", "scripts/prepare_native.py"}
    native_changes = []
    historical_count = native_count = 0
    with zipfile.ZipFile(archive) as zip_file:
        for name in zip_file.namelist():
            relative = Path(*Path(name).parts[1:])
            if name.endswith('/') or not relative.parts:
                continue
            target = ROOT / relative
            if relative.parts[0] in ('tests', 'validation'):
                assert target.is_file() and target.read_bytes() == zip_file.read(name), str(relative)
                historical_count += 1
            elif relative.parts[0] in ('native', 'patches') or str(relative) == 'scripts/prepare_native.py':
                native_count += 1
                old, new = zip_file.read(name), target.read_bytes()
                if old != new:
                    native_changes.append(str(relative))
                    assert str(relative) in allowed, 'Unexpected native/patch change: ' + str(relative)
                source_hashes[str(relative)] = sha(target)
    assert set(native_changes) == allowed, native_changes
    source_hashes["patches/native-ai161.patch"] = sha(ROOT / "patches/native-ai161.patch")
    generated_count = 0
    generated_hashes = {}
    generated_changes = []
    for old in sorted((baseline / 'native-engine').rglob('*')):
        if not old.is_file():
            continue
        relative = old.relative_to(baseline)
        current = ROOT / relative
        assert current.is_file(), str(relative)
        if old.read_bytes() != current.read_bytes():
            generated_changes.append(str(relative))
        generated_hashes[str(relative)] = sha(current)
        generated_count += 1
    assert generated_count > 400, 'Prepared baseline is missing engine sources'
    assert generated_changes == ['native-engine/web/campaign_ai.h'], generated_changes
    # Reproduce the only generated engine change from exact160, without
    # preparing over any live source or baseline receipt.
    with tempfile.TemporaryDirectory() as temporary:
        target = Path(temporary) / 'web/campaign_ai.h'
        target.parent.mkdir()
        target.write_bytes((baseline / 'native-engine/web/campaign_ai.h').read_bytes())
        subprocess.run(['patch', '-p1'], input=(ROOT / 'patches/native-ai161.patch').read_bytes(), cwd=temporary, check=True, capture_output=True)
        assert target.read_bytes() == (ROOT / 'native-engine/web/campaign_ai.h').read_bytes()
    ai = (ROOT / 'native-engine/web/campaign_ai.h').read_text()
    helper = ai.split('void ai_recover_supply161(int owner)', 1)[1].split('void ai_validate_supply_watches161()', 1)[0]
    for guard in ('!supply_recovery161', '!melee_ai', 'melee_ai_level!=3', 'controller_computer_game', '!ai_minerals_depleted160(owner)'):
        assert guard in helper, guard
    assert 'ai_clock-watch.last_progress<24*20' in helper
    assert 'xy_length(worker->position-watch.position)>=32' in helper and 'watch.target!=worker->order_target.pos' in helper
    assert 'cancel_build_queue(worker);issue_order(worker,false,get_order_type(Orders::Stop),{});' in helper
    eligibility = ai.split('bool ai_supply_builder161(', 1)[1].split('void ai_recover_supply161', 1)[0]
    for guard in ('current_build_unit', 'u_loaded(worker)', 'unit_is_disabled(worker)', 'unit_dying(worker)', '!u_completed(worker)', 'us_hidden(worker)', 'u_order_not_interruptible(worker)', 'u_iscript_nobrk(worker)'):
        assert guard in eligibility, guard
    replay = (ROOT / 'native/replay.h').read_text()
    assert 'engine==ENGINE||engine==160' in replay and 'ENGINE=161' in replay
    assert replay.index('supply_recovery161=!(r.present&&r.engine==160)') < replay.index('g_campaign->ai_start(')
    save = (ROOT / 'native/save_state.h').read_text()
    assert 'version<=25' in save and 'for(auto& watches:c->supply_watches161)sequence(watches,1700)' in save
    assert 'c->supply_recovery161=true;c->supply_watches161={}' in save
    assert 'campaign->supply_watches161=std::move(n.supply_watches161)' in save
    reviewed = ['FrameRateCounter161', 'FpsOverlay161', 'MatchSetup', 'MatchPreferences161',
                'NativeGlue', 'NativeResults', 'ReplayMenuLayout160', 'NativeSurface', 'MainActivity']
    for name in reviewed:
        relative = Path('app/src/main/java/org/openbw/androidtest') / (name + '.java')
        source_hashes[str(relative)] = sha(ROOT / relative)
    report = dict(
        build=161, passed=True, baselineArchiveSha256=EXPECTED,
        sourceSha256=source_hashes, generatedNativeSha256=generated_hashes,
        nativeInputsCompared=native_count, generatedFilesCompared=generated_count,
        unchangedHistoricalTestsAndReports=historical_count, productionNativeChanges=native_changes, generatedNativeChanges=generated_changes,
        findings=[
            'Only campaign_ai.h changes in the prepared engine; applying the new161 patch to exact160 reproduces it byte for byte. Existing patches and historical tests/reports remain unchanged.',
            'New supply recovery is limited to enabled Original non-UMS computer skirmishes after mineral depletion; paid, loaded, hidden, disabled and protected orders are excluded; travel of one build tile or a changed target/type resets the saved 480-frame wait. Stock script bytecode loading is unchanged.',
            'Schema25 saves bounded supply watches and replay policy; schema24 migration starts fresh watches. Replay161 records new behavior; exact160 replay disables it before scripts and persists that policy in checkpoints.',
            'Existing160 depletion policies require melee_ai and Original difficulty3; campaign/UMS initialization disables melee_ai.',
            'Independent review found no defect in FPS success counting, observer roster relocation, preference scope, replay panel anchoring or result layout changes.'
        ],
        limits=[
            'Source review does not establish full campaign parity with retail StarCraft.',
            'Retained campaign execution is reported separately in native-retained161.json.',
            'UI review and host tests do not replace physical Android screenshots or display timing.'
        ])
    (ROOT / 'validation/scope-audit161.json').write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({k: report[k] for k in ('passed', 'nativeInputsCompared', 'generatedFilesCompared', 'unchangedHistoricalTestsAndReports')}))


if __name__ == '__main__':
    main()
