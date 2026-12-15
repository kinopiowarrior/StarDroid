package org.openbw.androidtest;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;
import android.graphics.*;
import javax.imageio.ImageIO;

/** Real score parser/layout/font rendering through the retained host Canvas adapter. */
public final class ScoreDifficulty117Test {
  static int checks,fullStringRenders,screens,nativeRows,legacyRows;
  static final String[] LANG={"en","ru","de","es","fr","zh","zh-TW","ko","ja"};
  static final String[] RACES={"Zerg","Terran","Protoss"},LEVELS={"Easy","Normal","Hard","Original"};
  static Map<String,String[]> catalog=new HashMap<>();
  static void check(boolean ok,String why){checks++;if(!ok)throw new AssertionError(why);}
  static String translated(String text,int column){return catalog.containsKey(text)?catalog.get(text)[column]:text;}
  static String row(int local,int slot,int race,String faction,String level){return local+"\t"+race+"\t"+slot+"\t10\t20\t300\t400\t5\t6\t7\t8\t9\t100\t200\t120\t130\t"+slot+"\t3\t5\t"+faction+(level==null?"":"\t"+level);}
  static NativeResults screen(NativeArt art,String rows){NativeResults s=new NativeResults(art,1,true,"1\t2400\n"+rows);s.playerName="My Commander";s.animationElapsed=1000;s.progress=1;return s;}
  static int width(NativeResults s,int i){NativeArt.Widget name=s.layout.get(14+6*i),score=s.layout.get(15+6*i);return Math.min(name.w,score.x-name.x-8);}
  static Bitmap render(NativeResults s,int scale){Bitmap b=Bitmap.createBitmap(640*scale,480*scale,Bitmap.Config.ARGB_8888);Canvas c=new Canvas(b);c.scale(scale,scale);s.draw(c,0);return b;}
  static void same(Bitmap a,Bitmap b,String why){checks++;for(int y=0;y<a.getHeight();y++)for(int x=0;x<a.getWidth();x++)if(a.image.getRGB(x,y)!=b.image.getRGB(x,y))throw new AssertionError(why+" at "+x+","+y);}
  static void fullSubtitle(NativeResults s,String text,int scale){
    int width=width(s,0);NativeArt.Font font=s.tiny;String clean=NativeArt.clean(text);int measured=font.measure(clean);float fit=Math.min(1f,width/(float)Math.max(1,measured));
    Bitmap actual=Bitmap.createBitmap(210*scale,60*scale,Bitmap.Config.ARGB_8888);Canvas a=new Canvas(actual);a.scale(scale,scale);s.nameLine(a,text,font,2,10,20,width,14);
    // Full untruncated reference; no clip. Pixel equality catches missing suffix
    // edges, vertical clipping and unwanted secondary translation of components.
    Bitmap expected=Bitmap.createBitmap(210*scale,60*scale,Bitmap.Config.ARGB_8888);Canvas e=new Canvas(expected);e.scale(scale,scale);e.translate(10,20+Math.max(0,(14-font.height*fit)/2));e.scale(fit,fit);font.draw(e,clean,0,0,0,0,2,0);
    same(actual,expected,"Incomplete subtitle "+text+" scale="+scale);int visible=0;
    for(int y=0;y<actual.getHeight();y++)for(int x=0;x<actual.getWidth();x++)if((actual.image.getRGB(x,y)>>>24)!=0){visible++;check(x>=10*scale&&x<(10+width)*scale&&y>=20*scale&&y<34*scale,"Subtitle escaped score bounds");}
    check(visible>0,"Blank subtitle "+text);fullStringRenders++;
  }
  static void bounds(NativeResults with,NativeResults without,int scale){
    Bitmap actual=render(with,scale),old=render(without,scale);int changes=0;
    for(int y=0;y<480*scale;y++)for(int x=0;x<640*scale;x++)if(actual.image.getRGB(x,y)!=old.image.getRGB(x,y)){
      boolean inside=false;for(int i=0;i<with.rows.size();i++)if(with.cpuDifficulties117.get(i)>=0){NativeArt.Widget w=with.layout.get(14+6*i);inside|=x>=w.x*scale&&x<(w.x+width(with,i))*scale&&y>=(w.y+19)*scale&&y<(w.y+33)*scale;}
      check(inside,"Difficulty changed player name, scores or unrelated artwork");changes++;
    }
    check(changes>0,"Difficulty made no visible change");
  }
  public static void main(String[] args)throws Exception{
    NativeBridge.root=Paths.get(args[0]);Path out=Paths.get(args[1]);Path translations=Paths.get(args[2]);
    for(String line:Files.readAllLines(translations,StandardCharsets.UTF_8))if(!line.isEmpty()&&!line.startsWith("#")){String[] f=line.split("\t",-1);catalog.put(f[0],f);}
    PortText.load(Files.newInputStream(translations));NativeArt art=new NativeArt();
    for(int language=0;language<LANG.length;language++){
      PortText.select(LANG[language]);StringBuilder with=new StringBuilder(),without=new StringBuilder();
      for(int level=0;level<4;level++)for(int race=0;race<3;race++){
        NativeResults s=screen(art,row(0,1,race,"",Integer.toString(level)));String expected=translated(RACES[race],language)+" ("+translated(LEVELS[level],language)+")";
        check(s.rowSubtitle117(0).equals(expected),"Wrong race/difficulty translation "+LANG[language]);for(int scale:new int[]{1,2,3})fullSubtitle(s,expected,scale);
      }
      // All four levels together, plus humans, on the actual original BIN layout.
      for(int i=0;i<8;i++){String level=i<4?Integer.toString(i):"-1";with.append(row(i==4?1:0,i,i%3,"",level)).append('\n');without.append(row(i==4?1:0,i,i%3,"",null)).append('\n');}
      NativeResults s=screen(art,with.toString()),old=screen(art,without.toString());bounds(s,old,1);bounds(s,old,3);
      for(int tab=0;tab<4;tab++){s.tab=tab;old.tab=tab;bounds(s,old,1);screens++;}
      s.tab=0;ImageIO.write(render(s,1).image,"png",out.resolve("score-"+LANG[language]+".png").toFile());
      if(LANG[language].equals("ko"))ImageIO.write(render(s,3).image,"png",out.resolve("score-ko-scale3.png").toFile());
    }
    PortText.select("en");
    for(String invalid:new String[]{null,"","-1","4","255","garbage"}){
      NativeResults old=screen(art,row(0,1,1,"",invalid));check(old.rowSubtitle117(0).equals("Terran"),"Legacy/invalid metadata guessed CPU policy");
    }
    NativeResults old19=screen(art,row(0,1,1,"",null).replaceAll("\t$",""));check(old19.rowSubtitle117(0).equals("Terran"),"19-column legacy score failed");
    NativeResults faction=screen(art,row(1,0,1,"Colonial Militia","-1"));check(faction.rowSubtitle117(0).equals("Colonial Militia"),"Campaign faction subtitle changed");
    NativeResults observed=screen(art,row(1,1,2,"","3"));check(observed.rowSubtitle117(0).equals("Protoss (Original)"),"Observed local CPU lost policy");
    if(args.length>3){Path fixtures=Paths.get(args[3]);for(int level=0;level<4;level++){
      String raw=new String(Files.readAllBytes(fixtures.resolve("score-difficulty-"+level+".stats")),StandardCharsets.UTF_8);NativeResults actual=new NativeResults(art,1,true,raw);
      check(actual.rows.size()==4,"Actual native roster incomplete");for(int i=0;i<actual.rows.size();i++){int[] r=actual.rows.get(i);String expected=RACES[r[1]]+(r[16]==0?"":" ("+LEVELS[level]+")");check(actual.rowSubtitle117(i).equals(expected),"Actual native bridge lost policy/race");nativeRows++;}
    }}
    if(args.length>4){try(DirectoryStream<Path> files=Files.newDirectoryStream(Paths.get(args[4]),"*.stats")){for(Path file:files){
      String raw=new String(Files.readAllBytes(file),StandardCharsets.UTF_8);NativeResults old=new NativeResults(art,1,true,raw);String[] lines=raw.split("\n");
      check(old.rows.size()==lines.length-1,"Legacy native parser lost rows");for(int i=0;i<old.rows.size();i++){String[] f=lines[i+1].split("\t",-1);check(f.length==20,"Legacy fixture is not the actual20-column format");String expected=f[0].equals("1")&&!f[19].trim().isEmpty()?f[19].trim():RACES[Integer.parseInt(f[1])];check(old.rowSubtitle117(i).equals(expected),"Legacy native subtitle changed");check(old.cpuDifficulties117.get(i)==-1,"Legacy native row guessed policy");legacyRows++;}
    }}}
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"fullStringRenders\":"+fullStringRenders+",\"screens\":"+screens+",\"nativeRows\":"+nativeRows+",\"legacyRows\":"+legacyRows+"}");
  }
}
