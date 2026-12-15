package org.openbw.androidtest;

import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.text.Layout;
import android.text.StaticLayout;
import android.text.TextDirectionHeuristics;
import android.text.TextPaint;
import android.text.TextUtils;
import java.io.*;
import java.nio.ByteBuffer;
import java.nio.charset.*;
import java.util.*;
import java.util.regex.*;

/** Optional imported film captions, timed against the same clock as the picture. */
final class CinematicSubtitles150 {
  static final int MAX_BYTES = 256 * 1024, MAX_CUES = 4096, MAX_TEXT = 2048;
  static final CinematicSubtitles150 EMPTY = new CinematicSubtitles150(Collections.emptyList());
  private static final Pattern TIME = Pattern.compile(
      "^(\\d{2}):([0-5]\\d):([0-5]\\d),(\\d{3})[ \\t]+-->[ \\t]+"
      + "(\\d{2}):([0-5]\\d):([0-5]\\d),(\\d{3})[ \\t]*$");
  private static final class Cue {
    final long start, end;
    final String text;
    Cue(long start, long end, String text) { this.start=start; this.end=end; this.text=text; }
  }
  private final List<Cue> cues;
  private final long[] latestEnd;
  private final TextPaint textPaint = new TextPaint(Paint.ANTI_ALIAS_FLAG);
  private final Paint panelPaint = new Paint(Paint.ANTI_ALIAS_FLAG);
  private StaticLayout layout;
  private String layoutText = "";
  private int layoutWidth;
  private float layoutHeight;

  private CinematicSubtitles150(List<Cue> source) {
    cues=Collections.unmodifiableList(new ArrayList<>(source));
    latestEnd=new long[cues.size()];
    for(int i=0;i<cues.size();i++)latestEnd[i]=Math.max(i==0?0:latestEnd[i-1],cues.get(i).end);
    textPaint.setTypeface(Typeface.create("sans-serif",Typeface.NORMAL));
    textPaint.setColor(0xffffffff);
    textPaint.setShadowLayer(1.5f,0,1,0xff000000);
    panelPaint.setColor(0xb0000000);
  }

  static CinematicSubtitles150 load(String movie) {
    if(movie==null)return EMPTY;
    String path=movie.replace('\\','/').toLowerCase(Locale.ROOT);
    if(!path.matches("smk/[a-z0-9_]+\\.(smk|webm)"))return EMPTY;
    path=path.substring(0,path.lastIndexOf('.'))+".srt";
    // The resolver exhausts this language's variants before English/other installed data.
    for(File file:GameLocales149.mediaFiles(path))try {
      if(file.length()<=0||file.length()>MAX_BYTES)continue;
      byte[] bytes;
      try(InputStream in=new FileInputStream(file);ByteArrayOutputStream out=new ByteArrayOutputStream()) {
        byte[] buffer=new byte[4096];int n;
        while((n=in.read(buffer))!=-1) {
          if(out.size()+n>MAX_BYTES)throw new IOException("Subtitle is too large");
          out.write(buffer,0,n);
        }
        bytes=out.toByteArray();
      }
      CinematicSubtitles150 parsed=parseText(GameLocales149.decodeMediaText151(file,bytes));
      if(parsed.size()>0)return parsed;
    }catch(IOException|SecurityException invalid) { /* Captions must never prevent movie playback. */ }
    return EMPTY;
  }

  static CinematicSubtitles150 parse(byte[] bytes) {
    if(bytes==null||bytes.length==0||bytes.length>MAX_BYTES)return EMPTY;
    final String decoded;
    try {
      decoded=StandardCharsets.UTF_8.newDecoder().onMalformedInput(CodingErrorAction.REPORT)
          .onUnmappableCharacter(CodingErrorAction.REPORT).decode(ByteBuffer.wrap(bytes)).toString();
    }catch(CharacterCodingException malformed) { return EMPTY; }
    return parseText(decoded);
  }
  private static CinematicSubtitles150 parseText(String decoded) {
    String normalized=decoded.replace("\r\n","\n").replace('\r','\n');
    if(normalized.startsWith("\ufeff"))normalized=normalized.substring(1);
    ArrayList<Cue> cues=new ArrayList<>();
    for(String block:normalized.trim().split("\\n[ \\t]*\\n+")) {
      String[] lines=block.split("\n",-1);int at=0;
      if(lines.length>0&&lines[0].trim().matches("[0-9]{1,9}"))at++;
      if(at>=lines.length)continue;
      Matcher time=TIME.matcher(lines[at++].trim());
      if(!time.matches())continue;
      long start=millis(time,1),end=millis(time,5);
      if(end<=start)continue;
      StringBuilder text=new StringBuilder();
      for(;at<lines.length;at++) {
        String line=lines[at].replaceAll("[\\x00-\\x08\\x0b-\\x1f\\x7f]","").trim();
        if(!line.isEmpty()) {if(text.length()>0)text.append('\n');text.append(line);}
        if(text.length()>MAX_TEXT)break;
      }
      if(text.length()==0||text.length()>MAX_TEXT)continue;
      cues.add(new Cue(start,end,text.toString()));
      if(cues.size()>MAX_CUES)return EMPTY;
    }
    if(cues.isEmpty())return EMPTY;
    Collections.sort(cues,Comparator.comparingLong(cue->cue.start));
    return new CinematicSubtitles150(cues);
  }

  private static long millis(Matcher m,int n) {
    return ((Long.parseLong(m.group(n))*60+Long.parseLong(m.group(n+1)))*60
        +Long.parseLong(m.group(n+2)))*1000+Long.parseLong(m.group(n+3));
  }
  int size() { return cues.size(); }

  String textAt(double milliseconds) {
    if(!Double.isFinite(milliseconds)||milliseconds<0||cues.isEmpty())return "";
    int low=0,high=cues.size();
    while(low<high) {int mid=(low+high)>>>1;if(cues.get(mid).start<=milliseconds)low=mid+1;else high=mid;}
    ArrayList<String> active=new ArrayList<>();
    for(int i=low-1;i>=0&&latestEnd[i]>milliseconds;i--) {
      Cue cue=cues.get(i);
      if(cue.end>milliseconds) {active.add(cue.text);if(active.size()==8)break;}
    }
    Collections.reverse(active);
    return String.join("\n",active);
  }

  private StaticLayout layout(String text,int width) {
    return StaticLayout.Builder.obtain(text,0,text.length(),textPaint,width)
        .setAlignment(Layout.Alignment.ALIGN_CENTER).setIncludePad(false)
        .setTextDirection(TextDirectionHeuristics.FIRSTSTRONG_LTR)
        .setBreakStrategy(Layout.BREAK_STRATEGY_SIMPLE).setMaxLines(6)
        .setEllipsize(TextUtils.TruncateAt.END).build();
  }

  void draw(Canvas canvas,RectF picture,double milliseconds) {
    String text=textAt(milliseconds);
    if(text.isEmpty()||picture==null||picture.width()<40||picture.height()<40)return;
    int width=Math.max(1,(int)(picture.width()*.88f));
    if(layout==null||!text.equals(layoutText)||layoutWidth!=width||layoutHeight!=picture.height()) {
      float size=Math.max(10,Math.min(18,picture.height()*.055f));
      textPaint.setTextSize(size);layout=layout(text,width);
      while(layout.getHeight()>picture.height()*.40f&&size>10) {
        size=Math.max(10,size-1);textPaint.setTextSize(size);layout=layout(text,width);
      }
      layoutText=text;layoutWidth=width;layoutHeight=picture.height();
    }
    float padding=4,margin=Math.max(6,picture.height()*.035f);
    float left=picture.left+(picture.width()-width)/2f;
    float top=Math.max(picture.top+padding,picture.bottom-margin-padding-layout.getHeight());
    canvas.save();
    canvas.clipRect(picture.left,picture.top,picture.right,picture.bottom);
    canvas.drawRoundRect(new RectF(left-padding,top-padding,left+width+padding,
        Math.min(picture.bottom,top+layout.getHeight()+padding)),3,3,panelPaint);
    canvas.translate(left,top);
    // Authored dialogue is literal: app/menu language must not translate it again.
    layout.draw(canvas);
    canvas.restore();
  }
}
