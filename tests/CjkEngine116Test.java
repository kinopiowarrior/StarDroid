package org.openbw.androidtest;

import android.graphics.*;
import java.nio.charset.*;
import java.nio.file.*;
import java.io.*;
import java.text.Normalizer;
import java.util.*;
import javax.imageio.ImageIO;

/** Production codecs/layout/rasterizer under the retained AWT Canvas adapter. */
final class CjkEngine116Test {
  static int checks;
  static void need(boolean ok,String why){checks++;if(!ok)throw new AssertionError(why);}
  static void put16(byte[] b,int p,int v){b[p]=(byte)v;b[p+1]=(byte)(v>>>8);}
  static void put32(byte[] b,int p,int v){put16(b,p,v);put16(b,p+2,v>>>16);}
  static byte[] table(Charset cs,String... strings)throws Exception{
    int count=Math.max(228,strings.length),header=2+count*2;ByteArrayOutputStream out=new ByteArrayOutputStream();out.write(new byte[header]);
    int[] offsets=new int[count];for(int i=0;i<count;i++){offsets[i]=out.size();out.write(strings[i%strings.length].getBytes(cs));out.write(0);}
    byte[] b=out.toByteArray();put16(b,0,count);for(int i=0;i<count;i++)put16(b,2+i*2,offsets[i]);return b;
  }
  static byte[] section(String tag,byte[] body)throws Exception{ByteArrayOutputStream out=new ByteArrayOutputStream();out.write(tag.getBytes(StandardCharsets.US_ASCII));byte[] n=new byte[4];put32(n,0,body.length);out.write(n);out.write(body);return out.toByteArray();}
  static byte[] scenario(Charset cs,boolean eud,String... texts)throws Exception{
    ByteArrayOutputStream out=new ByteArrayOutputStream();byte[] dim={64,0,64,0},ver={(byte)205,0},prop={1,0,2,0};
    out.write(section("DIM ",dim));out.write(section("VER ",ver));out.write(section("SPRP",prop));
    byte[] tbl=table(cs,texts);out.write(section("STR ",tbl));
    if(eud){byte[] trig=new byte[2400];trig[2372]=1;put32(trig,4,0x100000);trig[15]=15;trig[14]=0;out.write(section("TRIG",trig));}
    return out.toByteArray();
  }
  static String wire(byte[] text){StringBuilder b=new StringBuilder("EUD96");for(int row=0;row<13;row++){b.append('\n');if(row==0)for(byte value:text)b.append(String.format(Locale.ROOT,"%02x",value&255));}return b.toString();}
  static boolean samePixels(Bitmap a,Bitmap b){if(a.getWidth()!=b.getWidth()||a.getHeight()!=b.getHeight())return false;for(int y=0;y<a.getHeight();y++)for(int x=0;x<a.getWidth();x++)if(a.getPixel(x,y)!=b.getPixel(x,y))return false;return true;}
  static int painted(Bitmap b){int n=0;for(int y=0;y<b.getHeight();y++)for(int x=0;x<b.getWidth();x++)if(b.getPixel(x,y)>>>24!=0)n++;return n;}
  static NativeArt.PCX tint(){byte[] b=new byte[128+64*3+769];b[0]=10;b[2]=0;b[3]=8;b[65]=1;put16(b,8,63);put16(b,10,2);put16(b,66,64);for(int i=0;i<192;i++)b[128+i]=(byte)(i%8);b[b.length-769]=12;for(int i=0;i<256;i++){b[b.length-768+i*3]=(byte)i;b[b.length-767+i*3]=(byte)i;b[b.length-766+i*3]=(byte)i;}return new NativeArt.PCX(b,false,-1);}
  static NativeArt.Font font(int size){NativeArt.PCX t=tint();int[] pal=new int[256];for(int i=0;i<256;i++)pal[i]=0xff000000|Math.min(255,80+i*24)*0x010101;return new NativeArt.Font(null,t,pal,0,size).withColor(0xffd3ddfa);}
  static Bitmap draw(NativeArt.Font f,String s,int width){List<String> lines=f.lines(s,width);Bitmap image=Bitmap.createBitmap(width,Math.max(1,lines.size()*(f.height+2)),Bitmap.Config.ARGB_8888);f.draw(new Canvas(image),s,0,0,width,0,2,f.height+2);return image;}

  public static void main(String[] args)throws Exception{
    Path out=Paths.get(args[0]);Files.createDirectories(out);PortText.select("en");GameLanguage.selectDataLanguage("en");GameLanguage.selectMapText("auto");
    String[] codes={"ko","ja","zh","zh-TW"};
    Charset[] charsets={GameLanguage.KOREAN,GameLanguage.JAPANESE,GameLanguage.CHINESE,GameLanguage.TRADITIONAL_CHINESE};
    String[][] text={
      {"스타크래프트 게임", "플레이어 유닛 선택 공격 방어 시작 승리 취소 미네랄 카드", "테란 마린 프로토스 저그"},
      {"スタークラフト ゲーム", "プレイヤー ユニット 選択 攻撃 防御 開始 勝利 キャンセル カード", "テラン マリーン プロトス ザーグ"},
      {"星际争霸游戏", "玩家单位选择攻击防御开始胜利取消矿物卡牌", "人类神族虫族生命护盾"},
      {"星際爭霸遊戲", "玩家單位選擇攻擊防禦開始勝利取消礦物卡牌", "人類神族蟲族生命護盾"}
    };
    for(int n=0;n<codes.length;n++){
      Charset cs=charsets[n];String code=codes[n];byte[] tbl=table(cs,text[n]);byte[] original=tbl.clone();
      need(GameLanguage.detect(tbl).equals(code),"TBL language "+code+" detected "+GameLanguage.detect(tbl));
      need(Arrays.equals(tbl,original),"TBL changed during decoding");
      need(Arrays.equals(NativeArt.tbl(tbl),decodeTableExpected(text[n])),"Mixed-language TBL decode failed "+code);
      GameLanguage.selectDataLanguage(code);need(GameLanguage.charset().equals(cs),"Data charset "+code);
      need(GameLanguage.decode(text[n][1].getBytes(cs)).equals(text[n][1]),"Native wire charset "+code);
      need(GameLanguage.decode(text[n][1].getBytes(StandardCharsets.UTF_8)).equals(text[n][1]),"UTF8 wire charset "+code);
      need(GameLanguage.glyphCode(text[n][0].codePointAt(0))==-1,"CJK byte mapped to singlebyteFONT "+code);
      GameLanguage.selectDataLanguage("en");
      for(boolean eud:new boolean[]{false,true}){
        byte[] chk=scenario(cs,eud,text[n]);byte[] saved=chk.clone();NativeCampaign c=new NativeCampaign(chk,0,true);NativeMapInfo m=NativeMapInfo.parse(chk,GameLanguage.WESTERN);
        need(c.textCharset.equals(cs),"CHK charset "+code+" EUD="+eud+" actual="+c.textCharset);
        need(c.text(1).equals(text[n][0])&&m.title.equals(text[n][0])&&m.description.equals(text[n][1]),"Metadata/briefing disagree "+code);
        String line="\u0003"+text[n][1]+"\u0002";
        need(NativeCampaign.runtimeMessage96(wire(line.getBytes(cs)),c.textCharset).startsWith(line),"Live EUD text "+code);
        need(Arrays.equals(chk,saved),"CHK/EUD bytes mutated "+code);
        String player=text[n][0].split(" ")[0];byte[] rawName=player.getBytes(cs);if(rawName.length<=24){StringBuilder namesWire=new StringBuilder("PLAYERS105\n1");for(byte value:rawName)namesWire.append(String.format(Locale.ROOT,"%02x",value&255));for(int slot=1;slot<12;slot++)namesWire.append("\n0");need(player.equals(EudPlayerNames105.parse(namesWire.toString(),c.textCharset)[0]),"Authored player name charset "+code);}
        GameLanguage.selectMapText("ru");need(c.text(2).equals(text[n][1]),"Openmap charset changed withnextsetting "+code);GameLanguage.selectMapText("auto");
      }
      byte[] utf=table(StandardCharsets.UTF_8,text[n]);need(GameLanguage.detect(utf).equals(code),"UTF8 installed language "+code);
      NativeCampaign utfMap=new NativeCampaign(scenario(StandardCharsets.UTF_8,true,text[n]),0,true);need(utfMap.text(1).equals(text[n][0]),"UTF8 priority "+code);
      byte[] dlg=dialog(cs,text[n]);NativeArt.Dialog parsed=new NativeArt.Dialog(dlg);for(int i=0;i<text[n].length;i++)need(parsed.widgets.get(i).text.equals(text[n][i]),"BIN language independence "+code);
    }
    GameLanguage.selectDataLanguage("ja");need(GameLanguage.glyphCode(0xff8f)==-1,"Halfwidth kana used Latin FONT slot");
    byte[] westernFont=new byte[8+224*4+5];System.arraycopy("FONT".getBytes(StandardCharsets.US_ASCII),0,westernFont,0,4);westernFont[4]=32;westernFont[5]=(byte)255;westernFont[6]=10;westernFont[7]=16;int glyphAt=8+224*4;for(int i=0;i<224;i++)put32(westernFont,8+i*4,glyphAt);westernFont[glyphAt]=1;westernFont[glyphAt+1]=1;westernFont[glyphAt+4]=1;
    NativeArt.PCX nativeTint=tint();NativeArt.Font western=new NativeArt.Font(westernFont,nativeTint,nativeTint.palette,0,16);
    need(western.glyph('A',2).getWidth()==2,"ASCII no longer uses original FONT");need(western.glyph(0xff8f,2).getWidth()>2,"Halfwidth Japanese rendered Western FONT artwork");
    String[] half={"ﾏﾘｰﾝ", "ﾃﾗﾝ", "ﾕﾆｯﾄ", "ﾌﾟﾚｲﾔｰ", "ｹﾞｰﾑ", "ｷｬﾝｾﾙ"};need(GameLanguage.detect(table(GameLanguage.JAPANESE,half)).equals("ja"),"Halfwidth legacy Japanese language detection");
    for(int i=0;i<half.length;i++)need(NativeArt.tbl(table(GameLanguage.JAPANESE,half))[i].equals(half[i]),"Halfwidth display normalized unexpectedly");
    for(String code:codes){GameLanguage.selectDataLanguage(code);need(GameLanguage.glyphCode('A')==65,"ASCII native font lost");}
    GameLanguage.selectDataLanguage("ru");need(GameLanguage.isRussian(table(GameLanguage.RUSSIAN,"морпех призрак зерг терран зонд гидралиск")),"Russian regressed");
    GameLanguage.selectDataLanguage("en");
    need(GameLanguage.detect(null).equals("en")&&GameLanguage.detect(new byte[]{-1,-1,0,0,0,0}).equals("en"),"Malformed archive language fallback");
    String[][] existingLanguages={{"en","Terran Marine Terran Goliath Protoss Zealot Zerg Drone"},{"es","Marine terran Fantasma Buitre Tanque de asedio Crucero de batalla Sonda Hidralisco"},{"de","Terranischer Goliath Feuerfresser Protoss Berserker Zerg Drohne Belagerungspanzer"},{"fr","Marine Fantôme Vautour Char de siège Zélote Couveuse"},{"ru","Морпех Призрак Трутень Зонд Гидралиск"}};
    for(String[] old:existingLanguages){byte[] oldTable=table(old[0].equals("ru")?GameLanguage.RUSSIAN:GameLanguage.WESTERN,old[1]);need(GameLanguage.detect(oldTable).equals(old[0]),"Existing archive language regressed "+old[0]);}
    for(String s:new String[]{"Marine", "Élite unité été français", "Übergröße Räuber", "Fantasma zángano hidralisco", "\u0003ASCII controls\u0001"})
      need(GameLanguage.detectTextCharset116(Arrays.asList(s.getBytes(GameLanguage.WESTERN)),GameLanguage.WESTERN).equals(GameLanguage.WESTERN),"Western false-positive "+s);
    need(GameLanguage.detectTextCharset116(Arrays.asList(new byte[]{(byte)0xb0,(byte)0xa1}),GameLanguage.KOREAN).equals(GameLanguage.KOREAN),"Ambiguous short EUD bytes lost CP949default");
    GameLanguage.selectMapText("zh");NativeCampaign forced=new NativeCampaign(scenario(GameLanguage.CHINESE,false,text[2]),0,true);need(forced.textCharset.equals(GameLanguage.CHINESE),"Explicit map language lost");
    NativeCampaign campaign=new NativeCampaign(scenario(GameLanguage.JAPANESE,false,text[1]),0,false);need(campaign.textCharset.equals(GameLanguage.JAPANESE),"Custom preference leaked into campaign");GameLanguage.selectMapText("auto");
    // Detect localized-only Classic data even with no BrooDat and mixed-case names.
    Path install=out.resolve("classic-japanese");Files.createDirectories(install);Path archive=install.resolve("sTaRdAt.MpQ");Files.write(archive,new byte[]{1});NativeBridge.archiveTable=table(GameLanguage.JAPANESE,text[1]);
    need(GameLanguage.installedLanguage(install.toFile()).equals("ja"),"Classic-only mixed-case installed archive");NativeBridge.archiveTable=null;
    hugeAscii();
    renderer(out,text);
    System.out.println("RESULT {\"build\":116,\"checks\":"+checks+",\"passed\":true}");
  }
  static String[] decodeTableExpected(String[] src){String[] result=new String[228];for(int i=0;i<result.length;i++)result[i]=src[i%src.length];return result;}
  static byte[] dialog(Charset cs,String[] strings)throws Exception{
    int header=86*(strings.length+1);ByteArrayOutputStream out=new ByteArrayOutputStream();out.write(new byte[header]);int[] offsets=new int[strings.length];for(int i=0;i<strings.length;i++){offsets[i]=out.size();out.write(strings[i].getBytes(cs));out.write(0);}byte[] b=out.toByteArray();put32(b,66,86);for(int i=0;i<strings.length;i++){int p=86*(i+1);put32(b,p,i+1<strings.length?p+86:0);put32(b,p+20,offsets[i]);put16(b,p+32,i);}return b;
  }
  static void hugeAscii()throws Exception{
    int count=1000000,header=4+count*4;byte[] table=new byte[header+count*2];put32(table,0,count);for(int i=0;i<count;i++){put32(table,4+i*4,header+i*2);table[header+i*2]='a';}
    ByteArrayOutputStream out=new ByteArrayOutputStream();out.write(section("VER ",new byte[]{(byte)206,0}));out.write(section("STRx",table));byte[] chk=out.toByteArray();table=null;out=null;NativeMapInfo.Scan scan=NativeMapInfo.scan(chk);
    need(GameLanguage.scenarioCharset116(chk,scan,true,GameLanguage.WESTERN).equals(GameLanguage.KOREAN),"Million-entry ASCII map detection/fallback");
    need(chk[chk.length-2]=='a'&&chk[chk.length-1]==0,"Large CHK mutated");
  }
  static void renderer(Path out,String[][] texts)throws Exception{
    java.awt.Font system=new java.awt.Font("SansSerif",java.awt.Font.PLAIN,16);
    for(String[] set:texts)for(String text:set)for(int cp:text.codePoints().toArray())if(cp>=128)need(system.canDisplay(cp),"Host font lacks actual CJK glyph U+"+Integer.toHexString(cp));
    Bitmap sheet=Bitmap.createBitmap(1160,1080,Bitmap.Config.ARGB_8888);Canvas canvas=new Canvas(sheet);Paint bg=new Paint();bg.setColor(0xff101827);canvas.drawRect(0,0,1160,1080,bg);
    for(int n=0;n<texts.length;n++){
      NativeArt.Font f=font(16);String sample="\u0003"+texts[n][0]+"\u0002\n"+texts[n][1]+"。 "+texts[n][2];
      List<String> lines=f.lines(sample,250);for(String line:lines){need(f.measure(line)<=250,"CJK wrapping overflow");for(int i=0;i<line.length();i++){char c=line.charAt(i);need(!Character.isLowSurrogate(c)||i>0&&Character.isHighSurrogate(line.charAt(i-1)),"Isolated low surrogate");}}
      Bitmap actual=draw(f,sample,250);need(painted(actual)>200,"CJK raster empty");canvas.drawBitmap(actual,20+n*285,20,NativeArt.PIXELS);
      for(int scale=1;scale<=3;scale++){canvas.save();canvas.translate(20+n*285,150+(scale-1)*215);canvas.scale(scale,scale);f.draw(canvas,texts[n][1],0,0,250/scale,0,2,19);canvas.restore();}
    }
    ImageIO.write(sheet.image,"png",out.resolve("cjk-production-render.png").toFile());
    NativeArt.Font f=font(16);String combined="한글 ガギグ 日本語";String nfd=Normalizer.normalize(combined,Normalizer.Form.NFD);
    need(f.measure(combined)==f.measure(nfd),"NFC/NFD metrics differ");need(samePixels(draw(f,combined,250),draw(f,nfd,250)),"NFC/NFD rendered pixels differ");
    int rare=0x2000b;String pair="A"+new String(Character.toChars(rare))+"B";
    need(system.canDisplay(rare),"Host font lacks supplementary CJK glyph");
    need(f.measure(pair)==f.advance('A')+f.advance(rare)+f.advance('B'),"Supplementary codepoint measured twice");
    Bitmap supplementary=f.glyph(rare,2),bmp=f.glyph(0x000b,2);need(supplementary!=bmp,"Unicode/color cache collision");
    for(String line:f.lines(pair+pair,20))for(int i=0;i<line.length();i++){char c=line.charAt(i);if(Character.isHighSurrogate(c))need(i+1<line.length()&&Character.isLowSurrogate(line.charAt(i+1)),"Wrapping cut surrogate pair");}
    Bitmap first=f.glyph('漢',2);for(int c=0x4e00;c<0x4e00+1300;c++)f.glyph(c,2);need(f.glyphs.size()<=1024,"Unbounded glyph cache");Bitmap again=f.glyph('漢',2);need(samePixels(first,again),"Evicted glyph recreation differs");
    java.lang.reflect.Field sf=NativeArt.Font.class.getDeclaredField("systemFont");sf.setAccessible(true);Object systemFont=sf.get(f);java.lang.reflect.Field masks=systemFont.getClass().getDeclaredField("masks");masks.setAccessible(true);need(((Map<?,?>)masks.get(systemFont)).size()<=1024,"Unbounded mask cache");
    for(int size:new int[]{8,10,14,16}){NativeArt.Font sized=font(size);for(String[] row:texts){for(String line:sized.lines(row[1],91))need(sized.measure(line)<=91,"Small CJK layout overflow");for(int cp:row[1].codePoints().distinct().toArray())if(cp>=128)glyphEdges(sized,cp);}glyphEdges(sized,rare);}
  }
  static void glyphEdges(NativeArt.Font font,int code)throws Exception{
    // Compare the production mask rectangle with the same platform glyph drawn
    // on a padded canvas: nonzero pixels outside expose clipped font bearings.
    font.advance(code);java.lang.reflect.Field sf=NativeArt.Font.class.getDeclaredField("systemFont");sf.setAccessible(true);Object sys=sf.get(font);
    java.lang.reflect.Field mf=sys.getClass().getDeclaredField("masks"),pf=sys.getClass().getDeclaredField("ink"),bf=sys.getClass().getDeclaredField("baseline");mf.setAccessible(true);pf.setAccessible(true);bf.setAccessible(true);
    Object mask=((Map<?,?>)mf.get(sys)).get(code);java.lang.reflect.Field wf=mask.getClass().getDeclaredField("width");wf.setAccessible(true);int width=wf.getInt(mask),height=font.height;
    Paint ink=(Paint)pf.get(sys);float saved=ink.getTextSize();String text=new String(Character.toChars(code));Rect bounds=new Rect();ink.getTextBounds(text,0,text.length(),bounds);if(bounds.height()>height-1){ink.setTextSize(saved*Math.max(1,height-1)/(float)bounds.height());ink.getTextBounds(text,0,text.length(),bounds);}
    int pad=40;Bitmap full=Bitmap.createBitmap(width+pad*2,height+pad*2,Bitmap.Config.ARGB_8888);new Canvas(full).drawText(text,pad+Math.max(0,-bounds.left),pad+Math.max(-bounds.top,Math.min(bf.getInt(sys),height-1-bounds.bottom)),ink);ink.setTextSize(saved);
    int outside=0,inside=0;for(int y=0;y<full.getHeight();y++)for(int x=0;x<full.getWidth();x++)if((full.getPixel(x,y)>>>24)!=0){if(x<pad||x>=pad+width||y<pad||y>=pad+height)outside++;else inside++;}
    need(inside>0&&outside==0,"Clipped CJK glyph U+"+Integer.toHexString(code)+" at size "+height+" outside="+outside);
  }
}
