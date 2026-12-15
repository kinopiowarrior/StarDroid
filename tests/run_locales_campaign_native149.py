#!/usr/bin/env python3
"""Consume a caller-owned baseline and production-converted localized mission.

The localized recording may be a deliberately distinct English fixture. This
gate tests Java-generated campaign bundle -> native mission_sound -> PCM, not
whether a foreign retail voice pack was present in the supplied installation.
"""
from pathlib import Path
import argparse, hashlib, json, subprocess, sys
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'scripts'))
from rebuild_mission_mpq import rebuild
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for name in ('core','baseline-bundle','localized-bundle','expected-voice','generation','output'):p.add_argument('--'+name,type=Path,required=True)
 p.add_argument('--campaign-code',type=int,required=True);p.add_argument('--logical-voice',required=True);p.add_argument('--skip-build',action='store_true');p.add_argument('--build-only',action='store_true');p.add_argument('--additional-cases',type=Path)
 args=p.parse_args();out=args.output.resolve();out.mkdir(parents=True,exist_ok=True);assert not out.is_relative_to(ROOT)
 base=out/'base.mpq';locale=out/'localized.mpq'
 binary=out/'native-campaign149';engine=ROOT/'native-engine'
 flags=['-std=c++17','-O0','-g0','-ffunction-sections','-fdata-sections','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER']
 includes=['-I'+str(d) for d in (engine,engine/'ui',engine/'web')];paths=[]
 for source in ('tests/native_locale_campaign149.cpp','native/generated/wasm_backend.cpp'):
  dependencies=subprocess.check_output(['g++',*flags,*includes,'-MM',str(ROOT/source)],text=True)
  paths += [Path(value).resolve() for value in dependencies.replace('\\\n',' ').split(':',1)[1].split()]
 paths += [ROOT/'tests/run_locales_campaign_native149.py',ROOT/'scripts/rebuild_mission_mpq.py',ROOT/'vendor/libsmacker/smacker.c',ROOT/'vendor/libsmacker/smacker.h',ROOT/'scripts/prepare_native.py',ROOT/'patches/native-content-languages149.patch']
 inputs={str(path.relative_to(ROOT)):sha(path) for path in sorted(set(paths)) if path.is_relative_to(ROOT)}
 if not args.skip_build:
  subprocess.run(['gcc','-O2','-c',str(ROOT/'vendor/libsmacker/smacker.c'),'-o',str(out/'smacker.o')],check=True)
  for source,objectname in [('tests/native_locale_campaign149.cpp','test.o'),('native/generated/wasm_backend.cpp','backend.o')]:
   result=subprocess.run(['g++',*flags,*includes,'-c',str(ROOT/source),'-o',str(out/objectname)],capture_output=True,text=True)
   (out/(objectname+'.log')).write_text(result.stdout+result.stderr)
   if result.returncode:raise RuntimeError((result.stdout+result.stderr)[-10000:])
  subprocess.run(['g++','-pthread','-Wl,--gc-sections',*[str(out/name) for name in ('test.o','backend.o','smacker.o')],'-o',str(binary)],check=True)
  assert all(sha(ROOT/name)==value for name,value in inputs.items()),'Native sources changed during compilation'
  (out/'compiled-inputs.json').write_text(json.dumps(inputs,indent=2))
 else:assert inputs==json.loads((out/'compiled-inputs.json').read_text()),'Stale native executable'
 if args.build_only:
  print('Native campaign consumer compiled; runtime fixture pending');return
 cases=[{'label':'real-modern-english','baseline_bundle':str(args.baseline_bundle),'localized_bundle':str(args.localized_bundle),'expected_voice':str(args.expected_voice),'generation':str(args.generation),'campaign_code':args.campaign_code,'logical_voice':args.logical_voice}]
 if args.additional_cases:cases.extend(json.loads(args.additional_cases.read_text()))
 results=[]
 for index,case in enumerate(cases):
  base=out/('base-'+str(index)+'.mpq');locale=out/('localized-'+str(index)+'.mpq')
  rebuild(case['baseline_bundle'],base);rebuild(case['localized_bundle'],locale)
  command=[str(binary),str(args.core),str(base),str(locale),str(case['campaign_code']),case['logical_voice'],case['expected_voice'],case['generation']]
  run=subprocess.run(command,capture_output=True,text=True,timeout=180);text=run.stdout+run.stderr;(out/('result-'+str(index)+'.log')).write_text(text);print(case['label'],text)
  records=[json.loads(line[7:]) for line in run.stdout.splitlines() if line.startswith('RESULT ')]
  results.append({'label':case['label'],'passed':run.returncode==0 and len(records)==1 and records[0]['passed'],'result':records[0] if records else {},'inputs':{'baselineBundleSha256':sha(case['baseline_bundle']),'localizedBundleSha256':sha(case['localized_bundle']),'expectedVoiceSha256':sha(case['expected_voice']),'campaignCode':case['campaign_code'],'logicalVoice':case['logical_voice']},'outputSha256':hashlib.sha256(text.encode()).hexdigest()})
 stable=all(sha(ROOT/name)==value for name,value in inputs.items())
 report={'passed':stable and all(case['passed'] for case in results),'testedBuild':149,'sourceSha256':inputs,'sourceUnchangedDuringRun':stable,'results':results,'binarySha256':sha(binary),'scope':'Production-generated localized campaign bundles reconstructed with original MPQ metadata and consumed by actual native campaign initialization, mission_sound STR lookup, decoder and PCM mixer. Selected embedded voices differ from baseline; audio leaves simulation checksum unchanged. Real English Ogg speech and a synthetic Russian audio-only PCM fixture exercise the same importer/runtime boundary; retail Russian speech is not claimed.','physicalAndroid':False}
 (ROOT/'validation/locales-campaign-native149.json').write_text(json.dumps(report,indent=2)+'\n')
 if not report['passed']:raise SystemExit(1)
 print('PASS validation/locales-campaign-native149.json')
if __name__=='__main__':main()
