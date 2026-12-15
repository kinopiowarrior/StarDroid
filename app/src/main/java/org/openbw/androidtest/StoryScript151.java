package org.openbw.androidtest;

import java.util.*;

/** Campaign text is selected independently from its SD/HD presentation. */
final class StoryScript151 {
  static class Page {
    String video="",background="",tint="",text="";
    boolean automatic,lower,textbox;
    int duration;
  }

  static List<Page> parse(String script) {
    if(script==null||script.length()>262144)throw new IllegalArgumentException("Oversized story script");
    ArrayList<Page> pages=new ArrayList<>();
    String background="",tint="";boolean lower=false;int duration=5000;
    Page page=new Page();StringBuilder text=new StringBuilder();
    for(String raw:script.replace("\r","").replace("\ufeff","").split("\n")) {
      String line=raw.trim();
      if(!line.startsWith("</")){text.append(raw).append('\n');continue;}
      if(!line.endsWith(">"))throw new IllegalArgumentException("Incomplete story command");
      String tag=line.substring(2,line.length()-1).trim();int space=0;
      while(space<tag.length()&&!Character.isWhitespace(tag.charAt(space)))space++;
      String key=tag.substring(0,space).toUpperCase(Locale.ROOT);
      String value=space==tag.length()?"":tag.substring(space+1).trim();
      switch(key) {
        case "COMMENT":break;
        case "BACKGROUND":background=asset(value);break;
        case "FONTCOLOR":tint=asset(value);break;
        case "SCREENLOWERLEFT":lower=true;break;
        case "SCREENLEFT":case "SCREENCENTER":case "SCREENUPPERLEFT":
        case "SCREENRIGHT":case "SCREENTOP":case "SCREENBOTTOM":lower=false;break;
        // Original campaign files include this command, unlike most HD movie
        // scripts. Keep the established cross-mode fade timing; its presence
        // must never reject an otherwise valid original campaign opening.
        case "FADESPEED":break;
        case "DISPLAYTIME":duration=Integer.parseInt(value);if(duration<0||duration>60000)throw new IllegalArgumentException("Invalid story duration");break;
        case "VIDEO":case "VIDEOAUTOPROCEED":page.video=asset(value);page.automatic=key.equals("VIDEOAUTOPROCEED");break;
        case "TEXTBOX":page.textbox=true;break;
        case "PAGE":
          page.text=text.toString().trim();page.background=background;page.tint=tint;page.lower=lower;page.duration=duration;
          if(!page.video.isEmpty()||!page.text.isEmpty())pages.add(page);
          if(pages.size()>64)throw new IllegalArgumentException("Too many story pages");
          page=new Page();text.setLength(0);break;
        // The original Classic loader ignored unsupported presentation hints.
        // Preserve that compatibility: a new hint must not hide every caption.
        // Paths, page counts, script size and malformed tag syntax stay bounded.
        default:break;
      }
    }
    if(pages.isEmpty())throw new IllegalArgumentException("Empty story script");
    return Collections.unmodifiableList(pages);
  }

  static String asset(String value) {
    String path=value.replace('\\','/').toLowerCase(Locale.ROOT);
    if(path.startsWith("/")||path.contains(":")||path.indexOf('\0')>=0)throw new IllegalArgumentException("Invalid story path");
    for(String part:path.split("/"))if(part.equals("..")||part.equals("."))throw new IllegalArgumentException("Invalid story path");
    return path;
  }

  /** Retain every translated caption when only an HD script was installed.
   * Use the original static page art; do not require HD video in Classic mode. */
  static String classic(String selected,String original) {
    List<Page> pages=parse(selected);
    boolean needsStatic=false;
    for(Page page:pages)if(!page.video.isEmpty()||!page.background.endsWith(".pcx"))needsStatic=true;
    if(!needsStatic)return selected.replace("\ufeff","");
    ArrayList<Page> artwork=new ArrayList<>();
    if(original!=null)for(Page page:parse(original))if(page.background.endsWith(".pcx")&&!page.tint.isEmpty())artwork.add(page);
    if(artwork.isEmpty())throw new IllegalArgumentException("Classic story artwork is unavailable");
    StringBuilder out=new StringBuilder();int index=0;
    for(Page page:pages) {
      if(page.text.isEmpty())continue;
      Page base=artwork.get(Math.min(index++,artwork.size()-1));
      out.append("</BACKGROUND ").append(base.background).append(">\n</FONTCOLOR ").append(base.tint)
          .append(">\n</").append(base.lower?"SCREENLOWERLEFT":"SCREENLEFT")
          .append(">\n</DISPLAYTIME ").append(page.duration>0?page.duration:Math.max(5000,base.duration))
          .append(">\n").append(page.text).append("\n</PAGE>\n");
    }
    if(out.length()==0)throw new IllegalArgumentException("Story contains no captions");
    return out.toString();
  }
  private StoryScript151(){}
}
