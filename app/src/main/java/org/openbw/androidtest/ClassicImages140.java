package org.openbw.androidtest;
import java.io.*;
import java.nio.file.*;
import java.util.*;
/** Convert installed SD textures using their original palette; no art is bundled. */
final class ClassicImages140 {
  static long u32(byte[] b,int p) {return NativeData.u32(b,p);}
  static int u16(byte[] b,int p) {return (b[p]&255)|((b[p+1]&255)<<8);}
  static int channel(long value,long mask,int missing) {if(mask==0)return missing;int shift=Long.numberOfTrailingZeros(mask);long max=mask>>>shift;return (int)(((value&mask)>>>shift)*255/max);}
  static int color565(int v) {int r=(v>>>11)&31,g=(v>>>5)&63,b=v&31;return 0xff000000|((r*255/31)<<16)|((g*255/63)<<8)|(b*255/31);}
  static int mix(int a,int b,int aw,int bw,int d) {return 0xff000000|(((((a>>>16)&255)*aw+((b>>>16)&255)*bw)/d)<<16)|(((((a>>>8)&255)*aw+((b>>>8)&255)*bw)/d)<<8)|(((a&255)*aw+(b&255)*bw)/d);}
  static final class Pixels {final int width,height;final int[] argb;Pixels(int w,int h,int[] p){width=w;height=h;argb=p;}}
  static Pixels decodeDds(byte[] bytes) throws IOException {
    if (bytes.length < 128 || u32(bytes, 0) != 0x20534444L || u32(bytes, 4) != 124 || u32(bytes, 76) != 32)
      throw new IOException("Invalid DDS header");
    int height = (int)u32(bytes, 12), width = (int)u32(bytes, 16);
    if (width < 1 || height < 1 || width > 8192 || height > 4096 || (long)width * height > 8L * 1024 * 1024)
      throw new IOException("Invalid DDS dimensions");
    int[] pixels = new int[width * height];
    long format = u32(bytes, 84);
    if ((u32(bytes, 80) & 4) == 0) {
      if (u32(bytes, 88) != 32 || 128L + (long)width * height * 4 > bytes.length)
        throw new IOException("Unsupported or truncated DDS pixels");
      long rm = u32(bytes, 92), gm = u32(bytes, 96), bm = u32(bytes, 100), am = u32(bytes, 104);
      for (int i = 0; i < pixels.length; i++) {
        long value = u32(bytes, 128 + i * 4);
        pixels[i] = channel(value, am, 255) << 24 | channel(value, rm, 0) << 16 | channel(value, gm, 0) << 8 | channel(value, bm, 0);
      }
    } else {
      boolean bc1 = format == 0x31545844L, bc2 = format == 0x33545844L, bc3 = format == 0x35545844L;
      if (!bc1 && !bc2 && !bc3) throw new IOException("Unsupported DDS compression");
      int blockSize = bc1 ? 8 : 16;
      if (128L + ((width + 3L) / 4) * ((height + 3L) / 4) * blockSize > bytes.length)
        throw new IOException("Truncated DDS blocks");
      int at = 128;
      int[] colors = new int[4], alpha = new int[8];
      for (int y = 0; y < height; y += 4) for (int x = 0; x < width; x += 4) {
        long alphaBits = 0;
        if (bc3) {
          alpha[0] = bytes[at] & 255; alpha[1] = bytes[at + 1] & 255;
          if (alpha[0] > alpha[1]) for (int i = 2; i < 8; i++) alpha[i] = ((8 - i) * alpha[0] + (i - 1) * alpha[1]) / 7;
          else {
            for (int i = 2; i < 6; i++) alpha[i] = ((6 - i) * alpha[0] + (i - 1) * alpha[1]) / 5;
            alpha[6] = 0; alpha[7] = 255;
          }
          for (int i = 0; i < 6; i++) alphaBits |= (long)(bytes[at + 2 + i] & 255) << (i * 8);
        } else if (bc2) for (int i = 0; i < 8; i++) alphaBits |= (long)(bytes[at + i] & 255) << (i * 8);
        int cp = at + (bc1 ? 0 : 8), c0 = u16(bytes, cp), c1 = u16(bytes, cp + 2);
        colors[0] = color565(c0); colors[1] = color565(c1);
        if (c0 > c1 || !bc1) { colors[2] = mix(colors[0], colors[1], 2, 1, 3); colors[3] = mix(colors[0], colors[1], 1, 2, 3); }
        else { colors[2] = mix(colors[0], colors[1], 1, 1, 2); colors[3] = 0; }
        long indices = u32(bytes, cp + 4);
        for (int row = 0; row < 4; row++) for (int col = 0; col < 4; col++) {
          int i = row * 4 + col, pixel = colors[(int)(indices >>> (2 * i)) & 3];
          if (bc3) pixel = pixel & 0xffffff | alpha[(int)(alphaBits >>> (3 * i)) & 7] << 24;
          if (bc2) pixel = pixel & 0xffffff | (int)((alphaBits >>> (4 * i)) & 15) * 17 << 24;
          if (x + col < width && y + row < height) pixels[(y + row) * width + x + col] = pixel;
        }
        at += blockSize;
      }
    }
    return new Pixels(width, height, pixels);
  }

  static void convert(File root,RemasteredPack.Progress progress) throws IOException {
    List<File> textures=new ArrayList<>();try(java.util.stream.Stream<Path> paths=Files.walk(root.toPath())) {
      paths.filter(p->p.toString().endsWith(".dds")).sorted().forEach(p->textures.add(p.toFile()));
    }
    for(int i=0;i<textures.size();i++) {
      File input=textures.get(i);RemasteredPack.check(progress,"Preparing classic interface…",i,textures.size());
      String relative=root.toPath().relativize(input.toPath()).toString().replace(File.separatorChar,'/');
      if(!relative.startsWith("game/")&&!relative.startsWith("glue/"))continue;
      if(input.length()>32L*1024*1024)throw new IOException("Classic interface texture is too large.");
      Pixels image=decodeDds(Files.readAllBytes(input.toPath()));
      if(relative.matches("game/[tzpn]console\\.dds")) {
        if(image.width!=640||image.height>480)throw new IOException("Invalid classic console dimensions.");
        int[] canvas=new int[640*480];System.arraycopy(image.argb,0,canvas,(480-image.height)*640,image.argb.length);image=new Pixels(640,480,canvas);
      }
      if(image.width>2048||image.height>2048)continue; // Modern web-only panels have no legacy counterpart.
      File paletteFile=new File(root,"game/tunit.pcx");
      if(relative.startsWith("glue/")) {
        File dir=input.getParentFile();boolean found=false;
        while(dir!=null&&!dir.equals(root)) {File candidate=new File(dir,"tfont.pcx");if(candidate.isFile()){paletteFile=candidate;found=true;break;}dir=dir.getParentFile();}
        if(!found)paletteFile=new File(root,"glue/"+scenePalette(relative)+"/tfont.pcx");
      }
      byte[] paletteSource=Files.readAllBytes(paletteFile.toPath());
      if(paletteSource.length<897)throw new IOException("Classic interface palette is missing.");
      byte[] palette=Arrays.copyOfRange(paletteSource,paletteSource.length-768,paletteSource.length);
      File output=new File(root,relative.substring(0,relative.length()-4)+".pcx");
      if(output.exists())continue; // Exact original PCX wins over a regenerated texture.
      try(FileOutputStream stream=new FileOutputStream(output)) {stream.write(pcx(image,palette));stream.getFD().sync();}
    }
  }
  static String scenePalette(String relative) {
    String scene=relative.substring("glue/".length()).split("/",2)[0];
    switch(scene) {
      case "campaign":case "expcampaign":return "palcs";
      case "scoretv":case "scoretd":case "scorezv":case "scorezd":case "scorepv":case "scorepd":return "pal"+scene.substring(5);
      case "readyt":return "palrt";
      case "readyp":return "palrp";
      case "readyz":return "palrz";
      case "create":case "load":case "battlenet":case "battle.net":
      case "login":case "chatroom":case "gamesel":case "selconn":return "palnl";
      default:return "palmm";
    }
  }
  static byte[] pcx(Pixels image,byte[] palette) throws IOException {
    int stride=(image.width+1)&~1;byte[] out=new byte[128+stride*image.height+769];
    out[0]=10;out[1]=5;out[2]=0;out[3]=8;put16(out,8,image.width-1);put16(out,10,image.height-1);
    put16(out,12,image.width);put16(out,14,image.height);out[65]=1;put16(out,66,stride);put16(out,68,1);
    int[] colors=new int[256];Map<Integer,Integer> lookup=new HashMap<>();
    for(int i=0;i<256;i++){colors[i]=((palette[i*3]&255)<<16)|((palette[i*3+1]&255)<<8)|(palette[i*3+2]&255);if(i!=0&&!lookup.containsKey(colors[i]))lookup.put(colors[i],i);}
    for(int y=0;y<image.height;y++)for(int x=0;x<image.width;x++) {
      int color=image.argb[y*image.width+x],index=0;
      if((color>>>24)>=128) {int rgb=color&0xffffff;Integer exact=lookup.get(rgb);
        if(exact!=null)index=exact;else {int best=Integer.MAX_VALUE;for(int i=1;i<256;i++){int dr=((rgb>>>16)&255)-((colors[i]>>>16)&255),dg=((rgb>>>8)&255)-((colors[i]>>>8)&255),db=(rgb&255)-(colors[i]&255);int score=dr*dr+dg*dg+db*db;if(score<best){best=score;index=i;}}lookup.put(rgb,index);}
      }
      out[128+y*stride+x]=(byte)index;
    }
    out[out.length-769]=12;System.arraycopy(palette,0,out,out.length-768,768);return out;
  }
  static void put16(byte[] b,int at,int value){b[at]=(byte)value;b[at+1]=(byte)(value>>>8);}
  static void panels(File root) throws IOException {
    File[] palettes=new File(root,"glue").listFiles();if(palettes==null)return;
    byte[] dialogPalette=palette(new File(root,"glue/palnl/tfont.pcx"));
    byte[] tilePalette=palette(new File(root,"game/tunit.pcx"));
    for(File dir:palettes)if(dir.isDirectory()&&dir.getName().startsWith("pal")&&new File(dir,"tfont.pcx").isFile()) {
      byte[] targetPalette=palette(new File(dir,"tfont.pcx"));
      for(String name:new String[]{"dlg.grp","tile.grp"}) {
        File output=new File(dir,name);if(output.exists())continue;
        File source=new File(root,name.equals("dlg.grp")?"glue/palnl/dlg.grp":"dlgs/tile.grp");
        if(!source.isFile())throw new IOException("Missing shared classic panel artwork.");
        byte[] converted=remapGroup(Files.readAllBytes(source.toPath()),name.equals("dlg.grp")?dialogPalette:tilePalette,targetPalette,name.equals("dlg.grp"));
        Files.write(output.toPath(),converted);
      }
    }
  }
  static byte[] palette(File file)throws IOException {byte[] b=Files.readAllBytes(file.toPath());if(b.length<897)throw new IOException("Invalid classic palette.");return Arrays.copyOfRange(b,b.length-768,b.length);}
  static byte[] remapGroup(byte[] source,byte[] from,byte[] to,boolean raw)throws IOException {
    if(source.length<6||source.length>4*1024*1024)throw new IOException("Invalid classic panel group.");
    int[] map=new int[256];
    for(int c=1;c<256;c++){int best=Integer.MAX_VALUE;for(int i=1;i<256;i++){int r=(from[c*3]&255)-(to[i*3]&255),g=(from[c*3+1]&255)-(to[i*3+1]&255),b=(from[c*3+2]&255)-(to[i*3+2]&255),score=r*r+g*g+b*b;if(score<best){best=score;map[c]=i;}}}
    byte[] result=source.clone();boolean[] touched=new boolean[source.length];int frames=u16(source,0);
    if(frames<1||6L+frames*8L>source.length)throw new IOException("Invalid classic panel frames.");
    for(int frame=0;frame<frames;frame++) {
      int at=6+frame*8,w=source[at+2]&255,h=source[at+3]&255,base=(int)u32(source,at+4);
      if(base<0||base>=source.length)throw new IOException("Invalid classic panel frame offset.");
      if(raw){if(base+(long)w*h>source.length)throw new IOException("Truncated classic panel.");for(int i=base;i<base+w*h;i++)result[i]=(byte)map[source[i]&255];continue;}
      if(base+h*2L>source.length)throw new IOException("Truncated classic panel rows.");
      for(int y=0;y<h;y++){int p=base+u16(source,base+y*2),x=0;
        while(x<w){if(p>=source.length)throw new IOException("Truncated classic panel pixels.");int command=source[p++]&255,n=(command&128)!=0?command&127:(command&64)!=0?command&63:command;
          if(n==0||x+n>w)throw new IOException("Invalid classic panel run.");x+=n;if((command&128)!=0)continue;int count=(command&64)!=0?1:n;
          if(p+count>source.length)throw new IOException("Truncated classic panel run.");for(int j=0;j<count;j++){if(!touched[p])result[p]=(byte)map[source[p]&255];touched[p++]=true;}
        }
      }
    }
    return result;
  }
  private ClassicImages140(){}
}
