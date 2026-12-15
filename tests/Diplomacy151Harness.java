package org.openbw.androidtest;
public final class Diplomacy151Harness {
  static void ok(boolean condition,String message){if(!condition)throw new AssertionError(message);}
  public static void main(String[] args) {
    String state="0\t0\t1\t1\t0\n1\t1\t0\t0\tGuest\n3\t5\t1\t1\tComputer\n";
    Diplomacy151 d=Diplomacy151.read(state);ok(d!=null&&d.active==10,"sparse roster");
    d.toggleAlly(1);d.toggleVision(3);d.toggleVictory();
    ok(d.allies==3&&d.vision==9&&d.alliedVictory,"independent draft");
    ok(d.changed==(2|2048|65536),"changed-field mask");
    d.toggleAlly(0);d.toggleVision(7);ok(d.changed==(2|2048|65536),"self and missing slot blocked");
    Diplomacy151 live=Diplomacy151.read("0\t0\t9\t3\t0\n1\t1\t2\t0\tGuest\n");
    d.refreshRoster(live);ok(d.active==2&&d.names[3]==null,"departed player removed");
    ok(d.allies==11&&d.vision==11&&d.alliedVictory,"preserve edits and apply live trigger changes");
    Diplomacy151 locked=Diplomacy151.read(state.replace("0\t0\t1", "0\t1\t1"));
    locked.toggleAlly(1);locked.toggleVision(3);locked.toggleVictory();ok(locked.changed==0,"teams locked");
    Diplomacy151 ffa=Diplomacy151.read(state.replace("0\t0\t1", "0\t2\t1"));
    ffa.toggleAlly(1);ok(ffa.changed==0,"FFA locked");
    ok(Diplomacy151.read("")==null&&Diplomacy151.read("0\t0\t512\t1\t0")==null,"bad snapshot rejected");
    ok(Diplomacy151.read(state+"1\t0\t0\t0\tDuplicate\n")==null,"duplicate rejected");
    System.out.println("Diplomacy draft: 10 checks passed");
  }
}
