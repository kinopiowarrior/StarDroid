package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import org.json.*;

/** Converts caller-owned retail dialog metadata to the original engine layout format. */
final class ClassicLayouts140 {
  private static final int RECORD = 86, MOVIE = 30;
  private static final Map<String,Integer> FLAGS = new HashMap<>();
  static {
    FLAGS.put("WS_VISIBLE",8); FLAGS.put("WS_TABSTOP",16); FLAGS.put("CTRL_ESCAPE",64);
    FLAGS.put("WS_HOTKEY",0x200); FLAGS.put("RC_SMALLTEXT",0x400); FLAGS.put("RC_BIGTEXT",0x800);
    FLAGS.put("WS_EX_TRANSPARENT",0x2000); FLAGS.put("RC_BIGGERTEXT",0x4000);
    FLAGS.put("RC_NO_TEXTKERN",0x10000); FLAGS.put("CTRL_TRANSLUCENT",0x40000);
    FLAGS.put("CTRL_ENTER",0x80000); FLAGS.put("FB_HTEXTLEFT",0x100000);
    FLAGS.put("FB_HTEXTCENTER",0x200000); FLAGS.put("FB_HTEXTRIGHT",0x400000);
    FLAGS.put("FB_VTEXTTOP",0x1000000); FLAGS.put("FB_VTEXTCENTER",0x2000000);
    FLAGS.put("FB_VTEXTBOTTOM",0x4000000);
  }
  private static String utf8(byte[] bytes)throws IOException {
    if(bytes==null||bytes.length>2*1024*1024)throw new IOException("Invalid dialog metadata size.");
    String s=new String(bytes,StandardCharsets.UTF_8);return s.startsWith("\ufeff")?s.substring(1):s;
  }
  static Map<String,String> labels(byte[] bytes)throws IOException {
    try {
      JSONArray rows=new JSONArray(utf8(bytes));if(rows.length()>20000)throw new IOException("Too many menu labels.");
      Map<String,String> result=new HashMap<>();
      for(int i=0;i<rows.length();i++){
        JSONObject row=rows.optJSONObject(i);if(row==null)continue;
        String key=row.optString("Key",row.optString("id"));String value=escapes(row.optString("Value"));
        if(!key.isEmpty()&&key.length()<256&&value.length()<=4096)result.put(key.toLowerCase(Locale.ROOT),value);
      }
      return result;
    }catch(JSONException e){throw new IOException("Invalid menu labels.",e);}
  }
  /** Dispatch bytes belong to WS_HOTKEY controls even without a highlighted mnemonic. */
  static Set<String> hotkeyLabels192(byte[] bytes)throws IOException {
    try {
      JSONObject root=new JSONObject(utf8(bytes));JSONArray children=root.optJSONArray("children");
      if(!"DIALOG".equals(root.optString("type"))||children==null||children.length()>512)
        throw new IOException("Invalid dialog controls.");
      Set<String> result=new HashSet<>();
      for(int i=0;i<children.length();i++) {
        JSONObject child=children.optJSONObject(i);if(child==null||!flag(child,"WS_HOTKEY"))continue;
        String key=child.optString("content");
        if(!key.isEmpty()&&key.length()<256)result.add(key.toLowerCase(Locale.ROOT));
      }
      return result;
    }catch(JSONException invalid){throw new IOException("Invalid dialog metadata.",invalid);}
  }
  // RC3 stores control escapes literally, sometimes with two backslashes.
  private static String escapes(String value) {
    for(int pass=0;pass<2;pass++){
      StringBuilder out=new StringBuilder();
      for(int i=0;i<value.length();i++){
        char c=value.charAt(i);
        if(c=='\\'&&i+1<value.length()){
          char next=value.charAt(i+1);
          if(next=='\\'){out.append('\\');i++;continue;}
          if(next=='n'||next=='r'||next=='t'){out.append(next=='n'?'\n':next=='r'?'\r':'\t');i++;continue;}
          if(next=='u'&&i+5<value.length())try{out.append((char)Integer.parseInt(value.substring(i+2,i+6),16));i+=5;continue;}catch(NumberFormatException ignored){}
        }
        out.append(c);
      }
      value=out.toString();
    }
    return value.replace('\0',' ');
  }
  private static boolean flag(JSONObject object,String name){JSONArray flags=object.optJSONArray("flags");if(flags!=null)for(int i=0;i<flags.length();i++)if(name.equals(flags.optString(i)))return true;return false;}
  private static int bits(JSONObject object){int value=0;JSONArray flags=object.optJSONArray("flags");if(flags!=null)for(int i=0;i<flags.length();i++)value|=FLAGS.getOrDefault(flags.optString(i),0);return value;}
  private static int type(String name){switch(name){case"DEFPUSHBUTTON":return 1;case"PUSHBUTTON":return 2;case"CHECKBOX":return 3;case"RADIOBUTTON":return 4;case"RECT":return 5;case"EDITTEXT":return 8;case"LTEXT":return 9;case"CTEXT":return 10;case"RTEXT":return 11;case"LISTBOX":return 12;case"COMBOBOX":return 13;case"FLCBTN":return 14;case"SLIDER":return 15;default:return -1;}}
  private static String path(String value)throws IOException{
    String s=value.replace('\\','/').toLowerCase(Locale.ROOT);
    if(s.startsWith("/")||s.contains(":")||s.indexOf('\0')>=0)throw new IOException("Invalid dialog asset path.");
    for(String part:s.split("/"))if(part.equals("..")||part.equals("."))throw new IOException("Invalid dialog asset path.");
    return s;
  }
  private static int[] rect(JSONObject object)throws IOException{
    JSONArray a=object.optJSONArray("rect");if(a==null||a.length()!=4)throw new IOException("Missing dialog rectangle.");
    int[] r=new int[4];for(int i=0;i<4;i++){double n=a.optDouble(i,Double.NaN);if(!Double.isFinite(n)||n!=Math.rint(n)||n<0||n>4096)throw new IOException("Invalid dialog rectangle.");r[i]=(int)n;}return r;
  }
  private static final class Entry {int id,type,flags;int[]rect,textbox,hotbox;String text;final List<Animation>movies=new ArrayList<>();}
  private static final class Animation {int flags,x,y;String name;}
  private static Entry label(int id,int x,int y,int w,int h){Entry e=new Entry();e.id=id;e.type=9;e.flags=8;e.rect=new int[]{x,y,w,h};e.text="";return e;}
  private static int mapId(String name,int id){
    // NativeGlue paints this outer frame behind the movies; it is not a foreground control.
    if((name.equals("glucmpgn")||name.equals("gluexpcmpgn"))&&(id==12||id==13))return -1;
    if(name.equals("glujoin")){if(id==13)return -1;if(id>=14&&id<=16)return id-1;}
    if(name.equals("gamemenu")){if(id==8||id==9)return -1;if(id>=5&&id<=7)return id-1;}
    if(name.equals("options")){if(id==4||id==5)return -1;if(id==6)return 4;}
    if(name.equals("gluchat")){switch(id){case 6:return 1;case 7:return 2;case 8:return 3;case 12:return 4;case 11:return 5;case 9:return 7;case 10:return 8;default:return -1;}}
    if(name.equals("glumain")){switch(id){case 1:case 2:case 3:case 4:case 6:case 7:case 8:return id;case 12:return 5;case 16:return 9;default:return -1;}}
    return id&65535;
  }
  static byte[] convert(String name,byte[] json,Map<String,String>labels)throws IOException{
    name=path(name);if(name.startsWith("rez/"))name=name.substring(4);name=name.replaceFirst("\\.(bin|ui\\.json)$","");
    try {
      JSONObject root=new JSONObject(utf8(json));JSONArray children=root.optJSONArray("children");
      if(!"DIALOG".equals(root.optString("type"))||children==null||children.length()>512)throw new IOException("Invalid dialog controls.");
      List<Entry> entries=new ArrayList<>();Set<Integer> ids=new HashSet<>();
      for(int i=0;i<children.length();i++){
        JSONObject c=children.optJSONObject(i);if(c==null)continue;int t=type(c.optString("type"));if(t<0)continue;
        int id=mapId(name,c.optInt("id"));if(id<0)continue;if(!ids.add(id)&&id!=65535)throw new IOException("Duplicate dialog control.");
        Entry e=new Entry();e.id=id;e.type=t;e.flags=bits(c);e.rect=rect(c);
        String content=c.optString("content");
        e.text=t==5?path(content).replaceFirst("\\.dds$",".pcx"):labels.getOrDefault(content.toLowerCase(Locale.ROOT),content.isEmpty()?"":"");
        if(t==14)e.textbox=new int[]{0,0,Math.max(0,e.rect[2]-1),Math.max(0,e.rect[3]-1)};
        JSONArray nested=c.optJSONArray("children");if(nested!=null){if(nested.length()>128)throw new IOException("Too many dialog decorations.");for(int j=0;j<nested.length();j++){
          JSONObject child=nested.optJSONObject(j);if(child==null)continue;String kind=child.optString("type");
          if(kind.equals("TEXTBOX"))e.textbox=rect(child);
          else if(kind.equals("HOTBOX"))e.hotbox=rect(child);
          else if(kind.equals("FLC")&&!flag(child,"RC_FLC_HD")){
            Animation movie=new Animation();movie.name=path(child.optString("content")).replaceFirst("\\.webm$",".smk");int[]r=rect(child);movie.x=r[0];movie.y=r[1];
            movie.flags=(flag(child,"FLC_FADEIN")?1:0)|(flag(child,"FLC_FADED")?2:0)|(flag(child,"FLC_LOOP")?4:0)|(flag(child,"FLC_MOUSEOVER")?8:0);e.movies.add(movie);
          }
        }}
        entries.add(e);
      }
      // These labels were replaced by web panels in retail. The port draws the
      // corresponding native labels using its established original control IDs.
      if(name.equals("gluconn")&&!ids.contains(14))entries.add(label(14,35,255,220,20));
      if(name.equals("glucustm")){if(!ids.contains(10))entries.add(label(10,418,242,172,20));if(!ids.contains(11))entries.add(label(11,418,262,172,20));}
      if(entries.isEmpty()||entries.size()>512)throw new IOException("Empty dialog metadata.");
      int movies=0;for(Entry e:entries)movies+=e.movies.size();
      int stringsStart=RECORD*(entries.size()+1)+MOVIE*movies;
      ByteArrayOutputStream strings=new ByteArrayOutputStream();byte[] head=new byte[stringsStart];
      int[] rootRect=rect(root);put16(head,4,rootRect[0]);put16(head,6,rootRect[1]);put16(head,8,Math.max(0,rootRect[2]-1));put16(head,10,Math.max(0,rootRect[3]-1));put16(head,12,rootRect[2]);put16(head,14,rootRect[3]);put32(head,24,8);put32(head,66,RECORD);int movieAt=RECORD*(entries.size()+1);
      for(int i=0;i<entries.size();i++){
        Entry e=entries.get(i);int at=RECORD*(i+1);put32(head,at,i+1<entries.size()?at+RECORD:0);
        put16(head,at+4,e.rect[0]);put16(head,at+6,e.rect[1]);put16(head,at+8,e.rect[0]+e.rect[2]-1);put16(head,at+10,e.rect[1]+e.rect[3]-1);put16(head,at+12,e.rect[2]);put16(head,at+14,e.rect[3]);
        put32(head,at+20,append(strings,e.text,stringsStart));put32(head,at+24,e.flags);put16(head,at+32,e.id);put32(head,at+34,e.type);
        if(e.hotbox!=null)for(int n=0;n<4;n++)put16(head,at+54+n*2,e.hotbox[n]);
        if(e.textbox!=null)for(int n=0;n<4;n++)put16(head,at+70+n*2,e.textbox[n]);
        if(!e.movies.isEmpty())put32(head,at+66,movieAt);
        for(int j=0;j<e.movies.size();j++){
          Animation m=e.movies.get(j);put32(head,movieAt,j+1<e.movies.size()?movieAt+MOVIE:0);put16(head,movieAt+4,m.flags);put32(head,movieAt+10,append(strings,m.name,stringsStart));put16(head,movieAt+18,m.x);put16(head,movieAt+20,m.y);movieAt+=MOVIE;
        }
      }
      ByteArrayOutputStream output=new ByteArrayOutputStream();output.write(head);strings.writeTo(output);return output.toByteArray();
    }catch(JSONException e){throw new IOException("Invalid dialog metadata.",e);}
  }
  private static int append(ByteArrayOutputStream out,String s,int base)throws IOException{int offset=base+out.size();out.write(s.getBytes(StandardCharsets.UTF_8));out.write(0);return offset;}
  private static void put16(byte[] b,int offset,int v){b[offset]=(byte)v;b[offset+1]=(byte)(v>>>8);}
  private static void put32(byte[] b,int offset,int v){put16(b,offset,v);put16(b,offset+2,v>>>16);}
}
