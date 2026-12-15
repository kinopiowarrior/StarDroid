#!/usr/bin/env python3
"""Exercise exact production HUD geometry methods independently of Android drawing.

The full hud-presentation136 gate separately renders original GRP/DDS artwork and
checks the drawn hit regions. This fast gate checks layout bounds, ordering,
Classic compatibility, authored HD anchors and map-edited widget offsets.
"""
from pathlib import Path
import argparse
import hashlib
import importlib.util
import json
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--java-home', type=Path)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/hud-layout136.json')
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    hud_path = ROOT / 'app/src/main/java/org/openbw/androidtest/NativeHud.java'
    helper_path = ROOT / 'tests/run_lobby_ui94.py'
    spec = importlib.util.spec_from_file_location('methods', helper_path)
    helper = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(helper)
    source = hud_path.read_text()
    methods = {name: helper.method(source, name)
               for name in ['selectionIconRect125', 'commandRect', 'infoOffset136']}
    template = ROOT / 'tests/HudLayout136Test.java.in'
    before = {str(p.relative_to(ROOT)): sha(p)
              for p in [hud_path, helper_path, template, Path(__file__)]}
    generated = args.output / 'HudLayout136Test.java'
    generated.write_text(template.read_text().replace('/* PRODUCTION_LAYOUT */',
                                                     '\n'.join(methods.values())))
    javac = str(args.java_home / 'bin/javac') if args.java_home else shutil.which('javac')
    java = str(args.java_home / 'bin/java') if args.java_home else shutil.which('java')
    subprocess.run([javac, '--release', '8', '-d', str(args.output), str(generated)], check=True)
    result = subprocess.check_output([java, '-cp', str(args.output), 'HudLayout136Test'], text=True)
    data = json.loads(result.strip())
    assert before == {name: sha(ROOT / name) for name in before}, 'Source changed during test'
    report = dict(passed=True, testedBuild=136, result=data, sourceSha256=before,
        testedRegionSha256={name: hashlib.sha256(body.encode()).hexdigest()
                            for name, body in methods.items()},
        generatedProbeSha256=sha(generated), physicalAndroidTested=False,
        scope='Exact production NativeHud layout methods with minimal data-only RectF/widget adapters.',
        limits=['No raster or device claim. Actual draw/hit/palette tests are in hud-presentation136.'])
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(result, end='')


if __name__ == '__main__':
    main()
