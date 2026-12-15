package org.openbw.androidtest;
import java.io.*;
import java.nio.file.*;
import java.security.MessageDigest;
import java.util.*;
import java.util.concurrent.*;

/** Runs the release browser parser, room admission, transfer, client, and native game entry points. */
public class UpstreamRoomGuest201 implements ScrLanClient200.Listener {
    protected final CountDownLatch end = new CountDownLatch(1);
    private final String driver,core;
    protected final int requiredFrame;
    private final boolean missing;
    private Process process;
    private BufferedReader in;
    private PrintWriter out;
    protected int frame, installs, local, sends, received;
    private boolean orders;
    UpstreamRoomGuest201(String[] args) {
        driver=args[0];core=args[1];requiredFrame=Integer.parseInt(args[4]);missing=args[5].equals("download");
    }
    protected String rpc(String line)throws Exception {
        out.println(line);
        for (String s;(s=in.readLine())!=null;) {
            if(s.startsWith("OK "))return s.substring(3);
            if(s.startsWith("ERR "))throw new IOException(s);
            System.err.println(s);
        }
        throw new EOFException("Native guest exited");
    }
    private static String table(int[] values) {
        StringBuilder result=new StringBuilder();
        for(int v:values)result.append(' ').append(v);
        return result.toString();
    }
    public void status(String text){System.out.println("STATUS "+text);}
    protected int hostSlot;
    public void prepare201(File map,int slot,int[] peers,int[] races,int[] controllers,int[] teams,int[] colors,
                            int mode,int speed,int rate,long seed)throws Exception {
        if(missing && installs!=1)throw new IOException("Entered game before stock map import");
        local=slot;
        hostSlot=peers[0];
        System.out.printf("PREPARE local=%d peers=%s races=%s controllers=%s teams=%s colors=%s mode=%d speed=%d rate=%d seed=%08x%n",
            local,Arrays.toString(peers),Arrays.toString(races),Arrays.toString(controllers),Arrays.toString(teams),Arrays.toString(colors),mode,speed,rate,seed);
        process=new ProcessBuilder(driver,core,map.getAbsolutePath(),requiredFrame>400?"economy":"short").redirectError(ProcessBuilder.Redirect.INHERIT).start();
        in=new BufferedReader(new InputStreamReader(process.getInputStream()));
        out=new PrintWriter(process.getOutputStream(),true);
        rpc("start "+slot+" "+mode+" "+speed+" "+rate+" "+seed+" "+peers.length+
            table(peers)+table(races)+table(controllers)+table(teams)+table(colors));
    }
    public byte[] localTurn(int update)throws Exception {
        byte[] bytes=HexFormat.of().parseHex(rpc("local "+update));
        if(update==18) {
            if(bytes.length<=7)throw new IOException("Native worker command missing");
            orders=true;System.out.println("GUEST_ORDER "+HexFormat.of().formatHex(bytes));
        }
        if(requiredFrame>400 && (update==48 || update==120))System.out.println("ECONOMY update="+update+" payload="+HexFormat.of().formatHex(bytes));
        ++sends;
        return bytes;
    }
    public void turns201(int sequence,byte[][] streams)throws Exception {
        StringBuilder command=new StringBuilder("apply ").append(sequence);
        for(byte[] bytes:streams)command.append(' ').append(bytes==null?"null":bytes.length==0?"-":HexFormat.of().formatHex(bytes));
        frame=Integer.parseInt(rpc(command.toString()));
        ++received;
        if(frame>=requiredFrame)end.countDown();
    }
    public void ended(String reason){System.out.println("ENDED "+reason);end.countDown();}
    protected void opened(ScrLanClient200 client) {}
    protected void verifyRun() {
        if(frame<requiredFrame || !orders || installs!=(missing?1:0))
            throw new AssertionError("frame "+frame+" imported "+installs+" orders "+orders);
    }
    final void run(String[] args)throws Exception {
        RemasteredMdns200.Room room=DiscoverRoom201.read(Path.of(args[6]),Integer.parseInt(args[3]));
        if(!ScrRoomMap200.supported(room))throw new IOException("Production picker rejected the original four-slot room");
        Path dir=Files.createTempDirectory("pc201-guest-");
        Path stock=Path.of(args[2]);
        try {
            File localFile=missing?null:ScrRoomMap200.find(List.of(stock.toFile()),room.mapFileSize,room.mapCrc,room.mapMd5);
            if(!missing && localFile==null)throw new IOException("Production lookup failed");
            ScrMapTransfer201.Installer installer=(staged,name)->{
                if(!missing || ++installs!=1 || !name.equals(room.mapFile))throw new IOException("Unexpected import "+name);
                byte[] bytes=Files.readAllBytes(staged.toPath());
                String hash=HexFormat.of().formatHex(MessageDigest.getInstance("SHA-256").digest(bytes));
                if(!hash.equals("de392bcb13f7f88893b9b67931bae4464cdf6b488509e85f2ff084012e443f0c"))
                    throw new IOException("Downloaded archive differs from original");
                Path installed=dir.resolve("imported.scm");
                Files.copy(staged.toPath(),installed);
                System.out.println("INSTALLED bytes="+bytes.length+" sha256="+hash);
                return installed.toFile();
            };
            try(ScrLanClient200 client=new ScrLanClient200(room,"StarDroid",localFile,dir.toFile(),installer,this)){
                opened(client);client.start();end.await(Math.max(105,requiredFrame/16+50),TimeUnit.SECONDS);
            }
            verifyRun();
            System.out.printf("GUEST frames=%d sends=%d applied=%d imports=%d%n",frame,sends,received,installs);
        } finally {
            if(process!=null)process.destroy();
            try(var files=Files.list(dir)){for(Path file:files.toList())Files.delete(file);}
            Files.delete(dir);
        }
    }
    public static void main(String[] args)throws Exception {new UpstreamRoomGuest201(args).run(args);}
}
