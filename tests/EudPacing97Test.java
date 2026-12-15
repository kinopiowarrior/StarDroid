package org.openbw.androidtest;

/** Executes production solo scheduling and room lockstep across authored speed changes. */
public final class EudPacing97Test {
  static int checks;
  static void check(boolean ok,String why){checks++;if(!ok)throw new AssertionError(why);}
  static class Solo implements GamePacing97.Engine {
    int frames,index=-1;java.util.function.IntUnaryOperator schedule=n->0;
    public int frameMs(int i){index=i;return schedule.applyAsInt(frames);}
    public void step(){frames++;}
  }
  static void solo() {
    Solo e=new Solo();e.schedule=n->n==0?42:n<3?21:84;
    double left=GamePacing97.advance(142,42,1,e);
    check(e.frames==3&&left==58,"Mid-draw speed change used a stale interval or charged the new cost for the old frame");
    left=GamePacing97.advance(left+26,42,1,e);
    check(e.frames==4&&left==0,"Slow frame lost accumulated time");
    for(int i=0;i<7;i++) {
      e=new Solo();left=GamePacing97.advance(MatchSetup.FRAME_MS[i]*3+0.5,MatchSetup.FRAME_MS[i],1,e);
      check(e.index==i&&e.frames==3&&left==0.5,"Unmodified speed changed at index "+i);
    }
    e=new Solo();e.schedule=n->21;left=GamePacing97.advance(42,42,2,e);
    check(e.frames==4&&left==0,"Replay multiplier ignored authored interval");
    e=new Solo();e.schedule=n->21;left=GamePacing97.advance(21,21,1,e);
    check(e.index==6&&e.frames==2&&left==0,"Extra fastest multiplier ignored authored interval");
    e=new Solo();e.schedule=n->1;left=GamePacing97.advance(1000,42,1,e);
    check(e.frames==32&&left==968,"Fast table write exceeded per-draw bound");
    e=new Solo();e.schedule=n->Integer.MAX_VALUE;left=GamePacing97.advance(5000,42,1,e);
    check(e.frames==0&&left==5000,"Large table interval overflowed");
  }
  static void room()throws Exception {
    RoomMatchTest.Network net=new RoomMatchTest.Network(3,null,null);net.delay=false;
    for(RoomMatchTest.Engine e:net.engines)e.pacing=i->e.frame<40?21:e.frame<80?84:0;
    net.lobby();net.start();
    net.runFrames(20);check(net.games[0].frameMs()==21,"Room ignored faster EUD interval");
    net.until(()->net.engines[0].frame>=44,1000,"slower speed transition");
    check(net.games[0].frameMs()==84,"Room ignored slower EUD interval");
    net.pause[2]=true;for(int i=0;i<40;i++)net.step();
    int frame=net.engines[0].frame;for(int i=0;i<40;i++)net.step();
    check(net.engines[0].frame==frame,"Authored speed bypassed pause");
    final byte[][] saved={null};net.games[0].save(bytes->saved[0]=bytes);
    net.until(()->saved[0]!=null,1000,"paced paused save barrier");
    net.pause[2]=false;net.runFrames(100);net.compare();
    check(net.games[0].frameMs()==42,"Restoring stock table did not restore lobby speed");
    RoomMatchTest.Network restored=new RoomMatchTest.Network(3,saved[0],net.games[0].setup.copy());restored.delay=false;
    for(RoomMatchTest.Engine e:restored.engines)e.pacing=i->e.frame<40?21:e.frame<80?84:0;
    restored.lobby();restored.start();restored.runFrames(100);
    for(int n:restored.engines[0].trace.keySet())if(net.engines[0].trace.containsKey(n))
      check(restored.engines[0].trace.get(n).equals(net.engines[0].trace.get(n)),"Paced save continuation differs at "+n);
    for(RoomMatchTest.Engine e:restored.engines)e.pacing=i->Integer.MAX_VALUE;
    int[] before=new int[3];for(int i=0;i<3;i++)before[i]=restored.engines[i].frame;
    for(int i=0;i<50;i++)restored.step();
    for(int i=0;i<3;i++)check(restored.engines[i].frame==before[i],"Large room interval overflowed");
    for(RoomMatchTest.Engine e:restored.engines)e.pacing=i->1;
    for(int k=0;k<40;k++) {
      for(int i=0;i<3;i++)before[i]=restored.engines[i].frame;restored.step();
      for(int i=0;i<3;i++)check(restored.engines[i].frame-before[i]<=8,"Fast room interval bypassed step cap");
    }
    restored.compare();
  }
  public static void main(String[] args)throws Exception {
    solo();room();System.out.println("PASS EudPacing97Test "+checks+" checks: dynamic solo/replay timing, lockstep, pause, save/restore and bounded extremes");
  }
}
