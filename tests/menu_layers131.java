package org.openbw.androidtest;
import android.graphics.*;import java.io.*;import java.lang.management.ManagementFactory;import java.lang.reflect.Field;import java.nio.*;import java.util.*;
public class MenuLayers131 {
 static native long[] counters(); static native void resetCounters();
 static void need(boolean x,String why){if(!x)throw new AssertionError(why);}
 static long hash(Bitmap b){ByteBuffer p=b.buffer.duplicate();long v=0xcbf29ce484222325L;while(p.hasRemaining()){v^=p.get()&255;v*=1099511628211L;}return v;}
 static long target(Hd2Movie m,long t)throws Exception{Field f=Hd2Movie.class.getDeclaredField("interval");f.setAccessible(true);long interval=f.getInt(m),duration=m.durationMs();return duration>0?(t%duration)/interval*interval:-2;}
 public static void main(String[] a)throws Exception{
  System.load(a[0]);File root=new File(a[1]);boolean campaign=a[2].equals("campaign");PrintWriter trace=new PrintWriter(new File(a[3]));
  String[] paths=campaign?new String[]{"glue/campaign/diskprot.webm","glue/campaign/diskterr.webm","glue/campaign/diskzerg.webm","glue/campaign/prot.webm","glue/campaign/terr.webm","glue/campaign/zerg.webm","glue/campaign/terron.webm"}:new String[]{"hd2/glue/mainmenu/single.webm","hd2/glue/mainmenu/multi.webm","hd2/glue/mainmenu/exit.webm","hd2/glue/mainmenu/singleon.webm"};
  int[][] sizes=campaign?new int[][]{{148,60},{148,60},{148,60},{208,212},{232,208},{196,220},{232,208}}:new int[][]{{425,175},{282,270},{204,182},{425,200}};
  Hd2Movie[] clips=new Hd2Movie[paths.length];for(int i=0;i<clips.length;++i)clips[i]=new Hd2Movie(new File(root,paths[i]),sizes[i][0]*2,sizes[i][1]*2);
  Canvas c=new Canvas();Paint p=new Paint();long[] start=null;long allocations=0,allocatedBytes=0,totalDrawCpu=0;long[] latency=new long[90];int readyFrames=0;
  java.lang.management.ThreadMXBean cpu=ManagementFactory.getThreadMXBean();cpu.setThreadCpuTimeEnabled(true);
  for(int frame=-1;frame<90;++frame){long t=frame<0?0:Math.round((frame+1)*1000.0/15),begin=System.nanoTime();boolean[] ready=new boolean[clips.length];Bitmap[] presented=new Bitmap[clips.length];int left=clips.length;
   while(left>0){long before=cpu.getCurrentThreadCpuTime();for(int i=0;i<clips.length;++i)if(!ready[i]){c.last=null;boolean visible=clips[i].draw(c,0,0,sizes[i][0],sizes[i][1],t,true,p);need(!clips[i].failed(),"Decoder failed for "+paths[i]);if(visible&&c.last!=null&&c.last.stamp==target(clips[i],t)){ready[i]=true;presented[i]=c.last;--left;}}
    long cost=cpu.getCurrentThreadCpuTime()-before;if(frame>=0)totalDrawCpu+=cost;
    need(System.nanoTime()-begin<20_000_000_000L,"Playback stalled at frame "+frame);if(left>0)Thread.sleep(1);
   }
   if(frame<0){start=counters();allocations=Bitmap.allocations;allocatedBytes=Bitmap.allocatedBytes;continue;}
   latency[frame]=System.nanoTime()-begin;readyFrames+=clips.length;
   trace.print("{\"frame\":"+frame+",\"timeMs\":"+t+",\"layers\":[");for(int i=0;i<clips.length;++i){if(i>0)trace.print(',');trace.print("{\"path\":\""+paths[i]+"\",\"time\":"+presented[i].stamp+",\"width\":"+presented[i].getWidth()+",\"height\":"+presented[i].getHeight()+",\"hash\":\""+Long.toHexString(hash(presented[i]))+"\"}");}trace.println("]}");
  }
  trace.close();long[] end=counters();Arrays.sort(latency);long nativeCpu=end[6]-start[6];
  System.out.print("RESULT {\"passed\":true,\"layers\":"+clips.length+",\"frames\":90,\"presentedLayers\":"+readyFrames+",\"warmOpens\":"+(end[0]-start[0])+",\"warmCloses\":"+(end[1]-start[1])+",\"warmNativeFrames\":"+(end[2]-start[2])+",\"warmPackets\":"+(end[3]-start[3])+",\"warmAlphaPackets\":"+(end[4]-start[4])+",\"warmResets\":"+(end[5]-start[5])+",\"nativeCpuMs\":"+(nativeCpu/1e6)+",\"drawCpuMs\":"+(totalDrawCpu/1e6)+",\"totalCpuMs\":"+((nativeCpu+totalDrawCpu)/1e6)+",\"p95SettledLatencyMs\":"+(latency[85]/1e6)+",\"warmBitmapAllocations\":"+(Bitmap.allocations-allocations)+",\"warmBitmapAllocatedBytes\":"+(Bitmap.allocatedBytes-allocatedBytes)+",\"peakDecoders\":"+end[7]+"}");
  for(Hd2Movie m:clips)m.close();
 }
}
