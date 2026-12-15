package org.openbw.androidtest;

import java.util.*;

/** Drives normal StarDroid commands and callbacks. The native process holds the actual guest game state. */
public final class GameplayGuest202 extends UpstreamRoomGuest201 {
    private final String scenario;
    private ScrLanClient200 client;
    public void prepare201(java.io.File map,int slot,int[] peers,int[] races,int[] controllers,int[] teams,int[] colors,
                           int mode,int speed,int rate,long seed)throws Exception{
        if(!scenario.equals("slow-start")){
            super.prepare201(map,slot,peers,races,controllers,teams,colors,mode,speed,rate,seed);
            return;
        }
        java.util.concurrent.FutureTask<Void> load=new java.util.concurrent.FutureTask<>(()->{
            Thread.sleep(22000);
            super.prepare201(map,slot,peers,races,controllers,teams,colors,mode,speed,rate,seed);
            return null;
        });
        long begin=System.nanoTime();
        Thread worker=new Thread(load,"slow-render-test");worker.setDaemon(true);worker.start();
        try{client.awaitPreparation203(load);}
        finally{load.cancel(true);}
        System.out.printf("SLOW_PREPARED elapsedMs=%d%n",(System.nanoTime()-begin)/1_000_000L);
    }
    private final List<Integer> checkedRaces=List.of(6,0,1,2,6);
    private int confirmedRaces;
    private long countdownStart=-1;
    private int previousSecond=-1;
    public void race201(int race){
        if(!scenario.equals("race-countdown") || confirmedRaces>=checkedRaces.size())return;
        if(race==7 && confirmedRaces==0)return;
        require(race==checkedRaces.get(confirmedRaces),"Unexpected race acknowledged: "+race);
        if(++confirmedRaces<checkedRaces.size())client.chooseRace201(checkedRaces.get(confirmedRaces));
    }
    public void lobby202(ScrLanPeer200.LobbyView view){
        if(!scenario.equals("race-countdown") || view.countdownSeconds<0 || previousSecond==view.countdownSeconds)return;
        long time=System.nanoTime();
        if(countdownStart<0)countdownStart=time;
        int second=view.countdownSeconds;
        require(previousSecond<0?second==5:second==previousSecond-1,"Countdown skipped a second");
        long elapsed=(time-countdownStart)/1_000_000L;
        require(Math.abs((5-second)*1000L-elapsed)<=300,"Incorrect countdown cadence "+elapsed);
        System.out.printf("GUEST_COUNTDOWN remaining=%d elapsedMs=%d%n",second,elapsed);
        previousSecond=second;
    }
    private String reason="", pausedSnapshot;
    private final Set<String> lobby=new HashSet<>(), game=new HashSet<>();
    private int pauses, resumes, pausedTurn, firstFrame;
    private boolean askedPause,askedResume,localExit,rallyObserved,recipientBarrier;
    GameplayGuest202(String[] args,String scenario){super(args);this.scenario=scenario;}
    protected void opened(ScrLanClient200 c){client=c;}
    private static void require(boolean condition,String detail) {if(!condition)throw new AssertionError(detail);}
    public void chat202(int peer,String sender,String text){
        System.out.println("GUEST_LOBBY_CHAT "+peer+" "+sender+" "+text);
        if(peer!=0 || !lobby.add(text))return;
        if(text.equals("Desktop lobby ✓"))require(client.sendChat202("Android lobby ✓"),"Could not reply in lobby");
        if(text.equals("Desktop lobby accepted") && scenario.equals("guest-leave-lobby")){
            localExit=true;client.close();
        }
    }
    public void gameChat202(int slot,String name,String text,boolean whisper){
        System.out.printf("GUEST_GAME_CHAT slot=%d name=%s whisper=%s text=%s%n",slot,name,whisper,text);
        if(scenario.equals("three-leaver") && whisper)throw new AssertionError("Nonrecipient saw private traffic");
        if(scenario.equals("three-leaver") && (text.contains("private") || text.equals("Android named")))throw new AssertionError("Nonrecipient saw private content");
        if(whisper && name.equals("Desktop201") && text.equals("Desktop private")){
            require(scenario.equals("three-survive"),"Expected targeted whisper at one peer");
            require(client.sendChat202("/r Android private") && client.sendChat202("/w Desktop201 Android named"),"Directed response failed");
        }
        if(!whisper && name.equals("Desktop201") && text.equals("whisper check done"))recipientBarrier=true;
        if(name.equals("Desktop201") && !whisper && game.add(text) && text.startsWith("Desktop paused ")){
            String reply=text.replace("Desktop","Android");
            require(client.sendChat202(reply),"Could not send paused chat");
        }
    }
    public byte[] localTurn(int update)throws Exception{
        if(scenario.equals("play") && update>=630 && !askedPause){
            rpc("pause 1");askedPause=true;
        }
        if(scenario.equals("play") && pauses==2 && resumes==1 && update-pausedTurn>=17 && !askedResume){
            rpc("pause 0");askedResume=true;
        }
        return super.localTurn(update);
    }
    public void turns201(int sequence,byte[][] streams)throws Exception{
        super.turns201(sequence,streams);
        if(scenario.equals("guest-leave-game") && frame>=62 && !localExit){
            localExit=true;client.close();return;
        }
        if(scenario.equals("three-leaver") && recipientBarrier && frame>=80 && !localExit){
            localExit=true;client.close();return;
        }
        if(!scenario.equals("play"))return;
        if(frame>=1160 && !rallyObserved){
            String point=rpc("rally "+hostSlot);require(point.equals("1992 3720"),"Desktop rally did not reach guest Nexus: "+point);
            rallyObserved=true;System.out.println("GUEST_RALLY nexus=1992,3720 frame="+frame);
        }
        String[] data=rpc("view").split(" ");
        boolean nowPaused=data[1].equals("1");
        String world=data[3]+"/"+data[4]+"/"+data[5];
        if(nowPaused && pausedSnapshot==null){
            pausedSnapshot=world;pausedTurn=sends;firstFrame=frame;++pauses;
            System.out.printf("GUEST_PAUSED n=%d seq=%d frame=%d quota=%s world=%s%n",pauses,sequence,frame,data[2],world);
        }else if(nowPaused){
            require(world.equals(pausedSnapshot),"Guest units, RNG or minerals changed while paused");
        }else if(pausedSnapshot!=null){
            require(sends-pausedTurn>=8,"Guest did not exchange turns while paused");
            ++resumes;System.out.printf("GUEST_RESUMED n=%d exchanged=%d startFrame=%d endFrame=%d%n",resumes,sends-pausedTurn,firstFrame,frame);
            pausedSnapshot=null;
        }
    }
    public void turns202(int sequence,byte[][] streams,int[] slots,int[] reasons)throws Exception{
        require((scenario.equals("three-survive") || scenario.equals("original-host-exits")) && slots.length==1 && reasons.length==1 && reasons[0]==3,"Unexpected departure");
        StringBuilder command=new StringBuilder("depart ").append(sequence).append(" 1 ").append(slots[0]).append(' ').append(reasons[0]);
        for(byte[] bytes:streams)command.append(' ').append(bytes==null?"null":bytes.length==0?"-":HexFormat.of().formatHex(bytes));
        frame=Integer.parseInt(rpc(command.toString()));++received;
        System.out.printf("GUEST_SURVIVOR firstLeave seq=%d slot=%d code=%d frame=%d%n",sequence,slots[0],reasons[0],frame);
    }
    public void ended(String detail){reason=detail;super.ended(detail);}
    protected void verifyRun(){
        require(lobby.contains("Desktop lobby ✓"),"No independent desktop lobby chat");
        if(scenario.contains("leave-") || scenario.equals("three-leaver")){
            require(localExit?reason.equals("Left PC room"):reason.toLowerCase(Locale.ROOT).contains("host") && reason.toLowerCase(Locale.ROOT).contains("left"),
                    "Incorrect departure reason "+reason);
            if(scenario.endsWith("lobby"))require(frame==0 && received==0,"Lobby departure created a game");
            else require(frame>=30,"Game departed before start");
            System.out.printf("GUEST_DEPARTURE local=%s frame=%d reason=%s%n",localExit,frame,reason);return;
        }
        super.verifyRun();
        if(scenario.equals("race-countdown")){
            require(confirmedRaces==5,"Desktop did not confirm default and explicitly reselected Random");
            require(previousSecond==0,"Game started before the countdown finished");
        }
        if(scenario.equals("play")) require(rallyObserved,"No host-originated order applied");
        if(scenario.equals("three-survive"))require(recipientBarrier,"Missing private chat broadcast barrier");
        if(scenario.equals("play")) require(pauses==2 && resumes==2 && game.containsAll(List.of("Desktop paused 1","Desktop paused 2")),
            "Missing controls/chat. pauses="+pauses+" resumes="+resumes+" chat="+game);
    }
    public static void main(String[] args)throws Exception {
        String[] session=Arrays.copyOfRange(args,1,args.length);
        new GameplayGuest202(session,args[0]).run(session);
    }
}
