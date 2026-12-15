#!/usr/bin/env python3
"""Check actual metadata, briefing, live EUD row and player-name decoding."""
from pathlib import Path
import argparse,hashlib,json,subprocess
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--json-jar',type=Path,required=True);p.add_argument('--java-home',type=Path);p.add_argument('--output',type=Path,default=ROOT/'build-native/eud-korean114');p.add_argument('--report',type=Path,default=ROOT/'validation/eud-korean114.json');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 src=ROOT/'app/src/main/java/org/openbw/androidtest';files=[src/(n+'.java')for n in ('GameLanguage','NativeMapInfo','NativeScenarioText','NativeCampaign','EudPlayerNames105')]+[Path(__file__),ROOT/'tests/EudKorean113Test.java'];before={str(f.relative_to(ROOT)):sha(f)for f in files};inputs={str(a.json_jar.resolve()):sha(a.json_jar)}
 stubs={'NativeArt':'static String normal(String s){return s;}','NativeBridge':'''static boolean runtime;static String wire="";static byte[] archiveText(String p){return null;}static int value(int q,int a){return q==41?(runtime?1:0):0;}static String text(int q){return q==16?wire:q==6?"0\\t0":"";}static boolean playing(int c){return false;}static int campaignSound(int id){return 0;}static void campaignEffect(int id){}static void sound(byte[]b,int c,boolean l){}static void seekSound(int c,int p){}'''}
 generated=[]
 for n,s in stubs.items():f=out/(n+'.java');f.write_text('package org.openbw.androidtest;final class '+n+'{'+s+'}');generated.append(f)
 exe=lambda n:str(a.java_home/'bin'/n)if a.java_home else n
 cp=str(out/'classes')+':'+str(a.json_jar)
 commands=[[exe('javac'),'--release','8','-encoding','UTF-8','-cp',str(a.json_jar),'-d',str(out/'classes'),*map(str,generated),*map(str,files[:5]),str(ROOT/'tests/EudKorean113Test.java')],[exe('java'),'-cp',cp,'org.openbw.androidtest.EudKorean113Test']];steps=[]
 for i,cmd in enumerate(commands):
  r=subprocess.run(cmd,capture_output=True,text=True);(out/(str(i)+'.log')).write_text(r.stdout+r.stderr);print(r.stdout+r.stderr);steps.append({'exitCode':r.returncode,'output':r.stdout+r.stderr});
  if r.returncode:break
 stable=all(sha(ROOT/k)==v for k,v in before.items());passed=stable and len(steps)==2 and all(s['exitCode']==0 for s in steps);a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(dict(build=114,retainedTestBuild=113,passed=passed,sourceSha256=before,inputSha256=inputs,sourcesUnchangedDuringRun=stable,steps=steps,limits=['Presentation tests use original synthetic CHK bytes; actual fonts/layout are validated by the separate UI114 gate.']),indent=2)+'\n');return 0 if passed else 1
if __name__=='__main__':raise SystemExit(main())
