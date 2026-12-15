package org.openbw.androidtest;

public final class ReplayPacing100Test {
  static int checks;
  static void check(boolean okay,String why){checks++;if(!okay)throw new AssertionError(why);}
  static class Engine implements GamePacing97.Engine {
    int frames,index=-1;boolean authored;
    public int frameMs(int value){index=value;return authored?(frames==0?84:21):0;}
    public void step(){frames++;}
  }
  public static void main(String[] args){
    int[] expected={167,111,83,67,56,48,42};
    for(int speed=0;speed<7;speed++)for(int multiplier:new int[]{1,2,4,8,16}){
      double rate=ReplayPacing100.rate(speed,multiplier);
      check(rate==(speed==0?1.0/multiplier:multiplier),"Replay rate direction differs");
      check(ReplayPacing100.baseInterval(speed)==expected[speed],"Replay speed interval differs");
      double duration=expected[speed]/rate;
      Engine e=new Engine();double remaining=GamePacing97.advance(duration*3+0.01,ReplayPacing100.baseInterval(speed),rate,e);
      check(e.frames==3&&e.index==speed&&Math.abs(remaining-0.01)<1e-8,"Replay scheduler lost speed index, multiplier or time");
    }
    for(int multiplier:new int[]{1,2,4,8}){
      check(ReplayPacing100.label(6,multiplier).equals(multiplier+"x"),"Existing replay rate label changed");
      Engine e=new Engine();e.authored=true;
      double remaining=GamePacing97.advance(126.0/multiplier,42,ReplayPacing100.rate(6,multiplier),e);
      check(e.frames==3&&remaining==0,"Replay multiplier ignored an authored mid-draw interval change");
    }
    check(ReplayPacing100.label(0,1).equals("0.25x"),"Slow playback label is not concise");
    Engine e=new Engine();double remaining=GamePacing97.advance(10000,42,16,e);
    check(e.frames==32&&remaining>0,"Replay control bypassed bounded frame batch");
    for(int[] bad:new int[][]{{-1,1},{7,1},{6,0},{6,3},{6,32}}){
      boolean failed=false;try{ReplayPacing100.rate(bad[0],bad[1]);}catch(IllegalArgumentException expectedError){failed=true;}
      check(failed,"Invalid native replay metadata was admitted");
    }
    System.out.println("PASS ReplayPacing100Test "+checks+" checks: full speed ladder, retained 1x/2x/4x/8x panel, authored frame intervals and bounded scheduling");
  }
}
