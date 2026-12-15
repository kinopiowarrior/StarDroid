package org.openbw.androidtest;
import java.util.*;

public final class UmsUnitNames92Test {
  static int checks;
  static void check(boolean value,String why){++checks;if(!value)throw new AssertionError(why);}
  public static void main(String[] args)throws Exception {
    String[] custom=new String[228];
    for(int id=0;id<228;id++)custom[id]="\u0003Custom "+id+" Élite 第三隊";
    HudNames90 hud=new HudNames90();hud.scenarioText=UmsText90Test.make(custom).strings;
    for(int id=0;id<228;id++) {
      hud.names[id]="Default "+id;NativeBridge.indices[id]=id+1;
      check(hud.unitName(id,"fallback").equals(custom[id]),"Selected/cargo custom name failed for type "+id);
      check(hud.commandUnitLabel(new String[]{"m","Default "+id,"1",Integer.toString(id)}).equals(custom[id]),"Production command custom name failed for type "+id);
    }
    // Passing over all entries twice also exercises eviction in the 64-entry string cache.
    for(int id=227;id>=0;id--)check(hud.unitName(id,"fallback").equals(custom[id]),"Name cache lost type "+id);
    for(int id=0;id<228;id++) {
      NativeBridge.indices[id]=0;check(hud.unitName(id,"fallback").equals("Default "+id),"Default name fallback failed for type "+id);
      NativeBridge.indices[id]=9999;check(hud.unitName(id,"fallback").equals("Default "+id),"Invalid-index fallback failed for type "+id);
    }
    for(int id:new int[]{176,177,178,188,194,195,196,197,198,199,215,216,217,218,219,220,221,222,223,224,225,226,227}) {
      NativeBridge.indices[id]=id+1;check(hud.unitName(id,"Resource").equals(custom[id]),"Resource/beacon/flag/crystal fallback replaced custom name");
    }
    check(hud.unitName(-1,"Unknown").equals("Unknown")&&hud.unitName(228,"Unknown").equals("Unknown"),"Type bounds changed");
    System.out.println("PASS "+checks+" all228 production Java HUD-name/command-label checks; includes beacons, crystals, flags, resources, Unicode/color and cache eviction");
  }
}
