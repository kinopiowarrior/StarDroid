#!/usr/bin/env python3
"""Raster and activate the actual multiplayer menu methods with optional original panel artwork."""
import argparse
import json
import os
import shutil
import struct
import subprocess
from pathlib import Path
from run_room_password199 import method

ROOT = Path(__file__).resolve().parents[1]
JAVA = ROOT / 'app/src/main/java/org/openbw/androidtest'


def selector_glyphs(work, face, tint, background, labels, ramps):
    from PIL import Image
    low, high, space, height=face[4:8]
    colors=background.getpalette()
    widths={}
    for label in labels:
        for ramp in ramps:
            glyphs=[]
            for char in label:
                if char==' ':
                    glyphs.append((None,space//2))
                    continue
                assert low<=ord(char)<=high
                at=struct.unpack_from('<I',face,8+4*(ord(char)-low))[0]
                width,rows,left,top=face[at:at+4]
                glyph=Image.new('RGBA',(width+left+1,height))
                at+=4
                pos=0
                while pos<width*rows:
                    op=face[at];at+=1;pos+=op>>3
                    shade=op&7
                    if pos>=width*rows:break
                    if shade:
                        idx=tint.getpixel(((ramp-2)*8+shade,0))
                        rgb=tuple(colors[3*idx:3*idx+3])
                        if idx and rgb!=(252,0,252):
                            glyph.putpixel((left+pos%width,top+pos//width),rgb+(255,))
                        pos+=1
                glyphs.append((glyph,glyph.width))
            width=sum(n for _,n in glyphs)
            bitmap=Image.new('RGBA',(width,height));x=0
            for glyph,n in glyphs:
                if glyph is not None:bitmap.alpha_composite(glyph,(x,0))
                x+=n
            name=label.replace(' ','_')+'-'+str(ramp)+'.png';bitmap.save(work/name)
            widths[label]=width
    return dict(height=height,widths=widths)


def original(work, archives):
    from PIL import Image
    extract = work / 'extract'
    subprocess.run(['c++', '-O2', '-std=c++17', '-Inative-engine', 'tests/extract_interface46.cpp', '-o', extract], cwd=ROOT, check=True)
    def fetch(asset, output):
        for archive in archives:
            if subprocess.run([extract, archive, asset, output], check=False).returncode == 0:
                return output.read_bytes()
        raise ValueError('Required menu asset missing: '+asset)
    background=work/'palnl.pcx'
    fetch('glue\\palnl\\backgnd.pcx',background)
    backdrop=Image.open(background).convert('RGBA')
    effects=work/'teffect.pcx';fetch(r'glue\palnl\teffect.pcx',effects)
    glass=Image.open(effects).getpixel((1,0))
    backdrop.save(work/'backdrop.png')
    sheet=fetch(r'glue\palnl\dlg.grp',work/'dialog.grp')
    assert len(sheet)>=6+(77+1)*8 and sheet[6+77*8+3]==16
    meta = {'bar77Height':sheet[6+77*8+3]}
    # The original installation stores its unwrapped 16px face. Core-only captures
    # still exercise the selector with host metrics if this optional face is missing.
    face=work/'font16.fnt'
    for archive in archives:
        if subprocess.run([extract,archive,r'files\font\font16.fnt',face]).returncode==0 and face.read_bytes()[:4]==b'FONT':
            colors=work/'tfont.pcx';fetch(r'glue\palnl\tfont.pcx',colors)
            tint,base=Image.open(colors),Image.open(background)
            meta['selectorFont']=selector_glyphs(work,face.read_bytes(),tint,base,('Bluetooth + Wi-Fi Direct','Bluetooth','Wi-Fi LAN','Internet'),(3,4))
            heading=work/'font16x.fnt'
            if subprocess.run([extract,archive,r'files\font\font16x.fnt',heading]).returncode==0 and heading.read_bytes()[:4]==b'FONT':
                meta['headingFont']=selector_glyphs(work,heading.read_bytes(),tint,base,('Select Connection',),(2,))
            break
    for name in ('gluconn', 'glucustm'):
        folder = work/name
        folder.mkdir(exist_ok=True)
        data = fetch('rez\\'+name+'.bin',folder/(name+'.bin'))
        u32=lambda p: struct.unpack_from('<I',data,p)[0]
        u16=lambda p: struct.unpack_from('<H',data,p)[0]
        widgets=[];panels=[]
        bg=backdrop.copy()
        p=u32(66)
        while p:
            wid,kind=u16(p+32),u32(p+34)
            x,y,w,h=(u16(p+o) for o in (4,6,12,14))
            widgets.append([wid,kind,x,y,w,h,u32(p+24)])
            if kind==5:
                asset=data[u32(p+20):].split(b'\0')[0].decode('ascii')
                file=folder/(str(wid)+'.pcx');fetch(asset,file)
                im=Image.open(file)
                alpha=[0]+[255]*255
                if u32(p+24)&0x40000:alpha[glass]=0x99
                im.info['transparency']=bytes(alpha)
                rgba=im.convert('RGBA');rgba.save(folder/(str(wid)+'.png'))
                bg.alpha_composite(rgba,(x,y));panels.append(asset)
            p=u32(p)
        (work/(name+'.tsv')).write_text('\n'.join('\t'.join(map(str,row)) for row in widgets))
        bg.save(work/(name+'.png'))
        meta[name]=dict(widgets=len(widgets),panels=panels)
        if name=='gluconn':assert [5,12,53,92,280,134,0x818] in widgets and [65535,9,50,59,220,20,0x4008] in widgets
    return meta


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--work',type=Path,required=True)
    parser.add_argument('--archive',type=Path,action='append',default=[],help='Caller-owned MPQ in precedence order')
    args=parser.parse_args();work=args.work.resolve();work.mkdir(parents=True,exist_ok=True)
    stock=original(work,args.archive) if args.archive else {}
    source=(JAVA/'NativeSurface.java').read_text();nearby=(JAVA/'NativeNearby.java').read_text()
    for name,points in {
        'showNearby':['restoreConnection200()','nearbyStage="connection"'],
        'drawNearby':['if(pendingScreen!=null','drawConnection200(c)','drawResumeHost200(c)'],
        'drawCustom':['drawHostSummary200(c,nearbySetup)','if(multiplayerSetup)drawHostSummary200(c,setup)'],
        'desktopPrimary':['desktopTouch(MotionEvent.ACTION_DOWN','desktopTouch(MotionEvent.ACTION_UP'],
        'desktopTouch':['touch(event)'],
        'gamepadTouch':['touch(event)'],
        'touch':['b.rect.contains(x, y)','b.action.run()']
    }.items():
        body=method(source,name)
        for item in points:assert item in body,(name,item)
    assert 'redBorder' not in method(source,'connectionRow200')
    glue=(JAVA/'NativeGlue.java').read_text()
    panel=(JAVA/'RemasteredArt.java').read_text()
    start=panel.index('  static boolean drawMenuPanel(')
    panel=panel[start:panel.index('\n  }',start)+4]
    methods=['setConnection200','restoreConnection200','connectionRow200','drawConnection200','drawHostSummary200','drawResumeHost200','drawHostPassword199','roomLine199','roomButton199','roomAction199','roomBacking199']
    template=(ROOT/'tests/MultiplayerMenus200.java.in').read_text()
    template=template.replace('/* ORIGINAL_BORDER */',method(source,'redBorder')).replace('/* HD_PANEL */',panel)
    template=template.replace('/* ROW_HEIGHT */',method(glue,'connectionRowHeight202'))
    font=glue[glue.index('  NativeArt.Font labelFont('):];font=font[:font.index('\n  }')+4]
    template=template.replace('/* LABEL_FONT */',font)
    template=template.replace('/* MENU */','\n'.join(method(source,n) for n in methods)).replace('/* RADIO */','\n'.join(method(nearby,n) for n in ['supportsConnection200','preferred199']))
    f=work/'MultiplayerMenus200.java';f.write_text(template)
    jdk=ROOT/'.tools/jdk-17.0.21+9/bin'
    if not (jdk/'javac').is_file():jdk=Path(os.environ['JAVA_HOME'])/'bin' if 'JAVA_HOME' in os.environ else Path(shutil.which('javac')).resolve().parent
    subprocess.run([jdk/'javac','-encoding','UTF-8','-d',work,f],check=True)
    out=subprocess.check_output([jdk/'java','-Djava.awt.headless=true','-cp',work,'MultiplayerMenus200',work,'stock' if stock else 'fixture','font' if 'selectorFont' in stock else 'host'],text=True).strip()
    result=dict(json.loads(out),stock=stock)
    (work/'results.json').write_text(json.dumps(result,indent=2)+'\n')
    print(out)

if __name__=='__main__':main()
