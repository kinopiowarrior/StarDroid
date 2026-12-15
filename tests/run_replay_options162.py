#!/usr/bin/env python3
"""Exercise real replay-browser options callbacks with real owned replay storage."""
from pathlib import Path
import hashlib,json,subprocess
from run_lobby_ui94 import method
ROOT=Path(__file__).resolve().parents[1];JAVA=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 tracked=[JAVA/'NativeSurface.java',JAVA/'NativeReplays.java',Path(__file__),ROOT/'tests/ReplayOptions162Test.java.in',ROOT/'tests/run_lobby_ui94.py']
 before={str(p.relative_to(ROOT)):sha(p)for p in tracked};surface=(JAVA/'NativeSurface.java').read_text()
 names=['replayListBounds','replayMaxOffset','drawReplayBrowser','replayBrowserKey160','openSelectedReplay','openReplayOptions162','closeReplayOptions162','drawReplayOptions162','drawReplayDialog','replayMessage','replayPanel','drawMapPopupBackground114','redBorder']
 methods='\n'.join(method(surface,n)for n in names)
 body=(ROOT/'tests/ReplayOptions162Test.java.in').read_text().replace('/* METHODS */',methods)
 out=ROOT/'build-native/replay-options162';out.mkdir(parents=True,exist_ok=True);source=out/'ReplayOptions162Test.java';source.write_text(body)
 jdk=ROOT/'.tools/jdk-17.0.21+9/bin'
 compile=subprocess.run([str(jdk/'javac'),'--release','8','-d',str(out),str(source),str(JAVA/'NativeReplays.java')],capture_output=True,text=True)
 (out/'compile.log').write_text(compile.stdout+compile.stderr);assert compile.returncode==0,compile.stderr
 run=subprocess.run([str(jdk/'java'),'-cp',str(out),'org.openbw.androidtest.ReplayOptions162Test'],capture_output=True,text=True)
 (out/'run.log').write_text(run.stdout+run.stderr);assert run.returncode==0,run.stderr;print(run.stdout)
 result=json.loads(next(l[7:]for l in run.stdout.splitlines()if l.startswith('RESULT ')))
 assert 'modal.equals("replay-options162")'in method(surface,'menuHot'),'New menu must share ordinary hover behavior'
 assert 'if(modal.equals("replay-options162")){closeReplayOptions162();return;}'in method(surface,'modalBack'),'Back must close only options'
 assert 'if(modal.equals("replay-delete")&&page.equals("replays")){openReplayOptions162();return;}'in method(surface,'modalBack'),'Back from delete must return to options'
 assert before=={str(p.relative_to(ROOT)):sha(p)for p in tracked},'Sources changed during test'
 report=dict(passed=True,build=162,sourceSha256=before,result=result,scope='Actual extracted replay browser/options/confirmation/input methods and real NativeReplays filesystem ownership/read/delete. Canvas/font/application-picker boundaries are modeled. Checks only one List options opener, matching Custom Game popup backing/border, empty selections, delayed picker identity, unavailable export, delete confirmation/return, input gates and modal cleanup. FPS tested separately.',limits=['No physical Android picker, touch, artwork identity or GPU claim.'])
 (ROOT/'validation/replay-options162.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
