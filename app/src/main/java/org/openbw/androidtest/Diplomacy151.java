package org.openbw.androidtest;

/** Editable local draft. Only changed fields are committed, so a map trigger
 * that runs while this non-pausing dialog is open keeps its untouched settings. */
final class Diplomacy151 {
  static final int[] COLORS = {0xfff40404,0xff0c48cc,0xff2cb494,0xff88409c,
      0xfff88c14,0xff703014,0xffcce0d0,0xfffcfc38,0xff088008,0xfffcfc7c,0xffecc4b0,0xff4068d4};
  final int local, lock;
  final String[] names = new String[8];
  final int[] colors = new int[8], incomingAlliance = new int[8];
  int active, allies, vision, changed;
  boolean alliedVictory;
  private Diplomacy151(int local,int lock,int allies,int vision,boolean victory) {
    this.local=local;this.lock=lock;this.allies=allies;this.vision=vision;alliedVictory=victory;
  }
  static Diplomacy151 read(String text) {
    if(text==null||text.isEmpty())return null;
    try {
      String[] rows=text.split("\n");String[] head=rows[0].split("\t");
      if(head.length!=5)return null;
      int local=Integer.parseInt(head[0]),lock=Integer.parseInt(head[1]);
      int allies=Integer.parseInt(head[2]),vision=Integer.parseInt(head[3]),victory=Integer.parseInt(head[4]);
      if(local<0||local>7||lock<0||lock>2||allies<0||allies>255||vision<0||vision>255||victory<0||victory>1)return null;
      Diplomacy151 result=new Diplomacy151(local,lock,allies,vision,victory!=0);
      for(int i=1;i<rows.length;++i) {
        String[] fields=rows[i].split("\t",5);if(fields.length!=5)return null;
        int slot=Integer.parseInt(fields[0]),color=Integer.parseInt(fields[1]),incoming=Integer.parseInt(fields[2]);
        if(slot<0||slot>7||slot==local||(result.active&(1<<slot))!=0||incoming<0||incoming>2)return null;
        result.active|=1<<slot;result.names[slot]=fields[4];
        result.colors[slot]=COLORS[Math.max(0,Math.min(COLORS.length-1,color))];
        result.incomingAlliance[slot]=incoming;
      }
      return result;
    }catch(NumberFormatException ignored){return null;}
  }
  boolean editable(int slot) {return lock==0&&slot>=0&&slot<8&&slot!=local&&(active&(1<<slot))!=0;}
  void toggleAlly(int slot) {if(editable(slot)){allies^=1<<slot;changed|=1<<slot;}}
  void toggleVision(int slot) {if(editable(slot)){vision^=1<<slot;changed|=1<<(slot+8);}}
  void toggleVictory(){if(lock==0){alliedVictory=!alliedVictory;changed|=0x10000;}}
  void refreshRoster(Diplomacy151 live) {
    if(live==null||live.local!=local)return;
    active=live.active;
    System.arraycopy(live.names,0,names,0,8);System.arraycopy(live.colors,0,colors,0,8);
    System.arraycopy(live.incomingAlliance,0,incomingAlliance,0,8);
    // Reflect current trigger/peer state unless this field has an unapplied edit.
    allies=(allies&changed)|(live.allies&~changed);
    int visionChanges=(changed>>8)&255;
    vision=(vision&visionChanges)|(live.vision&~visionChanges);
    if((changed&0x10000)==0)alliedVictory=live.alliedVictory;
  }
}
