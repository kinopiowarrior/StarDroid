package org.openbw.androidtest;

import android.graphics.*;
import java.util.*;

/** Race-specific original score artwork, BIN geometry and shaded UI fonts. */
final class NativeResults {
  final NativeArt.Dialog layout;
  final NativeArt.PCX background, main, inset, scorebox, tabArt;
  final NativeArt.Font tiny, small, medium, large, title;
  final boolean won, observer;
  final int themeRace;
  final ResultFrame162 frame162;
  final Bitmap notch167;
  final Rect notchSource167;
  final int notchAnchor167;
  final int notchOffsetX168,notchOffsetY168;
  Bitmap composedFrame167;
  boolean composedSmooth167;
  Paint compositionPaint167;
  final Map<Integer,int[]> originalBounds162=new HashMap<>();
  float viewport162=-1;
  boolean hdLayout162;
  RectF mainBounds162=new RectF(0,0,640,480);
  private static final float FOOTER_GAP164 = 6;
  final int outcome;
  boolean canSave, exiting, enterSoundPlayed;
  ResultTally224 tally;
  final Bitmap[][] barParts=new Bitmap[12][6];
  String playerName = "Player";
  final String[] slotNames = new String[8];
  final String[] authoredNames105 = new String[8];
  final List<String> factionNames = new ArrayList<String>();
  final List<Integer> cpuDifficulties117 = new ArrayList<Integer>();
  final List<int[]> rows = new ArrayList<int[]>();
  int elapsed;
  void rank225() {
    ResultTally224.rank226(rows, factionNames, cpuDifficulties117, tab);
  }
  int tab = 0, hot = -1;
  double animationElapsed = 0;
  final Paint paint = new Paint();
  final MenuHotkeys menuHotkeys=new MenuHotkeys();
  final Map<Integer,String> buttonCaptions=new HashMap<>();

  NativeResults(NativeArt art, int race, boolean victory, String raw) {
    this(art,race,victory?1:2,raw);
  }

  NativeResults(NativeArt art, int race, int outcome, String raw) {
    this(art,race,outcome,raw,outcome==4);
  }

  NativeResults(NativeArt art, int race, int outcome, String raw, boolean observer) {
    this.outcome=outcome;this.observer=observer;won=observer||outcome==1;
    themeRace=Math.max(0,Math.min(2,race));
    String key = new String[] {"z", "t", "p"}[Math.max(0, Math.min(2, race))] + (won ? "v" : "d"),
        pal = "glue/pal" + key + "/", prefix = "glue/score" + key + "/";
    background = art.pcx(pal + "backgnd.pcx", false, -1);
    NativeArt.PCX tint = art.pcx(pal + "tfont.pcx", false, -1);
    int glass = art.pcx(pal + "teffect.pcx", false, -1).pixels[1] & 255;
    main = resultPanel167(art, prefix + "pmain.pcx", glass, background.palette, true);
    inset = resultPanel167(art, prefix + "pinset.pcx", glass, background.palette, true);
    scorebox = resultPanel167(art, prefix + "scorebox.pcx", glass, background.palette, false);
    tabArt = resultPanel167(art, prefix + "untab.pcx", glass, background.palette, false);
    byte[] bars=art.read(prefix+"iscore.grp");
    for(int color=0;color<12;color++)for(int part=0;part<6;part++)barParts[color][part]=NativeArt.grp(bars,6+color*6+part,background.palette,true,false);
    // Match the glue menus' inter-glyph spacing, including the fallback font.
    tiny = art.font("8", tint, background.palette, 1).presentation(false);
    small = art.font("10", tint, background.palette, 1).presentation(false);
    medium = art.font("14", tint, background.palette, 1).presentation(false);
    large = art.font("16", tint, background.palette, 1).presentation(false);
    title = art.font("16x", tint, background.palette, 1).presentation(true);
    layout = new NativeArt.Dialog(art.read("rez/gluscore.bin"));
    placeReplayButton160();
    NativeArt.Widget time = layout.get(9);
    if (time != null) { time.x=36; time.y=438; time.w=206; time.h=28; }
    for(NativeArt.Widget widget:layout.widgets)
      originalBounds162.put(widget.id,new int[]{widget.x,widget.y,widget.w,widget.h});
    Bitmap hdMain=RemasteredArt.enabled()?RemasteredArt.replacement(main.image):null;
    frame162=hdMain==null?null:ResultFrame162.inspect(hdMain);
    if(frame162!=null&&frame162.canJoin168()
        && (853d/480d)*frame162.height*frame162.height<=4*1024*1024) {
      int edge=Math.max(3,Math.round(7*frame162.height/480f));
      // The score header already contains the exact authored concave bevel.
      // Rotate the bottom-left gutter corner; converting a convex footer cap
      // by changing its glass leaves the metal on the wrong side of the turn.
      int gutter=frame162.tabRailLeft168[0];
      int x=2*gutter-frame162.tabs.get(0)[0],y=frame162.tabBottom167-1;
      notchSource167=new Rect(Math.max(0,x-edge),Math.max(0,y-2*edge),
          Math.min(frame162.width,gutter+1),Math.min(frame162.height,y+edge));
      notch167=ResultsPanel167.rotateClockwise168(hdMain,notchSource167);
      notchAnchor167=x;
      // Match the bright/dim red rows, not just the two-pixel rail's extent.
      // The inner corner's bright rail is one pixel before each detected end.
      notchOffsetX168=notchSource167.bottom-y;
      notchOffsetY168=x-1-notchSource167.left;
    } else {notchSource167=null;notch167=null;notchAnchor167=0;notchOffsetX168=notchOffsetY168=0;}
    String[] lines = raw.split("\n");
    elapsed = PlayerStatistics195.displaySeconds243(NativeHud.number(lines[0].split("\t"), 1, 0));
    for (int i = 1; i < lines.length && rows.size() < 8; i++) {
      String[] fields = lines[i].split("\t", -1);
      if (fields.length < 16) continue;
      int[] row = new int[19];
      for (int j = 0; j < row.length; j++) row[j] = NativeHud.number(fields, j, 0);
      rows.add(row);
      factionNames.add(fields.length > 19 ? NativeArt.clean(fields[19]).trim() : "");
      int difficulty=NativeHud.number(fields,20,-1);
      cpuDifficulties117.add(difficulty>=0&&difficulty<4?difficulty:-1);
    }
  }

  private static NativeArt.PCX resultPanel167(NativeArt art,String path,int glass,
      int[] expectedPalette,boolean fillPanel) {
    // A private copy avoids changing the shared menu cache or another screen.
    // Do not assign glass alpha before verifying the palette: old converted
    // imports can use this index for an unrelated piece of metal.
    NativeArt.PCX panel=new NativeArt.PCX(art.read(path),true,-1);
    RemasteredArt.pcx(path,panel);
    Bitmap hd=RemasteredArt.replacement(panel.image);
    panel.image=ResultsPanel167.classic(panel,glass,expectedPalette,fillPanel);
    if(hd!=null)RemasteredArt.register(panel.image,path.endsWith("/pinset.pcx")
        ?ResultsPanel167.inset168(hd):ResultsPanel167.modern(hd,fillPanel));
    return panel;
  }

  private void placeReplayButton160() {
    NativeArt.Widget ok = layout.get(7), save = layout.get(61);
    if (ok == null || save == null) return;
    // Converted score dialogs can place Save Replay in the score table. Its
    // caption and input target belong together in the footer beside OK.
    save.w = Math.min(210, Math.max(1, ok.x - 10));
    save.x = ok.x - 10 - save.w;
    save.y = ok.y;
    save.h = ok.h;
    save.rx = save.ry = 0;
    save.rx2 = save.w - 1;
    save.ry2 = save.h - 1;
  }

  static int presentationRace162(int currentRace, boolean observer, String raw, int randomRace) {
    int fallback=Math.max(0,Math.min(2,currentRace));
    if(!observer)return fallback;
    String[] lines=raw==null?new String[0]:raw.split("\n");
    // Optional presentation-only survivor mask. Observer automatic game-over
    // deliberately does not change players' deterministic victory states.
    int survivors=lines.length==0?0:NativeHud.number(lines[0].split("\t",-1),2,0);
    int present=0,alive=0;
    for(int i=1;i<lines.length;i++) {
      String[] fields=lines[i].split("\t",-1);
      if(fields.length<19)continue;
      int state=NativeHud.number(fields,17,-1),race=NativeHud.number(fields,1,-1);
      int slot=NativeHud.number(fields,16,-1);
      if(race<0||race>2||slot<0||slot>=8)continue;
      present|=1<<race;
      // Victory and victory-with-continuation are explicit winners. A draw,
      // departure or defeat must never become a winner by numeric ordering.
      if(state==3||state==4)return race;
      if((survivors&(1<<slot))!=0)alive|=1<<race;
    }
    int choices=alive!=0?alive:present;
    if(choices==0)return fallback; // Invalid/empty metadata: keep the known theme.
    int pick=Math.floorMod(randomRace,Integer.bitCount(choices));
    for(int race=0;race<3;race++)if((choices&(1<<race))!=0&&pick--==0)return race;
    return fallback;
  }

  private void bounds162(int id,float x,float y,float width,float height) {
    NativeArt.Widget w=layout.get(id);if(w==null)return;
    w.x=Math.round(x);w.y=Math.round(y);w.w=Math.max(1,Math.round(width));w.h=Math.max(1,Math.round(height));
    w.rx=w.ry=0;w.rx2=w.w-1;w.ry2=w.h-1;
  }

  void placeForViewport162(float viewport) {
    viewport=Math.max(640,Math.min(853,viewport));
    boolean hd=RemasteredArt.enabled()&&RemasteredArt.replacement(main.image)!=null;
    if(viewport162==viewport&&hdLayout162==hd)return;viewport162=viewport;hdLayout162=hd;
    composedFrame167=null;
    for(Map.Entry<Integer,int[]> entry:originalBounds162.entrySet()) {
      int[] a=entry.getValue();bounds162(entry.getKey(),a[0],a[1],a[2],a[3]);
    }
    if(frame162==null||!hd){mainBounds162=new RectF(0,0,640,480);return;}
    // The authored HD artwork includes a large left scenery gutter and a
    // detached third footer. Reuse its metal/red frame, but give the score
    // window the same joined elapsed-time leg as Classic.
    float unit=frame162.height/480f,vertical=1f;
    mainBounds162=new RectF((640-viewport)/2,0,(640+viewport)/2,480);
    float left=frameX163(frame162.bodyLeft+16*unit);
    float right=frameX163(frame162.bodyRight-6*unit);
    float ratio=(right-left)/588f;
    for(int id=8;id<=60;id++) {
      if(id==9)continue;int[] old=originalBounds162.get(id);if(old==null)continue;
      bounds162(id,left+(old[0]-30)*ratio,old[1],old[2]*ratio,old[3]);
    }
    for(int i=0;i<4;i++) {
      int[] tab=frame162.tabs.get(i);
      bounds162(3+i,frameX163(tab[0]+unit),frame162.tabY/unit+1,
          frameX163(tab[1]-unit)-frameX163(tab[0]+unit),28);
    }
    NativeArt.Widget first=layout.get(3);
    float titleLeft=mainBounds162.left+26;
    bounds162(2,titleLeft,14,Math.max(70,first.x-titleLeft-8),28);
    int n=frame162.footer.size();int[] save=frame162.footer.get(n-2),ok=frame162.footer.get(n-1);
    bounds162(61,frameX163(save[0]+2*unit),frame162.footerY/unit+2,
        frameX163(save[1]-2*unit)-frameX163(save[0]+2*unit),30);
    bounds162(7,frameX163(ok[0]+2*unit),frame162.footerY/unit+2,
        frameX163(ok[1]-2*unit)-frameX163(ok[0]+2*unit),30);
    float timeLeft=left+6*ratio,timeRight=frameX163(save[0])-FOOTER_GAP164-10;
    bounds162(9,timeLeft,frame162.footerY/unit+6,Math.max(1,timeRight-timeLeft),28);
    if(frame162.footer.size()==3&&notch167==null) {
      // Unknown/custom fill: retain the complete authored layout, rather than
      // infer a corner mask that could erase artwork.
      int[] authoredTime=frame162.footer.get(0);
      bounds162(9,frameX163(authoredTime[0]+8*unit),frame162.footerY/unit+6,
          frameX163(authoredTime[1]-8*unit)-frameX163(authoredTime[0]+8*unit),28);
    }
  }

  float frameX163(float sourceX) {
    float unit=frame162.height/480f;
    float left=mainBounds162.left+14,right=mainBounds162.right-14;
    if(sourceX<frame162.bodyLeft)return left+(sourceX-frame162.bodyLeft)/unit;
    return left+(sourceX-frame162.bodyLeft)*(right-left)/(frame162.bodyRight-frame162.bodyLeft);
  }

  private void frameSlice163(Canvas canvas,Bitmap source,int l,int t,int r,int b,
      float x,float y,float right,float bottom) {
    if(r>l&&b>t&&right>x&&bottom>y)
      canvas.drawBitmap(source,new Rect(l,t,r,b),new RectF(x,y,right,bottom),
          compositionPaint167==null?NativeArt.PIXELS:compositionPaint167);
  }

  private void mappedSlice163(Canvas canvas,Bitmap source,int l,int t,int r,int b) {
    float unit=frame162.height/480f;
    if(l<frame162.bodyLeft&&r>frame162.bodyLeft) {
      mappedSlice163(canvas,source,l,t,frame162.bodyLeft,b);
      mappedSlice163(canvas,source,frame162.bodyLeft,t,r,b);
    } else frameSlice163(canvas,source,l,t,r,b,frameX163(l),t/unit,frameX163(r),b/unit);
  }

  private void drawHdFrame163(Canvas canvas,Bitmap source) {
    ResultFrame162 f=frame162;float unit=f.height/480f;
    // A joined two-button panel already contains the authored return corner.
    // Rebuilding it cuts off that artwork and duplicates its translucent fill.
    if(f.footer.size()==2||notch167==null) {mappedSlice163(canvas,source,0,0,f.width,f.height);return;}
    boolean smooth=NativeArt.PIXELS.isFilterBitmap();
    if(composedFrame167==null||composedSmooth167!=smooth) {
      // The results frame is static. Compose once at the artwork's density,
      // then reuse it during score counting and slide animations.
      int width=Math.max(1,Math.round((mainBounds162.right-mainBounds162.left)*unit));
      Bitmap composed=Bitmap.createBitmap(width,f.height,Bitmap.Config.ARGB_8888);
      Canvas target=new Canvas(composed);target.scale(unit,unit);target.translate(-mainBounds162.left,0);
      Paint copy=new Paint();copy.setFilterBitmap(smooth);copy.setDither(false);
      copy.setXfermode(new PorterDuffXfermode(PorterDuff.Mode.SRC));
      compositionPaint167=copy;
      try {
        drawHdBody168(target,source);
      } finally {compositionPaint167=null;}
      composedFrame167=composed;composedSmooth167=smooth;
    }
    canvas.drawBitmap(composedFrame167,null,mainBounds162,NativeArt.PIXELS);
  }

  private float snap168(float x) {
    float unit=frame162.height/480f;
    return Math.round(x*unit)/unit;
  }

  private void repeatRail168(Canvas canvas,Bitmap source,Rect rail,
      float left,float top,float right,float bottom) {
    float unit=frame162.height/480f;
    int remaining=Math.max(0,Math.round((right-left)*unit)),at=0;
    while(remaining>0) {
      int width=Math.min(remaining,rail.right-rail.left);
      if(width<=0)return;
      frameSlice163(canvas,source,rail.left,rail.top,rail.left+width,rail.bottom,
          left+at/unit,top,left+(at+width)/unit,bottom);
      at+=width;remaining-=width;
    }
  }

  private void drawHdBody168(Canvas canvas,Bitmap source) {
    ResultFrame162 f=frame162;float unit=f.height/480f;
    int edge=Math.max(3,Math.round(7*unit)),seam=f.bodyBottom-edge;
    int[] first=f.footer.get(0),save=f.footer.get(f.footer.size()-2);
    // Find the actual transparent gap beside Save Replay. The saturated red
    // anchor is inside the bevel; cutting at that anchor deletes its metal.
    int sampleY=(f.footerY+f.footerBottom)/2,saveOuter=save[0];
    while(saveOuter>first[1]&&(source.getPixel(saveOuter-1,sampleY)>>>24)!=0)saveOuter--;
    int rightOuter=f.bodyRight,sampleBodyY=f.height/2;
    while(rightOuter+1<f.width&&(source.getPixel(rightOuter+1,sampleBodyY)>>>24)!=0)rightOuter++;
    float left=snap168(frameX163(f.bodyLeft));
    float saveLeft=snap168(frameX163(saveOuter));
    float legRight=snap168(saveLeft-FOOTER_GAP164-(rightOuter-f.bodyRight+1)/unit);
    float top=seam/unit,bottom=f.footerBottom/unit;
    // Top ornament and the complete Save/OK portion retain their source art.
    mappedSlice163(canvas,source,0,0,f.width,seam);
    mappedSlice163(canvas,source,saveOuter,seam,f.width,f.height);
    // Extend only flat glass. No compressed metal or button-return loops are
    // allowed in the elapsed-time leg.
    int glassX=(f.bodyLeft+f.bodyRight)/2,glassY=f.bodyBottom-3*edge;
    frameSlice163(canvas,source,glassX,glassY,glassX+1,glassY+1,
        left,top,saveLeft,f.bodyBottom/unit);
    frameSlice163(canvas,source,glassX,glassY,glassX+1,glassY+1,
        left,f.bodyBottom/unit,legRight,bottom);
    // Complete, source-density corners. The last footer supplies an isolated
    // bottom-right cap; the main body's right edge continues into the footer
    // and is not a complete cap.
    frameSlice163(canvas,source,first[0]-edge,f.footerBottom-edge,
        first[0]+edge,f.footerBottom+edge,
        left-edge/unit,bottom-edge/unit,left+edge/unit,bottom+edge/unit);
    frameSlice163(canvas,source,f.bodyRight-edge,f.footerBottom-edge,
        f.bodyRight+edge,f.footerBottom+edge,
        legRight-edge/unit,bottom-edge/unit,legRight+edge/unit,bottom+edge/unit);
    // Repeat a straight authored bottom rail at native density. The old
    // donor crossed the decorative return loops above three separate buttons.
    repeatRail168(canvas,source,new Rect(first[0]+edge,f.footerBottom-edge,
        first[1]-edge,f.footerBottom+edge),left+edge/unit,bottom-edge/unit,
        legRight-edge/unit,bottom+edge/unit);
    int verticalY=f.height/2;
    int leftHeight=Math.max(0,Math.round((bottom-edge/unit-top)*unit));
    frameSlice163(canvas,source,f.bodyLeft-edge,verticalY,f.bodyLeft+edge,verticalY+leftHeight,
        left-edge/unit,top,left+edge/unit,bottom-edge/unit);
    float capTop=(f.bodyBottom-notchOffsetY168)/unit;
    float capBottom=capTop+notch167.getHeight()/unit;
    int rightHeight=Math.max(0,Math.round((bottom-edge/unit-capBottom)*unit));
    frameSlice163(canvas,source,f.bodyRight-edge,verticalY,f.bodyRight+edge,verticalY+rightHeight,
        legRight-edge/unit,capBottom,legRight+edge/unit,bottom-edge/unit);
    // SRC preserves the authored cutout and avoids double-blending glass.
    RectF cap=new RectF(legRight-notchOffsetX168/unit,capTop,
        legRight+(notch167.getWidth()-notchOffsetX168)/unit,capBottom);
    canvas.drawBitmap(notch167,null,cap,compositionPaint167);
  }

  /** Read the authored red frame anchors once, before any text is drawn.
   * Validated structural constraints prevent arbitrary textured pixels from
   * becoming controls. Missing/custom artwork falls back to one 640x480 plane.
   */
  static final class ResultFrame162 {
    int width,height,bodyLeft,bodyRight,bodyBottom,tabY,footerY,footerBottom,tabBottom167;
    int[] tabRailLeft168;
    List<int[]> tabs,footer;
    boolean canJoin168() {
      if(footer.size()!=3||tabRailLeft168==null)return false;
      int edge=Math.max(3,Math.round(7*height/480f));
      int gutter=tabRailLeft168[0],x=2*gutter-tabs.get(0)[0],y=tabBottom167-1;
      // Unknown packs retain their whole authored panel if any donor would
      // cross an edge or include another footer's artwork.
      return bodyLeft>=edge&&bodyRight+edge<=width&&footerBottom+edge<=height
          &&bodyBottom>3*edge&&footerBottom-bodyBottom>2*edge
          &&footer.get(0)[0]>=edge&&footer.get(0)[1]-footer.get(0)[0]>2*edge
          &&footer.get(1)[0]-footer.get(0)[1]>edge
          &&x>=edge&&y>=2*edge&&gutter+1<width&&y+edge<=height;
    }
    static boolean red(int c) {
      int r=(c>>>16)&255,g=(c>>>8)&255,b=c&255;
      return (c>>>24)>40&&r>=36&&r>g*2&&r>b*2;
    }
    static List<int[]> runs(int[] pixels,int width,int row,int minimum) {
      List<int[]> result=new ArrayList<>();int start=-1,last=-1;
      for(int x=0;x<=width+2;x++) {
        if(x<width&&red(pixels[row*width+x])){if(start<0)start=x;last=x;}
        if(start>=0&&x-last>2){if(last-start+1>=minimum)result.add(new int[]{start,last+1});start=-1;}
      }
      return result;
    }
    static ResultFrame162 inspect(Bitmap bitmap) {
      int w=bitmap.getWidth(),h=bitmap.getHeight();if(w<640||h<400)return null;
      int[] pixels=new int[w*h];bitmap.getPixels(pixels,0,w,0,0,w,h);
      ResultFrame162 frame=new ResultFrame162();frame.width=w;frame.height=h;
      int best=0;
      for(int y=h/60;y<h/12;y++) {
        List<int[]> runs=runs(pixels,w,y,Math.max(20,h/14));if(runs.size()!=4)continue;
        int sum=0;for(int[] r:runs)sum+=r[1]-r[0];
        if(sum>best){best=sum;frame.tabs=runs;frame.tabY=y;}
      }
      best=0;
      for(int y=h*88/100;y<h*96/100;y++) {
        List<int[]> runs=runs(pixels,w,y,Math.max(30,h/10));if(runs.size()<2||runs.size()>3)continue;
        int sum=0;for(int[] r:runs)sum+=r[1]-r[0];
        if(frame.footer==null){best=sum;frame.footer=runs;frame.footerY=y;}
        else if(y-frame.footerY<h/50&&sum>best){best=sum;frame.footer=runs;frame.footerY=y;}
      }
      frame.bodyLeft=w;frame.bodyRight=-1;
      for(int x=0;x<w;x++) {
        int count=0;for(int y=h/6;y<h*84/100;y++)if(red(pixels[y*w+x]))count++;
        if(count>h/3){frame.bodyLeft=Math.min(frame.bodyLeft,x);frame.bodyRight=Math.max(frame.bodyRight,x);}
      }
      if(frame.tabs==null||frame.footer==null||frame.bodyRight-frame.bodyLeft<w*.5
          ||frame.tabs.get(3)[1]>frame.bodyRight+h/25||frame.footer.get(frame.footer.size()-1)[1]>frame.bodyRight+h/25)return null;
      // Horizontal top rails include rounded-corner insets. Locate the lower
      // gutters independently so a closing strip joins the authored frame,
      // including HD replicas of Classic and differently inset HD artwork.
      int[] gutterBottoms=new int[3];int gutterMargin=Math.max(2,h/240);
      for(int i=0;i<3;i++) {
        int l=Math.max(0,frame.tabs.get(i)[1]-gutterMargin),
            r=Math.min(w,frame.tabs.get(i+1)[0]+gutterMargin);
        for(int y=frame.tabY+h/60;y<h/8;y++)for(int x=l;x<r;x++)
          if(red(pixels[y*w+x]))gutterBottoms[i]=y+1;
      }
      Arrays.sort(gutterBottoms);
      if(gutterBottoms[1]>frame.tabY+h/60
          && (gutterBottoms[1]-gutterBottoms[0]<=gutterMargin
              ||gutterBottoms[2]-gutterBottoms[1]<=gutterMargin))
        frame.tabBottom167=gutterBottoms[1];
      // Retail untab artwork bridges the centres of the U-shaped gutters.
      // Its span includes both side bevels; the smaller text hit rectangle
      // is not the image rectangle.
      if(frame.tabBottom167>0) {
        int row=frame.tabBottom167-2,margin=Math.max(12,h/32);
        int[] rails=new int[4];boolean found=true;
        for(int i=0;i<4;i++) {
          int end=frame.tabs.get(i)[0],first=-1,last=-1;
          for(int x=Math.max(0,end-margin);x<end;x++)if(red(pixels[row*w+x])) {
            if(first<0)first=x;last=x;
          }
          if(first<0||last-first<Math.max(2,h/240)){found=false;break;}
          rails[i]=(first+last)/2;
        }
        if(found)frame.tabRailLeft168=rails;
        else {
          // Hand-drawn Carbot rails vary vertically. A single row can split
          // a tab into several short runs. Find each gutter's broadest bottom
          // run in a narrow band, then recover the complete label span.
          found=true;
          for(int i=0;i<4;i++) {
            int end=frame.tabs.get(i)[0],bestWidth=0;
            for(int y=Math.max(frame.tabY,row-h/80);y<=row+1;y++) {
              List<int[]> segments=runs(pixels,w,y,Math.max(3,h/240));
              for(int[] segment:segments)if(segment[0]>=end-h/24&&segment[1]<=end
                  &&segment[1]-segment[0]>bestWidth) {
                bestWidth=segment[1]-segment[0];rails[i]=(segment[0]+segment[1]-1)/2;
              }
            }
            if(bestWidth<h/120){found=false;break;}
            if(i>0&&(rails[i]-rails[i-1]<h/7||rails[i]-rails[i-1]>h/4)) {found=false;break;}
          }
          if(found) {
            frame.tabRailLeft168=rails;
            int inset=Math.max(4,h/60);
            for(int i=0;i<4;i++)frame.tabs.set(i,new int[]{rails[i]+inset,
                i==3?frame.bodyRight-inset/2:rails[i+1]-inset});
          }
        }
      }
      // Some packs already have a two-button joined footer. Its horizontal
      // main-body edge starts at Save Replay, not at the elapsed-time leg.
      int join=frame.footer.get(frame.footer.size()-2)[0];
      int span=frame.bodyRight-join,bottomRun=0;
      for(int y=h*75/100;y<frame.footerY;y++) {
        int red=0;for(int x=join;x<=frame.bodyRight;x++)if(red(pixels[y*w+x]))red++;
        if(red>span*.8&&red>bottomRun){frame.bodyBottom=y;bottomRun=red;}
      }
      int[] last=frame.footer.get(frame.footer.size()-1);
      for(int y=frame.footerY+h/40;y<h;y++) {
        int red=0;for(int x=last[0];x<last[1];x++)if(red(pixels[y*w+x]))red++;
        if(red>(last[1]-last[0])*.8)frame.footerBottom=y;
      }
      if(frame.bodyBottom==0||frame.footerBottom<=frame.footerY)return null;
      // A rounded button's first horizontal red run begins after its corner.
      // Recover the vertical rails before cutting a cap; otherwise the cap's
      // left edge is already missing in the selected source rectangle.
      int margin=Math.max(4,h/40),top=frame.footerY+margin/2,
          bottom=frame.footerBottom-margin/2;
      List<int[]> originalFooter=new ArrayList<>();
      for(int[] button:frame.footer)originalFooter.add(button.clone());
      if(bottom>top)for(int i=0;i<frame.footer.size();i++) {
        int[] button=frame.footer.get(i),original=originalFooter.get(i);
        int searchLeft=Math.max(0,original[0]-margin),searchRight=Math.min(w,original[1]+margin);
        if(i>0)searchLeft=Math.max(searchLeft,(originalFooter.get(i-1)[1]+original[0])/2);
        if(i+1<originalFooter.size())searchRight=Math.min(searchRight,(original[1]+originalFooter.get(i+1)[0])/2);
        int left=w,right=-1;
        for(int x=searchLeft;x<searchRight;x++) {
          int count=0;for(int y=top;y<bottom;y++)if(red(pixels[y*w+x]))count++;
          if(count>(bottom-top)*.6){left=Math.min(left,x);right=Math.max(right,x);}
        }
        if(left<=button[0]&&right>=button[1]-1&&right-left>=.8*(button[1]-button[0])) {
          button[0]=left;button[1]=right+1;
        }
      }
      return frame;
    }
  }

  String rowName(int index) {
    int[] row=rows.get(index);int authoredSlot=row[16];
    if(authoredSlot>=0&&authoredSlot<8&&authoredNames105[authoredSlot]!=null)return authoredNames105[authoredSlot];
    if(row[0]!=0)return playerName;
    String faction=factionNames.get(index);if(!faction.isEmpty())return faction;
    int slot=row[16];String participant=slot>=0&&slot<slotNames.length?slotNames[slot]:null;
    return participant!=null&&!participant.trim().isEmpty()?participant:"Computer";
  }

  String rowSubtitle117(int index) {
    int[] row=rows.get(index);
    String subtitle=row[0]!=0&&!factionNames.get(index).isEmpty()?factionNames.get(index)
        :new String[]{"Zerg","Terran","Protoss"}[Math.max(0,Math.min(2,row[1]))];
    int difficulty=cpuDifficulties117.get(index);
    if(difficulty<0)return subtitle;
    // Translate the two labels separately; the combined string is not a
    // catalog entry. The existing full-name renderer keeps the suffix visible.
    return PortText.text(subtitle)+" ("+PortText.text(new String[]{"Easy","Normal","Hard","Original"}[difficulty])+")";
  }

  boolean slideFinished() { return animationElapsed >= (exiting ? MenuMotion195.EXIT_MS : MenuMotion195.ENTER_MS); }
  boolean ready() { return !exiting && slideFinished(); }

  static String fit(NativeArt.Font font, String text, int width) {
    text = NativeArt.clean(PortText.text(text)).replace('\n', ' ');
    if (font.measure(text) <= width) return text;
    while (!text.isEmpty() && font.measure(text + "...") > width) text = text.substring(0, text.length() - 1);
    return text + "...";
  }

  void line(Canvas c, String text, NativeArt.Font font, int color, int align,
      float x, float y, int width, int height) {
    c.save(); c.clipRect(x, y, x + width, y + height);
    font.draw(c, fit(font, text, width), x, y + Math.max(0, (height-font.height)/2), width, align, color, 0);
    c.restore();
  }

  NativeArt.Font nameFont(String text, int width) {
    for (NativeArt.Font font : new NativeArt.Font[] {large, medium, small})
      if (font.measure(text) <= width) return font;
    return tiny;
  }

  // Campaign factions and player IDs must remain complete. Use the largest
  // original bitmap font that fits, rather than hiding the end with an ellipsis.
  // Exceptionally long custom/localized names can still fit without crossing
  // the score columns; ordinary campaign names need no bitmap scaling.
  void nameLine(Canvas c, String text, NativeArt.Font font, int color,
      float x, float y, int width, int height) {
    text = NativeArt.clean(PortText.text(text)).replace('\n', ' ').trim();
    int measured = font.measure(text);
    float scale = Math.min(1f, width / (float)Math.max(1, measured));
    c.save(); c.clipRect(x, y, x + width, y + height);
    c.translate(x, y + Math.max(0, (height-font.height*scale)/2));
    c.scale(scale, scale);
    // Width zero keeps a name on one line; the outer transform owns its fit.
    font.draw(c, text, 0, 0, 0, 0, color, 0);
    c.restore();
  }

  void label(Canvas c, int id, String text, NativeArt.Font font, int color, int align) {
    NativeArt.Widget w = layout.get(id);
    if (w != null) line(c, text, font, color, align, w.x, w.y, w.w, w.h);
  }

  void image(Canvas c, NativeArt.PCX pcx, NativeArt.Widget w) {
    if (w != null) RemasteredArt.draw(c, pcx.image, null, w.rect(), NativeArt.PIXELS);
  }

  void prepareButtonCaptions(){
    String[] labels={"Overview","Units","Structures","Resources","OK"};
    int[] ids={3,4,5,6,7};ArrayList<MenuHotkeys.Entry> entries=new ArrayList<>();
    for(int i=0;i<ids.length;i++)entries.add(new MenuHotkeys.Entry(Integer.toString(ids[i]),
        MenuLabels.forWidget("gluscore",ids[i],layout.get(ids[i]),labels[i])));
    menuHotkeys.assign("score",entries);buttonCaptions.clear();
    for(int i=0;i<ids.length;i++)buttonCaptions.put(ids[i],entries.get(i).shown);
    // Saving is an in-place file action, not a menu-navigation shortcut.
    buttonCaptions.put(61,NativeArt.clean(PortText.text("Save Replay")));
  }

  String buttonCaption(int id){return buttonCaptions.getOrDefault(id,"");}

  void buttonLabel(Canvas c,int id,NativeArt.Font font,int color,boolean enabled){
    NativeArt.Widget w=layout.get(id);if(w==null)return;
    String label=buttonCaption(id);if(!enabled)label=NativeArt.clean(label);
    c.save();c.clipRect(w.x,w.y,w.x+w.w,w.y+w.h);
    font.draw(c,MenuHotkeys.fit(font,label,w.w),w.x,w.y+Math.max(0,(w.h-font.height)/2),w.w,1,color,0);c.restore();
  }

  void panels(Canvas c) {
    Bitmap hd=RemasteredArt.enabled()?RemasteredArt.replacement(main.image):null;
    if(hd!=null&&frame162!=null)drawHdFrame163(c,hd);
    else c.drawBitmap(hd==null?main.image:hd,null,mainBounds162,NativeArt.PIXELS);
    // untab is a thin closing rail, not a full button background. Inactive
    // tabs are closed at the bottom; the selected tab opens into the panel.
    for(int i=0;i<4;i++)if(i!=tab) {
      NativeArt.Widget w=layout.get(3+i);
      if(w!=null) {
        float height=Math.min(w.h,tabArt.height);
        // HD label hit boxes are inset vertically. The strip joins the lower
        // frame gutters, not the bottom of the label or its top red rail.
        int[] original=originalBounds162.get(3+i);
        float bottom=hdLayout162&&frame162!=null&&frame162.tabBottom167>0
            ?frame162.tabBottom167/(frame162.height/480f)
            :original==null?w.y+w.h:original[1]+original[3];
        Bitmap hdTab=hdLayout162?RemasteredArt.replacement(tabArt.image):null;
        float railLeft=w.x,railRight=w.x+w.w;
        if(hdTab!=null&&frame162!=null) {
          float unit=frame162.height/480f;
          height=hdTab.getHeight()/unit;
          if(frame162.tabRailLeft168!=null) {
            int sourceLeft=frame162.tabRailLeft168[i];
            railLeft=frameX163(sourceLeft);
            railRight=frameX163(Math.min(frame162.bodyRight,sourceLeft+hdTab.getWidth()));
          }
        }
        RemasteredArt.draw(c,tabArt.image,null,new RectF(railLeft,bottom-height,railRight,bottom),NativeArt.PIXELS);
      }
    }
    for (int i = 0; i < rows.size(); i++) {
      image(c, inset, layout.get(13 + i * 6));
      image(c, scorebox, layout.get(18 + i * 6));
    }
  }

  void bar(Canvas c,Bitmap[] parts,int first,float x,float y,int width) {
    Bitmap left=parts[first],middle=parts[first+1],right=parts[first+2];
    if(left==null||middle==null||right==null)return;
    float lw=left.getWidth(),rw=right.getWidth();
    RemasteredArt.draw(c,left,null,new RectF(x,y,x+lw,y+left.getHeight()),NativeArt.PIXELS);
    RemasteredArt.draw(c,middle,null,new RectF(x+lw,y,x+width-rw,y+middle.getHeight()),NativeArt.PIXELS);
    RemasteredArt.draw(c,right,null,new RectF(x+width-rw,y,x+width,y+right.getHeight()),NativeArt.PIXELS);
  }
  void scoreBar(Canvas c,int color,float x,float y,int width,float fraction) {
    Bitmap[] parts=barParts[Math.max(0,Math.min(11,color))];
    bar(c,parts,3,x,y,width);
    if(fraction<=0)return;
    c.save();c.clipRect(x+1,y+2,x+1+(width-2)*Math.min(1,fraction),y+16);
    bar(c,parts,0,x+2,y+2,width-4);c.restore();
  }

  void draw(Canvas c, double dt) { draw(c, dt, 640); }

  void draw(Canvas c, double dt, float viewportWidth) {
    placeForViewport162(viewportWidth);
    prepareButtonCaptions();
    animationElapsed += Math.max(0, dt);
    float slideDistance = 640 + (RemasteredArt.enabled() ? Math.max(0, (viewportWidth - 640) / 2) : 0);
    float distance = MenuMotion195.offset(slideDistance, animationElapsed, exiting);
    RemasteredArt.drawBackdrop(c, background.image, viewportWidth, NativeArt.PIXELS);
    c.save(); c.translate(-distance, 0);
    panels(c);
    if(hdLayout162&&frame162!=null) {
      NativeArt.Widget heading=layout.get(2);String caption=observer?"Results":MatchOutcome.scoreLabel159(outcome);
      if(heading!=null){int width=Math.min(heading.w,title.measure(PortText.text(caption)));
        nameLine(c,caption,title,won?4:2,heading.x+(heading.w-width)/2f,heading.y,width,heading.h);}
    } else label(c, 2, observer?"Results":MatchOutcome.scoreLabel159(outcome), title, won ? 4 : 2, 1);
    for (int i = 0; i < 4; i++) buttonLabel(c,3+i,small,i == tab || hot == 3+i ? 4 : 2,true);
    String[][] headings = {{"Units", "Structures", "Resources"}, {"Produced", "Killed", "Lost"},
        {"Constructed", "Razed", "Lost"}, {"Minerals", "Vespene Gas", "Spent"}};
    for (int i = 0; i < 3; i++) label(c, 10+i, headings[tab][i], small, 2, 1);
    NativeArt.Widget totalHeading=layout.get(8);
    if(totalHeading!=null)nameLine(c,"Total Score",title,2,totalHeading.x,totalHeading.y,totalHeading.w,totalHeading.h);
    long[] maxima = {1, 1, 1};
    for (int[] r : rows) {
      long[] values = ResultTally224.values(r, tab);
      for (int j = 0; j < 3; j++) maxima[j] = Math.max(maxima[j], values[j]);
    }
    for (int i = 0; i < rows.size(); i++) {
      int[] r = rows.get(i); int base = 13 + i * 6;
      NativeArt.Widget name = layout.get(base+1);
      if (name != null) {
        // The BIN name widget extends under score columns; its content must not.
        NativeArt.Widget firstScore = layout.get(base+2);
        int width = Math.max(1, Math.min(name.w,
            firstScore != null ? firstScore.x-name.x-8 : 144));
        String player = rowName(i);
        nameLine(c, player, nameFont(player, width), r[0] != 0 ? 4 : 2,
            name.x, name.y, width, 19);
        String subtitle=rowSubtitle117(i);
        nameLine(c, subtitle, tiny, 2, name.x, name.y+19, width, 14);
      }
      for (int j = 0; j < 3; j++) {
        NativeArt.Widget w = layout.get(base+2+j);
        long shown = tally == null ? 0 : tally.shown(i, j);
        label(c, base+2+j, Long.toString(shown), small, 2, 1);
        if (w != null) {
          float fraction = (float)shown / maxima[j];
          scoreBar(c,r[2],w.x,w.y+17,w.w,fraction);
        }
      }
      label(c, base+5, Long.toString(tally == null ? 0 : tally.shown(i, 3)), large, 2, 1);
    }
    NativeArt.Widget time = layout.get(9);
    if (time != null) line(c, "Elapsed Time: " + ResultTally224.clock225(elapsed),
        large,2,0,time.x,time.y,time.w,time.h);
    buttonLabel(c,7,title,hot == 7 ? 4 : 3,true);
    buttonLabel(c,61,title,canSave ? hot == 61 ? 4 : 3 : 5,canSave);
    c.restore();
  }
}
