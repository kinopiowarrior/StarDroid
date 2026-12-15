package org.openbw.androidtest;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/** Bounded, read-only observer snapshot. No Android or game-state side effects. */
final class ObserverStats159 {
  static final int MAX_WIRE = 262144, MAX_PRODUCTION = 8 * (228 + 44 + 61);
  static final class Player {
    final int slot, race, color, minerals, gas, supplyUsed, supplyAvailable, workers, army;
    final String name;
    Player(String[] f) {
      slot=number(f[1],0,7); race=number(f[2],0,2); color=number(f[3],0,255);
      minerals=number(f[4],0,Integer.MAX_VALUE);gas=number(f[5],0,Integer.MAX_VALUE);
      supplyUsed=number(f[6],0,Integer.MAX_VALUE);supplyAvailable=number(f[7],0,Integer.MAX_VALUE);
      workers=number(f[8],0,65535);army=number(f[9],0,65535);name=clean(f[10]);
    }
    String supply() {return half(supplyUsed)+"/"+half(supplyAvailable);}
  }
  static final class Production {
    final int owner, kind, id, remaining, total, queued, active, icon, labelIndex;
    Production(String[] f) {
      owner=number(f[1],0,7);kind=number(f[2],1,3);
      id=number(f[3],0,kind==1?227:kind==2?43:60);
      remaining=number(f[4],0,Integer.MAX_VALUE);total=number(f[5],0,Integer.MAX_VALUE);
      queued=number(f[6],0,65535);active=number(f[7],0,65535);
      icon=number(f[8],0,65535);labelIndex=number(f[9],0,65535);
      if(active==0&&(remaining!=0||total!=0)||active+queued==0)
        throw new IllegalArgumentException("Invalid production counts");
    }
    float progress() {return total<=0?0:Math.max(0,Math.min(1,1-remaining/(float)total));}
  }
  final int frame, view;
  final List<Player> players;
  final List<Production> production;
  private ObserverStats159(int frame,int view,List<Player> players,List<Production> production) {
    this.frame=frame;this.view=view;
    this.players=Collections.unmodifiableList(players);this.production=Collections.unmodifiableList(production);
  }
  static ObserverStats159 parse(String wire) {
    if(wire==null||wire.length()>MAX_WIRE)throw new IllegalArgumentException("Invalid observer snapshot");
    String[] lines=wire.split("\n",-1);
    if(lines.length<1||lines.length>MAX_PRODUCTION+10)throw new IllegalArgumentException("Invalid observer row count");
    String[] head=lines[0].split("\t",-1);
    if(head.length!=2)throw new IllegalArgumentException("Invalid observer header");
    int frame=number(head[0],0,Integer.MAX_VALUE),view=number(head[1],-1,7),mask=0;
    List<Player> players=new ArrayList<Player>(8);List<Production> production=new ArrayList<Production>();
    boolean[][] keys=new boolean[8][333];
    for(int i=1;i<lines.length;i++) {
      if(lines[i].isEmpty()&&i==lines.length-1)continue;
      String[] f=lines[i].split("\t",-1);
      if(f.length==11&&f[0].equals("R")) {
        Player player=new Player(f);
        if((mask&(1<<player.slot))!=0)throw new IllegalArgumentException("Duplicate observer player");
        mask|=1<<player.slot;players.add(player);
      }else if(f.length==10&&f[0].equals("P")) {
        Production item=new Production(f);int key=item.id+(item.kind==1?0:item.kind==2?228:272);
        if(keys[item.owner][key])throw new IllegalArgumentException("Duplicate observer production");
        keys[item.owner][key]=true;production.add(item);
      }else throw new IllegalArgumentException("Invalid observer row");
    }
    for(Production item:production)if((mask&(1<<item.owner))==0)
      throw new IllegalArgumentException("Production has no player");
    return new ObserverStats159(frame,view,players,production);
  }
  Player player(int slot) {for(Player player:players)if(player.slot==slot)return player;return null;}
  List<Production> production(int owner) {
    List<Production> result=new ArrayList<Production>();
    for(Production item:production)if(item.owner==owner)result.add(item);
    return result;
  }
  static String half(int value){return Integer.toString(value/2)+(value%2==0?"":".5");}
  private static int number(String text,int min,int max) {
    if(text.isEmpty()||text.length()>11)throw new IllegalArgumentException("Invalid observer number");
    int value=Integer.parseInt(text);if(value<min||value>max)throw new IllegalArgumentException("Observer number out of range");return value;
  }
  private static String clean(String text) {
    StringBuilder value=new StringBuilder(Math.min(128,text.length()));
    for(int i=0;i<text.length()&&value.length()<128;i++){char c=text.charAt(i);if(c>=32&&c!=127)value.append(c);}
    return value.toString();
  }
}
