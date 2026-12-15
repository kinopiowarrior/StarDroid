#!/usr/bin/env python3
"""Bounded opt-in diagnostics checks; --data additionally checks live engine determinism.

Uses caller-owned game archives, never copies them into test output. Heavy engine
compilation shares the build159 lock. Reports bind the exact compiled sources.
"""
from pathlib import Path
import argparse, ast, hashlib, json, os, re, shlex, subprocess

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--data', type=Path, help='Directory containing caller-owned classic MPQs')
parser.add_argument('--jdk', type=Path, default=root/'.tools/jdk-17.0.21+9')
args = parser.parse_args()
build = root/'build-native/diagnostics159'
build.mkdir(parents=True, exist_ok=True)
java = root/'app/src/main/java/org/openbw/androidtest'
results = []
bound = set()
hashes = {}

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def bind(paths):
    for path in paths:
        path = path.resolve()
        if path.is_relative_to(root):
            key = str(path.relative_to(root))
            if key in hashes and hashes[key] != digest(path):
                raise RuntimeError('Source changed during validation: '+key)
            bound.add(path)
            hashes[key] = digest(path)

def run(command, name, env=None):
    done = subprocess.run([str(x) for x in command], cwd=root, env=env,
                          text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    (build/(name+'.log')).write_text(done.stdout)
    if done.returncode:
        print(done.stdout[-6000:])
        raise RuntimeError(name+' failed with '+str(done.returncode))
    return done.stdout

def result(output, name):
    rows = [json.loads(line[7:]) for line in output.splitlines() if line.startswith('RESULT ')]
    if len(rows) != 1 or not rows[0].get('passed'):
        raise RuntimeError('No successful result for '+name)
    results.append(dict(name=name, **rows[0]))
    print(name+': '+json.dumps(rows[0]), flush=True)

bind([Path(__file__), root/'tests/diagnostics159.cpp',root/'tests/diagnostics_lifetime159.cpp',root/'tests/Diagnostics159Test.java',
      root/'tests/AppDiagnostics159Test.java',root/'tests/run_diagnostics1.py',
      root/'tests/ExitReportTest.java',root/'tests/NativeCrashTraceTest.java',
      *[java/(name+'.java') for name in ('Diagnostics159','AppDiagnostics','ExitReport','NativeCrashTrace')],
      *[root/'native'/name for name in ('diagnostics159.h','diagnostics_observer159.h','diagnostics_game159.h')]])
run(['g++','-std=c++17','-O1','-g0','-pthread','-fsanitize=address,undefined',
     'tests/diagnostics159.cpp','-o',build/'diagnostics159'],'standalone-build')
environment = os.environ.copy()
# LeakSanitizer cannot inspect threads under this container's ptrace sandbox.
environment['ASAN_OPTIONS'] = 'detect_leaks=0'
result(run([build/'diagnostics159',build/'native-history.txt'],'standalone',environment),'native-ASan-UBSan')

# Android's mutex has a nontrivial destructor, unlike the GNU host mutex. Check
# actual target objects so a host-only test cannot miss shutdown registration.
ndk=root/'.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin'
for abi,target in [('arm64-v8a','aarch64-linux-android21'),('armeabi-v7a','armv7a-linux-androideabi21')]:
    obj=build/('lifetime-'+abi+'.o')
    run([ndk/(target+'-clang++'),'-std=c++17','-O0','-c','tests/diagnostics_lifetime159.cpp','-o',obj],'lifetime-'+abi)
    symbols=run([ndk/'llvm-nm','--undefined-only',obj],'lifetime-symbols-'+abi)
    if '__cxa_atexit' in symbols or '__aeabi_atexit' in symbols:
        raise RuntimeError('Diagnostic singleton registers a premature exit destructor: '+abi)
results.append({'name':'Android-recorder-lifetime','passed':True,'abis':['arm64-v8a','armeabi-v7a']})

# Reuse the already tested minimal Android API fixtures without executing the
# old runner (which requires a different compiler distribution).
tree=ast.parse((root/'tests/run_diagnostics1.py').read_text())
stubs=next(ast.literal_eval(node.value) for node in tree.body
           if isinstance(node,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='stubs' for t in node.targets))
stub_paths=[]
for name,content in stubs.items():
    path=build/'stubs'/name
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_text(content)
    stub_paths.append(path)
production=[java/(name+'.java') for name in ('Diagnostics159','AppDiagnostics','ExitReport','NativeCrashTrace')]
tests=[root/'tests'/(name+'.java') for name in ('Diagnostics159Test','AppDiagnostics159Test','ExitReportTest','NativeCrashTraceTest')]
run([args.jdk/'bin/javac','--release','8','-encoding','UTF-8','-d',build/'classes',*production,*stub_paths,*tests],'java-build')
def jrun(name,*extra):
    return run([args.jdk/'bin/java','-cp',build/'classes','org.openbw.androidtest.'+name,*extra],name+'-'+str(len(results)))
result(jrun('Diagnostics159Test',build/'java-history.txt'),'java-history')
result(jrun('AppDiagnostics159Test',build/'detail-private'),'crash-history-integration')
retained=[]
for name,extra in [('ExitReportTest',[]),('NativeCrashTraceTest',[]),
                   ('AppDiagnosticsTest',['write',build/'retained']),('AppDiagnosticsTest',['read',build/'retained'])]:
    output=jrun(name,*extra)
    match=re.search(r'PASS (\d+)',output)
    if not match: raise RuntimeError('Missing retained test result: '+name)
    retained.append({'name':name,'checks':int(match[1]),'output':output.strip()})
results.append({'name':'retained-crash-exit','passed':True,'checks':sum(x['checks'] for x in retained),'details':retained})

# JSONL payloads contain numeric values and fixed enum labels. Parse real
# production output, including all retained records after ring rollover.
for name,expected in [('native',128),('java',64)]:
    lines=[line for line in (build/(name+'-history.txt')).read_text().splitlines() if line.startswith('{')]
    if len(lines)!=expected: raise RuntimeError('Unexpected history length')
    for line in lines:
        row=json.loads(line)
        if row['schema']!=159 or not isinstance(row['frame'],int): raise RuntimeError('Invalid diagnostic schema')
results.append({'name':'production-JSONL','passed':True,'records':192})

if args.data:
    flags=['-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE',
           '-DOPENBW_NO_SDL_MIXER','-Inative-engine','-Inative-engine/ui','-Inative-engine/web']
    sources=['tests/native_diagnostics159.cpp','native/generated/wasm_backend.cpp']
    dependencies=[]
    for source in sources:
        dep=run(['g++',*flags,'-MM',source],Path(source).stem+'-dependencies').replace('\\\n',' ')
        dependencies.extend(root/p for p in shlex.split(dep.split(':',1)[1]))
    dependencies.extend([root/'vendor/libsmacker'/p for p in ('smacker.c','smacker.h','smk_malloc.h')])
    bind(dependencies)
    snapshots=[]
    for source in sources:
        target=build/(Path(source).stem+'.ii')
        run(['g++',*flags,'-E',source,'-o',target],target.stem+'-preprocess')
        snapshots.append(target)
    bind(dependencies) # Reject a source edit during preprocessing.
    run(['gcc','-O1','-g0','-c','vendor/libsmacker/smacker.c','-o',build/'smacker.o'],'smacker-build')
    run(['flock','/tmp/stardroid-compile159.lock','g++','-std=c++17','-O1','-g0','-pthread',
         *snapshots,build/'smacker.o','-lz','-o',build/'native_diagnostics159'],'engine-build')
    result(run([build/'native_diagnostics159',args.data.resolve()],'engine-determinism'),'live-engine-read-only')
    bind(dependencies) # A stale result is never relabelled as current source.

bind(bound)
report={'passed':True,'version':'1.8.17','versionCode':159,'results':results,
        'engineTested':bool(args.data),'physicalDeviceTested':False,
        'limitations':['Host checks do not measure phone GPU execution or wireless sessions.',
                       'LeakSanitizer disabled because host ptrace prevents leak inspection; address and undefined-behavior sanitizers enabled.',
                       'Movement and AI observations are sparse hints, not confirmed faults or automatic repairs.'],
        'sourceSha256':dict(sorted(hashes.items()))}
output=root/'validation/diagnostics159.json'
output.parent.mkdir(parents=True,exist_ok=True)
output.write_text(json.dumps(report,indent=2)+'\n')
print('PASS '+str(output.relative_to(root)),flush=True)
