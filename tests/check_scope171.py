#!/usr/bin/env python3
"""Check the release delta against the actual shipped 1.8.28 source archive."""
from pathlib import Path
import argparse
import hashlib
import json
import re
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = '982880438253e6e044fa91ef0b7d2cb7d2206f81d998bd1e25d4a0d319c089a3'
ALLOWED = {
    'app/build.gradle', 'app/src/main/assets/ums/ATTRIBUTION.md',
    'app/src/main/assets/ums/manifest.json',
    *('app/src/main/java/org/openbw/androidtest/' + name + '.java' for name in (
        'BundledUmsMaps', 'EudMapProfile171', 'NativeMaps', 'NativeSurface',
        'NearbyProtocol', 'RoomProtocol')),
    'native/multiplayer.h', 'native/replay.h', 'native/save_state.h',
    'patches/native-eud171.patch', 'scripts/prepare_native.py',
    *('scripts/' + name + '171.py' for name in (
        'build_native', 'package_release', 'seal_release', 'sign_release',
        'verify_artifacts', 'verify_reproduction')),
}


def digest(data):
    return hashlib.sha256(data).hexdigest()


def method(text, signature):
    start = text.index('  ' + signature)
    end = text.index('\n  }', start) + len('\n  }')
    return text[start:end]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-source', type=Path, required=True)
    args = parser.parse_args()
    assert digest(args.baseline_source.read_bytes()) == BASE_SHA
    with zipfile.ZipFile(args.baseline_source) as archive:
        old = {n.removeprefix('StarDroid-1.8.28/'): archive.read(n)
               for n in archive.namelist() if not n.endswith('/')}
    removed = sorted(n for n in old if not (ROOT / n).is_file())
    maps = json.loads((ROOT / 'validation/bundled-maps171.json').read_text())
    assert removed == sorted(maps['removedFiles']) and len(removed) == 5
    history = [n for n in old if n.startswith(('tests/', 'validation/', 'patches/'))]
    assert all((ROOT / n).read_bytes() == old[n] for n in history)
    changed = []
    for directory in ('app', 'native', 'patches', 'scripts'):
        for path in (ROOT / directory).rglob('*'):
            if not path.is_file() or '__pycache__' in path.parts or path.suffix == '.pyc':
                continue
            name = path.relative_to(ROOT).as_posix()
            if name not in old or path.read_bytes() != old[name]:
                changed.append(name)
    assert set(changed) == ALLOWED, 'Unexpected production changes: ' + repr(set(changed) ^ ALLOWED)
    surface_path = 'app/src/main/java/org/openbw/androidtest/NativeSurface.java'
    before = old[surface_path].decode()
    after = (ROOT / surface_path).read_text()
    # Reverse exactly the profile cache and two getters; all rendering, campaign,
    # import and saved-game paths in this large UI file must remain unchanged.
    reversed_surface = after.replace('  private int customMapProfile171;\n', '')
    reversed_surface = reversed_surface.replace('    customMapProfile171=EudMapProfile171.identify(chk);\n', '')
    reversed_surface = reversed_surface.replace('    customMapScenario107=null;inspectedMap107=null;customMapProfile171=EudMapProfile171.DEFAULT;\n', '')
    for signature in ('private int preferredEudTiming(File map)', 'private int preferredEudOptions109(File map)'):
        reversed_surface = reversed_surface.replace(method(reversed_surface, signature), method(before, signature))
    reversed_surface = reversed_surface.replace(method(reversed_surface, 'private int preferredEudProfile171(File map)') + '\n', '')
    assert reversed_surface == before, 'Unrelated NativeSurface change'
    compatibility = {}
    for key, name, pattern in (
        ('nativeSimulationVersion', 'native/replay.h', r'ENGINE\s*=\s*(\d+)'),
        ('nearbyProtocolBuild', 'app/src/main/java/org/openbw/androidtest/NearbyProtocol.java', r'BUILD\s*=\s*(\d+)'),
        ('multiplayerProtocolBuild', 'app/src/main/java/org/openbw/androidtest/RoomProtocol.java', r'BUILD\s*=\s*(\d+)'),
        ('saveSchema', 'native/save_state.h', r'uint64_t\s+version\s*=\s*(\d+)')):
        compatibility[key] = int(re.search(pattern, (ROOT / name).read_text())[1])
    assert compatibility == dict(nativeSimulationVersion=171, nearbyProtocolBuild=171,
                                 multiplayerProtocolBuild=171, saveSchema=28)
    inputs = sorted([*changed, Path(__file__).relative_to(ROOT).as_posix()])
    report = dict(passed=True, version='1.8.29', baselineSourceSha256=BASE_SHA,
        compatibility=compatibility, changedProductionFiles=sorted(changed), removedFiles=removed,
        historicalEvidenceUnchanged=len(history), unrelatedNativeSurfaceCodeUnchanged=True,
        sourceSha256={n: digest((ROOT / n).read_bytes()) for n in inputs},
        scope='Static release delta: Weave-only bundle and non-destructive retirement; exact Poker scenario defaults; bounded score-counter EUD views and required compatibility metadata. Runtime results are separate reports.',
        limitations=['Identical old same-name imported sample maps lack origin metadata; bytes remain and explicit reimport restores listing.',
                     'No full Poker playthrough or physical Android/two-device test is claimed.'])
    (ROOT / 'validation/scope171.json').write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(dict(passed=True, productionFiles=len(changed), removedFiles=len(removed),
                         historicalEvidenceUnchanged=len(history))))


if __name__ == '__main__':
    main()
