package org.openbw.androidtest;

import android.graphics.*;
import java.nio.file.*;
import java.util.*;
import org.json.JSONObject;

/** Production HUD and gesture identity checks using original-art AWT adapters. */
public final class Portrait94Test {
  static int checks;
  static void check(boolean pass,String why){++checks;if(!pass)throw new AssertionError(why);}
  static NativeHud.Hit render(NativeHud hud,int width) {
    hud.draw(new Canvas(Bitmap.createBitmap(width,480,Bitmap.Config.ARGB_8888)),NativeBridge.world,width,1,0);
    NativeHud.Hit target=null;
    for(NativeHud.Hit hit:hud.hits)if(hit.centerUnit>0){check(target==null,"Duplicate portrait targets");target=hit;}
    return target;
  }
  public static void main(String[]args)throws Exception {
    NativeBridge.root=Paths.get(args[0]);NativeBridge.load(Paths.get(args[1]),"portrait");
    JSONObject maps=new JSONObject(new String(Files.readAllBytes(Paths.get(args[2])),"UTF-8"));
    int identity=NativeBridge.value(40,0);check(identity>0,"Real native fixture has no portrait identity");
    for(int race=0;race<3;++race)for(int width:new int[]{640,854,1000,1600}) {
      NativeHud hud=new NativeHud(new NativeArt(),race,maps);NativeBridge.values.put(30,-1);
      NativeBridge.values.put(40,identity);
      NativeHud.Hit hit=render(hud,width);check(hit!=null&&hit.centerUnit==identity,"Portrait hit does not carry native selection identity");
      float left=413+width-640;
      check(hit.rect.left==left&&hit.rect.right==left+60&&hit.rect.top==410&&hit.rect.bottom==466,"Portrait hit does not match rendered portrait bounds");
      check(hud.hit(left+30,438)==hit,"Portrait center not hittable");
      check(hud.hit(left-1,438)!=hit&&hud.hit(left+60,438)!=hit,"Portrait hit leaks beyond the video bounds");
      check(hud.hint(hit).startsWith("Center on unit"),"Portrait hover gives no camera hint");
      // The native camera route is the same for a mouse release and a touch/
      // gamepad release; the latter additionally verifies action identity.
      SurfacePortrait94 input=new SurfacePortrait94();input.hud=hud;
      input.cameraPan.drag(5.75,6.75);NativeBridge.commands.clear();input.activateDesktopHud(hit);
      check(input.cameraPan.dx==0&&input.cameraPan.dy==0,"Portrait click leaves camera inertia");
      check(NativeBridge.commands.size()==1&&Arrays.equals(NativeBridge.commands.get(0),new int[]{36,identity,0,0,0}),"Desktop portrait activation does not issue the camera-only command");
      CommandHover gesture=new CommandHover();List<NativeHud.Hit> live=new ArrayList<NativeHud.Hit>();live.add(hit);
      gesture.begin(hit,left+30,438,1000);
      NativeHud.Hit redraw=NativeHud.portraitHit(identity,width-640);live.set(0,redraw);
      check(gesture.release(live,left+30,438,1100)==redraw,"Portrait redraw cancels a stable quick tap");
      gesture.begin(hit,left+30,438,2000);live.set(0,NativeHud.portraitHit(identity+4096,width-640));
      check(gesture.release(live,left+30,438,2100)==null,"Reused unit pool slot activates old portrait press");
      live.set(0,hit);gesture.begin(hit,left+30,438,3000);check(gesture.release(live,left+30,438,3220)==null,"Tooltip hold activates portrait");
      gesture.begin(hit,left+30,438,4000);gesture.move(left-15,438,4050,10);check(gesture.release(live,left+30,438,4100)==null,"Drag away activates portrait");
      gesture.begin(hit,left+30,438,5000);gesture.cancel();check(gesture.release(live,left+30,438,5100)==null,"Canceled gesture activates portrait");
      NativeBridge.values.put(40,-1);check(render(hud,width)==null,"Empty selection shows portrait target");
      NativeBridge.values.put(40,identity);hud.transmissionType=0;check(render(hud,width)==null,"Transmission portrait points at unrelated selected unit");
      hud.transmissionType=-1;NativeBridge.values.put(30,0);check(render(hud,width)==null,"Ready announcement portrait points at unrelated selected unit");
      NativeBridge.values.put(30,-1);check(render(hud,width)!=null,"Portrait target does not return after announcement");
      hud.close();
    }
    System.out.println("PASS "+checks+" production portrait HUD/input checks: 3 race consoles, 4 widths, desktop dispatch, redraw/generation safety, hold/drag/cancel, empty/announcement portraits");
  }
}
