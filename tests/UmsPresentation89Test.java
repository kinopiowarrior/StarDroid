package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.*;
import java.util.*;
import org.json.*;

/** Real CHK presentation/parser code; graphics and sound alone are stubbed. */
public final class UmsPresentation89Test {
  static int checks;
  static void check(boolean value,String message){checks++;if(!value)throw new AssertionError(message);}
  static void word(byte[] b,int p,long n){b[p]=(byte)n;b[p+1]=(byte)(n>>8);}
  static void dword(byte[] b,int p,long n){word(b,p,n);word(b,p+2,n>>16);}
  static byte[] join(byte[]... parts)throws Exception {
    ByteArrayOutputStream out=new ByteArrayOutputStream();for(byte[] part:parts)out.write(part);return out.toByteArray();
  }
  static byte[] section(String tag,byte[] body)throws Exception {
    byte[] header=new byte[8];System.arraycopy(tag.getBytes("US-ASCII"),0,header,0,4);dword(header,4,body.length);return join(header,body);
  }
  static byte[] table(String value,boolean wide,int count,Charset charset)throws Exception {
    byte[] text=value.getBytes(charset);int word=wide?4:2,header=(count+1)*word;
    byte[] b=new byte[header+text.length+1];if(wide)dword(b,0,count);else word(b,0,count);
    if(wide)dword(b,count*word,header);else word(b,count*word,header);
    System.arraycopy(text,0,b,header,text.length);return b;
  }
  static byte[] briefing(int owner,int type,int text,boolean disabled) {
    byte[] b=new byte[2400];b[15]=13;if(owner>=0)b[2372+owner]=1;
    b[320+26]=(byte)type;dword(b,320+4,text);dword(b,320+12,4200);b[320+28]=(byte)(disabled?2:0);return b;
  }
  static NativeCampaign campaign(byte[]... sections)throws Exception {return new NativeCampaign(join(sections),6);}

  public static void main(String[] args)throws Exception {
    Charset cp=Charset.forName("windows-1252");
    byte[] classic=section("STR ",table("\u0003Misión\nObjetivo",false,1,cp));
    NativeCampaign plain=campaign(classic);
    check(plain.text(1).equals("\u0003Misión\nObjetivo"),"legacy localized text and original color controls preserved");
    check(plain.text(0).isEmpty()&&plain.text(-1).isEmpty()&&plain.text(2).isEmpty(),"string ID bounds");
    byte[] version=section("VER ",new byte[]{(byte)206,0});
    byte[] wide=section("STRx",table("\u0004Defensa — 第三波",true,70000,StandardCharsets.UTF_8));
    NativeCampaign extended=campaign(version,classic,wide);
    check(extended.text(70000).equals("\u0004Defensa — 第三波"),"STRx IDs above 65535 and UTF-8 text");
    check(campaign(section("STRx",table("extended",true,1,cp))).text(1).equals("extended"),"STRx-only maps");
    check(campaign(classic,wide).text(1).equals(plain.text(1)),"legacy version keeps legacy table when both exist");
    byte[] invalid=table("x",true,1,cp);dword(invalid,4,0xffffffffL);
    check(campaign(section("STRx",invalid)).text(1).isEmpty(),"unsigned invalid string offset rejected");
    invalid=table("safe",true,1,cp);dword(invalid,0,0xffffffffL);
    check(campaign(section("STRx",invalid)).text(1).equals("safe"),"declared huge table count does not allocate per-entry objects");
    char[] longText=new char[70000];Arrays.fill(longText,'x');
    check(campaign(section("STRx",table(new String(longText),true,1,cp))).text(1).length()==65536,"individual presentation text has bounded decoding");

    byte[] force=new byte[20];force[6]=2;
    NativeCampaign multi=campaign(classic,section("FORC",force),section("MBRF",briefing(6,3,1,false)),
        section("MBRF",join(briefing(20,4,1,false),briefing(17,3,1,false),briefing(5,3,1,false),briefing(-1,3,1,false),briefing(6,3,1,true))));
    check(multi.actions.size()==3,"multiple MBRF sections append; direct, force and all-player ownership respected");
    check(multi.actions.get(0).type==3&&multi.actions.get(1).type==4&&multi.actions.get(2).type==3,"briefing section action order retained");
    check(multi.objectives.isEmpty(),"briefing objectives wait for the authored action");
    multi.replay();multi.tick(0);
    check(multi.objectives.equals(plain.text(1)),"player's scripted objectives displayed during playback");
    byte[] trailer=new byte[8];System.arraycopy("uBeR".getBytes("US-ASCII"),0,trailer,0,4);dword(trailer,4,0x7fffffffL);
    check(campaign(classic,trailer).text(1).equals(plain.text(1)),"bounded protected-map trailing marker accepted");
    byte[] cycle=new byte[8];System.arraycopy("SEEK".getBytes("US-ASCII"),0,cycle,0,4);dword(cycle,4,-8);
    check(campaign(classic,cycle).text(1).equals(plain.text(1)),"cyclic protected section seek terminates");
    try{campaign(section("MBRF",new byte[2399]));throw new AssertionError("truncated briefing accepted");}catch(IllegalArgumentException expected){checks++;}
    try{new NativeCampaign(classic,12);throw new AssertionError("invalid player accepted");}catch(IllegalArgumentException expected){checks++;}
    check(campaign(classic,section("MBRF",briefing(18,3,1,false))).actions.isEmpty(),"missing force data does not assign a player to Force 1");

    NativeCampaign movie=campaign(classic);NativeBridge.frame=100;NativeBridge.events="29\t0\t0\t4200\t16";movie.poll();
    check(movie.talking==0&&movie.portraits[0]==16&&movie.portraitSpeaking,"Talking Portrait event uses existing portrait presentation");
    NativeBridge.frame=199;movie.poll();check(movie.talking==0,"portrait remains visible until requested simulation duration");
    JSONObject saved=movie.save();NativeCampaign resumed=campaign(classic);resumed.restore(saved);
    check(resumed.portraitSpeaking&&resumed.portraits[0]==16&&resumed.messageUntil==200,"Talking Portrait state survives saves");
    NativeBridge.audio=true;NativeBridge.frame=200;resumed.poll();
    check(resumed.talking==-1&&!resumed.portraitSpeaking,"portrait expires exactly on its timer even with unrelated audio");NativeBridge.audio=false;
    NativeBridge.events="garbage\t0\t0\t0\t0\n29\t0\t0\t4294967295\t16";movie.poll();
    check(movie.talking==0&&movie.messageUntil>NativeBridge.frame,"malformed events ignored and unsigned durations bounded");
    NativeBridge.events="9\t1\t0\t6500\t0";NativeBridge.status="1\t0";movie.poll();
    check(movie.message.equals(plain.text(1))&&movie.objectives.equals(plain.text(1)),"trigger text and objective IDs use same map table");
    movie.enterMission();check(movie.message.isEmpty()&&movie.messages.isEmpty()&&movie.talking==-1&&!movie.portraitSpeaking,"entering mission clears briefing portrait and text");
    NativeBridge.events="7\t1\t1\t1000\t16\n7\t1\t2\t1000\t17";movie.poll();
    check(movie.pendingSpeech.size()==1&&NativeBridge.lastSound==1,"trigger transmissions still queue behind active speech");
    NativeBridge.audio=false;movie.poll();check(movie.pendingSpeech.isEmpty()&&NativeBridge.lastSound==2&&movie.portraits[0]==17,"queued speech starts in order");NativeBridge.audio=false;
    movie.next="next.scx";movie.enterReplay();
    check(movie.objectives.isEmpty()&&movie.next.isEmpty()&&movie.messages.isEmpty()&&movie.pendingSpeech.isEmpty()&&movie.talking==-1,"replay seek/view changes clear previous objectives and transient dialogue");

    for(int type:new int[]{17,18,19,20,21,33,34,35,36,37,40}) {
      UmsLeaderboard board=UmsLeaderboard.parse(type+"\t70000\t4294967295\n6\t11\t8589934590\n1\t0\t0\n");
      check(board!=null&&board.stringId==70000&&board.goal==0xffffffffL&&board.entries.size()==2&&board.entries.get(0).value==8589934590L,"leaderboard action "+type+" preserves unsigned values and native rank order");
    }
    for(int kills:new int[]{0,1,4,5}){
      UmsLeaderboard h=UmsLeaderboard.parse("36\t1\t4\n0\t0\t"+kills);
      check(h.countsDown() && h.displayValue(h.entries.get(0))==Math.max(0,4-kills),"Remaining hives after "+kills+" kills");
    }
    check(UmsLeaderboard.parse("")==null&&UmsLeaderboard.parse(null)==null,"hidden board is absent");
    for(String bad:new String[]{"99\t0\t0","17\t-1\t0","17\t0\t4294967296","17\t0","abc\t0\t0","17\t2147483648\t0"})
      check(UmsLeaderboard.parse(bad)==null,"malformed leaderboard header rejected: "+bad);
    UmsLeaderboard filtered=UmsLeaderboard.parse("19\t0\t0\n0\t0\t1\n0\t0\t8\n8\t0\t2\n1\t12\t3\n2\t2\t-1\n3\t3\t8589934591\n4\t4\t4");
    check(filtered.entries.size()==2&&filtered.entries.get(1).player==4,"duplicate/out-of-range/malformed leaderboard rows excluded");
    StringBuilder tooMany=new StringBuilder("17\t0\t0");for(int i=0;i<9;i++)tooMany.append("\n0\t0\t0");
    check(UmsLeaderboard.parse(tooMany.toString())==null,"leaderboard row count bounded");
    check(UmsLeaderboard.parse(new String(longText))==null,"leaderboard total payload bounded");
    check(MatchOutcome.label(3).equals("Draw")&&MatchOutcome.message(3).equals("The game ended in a draw.")&&MatchOutcome.sound(3).isEmpty()&&MatchOutcome.music(3).equals("title"),"Draw never claims defeat or plays defeat cues");
    check(MatchOutcome.label(1).equals("Victory")&&MatchOutcome.sound(1).equals("youwin")&&MatchOutcome.label(2).equals("Defeat")&&MatchOutcome.sound(2).equals("youlose"),"existing victory and defeat presentation preserved");
    System.out.println("PASS "+checks+" UMS presentation checks (STR/STRx, protected sections, briefing ownership, portraits, leaderboard bounds, Draw)");
  }
}

final class NativeArt {static String normal(String s){return s.replace('\\','/').toLowerCase(Locale.ROOT);}}
final class NativeBridge {
  static int frame,lastSound;static String events="",status="0\t0";static boolean audio;
  static int seekTarget,replayLength=1000;static boolean seeking;static byte[] replayChk;
  static boolean replayPaused100;static int replayRate100=1;
  static int value(int query,int arg){return query==46?(replayPaused100?1:0):query==48?replayRate100:query==8?frame:query==26?replayLength:query==28?(seeking?1:0):-1;}
  static String text(int query){if(query==5){String result=events;events="";return result;}return status;}
  static boolean playing(int channel){return audio;}
  static int campaignSound(int id){lastSound=id;audio=true;return 1000;}
  static void campaignEffect(int id){}
  static void sound(byte[] bytes,int channel,boolean loop){audio=false;}
  static void seekSound(int channel,int position){}
  static byte[] archiveText(String path){return null;}
  static void replayOpen(byte[] bytes){replayPaused100=false;replayRate100=1;frame=0;seeking=false;events="";}
  static byte[] replayScenario(byte[] bytes){return replayChk;}
  static void replaySeek(int target){seekTarget=target;seeking=target!=frame;events="";}
  static void frame(Object bitmap,int steps,double clock){}
}
