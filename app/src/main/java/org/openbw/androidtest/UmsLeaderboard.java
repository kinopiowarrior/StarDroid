package org.openbw.androidtest;

import java.util.*;

/** Small, validated view of the native scenario leaderboard; values can exceed uint32. */
final class UmsLeaderboard {
  static final class Entry {
    final int player,color;final long value;
    Entry(int player,int color,long value){this.player=player;this.color=color;this.value=value;}
  }
  final int type,stringId;
  final long goal;
  final boolean retail;
  final List<Entry> entries;
  private UmsLeaderboard(int type,int stringId,long goal,List<Entry> entries,boolean retail) {
    this.type=type;this.stringId=stringId;this.goal=goal;this.entries=Collections.unmodifiableList(entries);this.retail=retail;
  }
  static UmsLeaderboard parse(String raw) {
    if(raw==null||raw.isEmpty()||raw.length()>4096)return null;
    String[] lines=raw.split("\n",-1),header=lines[0].split("\t",-1);
    boolean retail=header.length==4 && header[3].equals("retail");
    if((header.length!=3&&!retail)||lines.length>10||lines.length==10&&!lines[9].isEmpty())return null;
    try {
      int type=Integer.parseInt(header[0]);long id=unsigned(header[1],0xffffffffL),goal=unsigned(header[2],0xffffffffL);
      if(!(type>=17&&type<=21||type>=33&&type<=37||type==40)||(!retail&&id>Integer.MAX_VALUE))return null;
      List<Entry> entries=new ArrayList<Entry>();boolean[] players=new boolean[8];
      for(int i=1;i<lines.length&&entries.size()<8;i++) {
        String[] row=lines[i].split("\t",-1);if(row.length!=3)continue;
        try {
          int player=Integer.parseInt(row[0]),color=Integer.parseInt(row[1]);long value=unsigned(row[2],0x1fffffffeL);
          if(player<0||player>=8||color<0||color>=12||players[player])continue;
          entries.add(new Entry(player,color,value));players[player]=true;
        }catch(NumberFormatException ignored){}
      }
      return new UmsLeaderboard(type,(int)id,goal,entries,retail);
    }catch(NumberFormatException invalid){return null;}
  }
  private static long unsigned(String value,long max) {
    if(value.isEmpty()||value.charAt(0)=='-'||value.charAt(0)=='+')throw new NumberFormatException();
    long n=Long.parseLong(value);if(n<0||n>max)throw new NumberFormatException();return n;
  }
  boolean countsDown() {
    return type >= 33 && type <= 37 || retail && type == 40;
  }
  long displayValue(Entry entry) {
    return countsDown() && !retail ? Math.max(0, goal - entry.value) : entry.value;
  }
  String fallbackTitle() {
    switch(type){case 17:case 18:case 33:case 34:return "Units";case 19:case 35:case 40:return "Resources";case 20:case 36:return "Kills";default:return "Score";}
  }
}
