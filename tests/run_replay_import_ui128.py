#!/usr/bin/env python3
"""Run production replay progress/completion methods with a deterministic render queue."""
from pathlib import Path
import argparse, hashlib, json, subprocess, tempfile
from run_map_details92 import method
ROOT=Path(__file__).resolve().parents[1]
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/replay-import-ui128.json');a=p.parse_args()
 source=ROOT/'app/src/main/java/org/openbw/androidtest/NativeSurface.java';text=source.read_text()
 regions={name:method(text,name) for name in ['replayImportProgress','replayImported','replayMessage']}
 selected='\n'.join(regions.values())
 fields='\n'.join(line for line in text.splitlines() if any(name in line for name in ['private final Object replayImportProgressLock','private String pendingReplayImportProgress','private boolean replayImportProgressQueued']))
 program='''package org.openbw.androidtest;import java.util.*;public class ReplayImportUi128Test{
 String page="replays",modal="",replayNotice="";int cancelled,refreshes;Deque<Runnable> tasks=new ArrayDeque<>();
 void enqueue(Runnable task){tasks.add(task);}void cancelGesture(){cancelled++;}void refreshReplays(){refreshes++;replayNotice="";}void drain(){while(!tasks.isEmpty())tasks.remove().run();}
 FIELDS
 METHODS
 static int checks;static void check(boolean b,String why){checks++;if(!b)throw new AssertionError(why);}
 public static void main(String[] args){ReplayImportUi128Test ui=new ReplayImportUi128Test();
 for(int i=0;i<10000;i++)ui.replayImportProgress("Reading "+i);check(ui.tasks.size()==1,"Progress flooded renderer queue");check(ui.modal.isEmpty(),"Background callback mutated UI");ui.drain();check(ui.modal.equals("replay-notice")&&ui.replayNotice.equals("Reading 9999"),"Latest progress was not shown");check(ui.cancelled==1,"Initial notice did not cancel gesture once");
 ui.replayImportProgress("Checking replays");ui.drain();check(ui.replayNotice.equals("Checking replays")&&ui.cancelled==1,"Progress reopened notice");ui.modal="";ui.replayImportProgress("Importing replays");ui.drain();check(ui.modal.isEmpty(),"Dismissed progress reopened");
 ui.replayImported("3 replays imported.");ui.drain();check(ui.refreshes==1&&ui.replayNotice.equals("3 replays imported.")&&ui.modal.equals("replay-notice"),"Completion did not refresh and show summary");ui.modal="";ui.replayImportProgress("New import");ui.drain();check(ui.modal.equals("replay-notice")&&ui.replayNotice.equals("New import"),"New import never showed progress");
 ui=new ReplayImportUi128Test();ui.replayImportProgress("Before completion");ui.replayImported("Finished");ui.drain();check(ui.replayNotice.equals("Finished"),"Queued progress overwrote completion");
 ui=new ReplayImportUi128Test();ui.page="main";ui.replayImportProgress("Reading elsewhere");ui.drain();check(ui.page.equals("main")&&ui.modal.isEmpty(),"Progress stole navigation");ui.replayImported("Finished elsewhere");ui.drain();check(ui.page.equals("main")&&ui.modal.isEmpty()&&ui.refreshes==0,"Completion stole navigation");
 ui=new ReplayImportUi128Test();ui.modal="replay-delete";ui.replayImportProgress("Reading");ui.drain();check(ui.modal.equals("replay-delete"),"Progress replaced delete confirmation");ui.modal="";ui.replayImportProgress(null);ui.drain();check(ui.modal.equals("replay-notice")&&ui.replayNotice.equals("Importing replays..."),"Progress could not open after unrelated dialog closed");
 System.out.println("RESULT {\\"passed\\":true,\\"checks\\":"+checks+"}");}}
 '''.replace('FIELDS',fields).replace('METHODS',selected)
 tracked=[source,Path(__file__),ROOT/'tests/run_map_details92.py'];hashes={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest() for f in tracked}
 with tempfile.TemporaryDirectory(prefix='stardroid-replay-import-ui128-') as tmp:
  work=Path(tmp);java=work/'ReplayImportUi128Test.java';java.write_text(program)
  subprocess.run([str(a.java_home/'bin/javac'),'--release','8','-d',str(work),str(java)],check=True)
  result=subprocess.run([str(a.java_home/'bin/java'),'-cp',str(work),'org.openbw.androidtest.ReplayImportUi128Test'],text=True,capture_output=True,check=True);print(result.stdout)
 after={str(f.relative_to(ROOT)):hashlib.sha256(f.read_bytes()).hexdigest() for f in tracked}
 if after!=hashes:raise RuntimeError('Production source changed during replay UI test')
 regions['progressFields']=fields
 report=json.loads(result.stdout.strip().removeprefix('RESULT '));report.update(sourceSha256=hashes,testedRegionSha256={name:hashlib.sha256(code.encode()).hexdigest() for name,code in regions.items()},sourcesUnchangedDuringRun=True,physicalAndroidTested=False,limits=['Production progress/completion methods execute with a deterministic render queue; no Android Activity or document picker is simulated.'])
 a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
