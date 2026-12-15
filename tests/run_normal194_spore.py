#!/usr/bin/env python3
"""Run the real morph requirement formatter with controlled data lookup boundaries."""
from pathlib import Path
import argparse
import datetime
import hashlib
import json
import os
import re
import shutil
import subprocess
import zipfile
from run_lobby_ui94 import extract_method

ROOT = Path(__file__).resolve().parents[1]
BASE_SHA = '54623d26f0bbada50eb4e02e6cf7ba0e7429da69c1fceec7bb20e6f9f0134586'
METHODS = ('bw_requires', 'bw_addon_parent', 'bw_what_builds', 'command_requirements113')


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def method(source, name):
    match = re.search(r'^\s*(?:static )?[^{};\n]+\b' + name + r'\([^;\n]*\)\s*\{', source, re.M)
    if not match:
        raise ValueError('Missing production method ' + name)
    return extract_method(source, match).strip()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline-source', type=Path, required=True)
    parser.add_argument('--output', type=Path, default=ROOT/'build-native/normal194-spore')
    parser.add_argument('--report', type=Path, default=ROOT/'validation/normal194-spore.json')
    args = parser.parse_args()
    assert sha(args.baseline_source) == BASE_SHA, 'Wrong published 1.9.3 baseline'
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    args.report.unlink(missing_ok=True)
    tracked = [Path(__file__), ROOT/'tests/NormalSpore194Harness.cpp.in',
               ROOT/'tests/run_lobby_ui94.py', ROOT/'native-engine/web/sandbox.h',
               ROOT/'native-engine/bwenums.h', ROOT/'patches/native-spore183.patch',
               ROOT/'scripts/prepare_native.py', ROOT/'app/src/main/java/org/openbw/androidtest/NativeHud.java',
               ROOT/'app/src/main/java/org/openbw/androidtest/CommandHint.java',
               ROOT/'app/src/main/assets/native/commands.json']
    before = {str(p.relative_to(ROOT)): sha(p) for p in tracked}
    source = (ROOT/'native-engine/web/sandbox.h').read_text()
    parts = {name: method(source, name) for name in METHODS}
    with zipfile.ZipFile(args.baseline_source) as z:
        old_patch = z.read('StarDroid-1.9.3/patches/native-prerequisites113.patch').decode()
        old_method = method('\n'.join(line[1:] for line in old_patch.splitlines()
                                     if line.startswith('+') and not line.startswith('+++')), 'command_requirements113')
        # The UI boundaries and map fallback already name Evolution Chamber.
        # The fix changes only the native source-unit append condition.
        for rel in ('app/src/main/java/org/openbw/androidtest/NativeHud.java',
                    'app/src/main/java/org/openbw/androidtest/CommandHint.java',
                    'app/src/main/assets/native/commands.json'):
            assert (ROOT/rel).read_bytes() == z.read('StarDroid-1.9.3/'+rel), 'Unexpected UI change: '+rel
    restored = parts['command_requirements113'].replace('if(c.act==C_MORPH) {', 'if(c.act==C_MORPH || c.act==C_MORPHBLDG) {')
    assert restored == old_method, 'Formatter changed beyond building-source omission'
    assert "card_text += '\\t'; card_text += command_requirements113(c);" in source
    maps = json.loads((ROOT/'app/src/main/assets/native/commands.json').read_text())
    assert maps['requirementUnits']['144'] == 139 and maps['requirementUnits']['146'] == 142
    # Build with verbatim production command types/tables/formatter; unit labels
    # are synthetic English enum names, not a claim about imported game assets.
    command_type = source[source.index('enum cmd_act {'):source.index('    virtual void validate_eud_command98')].strip()
    names = sorted(set(re.findall(r'\bU::([A-Za-z_0-9]+)', '\n'.join(parts.values()))))
    name_cases = '\n'.join('case UnitTypes::'+n+':return "'+n.replace('_', ' ')+'";' for n in names)
    template = (ROOT/'tests/NormalSpore194Harness.cpp.in').read_text()
    generated = {}
    runs = []
    compiler = shutil.which(os.environ.get('CXX', 'g++'))
    assert compiler, 'A C++ compiler is required'
    for variant in ('baseline', 'candidate'):
        current = dict(parts)
        if variant == 'baseline':
            current['command_requirements113'] = old_method
        body = template.replace('/* UNIT NAMES */', name_cases).replace('/* COMMAND TYPE */', command_type)
        body = body.replace('/* PRODUCTION METHODS */', '\n\n'.join(current.values()))
        cpp, exe = out/(variant+'.cpp'), out/variant
        cpp.write_text(body)
        result = subprocess.run([compiler, '-std=c++17', '-O2', '-Wall', '-Wextra', '-I'+str(ROOT/'native-engine'), str(cpp), '-o', str(exe)], capture_output=True, text=True)
        (out/(variant+'-compile.log')).write_text(result.stdout+result.stderr)
        result.check_returncode()
        generated[variant] = {'adapterSha256': sha(cpp), 'binarySha256': sha(exe)}
        result = subprocess.run([str(exe), *(['--baseline'] if variant == 'baseline' else [])], capture_output=True, text=True)
        result.check_returncode()
        runs.append({'variant': variant, 'output': result.stdout.strip(), 'exitCode': result.returncode})
    # The unchanged published formatter must reproduce the requested failure.
    regression = subprocess.run([str(out/'baseline')], capture_output=True, text=True)
    assert regression.returncode != 0 and "got 'Zerg Evolution Chamber, Zerg Creep Colony'" in regression.stderr, regression.stderr
    stable = before == {str(p.relative_to(ROOT)): sha(p) for p in tracked}
    assert stable, 'Sources changed during focused test'
    report = {'release': '1.9.4', 'versionCode': 183, 'passed': True,
              'createdUtc': datetime.datetime.now(datetime.timezone.utc).isoformat(),
              'baselineSourceSha256': BASE_SHA, 'sourceSha256': before,
              'sourcesUnchangedDuringRun': stable, 'compilerSha256': sha(compiler),
              'generated': generated, 'results': runs,
              'baselineRegression': {'exitCode': regression.returncode, 'output': regression.stderr.strip()},
              'scope': ['Five building morph requirement lists in enabled and disabled states',
                        'Evolution Chamber and Spawning Pool remain visible',
                        'Mobile-unit morph inputs, genuine upgrades, multi-building requirements, EUD overrides retained',
                        'Production command fields are unchanged by formatting; existing Java boundary and fallback data unchanged'],
              'limits': ['Host execution of verbatim production requirement methods with controlled data/label lookup adapters.',
                         'No retail game archives or physical Android device used; this is requirement-text regression coverage, not a full gameplay/render test.']}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2)+'\n')
    print(json.dumps({'passed': True, 'report': str(args.report), 'baselineRegressionReproduced': True}))


if __name__ == '__main__':
    main()
