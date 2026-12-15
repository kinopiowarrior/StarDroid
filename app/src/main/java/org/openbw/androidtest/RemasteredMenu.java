package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import org.json.*;

/** Retail menu animation geometry. Original controls and localized captions remain authoritative. */
final class RemasteredMenu {
  static final class Animation {
    final String path;
    final float[] bounds;
    Animation(String path, float[] bounds) { this.path=path; this.bounds=bounds; }
  }
  private final Map<Integer, JSONObject> controls = new HashMap<>();
  private JSONObject movies;

  RemasteredMenu(String name) {
    if (!RemasteredArt.enabled()) {
      LaunchTiming205.note("HD menu assets", "Classic selected; HD layout, textures and WebM replacements skipped");
      return;
    }
    // Retail renamed the multiplayer lobby and renumbered its decorative
    // panels. Keep the classic controls, but use the matching HD panel anchors.
    boolean lobby = name.equals("gluchat");
    JSONObject layout;
    try (LaunchTiming205.Span ignored = LaunchTiming205.span("HD menu assets", "Read and parse layout JSON")) {
      layout = json("sd/rez/" + (lobby ? "glugamelobby" : name) + ".ui.json");
    }
    if (layout == null) {
      LaunchTiming205.note("HD menu assets", "Layout absent or unreadable; using Classic layout");
      return;
    }
    JSONArray children = layout.optJSONArray("children");
    if (children != null && children.length() <= 512) for (int i=0;i<children.length();i++) {
      JSONObject child=children.optJSONObject(i);
      if (child != null) {
        int id = child.optInt("id") & 65535;
        if (lobby) {
          switch (id) {
            case 6: id = 1; break;
            case 7: id = 2; break;
            case 8: id = 3; break;
            case 12: id = 4; break;
            case 11: id = 5; break;
            default: continue;
          }
        }
        controls.put(id, child);
      }
    }
    try (LaunchTiming205.Span ignored = LaunchTiming205.span("HD menu assets", "Read and parse animation geometry JSON")) {
      JSONObject flc = json("rez/flc.json");
      if (flc != null) movies = flc.optJSONObject("flc");
    }
    if (movies == null) LaunchTiming205.note("HD menu assets", "No imported animation geometry");
  }

  static JSONObject json(String path) {
    File file=RemasteredArt.file(path);
    if(file==null||file.length()>2*1024*1024) return null;
    try(FileInputStream in=new FileInputStream(file)) {
      String text=new String(NativeData.read(in,2*1024*1024),StandardCharsets.UTF_8);
      if(text.startsWith("\ufeff")) text=text.substring(1);
      return new JSONObject(text);
    } catch(Exception error) {return null;}
  }

  private static boolean flag(JSONObject object,String flag) {
    JSONArray flags=object.optJSONArray("flags");
    if(flags!=null) for(int i=0;i<flags.length();i++) if(flag.equals(flags.optString(i)))return true;
    return false;
  }

  boolean rightAnchor(int id) {
    JSONObject control=controls.get(id);
    return control!=null&&flag(control,"RC_ANCHOR_TOPRIGHT");
  }

  float anchorWidth(int id,float fallback) {
    JSONObject control=controls.get(id);JSONArray rectangle=control==null?null:control.optJSONArray("rect");
    double width=rectangle==null?fallback:rectangle.optDouble(2,fallback);
    return width>0&&width<=2048?(float)width:fallback;
  }

  String panelPath140(int id) {
    JSONObject control = controls.get(id);
    if (control == null || !"RECT".equals(control.optString("type"))) return null;
    String path = NativeArt.normal(control.optString("content")).replaceFirst("\\.pcx$", ".dds");
    return path.startsWith("glue/") && path.endsWith(".dds") ? "hd2/" + path : null;
  }

  Animation animation(int id,NativeArt.Anim original) {
    JSONObject control=controls.get(id);
    if(control==null||movies==null)return null;
    JSONArray children=control.optJSONArray("children");
    if(children==null)return null;
    String wanted=NativeArt.normal(original.name).replaceFirst("\\.smk$", ".webm");
    for(int i=0;i<children.length();i++) {
      JSONObject child=children.optJSONObject(i);
      if(child==null||!"FLC".equals(child.optString("type"))||!flag(child,"RC_FLC_HD"))continue;
      String path=NativeArt.normal(child.optString("content"));
      // The classic shared pedestal became one named movie for each race.
      boolean pedestal=wanted.endsWith("/disk.webm") && path.matches("glue/(exp)?campaign/disk[a-z]+\\.webm");
      // The optional Terran hover layer is absent from the retail control's
      // child list. It uses the same movie canvas as its idle companion.
      boolean terranHover=wanted.equals("glue/readyt/starton.webm")&&path.equals("glue/readyt/start.webm");
      if(!path.equals(wanted)&&!pedestal&&!terranHover)continue;
      String selectedPath=terranHover?wanted:path;
      if(RemasteredArt.file("hd2/"+selectedPath)==null&&RemasteredArt.file(selectedPath)==null)continue;
      JSONArray rectangle=null;
      for(Iterator<String> keys=movies.keys();keys.hasNext();) {
        String key=keys.next();
        if(NativeArt.normal(key).equals(path)){rectangle=movies.optJSONArray(key);break;}
      }
      if(rectangle==null||rectangle.length()!=4)continue;
      float[] b=new float[4];
      for(int n=0;n<4;n++)b[n]=(float)rectangle.optDouble(n,Double.NaN);
      if(!Float.isFinite(b[0])||!Float.isFinite(b[1])||!Float.isFinite(b[2])||!Float.isFinite(b[3])
          ||Math.abs(b[0])>2048||Math.abs(b[1])>2048||b[2]<=0||b[3]<=0||b[2]>2048||b[3]>2048)continue;
      // The Zerg hover effect and idle movie are authored on the same896x1152
      // canvas. flc.json's228px hover height squashes its lower glow; use the
      // companion's full288px extent rather than stretching the effect.
      if (path.equals("glue/readyz/starton.webm")) {
        for (Iterator<String> keys=movies.keys();keys.hasNext();) {
          String key=keys.next();
          if (!NativeArt.normal(key).equals("glue/readyz/start.webm")) continue;
          JSONArray idle=movies.optJSONArray(key);
          if (idle!=null&&idle.length()==4&&idle.optDouble(0,Double.NaN)==b[0]
              &&idle.optDouble(1,Double.NaN)==b[1]&&idle.optDouble(2,Double.NaN)==b[2]) {
            double height=idle.optDouble(3,Double.NaN);
            if (height>=b[3]&&height<=2048)b[3]=(float)height;
          }
          break;
        }
      }
      // These full-room movie crops register one HD pixel left of their
      // rounded flc.json origin throughout their complete authored loops.
      // Preserve the half logical pixel instead of moving the room on hover.
      if (path.equals("glue/readyp/glow.webm") || path.equals("glue/readyz/start.webm")
          || path.equals("glue/readyz/starton.webm")) b[0] -= .5f;
      return new Animation(selectedPath,b);
    }
    return null;
  }
}
