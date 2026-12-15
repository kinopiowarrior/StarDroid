package org.openbw.androidtest;

import android.graphics.*;
import android.text.StaticLayout;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;
import org.json.*;

/** Real imported scripts; multilingual/corruption fixtures are explicitly synthetic. */
public final class CinematicSubtitles150Test {
  static int checks, rendered;
  static Bitmap filmFrame;
  static void ok(boolean b,String why){checks++;if(!b)throw new AssertionError(why);}
  static void eq(Object a,Object b,String why){ok(Objects.equals(a,b),why+": "+a+" != "+b);}
  static byte[] utf(String s){return s.getBytes(StandardCharsets.UTF_8);}
  static CinematicSubtitles150 parse(String s){return CinematicSubtitles150.parse(utf(s));}
  static String cue(String text){return "1\r\n00:00:01,000 --> 00:00:03,000\r\n"+text+"\r\n\r\n";}
  static File put(File root,String path,byte[] bytes)throws Exception {
    File f=new File(root,path);Files.createDirectories(f.toPath().getParent());Files.write(f.toPath(),bytes);return f;
  }
  static void voice(File root,String tag)throws Exception {
    // A tiny valid PCM recording establishes a synthetic installed voice language.
    byte[] wav=new byte[48];System.arraycopy(utf("RIFF"),0,wav,0,4);wav[4]=40;System.arraycopy(utf("WAVEfmt "),0,wav,8,8);
    wav[16]=16;wav[20]=1;wav[22]=1;wav[24]=0x22;wav[25]=0x56;wav[28]=0x44;wav[29]=(byte)0xac;wav[32]=2;wav[34]=16;
    System.arraycopy(utf("data"),0,wav,36,4);wav[40]=4;wav[44]=42;wav[46]=64;
    put(root,"locales/"+tag+"/assets/sound/terran/marine/tmawht00.wav",wav);
  }
  static File script(File root,String tag,String variant,String movie,String body)throws Exception {
    return put(root,"locales/"+tag+"/assets/"+variant+"smk/"+movie+".srt",utf(body));
  }
  static Bitmap image(int width,int height) {
    Bitmap b=Bitmap.createBitmap(width,height,Bitmap.Config.ARGB_8888);Paint p=new Paint();p.setColor(0xff06101a);
    new Canvas(b).drawRect(0,0,width,height,p);return b;
  }
  static void render(CinematicSubtitles150 subtitles,RectF picture,double time,File out,String name)throws Exception {
    Bitmap before=image(1280,720),after=image(1280,720);Canvas a=new Canvas(before),b=new Canvas(after);
    a.scale(1.5f,1.5f);b.scale(1.5f,1.5f);
    Paint p=new Paint();p.setColor(0xff455b69);a.drawBitmap(filmFrame,null,picture,p);b.drawBitmap(filmFrame,null,picture,p);
    StaticLayout.lastDrawn="";subtitles.draw(b,picture,time);
    int changes=0,outside=0;for(int y=0;y<720;y++)for(int x=0;x<1280;x++)if(before.getPixel(x,y)!=after.getPixel(x,y)){
      changes++;if(!picture.contains((x+.5f)/1.5f,(y+.5f)/1.5f))outside++;
    }
    eq(outside,0,"Subtitle never changes pixels outside picture");
    ok(changes>0,"Visible caption render");
    javax.imageio.ImageIO.write(after.image,"png",new File(out,name));rendered++;
  }
  public static void main(String[] args)throws Exception {
    File out=new File(args[0]),owned=new File(args[1]),game=new File(out,"empty-game");game.mkdirs();
    java.awt.image.BufferedImage frame=javax.imageio.ImageIO.read(new File(out,"owned-frame150.png"));
    filmFrame=Bitmap.createBitmap(frame.getRGB(0,0,frame.getWidth(),frame.getHeight(),null,0,frame.getWidth()),frame.getWidth(),frame.getHeight(),Bitmap.Config.ARGB_8888);
    PortText.load(new FileInputStream(args[2]));PortText.select("ru");
    String lines="\ufeff7\r\n00:00:01,000 --> 00:00:03,000\r\nПривет, командир.\r\n準備完了 — 준비 완료\r\n\r\n"
        +"2\n00:00:02,000 --> 00:00:04,000\nCancel\n\n";
    CinematicSubtitles150 mixed=parse(lines);eq(mixed.size(),2,"BOM/CRLF and UTF-8 multilingual cues");
    eq(mixed.textAt(999.9),"","Before exact start");eq(mixed.textAt(1000),"Привет, командир.\n準備完了 — 준비 완료","Inclusive start/multiline");
    eq(mixed.textAt(2000),"Привет, командир.\n準備完了 — 준비 완료\nCancel","Overlapping authored cues");
    eq(mixed.textAt(3000),"Cancel","Exclusive end");eq(mixed.textAt(4000),"","No stale end cue");
    eq(mixed.textAt(1000),mixed.textAt(1000),"Pause is stateless");eq(mixed.textAt(2500),mixed.textAt(2000),"Backward seek returns correct cues");
    eq(mixed.textAt(-1),"","Negative time");eq(mixed.textAt(Double.NaN),"","Invalid clock");eq(mixed.textAt(Double.POSITIVE_INFINITY),"","Infinite clock");
    eq(parse("2\n00:00:02,000 --> 00:00:03,000\nlater\n\n1\n00:00:01,000 --> 00:00:02,000\nearlier\n").textAt(1000),"earlier","Unsorted cues are ordered");
    eq(parse("1\n99:59:59,998 --> 99:59:59,999\nlate\n").textAt(359999998),"late","Hour arithmetic does not overflow");
    for(String invalid:new String[]{"","garbage","1\n00:61:00,000 --> 00:62:00,000\nBad","1\n00:00:03,000 --> 00:00:01,000\nBad","1\n00:00:01,000 --> 00:00:01,000\nBad","1\n00:00:01,000 --> 00:00:02,000\n"})
      eq(parse(invalid).size(),0,"Malformed cue skipped safely");
    eq(CinematicSubtitles150.parse(new byte[]{(byte)0xc3,0x28}).size(),0,"Malformed UTF-8 rejected");
    eq(CinematicSubtitles150.parse(new byte[CinematicSubtitles150.MAX_BYTES+1]).size(),0,"Byte limit");
    eq(parse(cue(String.join("",Collections.nCopies(2049,"x")))).size(),0,"Cue text limit");
    eq(parse(String.join("",Collections.nCopies(4097,cue("x")))).size(),0,"Cue count limit");
    eq(parse(cue("Valid")+"bad\nmalformed\n\n").textAt(2000),"Valid","Bad block does not hide valid caption");
    eq(parse(String.join("",Collections.nCopies(100,cue("x")))).textAt(2000).split("\n").length,8,"Overlap work/output bounded");
    int realFiles=0,realCues=0;JSONObject realCounts=new JSONObject();
    for(File f:Objects.requireNonNull(new File(owned,"locales/enus/assets/smk").listFiles()))if(f.getName().endsWith(".srt")) {
      CinematicSubtitles150 s=CinematicSubtitles150.parse(Files.readAllBytes(f.toPath()));ok(s.size()>0,"Owned script parses "+f.getName());
      realFiles++;realCues+=s.size();realCounts.put(f.getName(),s.size());
    }
    eq(realFiles,10,"All owned English film scripts");
    GameLocales149.configure(game,owned,"ru","en");
    CinematicSubtitles150 actual=CinematicSubtitles150.load("smk/starintr.smk");
    ok(actual.textAt(6300).contains("Jim"),"Real imported English caption resolves through production locale catalog");
    eq(CinematicSubtitles150.load("smk/absent.smk").size(),0,"Missing subtitles do not prevent a film");
    for(String bad:new String[]{"../starintr.smk","smk/../starintr.smk","/smk/starintr.smk","smk/starintr.srt"})eq(CinematicSubtitles150.load(bad).size(),0,"Unsafe/unrelated movie name rejected");
    File pack=new File(out,"fixtures/pack");voice(pack,"enus");voice(pack,"ruru");voice(pack,"plpl");
    script(pack,"enus","","test",cue("Cancel"));File russian=script(pack,"ruru","hd2/","test",cue("Отмена"));
    GameLocales149.configure(game,pack,"ru","en");eq(CinematicSubtitles150.load("SMK\\TEST.SMK").textAt(2000),"Отмена","Selected language HD variant wins before English");
    Files.write(russian.toPath(),utf("broken"));eq(CinematicSubtitles150.load("smk/test.webm").textAt(2000),"Cancel","Malformed selected caption falls back per file");
    Files.write(russian.toPath(),new byte[CinematicSubtitles150.MAX_BYTES+1]);eq(CinematicSubtitles150.load("smk/test.smk").textAt(2000),"Cancel","Oversized selected caption falls back");
    Files.write(russian.toPath(),new byte[]{(byte)0xff});eq(CinematicSubtitles150.load("smk/test.smk").textAt(2000),"Cancel","Bad selected encoding falls back");
    Files.delete(russian.toPath());script(pack,"plpl","sd/","missing",cue("Gotowe"));
    eq(CinematicSubtitles150.load("smk/missing.smk").textAt(2000),"","Unrelated Polish captions are not substituted for absent Russian");
    GameLocales149.configure(game,pack,"ru","en");PortText.select("ru");
    CinematicSubtitles150 literal=CinematicSubtitles150.load("smk/test.smk");
    render(literal,new RectF(0,0,853,480),2000,out,"subtitle150-literal-English.png");
    eq(StaticLayout.lastDrawn,"Cancel","English authored cue is never translated by Russian app UI");
    script(pack,"ruru","","test",cue("Готовы к бою.\nПриказы, командир?"));GameLocales149.configure(game,pack,"ru","en");
    render(CinematicSubtitles150.load("smk/test.smk"),new RectF(0,0,853,480),2000,out,"subtitle150-russian.png");
    render(parse(cue("準備が完了しました。\n指示をお待ちしています。")),new RectF(0,0,853,480),2000,out,"subtitle150-japanese.png");
    GameLocales149.configure(game,owned,"ru","en");
    render(actual,new RectF(0,0,853,480),12500,out,"subtitle150-real-English.png");

    // The real Movie class and extracted Surface draw/close methods execute on
    // a deterministic video-decoder/audio-clock boundary, not Android codecs.
    MovieSurface150 surface=new MovieSurface150();surface.cinematicSubtitles150=actual;
    RemasteredArt.hdEnabled=true;RemasteredArt.hdFile=new File("hd.webm");Hd2Movie.ready=true;Hd2Movie.hdWidth=1280;Hd2Movie.hdHeight=520;
    CinematicAudio144.position=6300;surface.cinematic=NativeArt.Movie.cascCinematic144(new File("sd.webm"),"smk/starintr.smk");
    surface.clock=99999;surface.cinematicStart=0;surface.frontendWidth131=853;
    surface.draw(new Canvas(image(1280,720)));
    eq(surface.cinematic.cinematicPosition150(),6300.0,"Captions use actual audio-driven movie time, not wall time");
    ok(StaticLayout.lastDrawn.contains("Jim"),"Surface draws real caption at audio timestamp");
    RectF hd=surface.cinematic.cinematicPicture150();ok(Math.abs(hd.width()-853)<.01&&hd.height()<480,"HD contain-fit picture rectangle");
    surface.clock+=20000;surface.draw(new Canvas(image(1280,720)));eq(surface.cinematic.cinematicPosition150(),6300.0,"Paused audio keeps captions frozen");
    CinematicAudio144.position=12500;surface.draw(new Canvas(image(1280,720)));ok(StaticLayout.lastDrawn.contains("Wait"),"Caption follows changed media timestamp");
    CinematicAudio144.position=6300;surface.draw(new Canvas(image(1280,720)));ok(StaticLayout.lastDrawn.contains("Jim"),"Backward seek has no stale cursor");
    RemasteredArt.hdEnabled=false;surface.draw(new Canvas(image(1280,720)));RectF sd=surface.cinematic.cinematicPicture150();eq(sd.width(),640f,"Classic mode uses drawn fallback width");eq(sd.height(),200f,"Classic mode uses drawn fallback height");
    RemasteredArt.hdEnabled=true;Hd2Movie.ready=false;surface.draw(new Canvas(image(1280,720)));eq(surface.cinematic.cinematicPicture150().height(),200f,"Unready HD decoder caption bounds match actual fallback");
    Hd2Movie.ready=true;surface.closeCinematic144();eq(surface.cinematic,null,"Skip/finish closes movie");eq(surface.cinematicSubtitles150.size(),0,"No subtitles survive close");
    surface.cinematic=new NativeArt.Movie(new byte[]{1});surface.clock=9999;surface.cinematicStart=4321;surface.draw(new Canvas(image(1280,720)));eq(surface.cinematic.cinematicPosition150(),5678.0,"Legacy Smacker retains original elapsed clock");surface.closeCinematic144();
    GameLocales149.clear();eq(CinematicSubtitles150.load("smk/starintr.smk").size(),0,"Unloaded generation cannot leak cached captions");
    System.out.println("RESULT "+new JSONObject().put("passed",true).put("checks",checks).put("realEnglishFiles",realFiles).put("realEnglishCues",realCues).put("realCounts",realCounts).put("renders",rendered));
  }
}
