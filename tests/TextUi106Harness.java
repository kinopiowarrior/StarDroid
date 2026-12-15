package org.openbw.androidtest;

import android.graphics.*;
import java.nio.file.*;
import java.nio.charset.*;
import java.util.*;
import javax.imageio.ImageIO;
import org.json.*;

/** Actual text decoding and extracted production presentation methods. */
public final class TextUi106Harness {
  static int checks;
  static void need(boolean value,String why){++checks;if(!value)throw new AssertionError(why);}
  static final class Hud {NativeArt.Font small;}
  NativeCampaign campaign;NativeGlue glue;Hud hud=new Hud();
  int logicalWidth=640,descriptionPercent=100,lastBriefRevision=-1;
  double clock=1000,transmissionStart,transmissionLength,briefDrawTime,briefManualUntil;
  float briefManual=-1,briefScroll;
  /* PRODUCTION_RUNTIME_DRAW */
  /* PRODUCTION_BRIEFING_DRAW */
  /* PRODUCTION_AUTHORED_NAMES */
  static int painted(Bitmap image){int result=0;for(int y=0;y<image.getHeight();++y)for(int x=0;x<image.getWidth();++x)if((image.getPixel(x,y)>>>24)!=0)++result;return result;}
  static void save(Bitmap image,Path path)throws Exception{ImageIO.write(image.image,"png",path.toFile());}
  Bitmap runtime(){Bitmap image=Bitmap.createBitmap(logicalWidth,480,Bitmap.Config.ARGB_8888);drawRuntime(new Canvas(image));return image;}
  Bitmap briefing(){Bitmap image=Bitmap.createBitmap(640,480,Bitmap.Config.ARGB_8888);drawBriefingText(new Canvas(image));return image;}
  static String wire(String[] rows){StringBuilder result=new StringBuilder("EUD96");for(String row:rows){result.append('\n');for(byte b:row.getBytes(StandardCharsets.UTF_8))result.append(String.format(Locale.ROOT,"%02x",b&255));}return result.toString();}
  static void routing()throws Exception{
    byte[] chk=ScenarioText106Test.scenario(205,ScenarioText106Test.named(false,"authored"));NativeCampaign c=new NativeCampaign(chk,0);
    NativeBridge.runtime=false;NativeBridge.audio=false;NativeBridge.sounds.clear();NativeBridge.status="0\t0";
    int text=0xffff0001,sound=0xffff0002;String ti=Integer.toUnsignedString(text),wi=Integer.toUnsignedString(sound);
    NativeBridge.events="9\t"+ti+"\t0\t0\t0\n12\t"+ti+"\t0\t0\t0\n";c.poll();
    need(c.message.equals("authored")&&c.objectives.equals("authored"),"Unsigned classic event was dropped");
    NativeBridge.events="7\t"+ti+"\t"+wi+"\t2000\t0\n";c.poll();need(c.missionVoice==sound&&c.missionText==text&&NativeBridge.sounds.get(0)==sound,"Padded voice operands were changed or dropped");
    NativeBridge.events="7\t"+ti+"\t"+wi+"\t2000\t0\n";c.poll();need(c.pendingSpeech.size()==1,"Padded voice did not queue behind active speech");
    JSONObject saved=c.save();need(saved.getInt("voice")==sound&&saved.getInt("voiceText")==text,"Save normalized raw action IDs");
    NativeCampaign restored=new NativeCampaign(chk,0);int before=NativeBridge.sounds.size();restored.restore(saved);need(NativeBridge.sounds.size()==before+1&&NativeBridge.sounds.get(before)==sound,"Restore skipped padded voice");
    NativeBridge.audio=false;NativeBridge.events="";restored.poll();need(restored.pendingSpeech.isEmpty()&&NativeBridge.sounds.size()==before+2,"Queued padded voice was not resumed");
    NativeBridge.audio=false;NativeBridge.events="9\t4294967296\t0\t0\t0\n9\t-1\t0\t0\t0\n";restored.enterMission();restored.poll();need(restored.message.isEmpty(),"Malformed event operand escaped unsigned32 bound");
    NativeBridge.events="";NativeBridge.audio=false;
  }
  public static void main(String[] args)throws Exception{
    NativeBridge.root=Paths.get(args[0]);Path out=Paths.get(args[1]);PortText.load(Files.newInputStream(Paths.get(args[2])));PortText.select("en");
    byte[] original=Files.readAllBytes(Paths.get(args[3]));boolean baseline=args[4].equals("baseline");
    if(!baseline){ScenarioText106Test.synthetic();ScenarioText106Test.original(Paths.get(args[3]));routing();}
    NativeArt art=new NativeArt();TextUi106Harness h=new TextUi106Harness();NativeArt.PCX tint=art.pcx("game/tfontgam.pcx",false,-1);int[] palette=tint.palette.clone();byte[] wpe=art.read("tileset/badlands.wpe");for(int i=0;i<256;++i)palette[i]=Color.rgb(wpe[i*4]&255,wpe[i*4+1]&255,wpe[i*4+2]&255);
    h.hud.small=art.font("10",tint,palette,0);need(!h.hud.small.fallback,"Original game font was not used");
    for(String race:new String[]{"z","t","p"}){
      h.glue=new NativeGlue(art,"glurdy"+race,"palr"+race,false);h.glue.elapsed=1000;need(!h.glue.dialogue.fallback&&!h.glue.small.fallback,"Original briefing fonts were not used");
      h.clock=1000;h.campaign=new NativeCampaign(original,0);h.campaign.replay();h.campaign.tick(0);h.lastBriefRevision=-1;
      Bitmap image=h.briefing();int pixels=painted(image);need(baseline?pixels==0:pixels>100,"Original briefing visibility did not match baseline/candidate");
      save(image,out.resolve((baseline?"baseline":"fixed")+"-briefing-"+race+".png"));
      if(!baseline){
        Bitmap late=image;for(int t=0;t<4800;t+=100){h.campaign.tick(100);h.clock+=100;late=h.briefing();}
        need(h.campaign.message.contains("IntotheMap ID"),"Original briefing expired before final credit");NativeArt.Widget box=h.glue.layout.get(65526);List<String> lines=h.glue.dialogue.lines(h.campaign.message,box.w);int last=lines.size()-1;
        need(lines.get(last).contains("DarkGalaxy"),"Wrong last authored briefing line");Bitmap expected=Bitmap.createBitmap(640,480,Bitmap.Config.ARGB_8888);Canvas lastCanvas=new Canvas(expected);lastCanvas.translate(h.glue.shift(box),0);lastCanvas.clipRect(box.rect());h.glue.dialogue.draw(lastCanvas,lines.get(last),box.x,box.y-h.briefScroll+last*19,box.w,0,2,19);
        need(painted(expected)>50,"Automatic briefing scroll did not expose final credit before expiry");for(int y=0;y<480;++y)for(int x=0;x<640;++x)if((expected.getPixel(x,y)>>>24)!=0)need(expected.getPixel(x,y)==late.getPixel(x,y),"Final authored briefing glyph differs from visible pixels");
        save(late,out.resolve("fixed-briefing-"+race+"-4800ms.png"));
      }
      h.glue.close();
    }
    if(baseline){System.out.println("PASS baseline reproduces empty original briefing with actual font/layout");return;}
    TextCharset106Test.run(h,original,out);
    byte[] zombie=args[5].equals("-")?null:Files.readAllBytes(Paths.get(args[5]));
    if(zombie!=null){GameLanguage.selectMapText("ko");NativeCampaign z=new NativeCampaign(zombie,0,true);need(NativeArt.clean(z.text(0xffff2131)).contains("Korea Zombie Invasion"),"Original padded Korean Zombie title is missing");boolean padded=false;for(NativeCampaign.Action action:z.actions)if(action.text==0xffff210e)padded=true;need(padded,"Original padded briefing action was normalized or removed");GameLanguage.selectMapText("auto");}
    h.campaign=new NativeCampaign(original,0);h.campaign.enterMission();NativeBridge.runtime=true;
    String[] rows=new String[13];Arrays.fill(rows,"");rows[8]="\u0003Actual runtime text";rows[11]="\u0006Hint";rows[12]="Status";NativeBridge.wire=wire(rows);h.campaign.poll();
    need(h.campaign.message.contains("Actual runtime text")&&h.campaign.runtimeHint96.equals(rows[11])&&h.campaign.runtimeStatus96.equals(rows[12]),"Canonical13-row wire lost authored control/text");
    for(int width:new int[]{640,960})for(int scale:new int[]{100,125,150}){h.logicalWidth=width;h.descriptionPercent=scale;Bitmap image=h.runtime();need(painted(image)>100,"Runtime text not visible at UI scale");save(image,out.resolve("runtime-layout-"+width+"-"+scale+".png"));}
    for(String malformed:new String[]{"",wire(rows)+"\n","EUD96\n00","EUD96\ngg"})need(NativeCampaign.runtimeMessage96(malformed).isEmpty(),"Malformed runtime wire displayed text");
    int snapshotVisible=0,snapshotEmpty=0;
    for(int arg=6;arg<args.length;++arg){Path path=Paths.get(args[arg]);boolean korean=path.getFileName().toString().startsWith("zombie-");need(!korean||zombie!=null,"Korean snapshot has no unchanged source map");GameLanguage.selectMapText(korean?"ko":"auto");h.campaign=new NativeCampaign(korean?zombie:original,0,true);h.campaign.enterMission();NativeBridge.wire=new String(Files.readAllBytes(path),StandardCharsets.UTF_8);h.campaign.poll();h.logicalWidth=640;h.descriptionPercent=100;Bitmap image=h.runtime();int pixels=painted(image);boolean visible=!h.campaign.message.isEmpty()||!h.campaign.runtimeHint96.isEmpty();need(visible?pixels>0:pixels==0,"Actual native snapshot text/pixel mismatch: "+path.getFileName());if(visible)++snapshotVisible;else++snapshotEmpty;if(korean&&visible){boolean hangul=false;for(char c:h.campaign.message.toCharArray())if(c>=0xac00&&c<=0xd7a3)hangul=true;need(hangul,"Actual Korean runtime did not decode Hangul");}save(image,out.resolve("native-"+path.getFileName().toString().replace(".txt","")+".png"));System.out.println("SNAPSHOT "+path.getFileName()+" pixels="+pixels+" visible="+visible);}
    System.out.println("RESULT {\"passed\":true,\"parserChecks\":"+ScenarioText106Test.checks+",\"uiChecks\":"+checks+",\"charsetChecks\":"+TextCharset106Test.checks+",\"nativeVisibleSnapshots\":"+snapshotVisible+",\"nativeEmptySnapshots\":"+snapshotEmpty+"}");
  }
}
