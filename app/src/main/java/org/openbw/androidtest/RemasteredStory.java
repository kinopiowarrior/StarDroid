package org.openbw.androidtest;

import android.graphics.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;

/** Plays the installed campaign scripts, including their animated transition pages. */
final class RemasteredStory implements AutoCloseable {
  static final class Page extends StoryScript151.Page { }

  static List<Page> parse(String script) {
    ArrayList<Page> pages=new ArrayList<>();
    for(StoryScript151.Page source:StoryScript151.parse(script)) {
      Page page=new Page();page.video=source.video;page.background=source.background;page.tint=source.tint;page.text=source.text;
      page.automatic=source.automatic;page.lower=source.lower;page.textbox=source.textbox;page.duration=source.duration;pages.add(page);
    }
    return Collections.unmodifiableList(pages);
  }

  private static String asset(String path) { return StoryScript151.asset(path); }

  static String locale(String language) {
    switch(language==null?"en":language) {
      case "en":return "enus";case "de":return "dede";case "fr":return "frfr";
      case "es":return "eses";case "es-MX":return "esmx";case "it":return "itit";
      case "pt":case "pt-BR":return "ptbr";case "pl":return "plpl";case "ru":return "ruru";
      case "ko":return "kokr";case "ja":return "jajp";case "zh":return "zhcn";case "zh-TW":return "zhtw";
      default:return "";
    }
  }

  static RemasteredStory open(String opening,NativeArt art,int archive,String language) {
    String locale=locale(language);if(locale.isEmpty()||!RemasteredArt.enabled())return null;
    String path=asset(opening).replaceFirst("\\.txt$","_hd.txt");
    LinkedHashSet<File> candidates=new LinkedHashSet<>(GameLocales149.storyFiles151(opening,true));
    for(String tag:new String[]{locale,"enus"})for(String variant:new String[]{path,asset(opening)})
      candidates.add(RemasteredArt.file("locales/"+tag+"/assets/"+variant));
    for(File script:candidates) {
      if(script==null||script.length()>262144)continue;
      try(FileInputStream in=new FileInputStream(script)) {
        List<Page> pages=parse(GameLocales149.decodeMediaText151(script,NativeData.read(in,262144)));
        boolean complete=true;
        for(Page page:pages)if(!page.video.isEmpty()&&RemasteredArt.file(page.video)==null){complete=false;break;}
        if(complete)return new RemasteredStory(pages,art,archive);
        // Keep the selected translation when its optional video is absent.
        // The static story path can display those same captions.
        return null;
      } catch(Exception unavailable) { /* Try the next actually installed language. */ }
    }
    return null;
  }

  final List<Page> pages;
  private NativeArt art;
  private final int archive;
  private NativeArt.Font defaultFont;
  private NativeArt.Font font;
  private NativeArt.PCX background;
  private Hd2Movie movie;
  private Bitmap previousPicture;
  private int index;
  private double elapsed,readyElapsed;
  private boolean ready,closed;
  private Caption caption;
  private CarbotTheater148 theater148;
  private boolean captionTheater148;
  private static final Paint SHADE = new Paint();
  static final int TEXT_COLOR = 0xffb4ff00;
  static { SHADE.setColor(0xa8000000); }

  private RemasteredStory(List<Page> pages,NativeArt art,int archive) {
    this.pages=pages;this.art=art;this.archive=archive;
    fonts141();
    enter();
  }

  private void fonts141() {
    NativeArt.PCX colors=art.pcx("glue/palnl/tfont.pcx",false,-1),pal=art.pcx("glue/palnl/backgnd.pcx",false,-1);
    defaultFont=art.font("16",colors,pal.palette,1).presentation(false).withColor(TEXT_COLOR);
    theater148=CarbotTheater148.open();
  }

  void refreshGraphics141(NativeArt replacement) {
    if(closed)return;
    art=replacement;
    fonts141();
    double elapsedBefore=elapsed,readyBefore=readyElapsed;
    previousPicture=null;
    enter();
    elapsed=elapsedBefore;readyElapsed=readyBefore;
    // The page and reading position stay fixed while its new decoder prepares
    // that same frame. No campaign command or transition is replayed.
  }

  private void enter() {
    if(movie!=null){movie.close();movie=null;}
    background=null;caption=null;elapsed=readyElapsed=0;ready=false;font=defaultFont;
    if(index>=pages.size())return;
    Page page=pages.get(index);
    if(!page.video.isEmpty()) {
      try {
        movie=new Hd2Movie(RemasteredArt.file(page.video),1280,720);
        movie.prepareFrame(0,false);
      }catch(RuntimeException unavailable) { }
    } else {
      try {
        background=new NativeArt.PCX(NativeBridge.asset(archive,page.background),false,-1);
        RemasteredArt.pcx(page.background,background);
        NativeArt.PCX colors=new NativeArt.PCX(NativeBridge.asset(archive,page.tint),false,-1);
        font=art.font("16",colors,background.palette,1).presentation(false).withColor(TEXT_COLOR);
      } catch(RuntimeException unavailable) { }
      ready=true;
    }
  }

  boolean tick(double delta) {
    if(closed||index>=pages.size())return true;
    double dt=Math.max(0,Math.min(250,delta));elapsed+=dt;if(ready)readyElapsed+=dt;
    Page page=pages.get(index);
    if(!page.video.isEmpty()) {
      if(movie==null||movie.failed()) {
        ready=true;
        // Never strand a silent transition on a damaged optional movie.
        if(page.automatic&&elapsed>=400)return next();
      } else if(page.automatic&&ready&&movie.durationMs()>0&&readyElapsed>=captionDuration(movie.durationMs()))return next();
      // DISPLAYTIME 0 pages explicitly wait for the reader; only AUTO pages advance.
      if(page.duration>0&&readyElapsed>=captionDuration(page.duration))return next();
    } else if(readyElapsed>=captionDuration(Math.max(1000,page.duration))+800)return next();
    return false;
  }

  private double captionDuration(double requested) {
    return Math.max(requested,caption==null?0:caption.readingDuration());
  }

  boolean next() {
    if(closed)return true;
    if(++index>=pages.size()){close();return true;}
    // Keep the last *presented* picture across a cold decoder handoff,
    // including repeated skips before an intermediate clip has drawn.
    if (movie != null) {
      Bitmap shown = movie.lastPresentedPicture();
      if (shown != null) previousPicture = shown;
    } else if (background != null && readyElapsed >= 400
        && readyElapsed <= captionDuration(Math.max(1000,pages.get(index-1).duration))+400) {
      previousPicture = RemasteredArt.fullBackdrop137(background.image);
    }
    enter();return false;
  }

  void draw(Canvas canvas) { draw(canvas, 640); }

  void draw(Canvas canvas, float viewportWidth) {
    if(closed||index>=pages.size())return;
    float width=FrontendViewport131.storyWidth(viewportWidth);
    Page page=pages.get(index);
    // Classic mode does not recreate an already-open HD story. Release the
    // optional frame immediately when that presentation is disabled.
    if(!RemasteredArt.carbot141())theater148=null;
    CarbotTheater148 theater=theater148;
    if(!page.text.isEmpty()&&(caption==null||caption.viewportWidth!=width||captionTheater148!=(theater!=null))) {
      caption=theater==null?new Caption(font,page.text,width):new Caption(font,page.text,width,theater.caption(width));
      captionTheater148=theater!=null;
    }
    if(theater!=null)theater.clearScreen(canvas,width);
    if(!page.video.isEmpty()) {
      // Authored illustrations and their transitions are one 16:9 composition.
      // Fit the whole composition inside the display independently of the caption.
      RectF frame=theater==null?fit(width,16,9):theater.artwork(width,16,9);
      if(movie!=null&&movie.draw(canvas,frame.left,frame.top,frame.width(),frame.height(),
          readyElapsed,false,NativeArt.PIXELS)) {
        ready=true;
        previousPicture=null;
      } else if (previousPicture!=null) {
        drawPreviousPicture(canvas,width,theater);
      }
      if(caption!=null)caption.draw(canvas,font,readyElapsed);
      if(theater!=null)theater.draw(canvas,width);
    } else {
      float alpha=(float)Math.min(1,Math.min(readyElapsed/400,(captionDuration(Math.max(1000,page.duration))+800-readyElapsed)/400));
      float left=FrontendViewport131.left(width);
      boolean samePicture = readyElapsed < 400 ? sameArtwork(index-1,page) : sameArtwork(index+1,page);
      if(alpha<1 && samePicture && background!=null)
        drawArtwork(canvas,background.image,width,theater);
      if(previousPicture!=null) {
        if (alpha < 1) drawPreviousPicture(canvas,width,theater);
        else previousPicture=null;
      }
      int layer=canvas.saveLayerAlpha(left,0,640-left,480,Math.max(0,Math.min(255,Math.round(alpha*255))));
      if(background!=null)drawArtwork(canvas,background.image,width,theater);
      if(caption!=null)caption.draw(canvas,font,readyElapsed);
      canvas.restoreToCount(layer);
      if(theater!=null)theater.draw(canvas,width);
    }
  }

  private boolean sameArtwork(int neighbor,Page page) {
    return neighbor >= 0 && neighbor < pages.size() && pages.get(neighbor).video.isEmpty()
        && page.background.equals(pages.get(neighbor).background);
  }

  private void drawPreviousPicture(Canvas canvas,float width,CarbotTheater148 theater) {
    int w=previousPicture.getWidth(),h=previousPicture.getHeight();
    RectF bounds=theater==null?fit(width,w,h):theater.artwork(width,w,h);
    canvas.drawBitmap(previousPicture,null,bounds,NativeArt.PIXELS);
  }

  static RectF fit(float viewportWidth,float imageWidth,float imageHeight) {
    float scale=Math.min(viewportWidth/imageWidth,480/imageHeight);
    float width=imageWidth*scale,height=imageHeight*scale;
    return new RectF(320-width/2,240-height/2,320+width/2,240+height/2);
  }

  static void drawArtwork(Canvas canvas,Bitmap bitmap,float viewportWidth) {
    drawArtwork(canvas,bitmap,viewportWidth,null);
  }

  static void drawArtwork(Canvas canvas,Bitmap bitmap,float viewportWidth,CarbotTheater148 theater) {
    Bitmap source=RemasteredArt.fullBackdrop137(bitmap);
    RectF frame=theater==null?fit(viewportWidth,source.getWidth(),source.getHeight())
        :theater.artwork(viewportWidth,source.getWidth(),source.getHeight());
    canvas.drawBitmap(source,null,frame,NativeArt.PIXELS);
  }

  static final class Caption {
    static final float TOP=360,BOTTOM=470,PADDING=10,SCROLL_PER_MS=.007f;
    static final double START_HOLD=3000,END_HOLD=3000;
    final float viewportWidth,left,right,top,bottom,height,maxScroll;
    final int width,lineHeight;
    final List<String> lines;
    Caption(NativeArt.Font font,String text,float viewportWidth) {
      this(font,text,viewportWidth,bounds(viewportWidth));
    }
    private static RectF bounds(float viewportWidth) {
      float inset=Math.max(32,viewportWidth*.1f);
      return new RectF((640-viewportWidth)/2+inset,TOP,(640+viewportWidth)/2-inset,BOTTOM);
    }
    Caption(NativeArt.Font font,String text,float viewportWidth,RectF bounds) {
      this.viewportWidth=viewportWidth;
      left=bounds.left;right=bounds.right;top=bounds.top;bottom=bounds.bottom;
      width=Math.max(1,(int)(right-left-2*PADDING));
      lineHeight=Math.max(22,font.height+6);
      lines=font.lines(text,width);height=lines.size()*lineHeight;
      int visibleLines=Math.max(1,(int)((bottom-top-2*PADDING)/lineHeight));
      // Stop on a full line so the final reading pause has no clipped heading
      // or fragment at the top edge. Intermediate frames still scroll smoothly.
      maxScroll=Math.max(0,(lines.size()-visibleLines)*lineHeight);
    }
    float scroll(double time) {
      return (float)Math.max(0,Math.min(maxScroll,(time-START_HOLD)*SCROLL_PER_MS));
    }
    double readingDuration() {
      return START_HOLD+maxScroll/SCROLL_PER_MS+END_HOLD;
    }
    void draw(Canvas canvas,NativeArt.Font font,double time) {
      float alpha=(float)Math.min(1,Math.max(0,(time-200)/300));
      int layer=canvas.saveLayerAlpha(left,top,right,bottom,Math.round(alpha*255));
      canvas.drawRect(left,top,right,bottom,SHADE);
      canvas.save();canvas.clipRect(left+PADDING,top+PADDING,right-PADDING,bottom-PADDING);
      float offset=scroll(time);
      int first=Math.max(0,(int)(offset/lineHeight));
      int end=Math.min(lines.size(),first+(int)Math.ceil((bottom-top-2*PADDING)/lineHeight)+1);
      for(int i=first;i<end;i++)font.draw(canvas,lines.get(i),left+PADDING,
          top+PADDING+i*lineHeight-offset,width,0,2,lineHeight);
      canvas.restore();canvas.restoreToCount(layer);
    }
  }

  public void close() {closed=true;previousPicture=null;theater148=null;if(movie!=null){movie.close();movie=null;}}
}
