"""Run the normal 1.9.68 parity checks on a Linux host with caller-supplied StarCraft data."""
import argparse
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
import tempfile
import time

from run_retail223 import campaign_startup_results

ROOT = Path(__file__).resolve().parents[1]
TESTS = ROOT / 'tests'
SUITES = ('retail249','retail248','retail247','retail246','retail245','retail244','stats243','retail243','retail242','retail241','retail240','retail239','retail238','retail237','retail236','retail235','retail234','retail233','retail232','retail231','retail230','retail229','retail228','retail227','retail226','retail225','combat', 'campaign', 'ai', 'hud', 'audio', 'effects', 'nexus', 'compatibility', 'startups', 'pc-menu')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--core', type=Path, required=True, help='Directory containing StarDat.mpq, BrooDat.mpq, patch_rt.mpq')
    parser.add_argument('--work', type=Path, required=True, help='Working directory for the report and temporary build files')
    parser.add_argument('--only', choices=SUITES, action='append', help='Run a single suite. Repeat to run several.')
    parser.add_argument('--original-cd', type=Path, help='Original StarCraft campaign CD MPQ, also detected in --core')
    parser.add_argument('--brood-war-cd', type=Path, help='Brood War campaign CD MPQ, also detected in --core')
    parser.add_argument('--pc-exe', type=Path, help='Original PC 1.16.1 executable for gameplay and menu comparisons. Requires Python unicorn.')
    parser.add_argument('--previous', type=Path, help='Prepared 1.9.67 source for the previous gameplay checks, save and replay writer')
    parser.add_argument('--java-home', type=Path, help='Host JDK with java and javac')
    parser.add_argument('--json-jar', type=Path, default=ROOT/'build-native/test-deps/json.jar')
    parser.add_argument('--egl', action='store_true', help='Run the Classic Nexus CPU/GPU checks with host EGL/GLES and Mesa software rendering')
    parser.add_argument('--egl-include', type=Path, help='Directory of EGL, GLES2, GLES3 and KHR headers. Implies --egl.')
    parser.add_argument('--report', type=Path, help='JSON results path, defaults to WORK/retail249-report.json')
    args = parser.parse_args()
    selected = set(args.only or SUITES)
    core, work = args.core.resolve(), args.work.resolve()
    if not core.is_dir():
        parser.error('--core must be a directory')
    files = {p.name.lower(): p for p in core.iterdir() if p.is_file()}
    names = ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq')
    if not all(n.lower() in files for n in names):
        parser.error('Missing one or more of StarDat.mpq, BrooDat.mpq and patch_rt.mpq in --core')
    original = args.original_cd or files.get('starcraft.mpq')
    brood = args.brood_war_cd or files.get('broodwar.mpq')
    for path in (original, brood):
        if path and not path.is_file():
            parser.error(f'Missing supplied campaign CD {path}')
    jdk = args.java_home or (Path(os.environ['JAVA_HOME']) if os.environ.get('JAVA_HOME') else None)
    if not jdk:
        bundled = sorted((ROOT/'.tools').glob('jdk-*'))
        compiler = shutil.which('javac')
        jdk = bundled[-1] if bundled else Path(compiler).resolve().parents[1] if compiler else None
    if selected & {'campaign', 'hud', 'audio','stats243'}:
        if not jdk or not (jdk/'bin/javac').is_file():
            parser.error('A JDK is required for the selected frontend tests. Supply --java-home.')
        jdk = jdk.resolve()
    jar = args.json_jar.resolve()
    if selected & {'campaign', 'audio','stats243'} and not jar.is_file():
        parser.error('Supply --json-jar with the org.json JAR used by the Android host tests')
    if args.pc_exe and not args.pc_exe.is_file():
        parser.error(f'Missing supplied PC executable {args.pc_exe}')
    if args.previous and not (args.previous/'native-engine/bwgame.h').is_file():
        parser.error('Prepare the 1.9.67 engine headers before passing its source to --previous')
    if args.egl_include and not (args.egl_include/'EGL/egl.h').is_file():
        parser.error('--egl-include must contain EGL/egl.h')
    work.mkdir(parents=True, exist_ok=True)
    report = (args.report or work/'retail249-report.json').resolve()
    report.parent.mkdir(parents=True, exist_ok=True)
    results = {'version': '1.9.68', 'build': 249, 'selected': sorted(selected), 'checks': [], 'skipped': []}

    def record():
        report.write_text(json.dumps(results, indent=2, ensure_ascii=False)+'\n', encoding='utf-8')

    def run(name, command, cwd=ROOT, env=None, stdin=None):
        print(f'Running {name}', flush=True)
        start = time.monotonic()
        process = subprocess.run(command, cwd=cwd, env=env, stdin=stdin, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, encoding='utf-8', errors='replace')
        output = process.stdout.strip()
        results['checks'].append({'name': name, 'status': 'passed' if not process.returncode else 'failed',
                                  'seconds': round(time.monotonic()-start, 2), 'output': output})
        record()
        if process.returncode:
            print(output, file=sys.stderr, flush=True)
            process.check_returncode()
        print(output.splitlines()[-1] if output else 'OK', flush=True)
        return output

    def skip(name, reason):
        results['skipped'].append({'name': name, 'reason': reason})
        record()
        print(f'Skipped {name} ({reason})', flush=True)

    cxx = shlex.split(os.environ.get('CXX', 'c++'))
    cc = shlex.split(os.environ.get('CC', 'cc'))
    with tempfile.TemporaryDirectory(prefix='stardroid249-', dir=work) as temporary:
        out = Path(temporary)
        data = out/'archives'
        data.mkdir()
        for name in names:
            for alias in {name, name.upper()}:
                (data/alias).symlink_to(core/name if (core/name).is_file() else files[name.lower()])
        if brood:
            (data/'BroodWar.mpq').symlink_to(brood.resolve())
        if original:
            (data/'StarCraft.mpq').symlink_to(original.resolve())
        flags = ['-std=c++17', '-O0', '-g0', '-w', '-pthread', '-ffunction-sections', '-fdata-sections',
                 '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER']
        smacker = out/'smacker.o'
        if selected-{'audio', 'pc-menu','stats243'}:
            run('Smacker host object', [*cc, '-O2', '-c', ROOT/'vendor/libsmacker/smacker.c', '-o', smacker])
        backends = {}

        def build(name, tree=ROOT, extra=(), headers=(), sources=(), libraries=(), label=None):
            includes = ['-I'+str(tree/d) for d in ('tests', 'native', 'native-engine', 'native-engine/ui', 'native-engine/web')]
            key = (tree, tuple(headers))
            if key not in backends:
                backend = out/f'backend-{len(backends)}.o'
                run(f'{tree.name} host backend {len(backends)+1}', [*cxx, *flags, *headers, *includes, '-c',
                    tree/'native/generated/wasm_backend.cpp', '-o', backend], tree)
                backends[key] = backend
            binary = out/(label or name)
            run(f'Compile {binary.name}', [*cxx, *flags, *headers, *extra, *includes, TESTS/(name+'.cpp'),
                *sources, backends[key], smacker, '-Wl,--gc-sections', *libraries, '-o', binary], tree)
            return binary

        def java(script):
            run(script, [sys.executable, TESTS/script, '--java-home', jdk])

        if 'pc-menu' in selected:
            if args.pc_exe:
                run('Original PC menu, music and score routines', [sys.executable, TESTS/'retail_menu_reference224.py', args.pc_exe.resolve()])
            else:
                skip('Original PC menu, music and score routines', 'requires --pc-exe with the supported 1.16.1 executable and Python unicorn')
        if 'stats243' in selected:
            run('243 match duration, signed balances and profile credit',
                [sys.executable,TESTS/'run_stats195.py','--java-home',jdk,'--json-jar',jar,
                 '--output',out/'statistics','--report',work/'normal243-stats.json'])
        if 'retail249' in selected:
            checks = build('retail249',libraries=['-lz'])
            run('249 image registers, vision and continuation', [checks, data, ROOT/'app/src/main/assets/native/weave.scx'])
        if 'retail248' in selected:
            checks = build('retail248',libraries=['-lz'])
            run('248 vision, commands, damage and continuation', [checks, data, ROOT/'app/src/main/assets/native/weave.scx'])
        if 'retail247' in selected:
            checks = build('retail247',libraries=['-lz'])
            run('247 route, history and playback guards', [checks, data, ROOT/'app/src/main/assets/native/weave.scx'])
        if 'retail246' in selected:
            checks = build('retail246',libraries=['-lz'])
            run('246 unit recycling and save continuity', [checks, data, ROOT/'app/src/main/assets/native/weave.scx'])
        if 'retail245' in selected:
            checks = build('retail245',libraries=['-lz'])
            run('245 classic replay admission and simultaneous damage', [checks, data, ROOT/'app/src/main/assets/native/weave.scx'])
        if 'retail244' in selected:
            probe = build('retail244')
            previous_probe = None
            run('244 continuous PC unit simulations', [sys.executable, TESTS/'compare244/check.py',
                probe, data, out, *(['--pc-exe',args.pc_exe.resolve()] if args.pc_exe else []),
                *(['--previous-probe', previous_probe] if previous_probe else [])])
            shutil.copyfile(out/'244'/'changes.tsv',work/'retail244-changes.tsv')
            if not args.pc_exe:
                skip('244 live PC comparison','recorded expectations used, supply --pc-exe to rerun PC routines')
        if 'retail243' in selected:
            probe = build('retail243')
            previous_probe = None
            run('243 scoring, scenario counters, alliances and fog', [sys.executable, TESTS/'compare243/check.py',
                probe, data, out, *(['--pc-exe',args.pc_exe.resolve()] if args.pc_exe else []),
                *(['--previous-probe', previous_probe] if previous_probe else [])])
            shutil.copyfile(out/'243'/'changes.tsv',work/'retail243-changes.tsv')
            if not args.pc_exe:
                skip('243 live PC comparison','recorded expectations used, supply --pc-exe to rerun PC routines')
        if 'retail242' in selected:
            probe = build('retail242')
            previous_probe = None
            run('242 order permissions, right clicks and production', [sys.executable, TESTS/'compare242/check.py',
                probe, data, out, *(['--pc-exe',args.pc_exe.resolve()] if args.pc_exe else []),
                *(['--previous-probe', previous_probe] if previous_probe else [])])
            shutil.copyfile(out/'242'/'changes.tsv',work/'retail242-changes.tsv')
            if not args.pc_exe:
                skip('242 live PC comparison','recorded expectations used, supply --pc-exe to rerun PC routines')
        if 'retail241' in selected:
            probe = build('retail241')
            run('241 targeting, alerts, campaign actions and spell validation', [sys.executable, TESTS/'compare241/check.py',
                probe, data, out, *([args.pc_exe.resolve()] if args.pc_exe else [])])
            if not args.pc_exe:
                skip('241 live PC comparison','recorded expectations used, supply --pc-exe to rerun PC routines')
        if 'retail240' in selected:
            probe = build('retail240')
            run('240 spell decisions, launch timing and campaign speakers', [sys.executable, TESTS/'compare240/check.py',
                probe, data, out, *([args.pc_exe.resolve()] if args.pc_exe else [])])
            if not args.pc_exe:
                skip('240 live PC comparison','recorded expectations used, supply --pc-exe to rerun PC routines')
        if 'retail239' in selected:
            probe = build('retail239')
            run('239 area scoring, designated Medics and controls', [sys.executable, TESTS/'compare239/check.py',
                probe, data, out, *([args.pc_exe.resolve()] if args.pc_exe else [])])
            if not args.pc_exe:
                skip('239 live PC comparison','recorded expectations used, supply --pc-exe to rerun PC routines')
        if 'retail238' in selected:
            probe = build('retail238')
            run('238 spell reservations, Queens, Restoration and voice cycles', [sys.executable, TESTS/'compare238/check.py',
                probe, data, out, *([args.pc_exe.resolve()] if args.pc_exe else [])])
            if not args.pc_exe:
                skip('238 live PC comparison','recorded expectations used, supply --pc-exe to rerun PC routines')
            if not brood:
                skip('238 Countdown check','supply BroodWar.mpq for this campaign test')
        if 'retail237' in selected:
            probe = build('retail237')
            run('237 spell selection and EMP release', [sys.executable, TESTS/'compare237/check.py',
                probe, data, out, *([args.pc_exe.resolve()] if args.pc_exe else [])])
            if not args.pc_exe:
                skip('237 live PC comparison','recorded expectations used, supply --pc-exe to rerun PC routines')
        if 'retail236' in selected:
            if not original or not brood:
                skip('236 spell, campaign advisor and response comparisons','requires StarCraft.mpq and BroodWar.mpq')
            else:
                probe = build('retail236')
                run('236 spell choices, responses and advisors', [sys.executable, TESTS/'compare236/check.py',
                    probe, data, out, *([args.pc_exe.resolve()] if args.pc_exe else [])])
                if not args.pc_exe:
                    skip('236 live PC comparison','measured expectations used, supply --pc-exe to rerun the PC routines')
        if 'retail235' in selected:
            cargo_test=build('retail235')
            run('235 mission items and hidden orders', [cargo_test, data])
            if args.pc_exe:
                with tempfile.TemporaryFile() as rows:
                    subprocess.run([cargo_test,data,'orders'],cwd=ROOT,stdout=rows,check=True)
                    rows.seek(0)
                    run('PC objective and transport pickup', [sys.executable,TESTS/'compare235/cargo.py',args.pc_exe.resolve()],stdin=rows)
        if 'retail234' in selected:
            effects_test = build('retail234')
            run('234 new engine checks', [effects_test, data])
            if args.pc_exe:
                with tempfile.TemporaryFile() as rows:
                    subprocess.run([effects_test, data, 'effects'], cwd=ROOT, stdout=rows, check=True)
                    rows.seek(0)
                    run('PC effects, orders, hangars, retaliation and construction feedback', [sys.executable, TESTS/'compare234/effects.py', args.pc_exe.resolve()], stdin=rows)
        if 'retail233' in selected:
            site_test = build('retail233')
            run('233 new engine checks', [site_test, data])
            if args.pc_exe:
                with tempfile.TemporaryFile() as rows:
                    subprocess.run([site_test, data, 'orders'], cwd=ROOT, stdout=rows, check=True)
                    rows.seek(0)
                    run('PC construction, training, aim and movement range', [sys.executable, TESTS/'compare233/placement.py', args.pc_exe.resolve()], stdin=rows)
        if 'retail232' in selected:
            ai_test = build('retail232')
            run('232 new engine checks', [ai_test, data])
            if args.pc_exe:
                with tempfile.TemporaryFile() as rows:
                    subprocess.run([ai_test, data, 'transport'], cwd=ROOT, stdout=rows, check=True)
                    rows.seek(0)
                    run('PC automated transport pickups', [sys.executable, TESTS/'compare232/transport.py', args.pc_exe.resolve()], stdin=rows)
        if 'retail231' in selected:
            cargo_test = build('retail231')
            run('231 new engine checks', [cargo_test, data])
            if args.pc_exe:
                with tempfile.TemporaryFile() as rows:
                    subprocess.run([cargo_test, data, 'cargo'], cwd=ROOT, stdout=rows, check=True)
                    rows.seek(0)
                    run('PC passengers, damage and computer drop orders', [sys.executable, TESTS/'compare231/cargo.py', args.pc_exe.resolve()], stdin=rows)
        if 'retail230' in selected:
            area_test = build('retail230')
            run('230 new engine checks', [area_test, data])
            if args.pc_exe:
                with tempfile.TemporaryFile() as rows:
                    subprocess.run([area_test, data, 'areas'], cwd=ROOT, stdout=rows, check=True)
                    rows.seek(0)
                    run('PC area rules and rescue edges', [sys.executable, TESTS/'compare230/area.py', args.pc_exe.resolve()], stdin=rows)
        if 'retail229' in selected:
            worker_test = build('retail229')
            run('229 new engine checks', [worker_test, data])
            if args.pc_exe:
                run('PC interrupted harvest', [sys.executable, TESTS/'compare229/resume.py', args.pc_exe.resolve()])
                with tempfile.TemporaryFile() as rows:
                    subprocess.run([worker_test, data, 'voices'], cwd=ROOT, stdout=rows, check=True)
                    rows.seek(0)
                    run('PC selection and order voice choices', [sys.executable, TESTS/'compare229/voice.py', args.pc_exe.resolve()], stdin=rows)
                with tempfile.TemporaryFile() as rows:
                    subprocess.run([worker_test, data, 'walk'], cwd=ROOT, stdout=rows, check=True)
                    rows.seek(0)
                    run('PC scripted movement and spells', [sys.executable, TESTS/'compare229/wander.py', args.pc_exe.resolve()], stdin=rows)
        if 'retail228' in selected:
            run('228 new engine checks', [build('retail228'), data])
        if 'retail227' in selected:
            run('227 new engine checks', [build('retail227'), data])
        if 'retail226' in selected:
            run('226 targeting, scripts and indexed minimap tests', [build('retail226'), data])
        if 'retail225' in selected:
            run('225 command, combat, trigger, AI and minimap cases', [build('retail225'), data])
        if 'combat' in selected:
            binary = build('native_combat_orders224')
            if brood:
                run('Combat and Braxis island order', [binary, data])
            else:
                for group in ('ammo', 'map', 'ai', 'reactive', 'warnings'):
                    run(f'Combat {group}', [binary, data, group])
                skip('Braxis island order', 'requires BroodWar.mpq')
        if 'campaign' in selected:
            binary = build('retail_campaign_triggers224')
            if original:
                run('Campaign triggers and original missions', [binary, data, original.resolve()])
            else:
                run('Campaign triggers', [binary, data])
                skip('Original campaign trap missions', 'requires StarCraft.mpq')
            classes = out/'briefing'
            classes.mkdir()
            src = ROOT/'app/src/main/java/org/openbw/androidtest'
            shared = ('NativeCampaign', 'NativeMapInfo', 'NativeScenarioText', 'MapExpansion116', 'GameLanguage', 'UmsLeaderboard', 'BriefingText', 'ResultTally224')
            run('Compile briefing', [jdk/'bin/javac', '-encoding', 'UTF-8', '-cp', jar, '-d', classes,
                *[src/(s+'.java') for s in shared], TESTS/'PausedTransmission219Test.java', TESTS/'retail_briefing224.java',TESTS/'frontend225.java',TESTS/'frontend226.java'])
            run('Briefing', [jdk/'bin/java', '-cp', os.pathsep.join(map(str, (classes, jar))), 'org.openbw.androidtest.retail_briefing224'])
            run('Briefing, sorting and score clock', [jdk/'bin/java','-cp',os.pathsep.join(map(str,(classes,jar))),'org.openbw.androidtest.frontend225'])
            run('Results ordering and metadata', [jdk/'bin/java','-cp',os.pathsep.join(map(str,(classes,jar))),'org.openbw.androidtest.frontend226'])
        if 'ai' in selected:
            run('AI orders', [build('retail_ai224'), data, *([original.resolve()] if original else [])])
            if not original:
                skip('Desperate Alliance AI', 'requires StarCraft.mpq')
        if 'hud' in selected:
            run('HUD contracts', [build('retail_hud224'), data])
            java('run_hud224.py')
        if 'audio' in selected:
            run('Stock mixer, feedback, results and dialogue', [sys.executable, TESTS/'run_audio223.py',
                '--data', data, '--java-home', jdk, '--json-jar', jar])
        if 'effects' in selected:
            run('Target effects', [build('native_target_effects224'), data])
        if 'nexus' in selected:
            if args.egl or args.egl_include:
                headers = ['-DUSE_OZONE']
                if args.egl_include:
                    headers.append('-I'+str(args.egl_include.resolve()))
                binary = build('native_nexus215', headers=headers, sources=[ROOT/'native/gpu_renderer.cpp'],
                               libraries=['-l:libGLESv2.so.2', '-l:libEGL.so.1'])
                run('Eight-tileset Classic Nexus CPU/GPU comparison', [binary, data], env=dict(os.environ, LIBGL_ALWAYS_SOFTWARE='1'))
            else:
                skip('Classic Nexus CPU/GPU comparison', 'requires --egl or --egl-include and a working headless EGL implementation')
        if 'compatibility' in selected:
            name = 'retail_compat223'
            reader = build(name, extra=['-DEXPECT_RULES223', '-DEXPECT_RULES224','-DEXPECT_RULES225','-DEXPECT_RULES226','-DEXPECT_RULES227','-DEXPECT_RULES228','-DEXPECT_RULES229','-DEXPECT_RULES230','-DEXPECT_RULES231','-DEXPECT_RULES232','-DEXPECT_RULES233','-DEXPECT_RULES234','-DEXPECT_RULES235','-DEXPECT_RULES236','-DEXPECT_RULES237','-DEXPECT_RULES238','-DEXPECT_RULES239','-DEXPECT_RULES240','-DEXPECT_RULES241','-DEXPECT_RULES242','-DEXPECT_RULES243','-DEXPECT_RULES244','-DEXPECT_RULES245','-DEXPECT_RULES246','-DEXPECT_RULES247','-DEXPECT_RULES248','-DEXPECT_RULES249'], label='reader248')
            current = out/'current'
            current.mkdir()
            run('Write 249 continuation', [reader, data, 'write-continued', current])
            run('Read 249 continuation', [reader, data, 'read-continued', current])
            if args.previous:
                old = args.previous.resolve()
                writer = build(name, tree=old, label='writer248')
                reference = out/'previous'
                reference.mkdir()
                run('Write original 248 continuation', [writer, data, 'write-continued', reference], old)
                run('Read 248 continuation in 249', [reader, data, 'read-continued', reference])
            else:
                skip('1.9.67 save and replay compatibility', 'requires --previous pointing to prepared 1.9.67 source')
        if 'startups' in selected:
            if original and brood:
                binary = build('retail_campaign_startups223')
                output = run('64 campaign starts and two extended checks', [binary, *[data/n for n in names], original.resolve(), brood.resolve()])
                results['campaignCheckpoints'] = campaign_startup_results(output)
            else:
                skip('64 campaign starts and two extended checks', 'requires both campaign CD MPQs')
    record()
    print(f'Results written to {report}', flush=True)


if __name__ == '__main__':
    main()
