#!/usr/bin/env python3
"""Raster and activation checks for the production room picker on a host Canvas."""
from pathlib import Path
import argparse
import os
import shutil
import subprocess

ROOT=Path(__file__).resolve().parents[1]
JAVA=ROOT/'app/src/main/java/org/openbw/androidtest'

def method(source,signature):
    start=source.index(signature);opening=source.index('{',start);depth=1
    for i in range(opening+1,len(source)):
        if source[i]=='{':depth+=1
        if source[i]=='}':
            depth-=1
            if depth==0:return source[start:i+1]
    raise ValueError(signature)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--work',type=Path,required=True)
    parser.add_argument('--data',type=Path,help='Optional original Classic archive directory for private raster captures')
    args=parser.parse_args();work=args.work.resolve();work.mkdir(parents=True,exist_ok=True)
    jdk=ROOT/'.tools/jdk-17.0.21+9/bin'
    if not (jdk/'javac').is_file():jdk=Path(os.environ['JAVA_HOME'])/'bin' if os.environ.get('JAVA_HOME') else Path(shutil.which('javac')).resolve().parent
    prod=(JAVA/'NativeSurface.java').read_text();art=(JAVA/'RemasteredArt.java').read_text();glue=(JAVA/'NativeGlue.java').read_text()
    pick=method(prod,'private void drawRoomPicker199(')
    for signature,fragment in [('private void drawNearby(','drawRoomPicker199(c)'),('private void setListOffset(','RoomPicker199.clampOffset(value,nearbyGames.size())'),('private float currentListOffset(','return roomOffset199')]:
        assert fragment in method(prod,signature)
    assert 'RoomPicker199.contains(x,y) ? "rooms"' in prod and 'RoomPicker199.contains(desktopX,desktopY)' in prod
    assert 'drawRoomPanel199(c,w,shift(w),p.image,remastered.rightAnchor(w.id))' in glue
    harness=(ROOT/'tests/RoomPicker199Harness.java.in').read_text().replace('// PRODUCTION_METHODS','\n'.join([method(prod,'private void roomLine199('),method(prod,'private void roomAction199('),method(prod,'private void roomButton199('),method(prod,'private void roomBacking199('),pick]))
    sources={'org/openbw/androidtest/PortText.java':'package org.openbw.androidtest;class PortText{static String text(String s){return s;}}',
        'org/openbw/androidtest/RemasteredMdns200.java':(JAVA/'RemasteredMdns200.java').read_text(),
        'org/openbw/androidtest/RoomPicker199Harness.java':harness,'org/openbw/androidtest/RoomPicker199.java':(JAVA/'RoomPicker199.java').read_text(),
        'org/openbw/androidtest/NativeGlue.java':'package org.openbw.androidtest;import android.graphics.*;class NativeGlue{'+method(glue,'static boolean drawRoomPanel199(')+'}',
        'org/openbw/androidtest/NativeArt.java':'''package org.openbw.androidtest;import android.graphics.*;class NativeArt{static class Widget{int id,type,x,y,w,h;}static final Paint PIXELS=new Paint();}''',
        'org/openbw/androidtest/RemasteredArt.java':'''package org.openbw.androidtest;import android.graphics.*;import java.util.*;class RemasteredArt{static boolean active;static boolean enabled(){return active;}static final Map<Bitmap,Bitmap>images=new IdentityHashMap<>(),replacements=images;'''+method(art,'static boolean drawMenuPanel(')+method(art,'static void draw(Canvas canvas, Bitmap bitmap, float x, float y, Paint paint)')+'}',
        'android/graphics/Paint.java':'''package android.graphics;public class Paint{int color;public void setColor(int rgb){color=rgb;}}''',
        'android/graphics/RectF.java':'''package android.graphics;public class RectF{public float left,top,right,bottom;public RectF(float l,float t,float r,float b){left=l;top=t;right=r;bottom=b;}public boolean contains(float x,float y){return x>=left&&x<right&&y>=top&&y<bottom;}}''',
        'android/graphics/Bitmap.java':'''package android.graphics;import java.awt.*;import java.awt.image.*;public class Bitmap{final BufferedImage art;final int w,h,color;public Bitmap(int w,int h,int rgb,BufferedImage image){this.w=w;this.h=h;color=rgb;art=image;}public int getWidth(){return w;}public int getHeight(){return h;}}''',
        'android/graphics/Canvas.java':'''package android.graphics;import java.awt.*;import java.awt.geom.*;import java.awt.image.*;import java.util.*;public class Canvas{
public final BufferedImage screen; BufferedImage underlay;Graphics2D g;final Deque<Graphics2D>stack=new ArrayDeque<>();public Bitmap lastBitmap;public RectF last;
public Canvas(int w,int h){screen=new BufferedImage(w,h,BufferedImage.TYPE_INT_RGB);g=screen.createGraphics();g.setColor(new Color(0x10131b));g.fillRect(0,0,w,h);}
public void saveUnderlay(){underlay=new BufferedImage(screen.getWidth(),screen.getHeight(),screen.getType());Graphics2D copy=underlay.createGraphics();copy.drawImage(screen,0,0,null);copy.dispose();}
public void restoreUnderlay(){Graphics2D copy=screen.createGraphics();copy.drawImage(underlay,0,0,null);copy.dispose();}
public void transform(float x,float y,float scale){g.translate(x,y);g.scale(scale,scale);}
public void drawBitmap(Bitmap b,float x,float y,Paint p){drawBitmap(b,null,new RectF(x,y,x+b.getWidth(),y+b.getHeight()),p);}
public void drawBitmap(Bitmap b,Object src,RectF r,Paint p){lastBitmap=b;last=r;if(b.art!=null){AffineTransform a=AffineTransform.getTranslateInstance(r.left,r.top);a.scale((r.right-r.left)/b.art.getWidth(),(r.bottom-r.top)/b.art.getHeight());g.drawImage(b.art,a,null);}else{g.setColor(new Color(b.color,true));g.fill(new Rectangle2D.Float(r.left,r.top,r.right-r.left,r.bottom-r.top));}}
public void drawRect(float x,float y,float r,float b,Paint p){g.setColor(new Color(p.color,true));g.fill(new Rectangle2D.Float(x,y,r-x,b-y));}
public void text(String s,float x,float y,int color){g.setColor(new Color(color,true));g.setFont(new Font(Font.SANS_SERIF,Font.PLAIN,12));g.drawString(s,x,y);}
public void clipRect(float x,float y,float r,float b){g.clip(new Rectangle2D.Float(x,y,r-x,b-y));}public void save(){stack.push(g);g=(Graphics2D)g.create();}public void restore(){g.dispose();g=stack.pop();}}'''}
    for name in ('ScrRoomMap200','NearbyProtocol','scrprovider/StandardGame201'):
        sources['org/openbw/androidtest/'+name+'.java']=(JAVA/(name+'.java')).read_text()
    for name,source in sources.items():
        f=work/'src'/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(source)
    classes=work/'classes';classes.mkdir(exist_ok=True)
    subprocess.run([jdk/'javac','--release','8','-encoding','UTF-8','-d',classes,*sorted((work/'src').rglob('*.java'))],check=True)
    argv=[jdk/'java','-Djava.awt.headless=true','-cp',classes,'org.openbw.androidtest.RoomPicker199Harness',work/'captures',ROOT/'tests/fixtures/remastered-lan200/game_announcement.bin']
    if args.data:
        from PIL import Image
        import struct
        stock=work/'private-stock';stock.mkdir(exist_ok=True);extract=work/'extract'
        subprocess.run(['c++','-O2','-std=c++17','-Inative-engine','tests/extract_interface46.cpp','-o',extract],cwd=ROOT,check=True)
        archive=args.data/'StarDat.mpq';subprocess.run([extract,archive,'rez\\glujoin.bin',stock/'glujoin.bin'],check=True)
        b=(stock/'glujoin.bin').read_bytes();u32=lambda at:struct.unpack_from('<I',b,at)[0];u16=lambda at:struct.unpack_from('<H',b,at)[0]
        p=u32(66);panels=[]
        while p:
            if u32(p+34)==5:
                panels.append((u16(p+4),u16(p+6),u16(p+12),u16(p+14)))
                path=b[u32(p+20):].split(b'\0',1)[0].decode('ascii');name=path.split('\\')[-1].lower();pcx=stock/name
                subprocess.run([extract,archive,path,pcx],check=True);img=Image.open(pcx);img.info['transparency']=0;img.convert('RGBA').save(pcx.with_suffix('.png'))
            p=u32(p)
        assert panels==[(0,0,364,356),(400,0,240,333),(472,356,168,91),(436,336,204,71)]
        argv.append(stock)
    subprocess.run(argv,check=True)
if __name__=='__main__':main()
