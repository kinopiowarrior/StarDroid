package org.openbw.androidtest;

import org.openbw.androidtest.scrprovider.ProviderPacket;
import org.openbw.androidtest.scrprovider.ProviderPeer;
import org.openbw.androidtest.scrprovider.LobbyResolution201;
import org.openbw.androidtest.scrprovider.StandardGame201;
import java.util.HashMap;
import java.util.Map;
import org.openbw.androidtest.scrprovider.ProviderSession;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.Inet4Address;
import java.net.InetAddress;
import java.net.InetSocketAddress;
import java.net.SocketTimeoutException;
import java.nio.charset.StandardCharsets;
import java.security.SecureRandom;
import java.util.Arrays;
import java.util.ArrayDeque;
import java.util.concurrent.TimeUnit;
import java.util.zip.CRC32;

/** Joins a direct, standard SCR LAN room from its advertised IPv4 endpoint. */
final class ScrLanClient200 implements AutoCloseable {
    interface Listener {
        void status(String text);
        default void race201(int race) {}
        default void preparing203(ScrLanClient200 owner) {}
        default void lobby202(ScrLanPeer200.LobbyView view) {}
        default void chat202(int peer,String name,String text) {}
        default void gameNames202(String[] namesBySlot) {}
        default void gameChat202(int slot,String name,String text,boolean whisper) {}
        default void prepare(File map, int localSlot, int[] races, long seed) throws Exception {
            throw new IOException("This listener cannot start a PC game.");
        }
        default void prepare201(File map,int localSlot,int[] peerSlots,int[] races,int[] controllers,
                                int[] teams,int[] colors,int mode,int speed,int turnRate,long seed) throws Exception {
            if (peerSlots.length!=2 || peerSlots[0]!=0 || peerSlots[1]!=1)
                throw new IOException("This listener requires the original two-slot test profile.");
            prepare(map,localSlot,Arrays.copyOf(races,2),seed);
        }
        byte[] localTurn(int update) throws Exception;
        default void turns(int sequence, byte[] host, byte[] joiner) throws Exception {
            throw new IOException("This listener cannot apply a PC game turn.");
        }
        default void turns201(int sequence,byte[][] streams) throws Exception { turns(sequence,streams[0],streams[1]); }
        default void turns202(int sequence,byte[][] streams,int[] departedSlots,int[] reasons) throws Exception {
            throw new IOException("This PC game listener cannot continue after a player leaves.");
        }
        void ended(String reason);
    }
    interface SocketBinder { void bind(DatagramSocket socket) throws IOException; }

    private static final byte[] KEEP_ALIVE = {5};
    private int discoveryType=13, discoverySubtype=1, speed=6, turnRate=24, gameType;
    private int[] gameSlotsByPeer;
    private final String[] playerNames=new String[8];
    private final ArrayDeque<ScrLanPeer200.ChatSend> outgoingChat=new ArrayDeque<>();
    // Host messages and roster turns travel on independent channels.
    // Keep early greetings on the network thread until we can reply.
    private final ArrayDeque<String> earlyHostChat=new ArrayDeque<>();
    private volatile int chatPhase; // 0 for joining/closed, 1 for lobby, 2 for game
    private int chatLocalPeer=-1,lastWhisper=-1;
    private int[] chatSlots;
    private long countdownAt=-1;
    private int lastCountdown=-1;
    private final ArrayDeque<int[]> departures=new ArrayDeque<>();
    private final boolean[] departing=new boolean[8];
    private boolean originalHostLeft;
    private final java.util.concurrent.atomic.AtomicInteger requestedRace=new java.util.concurrent.atomic.AtomicInteger(-1);
    private final java.util.concurrent.atomic.AtomicInteger requestedColor=new java.util.concurrent.atomic.AtomicInteger(-1);
    void chooseColor(int slot,int color) {
        if(slot>=0 && slot<8 && color>=0 && color<=LobbyResolution201.COLOR_NONE)
            requestedColor.set(slot<<8|color);
    }

    private int announcedSlot=-1, announcedRace=-1, frameBudget, framesAfterTurn=1;
    private final Map<InetSocketAddress,Probe> probesByPeer=new HashMap<>();
    private static final class Probe { int count; long last; }

    synchronized void configureRoom(int sdkType,int subtype,int speed,int turnRate) {
        if (started) throw new IllegalStateException("The PC room is already running.");
        String reason=StandardGame201.rejection(sdkType,subtype,speed,turnRate);
        if (reason!=null) throw new IllegalArgumentException(reason);
        discoveryType=sdkType;discoverySubtype=subtype;this.speed=speed;this.turnRate=turnRate==0 ? 24 : turnRate;
    }

    void chooseRace201(int race) {
        if (race!=0 && race!=1 && race!=2 && race!=ScrLanPeer200.RANDOM_RACE) throw new IllegalArgumentException("Invalid PC lobby race.");
        requestedRace.set(race);
    }

    synchronized int activeHumanPlayers204() {
        if (closed || chatPhase != 2 || chatSlots == null) return 0;
        int count = 0;
        for (int slot : chatSlots) if (slot >= 0) ++count;
        return count;
    }

    synchronized boolean sendChat202(String text) {
        boolean game=chatPhase==2;
        if(closed || chatPhase==0 || outgoingChat.size()>=16)return false;
        ScrLanPeer200.ChatSend send=ScrLanPeer200.addressedChat(game,text,chatLocalPeer,lastWhisper,chatSlots,playerNames);
        if(send==null)return false;
        outgoingChat.addLast(send);
        return true;
    }

    private void sendChatMessages() {
        for(;;){
            ScrLanPeer200.ChatSend send;
            synchronized(this){send=outgoingChat.pollFirst();}
            if(send==null)return;
            byte[] packet=send.packet;
            boolean game=packet[0]!=0x4c;
            if(chatPhase!=(game?2:1))continue;
            if(game){
                // Game sends exclude self. Never replace a private recipient with a broadcast.
                if(send.target>=0 && (gameSlotsByPeer[send.target]<0 || departing[send.target]))continue;
                if(provider.sendMessage(send.target,packet))receiveChat(provider.getLocalIdentifier(),packet);
            }else provider.sendMessage(-1,packet);
        }
    }

    private void receiveChat(int peer,byte[] packet) {
        if(peer<0 || peer>=8)return;
        boolean game=chatPhase==2;
        int slot=game?gameSlotsByPeer[peer]:room.slotFor(peer);
        String text=ScrLanPeer200.chatText(game,packet);
        if(text==null || closed)return;
        if(!game && peer==0 && room.seed<0 && (slot<0 || chatPhase==0)){
            if(earlyHostChat.size()<16)earlyHostChat.addLast(text);
            return;
        }
        if(slot<0)return;
        String name=playerNames[peer]==null?"":playerNames[peer];
        if(game){
            boolean whisper=packet[0]==1;
            if(whisper && peer!=provider.getLocalIdentifier()){
                synchronized(this){lastWhisper=peer;}
            }
            listener.gameChat202(slot,name,text,whisper);
        }
        else listener.chat202(peer,name,text);
    }

    private final InetSocketAddress host;
    private final String nickname;
    private File installedMap;
    private ScrMapTransfer201 mapTransfer;
    private long mapSettingsAt;
    private int reportedPercent = -1;
    private boolean askedToShare;
    private final Listener listener;
    private final ScrLanPeer200.RoomSetup room = new ScrLanPeer200.RoomSetup();
    private final ByteArrayOutputStream pending = new ByteArrayOutputStream();
    private final byte[] receiveBuffer = new byte[2049];
    private final long senderKey = new SecureRandom().nextLong();
    private volatile DatagramSocket socket;
    private volatile boolean closed;
    private boolean started, connected;
    private int gameTurnsSent, gameTurnsConsumed;
    private long lastCompleted, lastPeer, localChecksum, mapBytes;
    private IOException sendError;
    private ProviderSession provider;

    ScrLanClient200(InetAddress address, int port, String nickname, File installedMap, Listener listener) {
        if (!(address instanceof Inet4Address) || port < 1 || port > 65535 || listener == null
                || nickname == null || nickname.isEmpty() || nickname.indexOf(0) >= 0) {
            throw new IllegalArgumentException("Invalid PC room or local player");
        }
        this.host = new InetSocketAddress(address, port);
        this.nickname = wireName(nickname);
        this.installedMap = installedMap;
        this.listener = listener;
    }

    ScrLanClient200(RemasteredMdns200.Room advertised, String nickname, File installedMap, File cache,
                    ScrMapTransfer201.Installer installer, Listener listener) {
        this(advertised.host, advertised.port, nickname, installedMap, listener);
        configureRoom(advertised.sdkType, advertised.subtype, advertised.speed, advertised.turnRate);
        mapTransfer = new ScrMapTransfer201(advertised.mapFileSize, advertised.mapCrc, advertised.mapMd5,
                advertised.mapFile, installedMap, cache, installer);
    }

    static String wireName(String name) {
        int end=0, bytes=0;
        while (end < name.length()) {
            int point=name.codePointAt(end);
            int size=point<0x80 ? 1 : point<0x800 ? 2 : point<0x10000 ? 3 : 4;
            if (bytes+size > 24) break;
            bytes+=size;
            end+=Character.charCount(point);
        }
        return name.substring(0,end);
    }

    synchronized void start() { start(null); }

    synchronized void start(SocketBinder binder) {
        if (started || closed) throw new IllegalStateException("PC session already started or closed");
        started = true;
        Thread thread = new Thread(() -> run(binder), "StarDroid-PC-LAN");
        thread.setDaemon(true);
        thread.start();
    }

    @Override public synchronized void close() {
        closed = true;
        // A short receive timeout lets the worker send the ordinary departure record before closing.
    }

    private static long now() { return TimeUnit.NANOSECONDS.toMillis(System.nanoTime()); }

    private void verifyLocalMap() throws IOException {
        if (mapTransfer != null) {
            mapTransfer.verifyInstalled();
            installedMap = mapTransfer.file();
            return;
        }
        if (installedMap == null || !installedMap.isFile() || installedMap.length() <= 0 || installedMap.length() > 128L * 1024 * 1024) {
            throw new IOException("The selected PC map is unavailable");
        }
        CRC32 crc = new CRC32();
        byte[] buffer = new byte[32768];
        try (FileInputStream stream = new FileInputStream(installedMap)) {
            for (int n; (n = stream.read(buffer)) != -1;) {
                crc.update(buffer, 0, n);
                mapBytes += n;
            }
        }
        localChecksum = ~crc.getValue() & 0xffffffffL;
    }

    private void run(SocketBinder binder) {
        String reason = "Left PC room";
        try (DatagramSocket transport = new DatagramSocket(null)) {
            socket = transport;
            if (binder != null) binder.bind(transport);
            transport.bind(new InetSocketAddress(0));
            // Direct peers introduced by the selected host use this same bound socket.
            transport.setSoTimeout(5);
            verifyLocalMap();
            if (closed) return;
            listener.status("Connecting to PC");
            lastPeer = now();
            provider = new ProviderSession(this::sendPacket, () -> (int)now());
            provider.beginJoin(host, nickname, "", "");
            try {
                while (!closed) {
                    receive(transport);
                    provider.update();
                    if (sendError != null) throw sendError;
                    if (now() - lastPeer >= 20000) throw new IOException(originalHostLeft?"The other PC players stopped responding":"PC host stopped responding");
                    update();
                }
            } finally {
                if (connected && !transport.isClosed()) {
                    provider.leave(room.seed>=0?3:0x40000001);
                    // Retain the socket for the provider's pending turn and departure acknowledgments.
                    long until=now()+500;
                    while(now()<until){receive(transport);provider.update();}
                }
            }
        } catch (Exception e) {
            if (!closed) reason = e.getMessage() == null ? "PC LAN session ended" : e.getMessage();
        } finally {
            closed = true;
            chatPhase=0;
            socket = null;
            if (mapTransfer != null) mapTransfer.close();
            listener.ended(reason);
        }
    }

    private boolean knownEndpoint(InetSocketAddress address) {
        if(host.equals(address))return true;
        if(provider==null || !(address.getAddress() instanceof Inet4Address) || address.getAddress().isMulticastAddress()
                || address.getAddress().isAnyLocalAddress())return false;
        for(ProviderPeer peer:provider.getPeers()) {
            if(peer.getIdentifier()>=0 && peer.getIdentifier()<8 && address.equals(peer.getAddress()))return true;
        }
        return false;
    }

    private void sendPacket(InetSocketAddress destination, ProviderPacket packet) {
        if (!knownEndpoint(destination) || sendError != null) return;
        try {
            long tick = now();
            Probe probe=probesByPeer.get(destination);
            if(probe==null){probe=new Probe();probesByPeer.put(destination,probe);}
            if(tick-probe.last>5000)probe.count=0;
            boolean probing=probe.count<4;
            byte[] route = new byte[0];
            if (probing) {
                probe.count++;
                probe.last=tick;
                route = ScrLanPeer200.Proxy.destination(destination.getAddress().getAddress(), destination.getPort());
            }
            ScrLanPeer200.Packet inner = ScrLanPeer200.Packet.parse(packet.getEncodedBytes());
            byte[] wire = ScrLanPeer200.Proxy.data(inner, senderKey,
                    probing ? Math.max(1L, TimeUnit.NANOSECONDS.toMicros(System.nanoTime())) : 0L, route);
            socket.send(new DatagramPacket(wire, wire.length, destination));
        } catch (IOException e) {
            sendError = e;
        }
    }

    private void receive(DatagramSocket transport) throws IOException {
        DatagramPacket packet = new DatagramPacket(receiveBuffer, receiveBuffer.length);
        try { transport.receive(packet); }
        catch (SocketTimeoutException timeout) { return; }
        InetSocketAddress source=(InetSocketAddress)packet.getSocketAddress();
        if (!knownEndpoint(source) || packet.getLength() > 2048) return;
        ScrLanPeer200.Proxy proxy;
        ScrLanPeer200.Packet inner;
        try {
            proxy = ScrLanPeer200.Proxy.parse(Arrays.copyOf(receiveBuffer, packet.getLength()));
            if (proxy.isProbeAnswer()) return;
            inner = proxy.packet();
            if (proxy.timestamp() != 0) {
                byte[] answer = proxy.answerDirectProbe();
                transport.send(new DatagramPacket(answer, answer.length, source));
            }
        } catch (IOException invalid) {
            return;
        }
        if(host.equals(source) || originalHostLeft)lastPeer=now();
        provider.receive(source, inner.encode());
    }

    private void update() throws Exception {
        if (!connected) {
            ProviderSession.JoinState join = provider.pollJoin();
            if (join == ProviderSession.JoinState.REJECTED) throw new IOException("The PC host refused this join");
            if (join == ProviderSession.JoinState.TIMED_OUT) throw new IOException("PC room join timed out");
            if (join != ProviderSession.JoinState.JOINED) return;
            if (provider.getLocalIdentifier()<1 || provider.getLocalIdentifier()>=8) throw new IOException("The PC host did not assign a playable slot.");
            gameType=StandardGame201.verify(provider.getGameData(),discoveryType,discoverySubtype);
            connected = true;
            listener.status("Joining PC room");
            provider.sendTurn(KEEP_ALIVE);
            provider.sendTurn(KEEP_ALIVE);
            lastCompleted = now();
        }

        processEvents();
        sendChatMessages();
        for (ProviderSession.Message message; (message = provider.receiveMessage()) != null;) {
            byte[] packet = message.getData();
            if(packet.length==0)continue;
            if(chatPhase==2 || packet[0]==0x4c){
                receiveChat(message.getSender(),packet);
                continue;
            }
            if (mapTransfer != null && packet.length > 0 && packet[0] == 0x4f) {
                int from = message.getSender();
                if (from == 0) room.message(true, packet);
                mapTransfer.receive(from, packet, (target, reply) -> {
                    if (target == provider.getLocalIdentifier()) return;
                    provider.sendMessage(target, reply);
                    if (target == 0 && reply[3] == 0) room.message(false, reply);
                });
                installedMap = mapTransfer.file();
                reportMapProgress();
            } else if (message.getSender() == 0) message(packet);
        }
        checkMapSharing();
        if(room.seed<0)publishLobby();
        long elapsed = now() - lastCompleted;
        if (elapsed > 20000) throw new IOException("PC lockstep stalled while waiting for players");
        if (elapsed < (room.seed < 0 ? 50 : StandardGame201.duration(speed)*framesAfterTurn)) return;

        // Lobby maintains two submitted turns. Gameplay fills the third before consuming one.
        if (room.seed >= 0 && provider.getTurnsInTransit() < 3) {
            int update = Math.max(1, gameTurnsSent);
            byte[] outgoing = listener.localTurn(update);
            if (outgoing == null || outgoing.length < 7 || outgoing[0] != 0x37 || outgoing.length > 500) {
                throw new IOException("Native game could not produce a PC turn");
            }
            // The two startup sequences refer to the same Sync sample. Player commands belong only to their first sequence.
            if(gameTurnsSent==1 && outgoing.length>7)outgoing=Arrays.copyOf(outgoing,7);
            provider.sendTurn(outgoing);
            gameTurnsSent++;
        }
        int sequence = provider.getSelf().getChannel(ProviderPacket.TURN).getExpectedSequence();
        ProviderSession.TurnBatch batch = provider.receiveTurns(0, 8, 0);
        processEvents();
        if (!batch.isComplete()) return;
        lastCompleted = now();
        if (room.seed < 0) {
            if(batch.getTurn(0)==null || batch.getTurn(provider.getLocalIdentifier())==null)
                throw new IOException("The PC lobby lost a player.");
            provider.sendTurn(pending.size() == 0 ? KEEP_ALIVE : pending.toByteArray());
            pending.reset();
            for(int peer=0;peer<8;peer++) {
                byte[] turn=batch.getTurn(peer);
                if(turn!=null)lobbyTurn(sequence,peer,turn);
            }
            updateLobbyRace();
            int choice=requestedColor.getAndSet(-1);
            if(choice>=0 && !room.countdown){
                ScrLanPeer200.LobbyView view=room.snapshot(provider.getLocalIdentifier(),-1,playerNames);
                int slot=choice>>>8,color=choice&255;
                byte[] request=view.colorRequest(slot,color);
                if(request!=null)queue(request);
            }
            publishLobby();
            if (room.seed >= 0) beginGame();
        } else {
            byte[][] commands=new byte[8][];
            for(int peer=0;peer<8;peer++){
                int slot=gameSlotsByPeer[peer];
                byte[] input=batch.getTurn(peer);
                if(slot<0 && input==null)continue;
                if(slot>=0 && input==null && departing[peer])continue;
                if(slot<0 || input==null)throw new IOException("Missing PC player turn.");
                if(gameTurnsConsumed<2 && !Arrays.equals(input,KEEP_ALIVE))throw new IOException("Unexpected PC room-to-game turn.");
                commands[slot]=input;
            }
            if(++gameTurnsConsumed>=2){
                if(departures.isEmpty())listener.turns201(sequence,commands);
                else applyDepartures(sequence,commands);
                frameBudget+=StandardGame201.timeout(speed,turnRate);
                framesAfterTurn=(frameBudget+999)/1000;
                frameBudget-=1000*framesAfterTurn;
            }
        }
    }

    private void message(byte[] data) throws IOException {
        if (data.length == 0) return;
        room.message(true, data);
        switch (data[0] & 255) {
            case 0x4a:
                mapSettingsAt = now();
                byte[] join = new byte[364];
                join[0] = 0x40;
                join[9] = 1;
                join[11] = 5;
                queue(join);
                break;
            case 0x49:
                byte[] profile = new byte[406];
                profile[0] = 0x3a;
                profile[2] = (byte)provider.getLocalIdentifier();
                profile[106] = '?'; profile[107] = '?';
                byte[] name = nickname.getBytes(StandardCharsets.UTF_8);
                System.arraycopy(name,0,profile,206,name.length);
                provider.sendMessage(-2,profile);
                break;
            case 0x4e:
                if(data.length==2)throw new IOException(refusal(data[1]&255));
                break;
            case 0x4f:
                if (data.length >= 4 && data[3] == 1) {
                    byte[] response = ScrLanPeer200.matchingMapStatus(data,mapBytes,localChecksum);
                    provider.sendMessage(0,response);
                    room.message(false,response);
                    queue(new byte[]{0x3d,100});
                    room.progress(provider.getLocalIdentifier(),100);
                    listener.status("Waiting for PC host");
                }
                break;
            default: break;
        }
    }

    static String refusal(int reason) {
        switch(reason){
            case 1: return "The PC host banned this player.";
            case 2: return "The PC room has no open player slot.";
            case 3: return "The PC host left the room";
            case 4: return "The PC room is already starting.";
            case 5: return "The PC host requires a matching saved game.";
            case 6: return "The PC lobby could not transfer the map.";
            case 7: return "The PC host rejected this game version.";
            case 8: return "The PC host rejected this spawn installation.";
            case 9: return "The PC host rejected this map.";
            default: return "The PC host removed this player.";
        }
    }

    private void processEvents() throws IOException {
        for(ProviderSession.Event event;(event=provider.pollEvent())!=null;){
            if(event.getType()==ProviderSession.EVENT_PLAYER_JOINED){room.rosterChanged=true;continue;}
            if(event.getType()!=ProviderSession.EVENT_PLAYER_LEFT)continue;
            int peer=event.getPlayerIdentifier();
            if(peer<0 || peer>=8)continue;
            if(gameSlotsByPeer==null){
                if(peer==0)throw new IOException("The PC host left the room");
                room.left(peer);
                continue;
            }
            if(gameSlotsByPeer[peer]<0 || departing[peer])continue;
            byte[] reason=event.getData();
            departing[peer]=true;
            synchronized(this){if(chatSlots!=null)chatSlots[peer]=-1;}
            departures.addLast(new int[]{peer,reason.length==4?reason[0]&255:0});
            if(peer==0)originalHostLeft=true;
        }
    }

    private void applyDepartures(int sequence,byte[][] commands) throws Exception {
        int remaining=0;
        for(int peer=0;peer<8;peer++)if(gameSlotsByPeer[peer]>=0 && !departing[peer])remaining++;
        if(remaining<2){
            int leaver=departures.getFirst()[0];
            if(leaver==0)throw new IOException("The PC host left the room");
            String name=playerNames[leaver];
            throw new IOException(name==null || name.isEmpty()?"The other player left the game":name+" left the game");
        }
        int[] slots=new int[departures.size()],reasons=new int[departures.size()];
        for(int i=0;i<slots.length;i++){
            int[] event=departures.removeFirst();int peer=event[0];
            slots[i]=gameSlotsByPeer[peer];reasons[i]=event[1];
            gameSlotsByPeer[peer]=-1;departing[peer]=false;
        }
        listener.turns202(sequence,commands,slots,reasons);
    }

    private void lobbyTurn(int sequence,int peer,byte[] turn) throws IOException {
        for(int at=0;at<turn.length;){
            int operation=turn[at]&255,size=lobbyLength(operation);
            if(size==0 || size>turn.length-at){
                if(peer==0)throw new IOException("Unsupported PC room command");
                break;
            }
            if(operation==0x3d && peer!=provider.getLocalIdentifier()){
                int percent=turn[at+1]&255;
                room.progress(peer,percent<=100?percent:0);
            }else if(peer==0){
                byte[] command=Arrays.copyOfRange(turn,at,at+size);
                if(operation!=0x3e || (command[1]&255)<8)room.hostTurn(sequence,command);
                else if((command[2]&255)!=255)throw new IOException("PC observer rooms are unsupported");
            }
            at+=size;
        }
    }

    private void updateLobbyRace() throws IOException {
        int slot=room.slotFor(provider.getLocalIdentifier());
        if(slot<0){
            announcedSlot=-1;
            announcedRace=-1;
            return;
        }
        int race=room.slots[slot][2];
        boolean changed=slot!=announcedSlot || race!=announcedRace;
        if(changed){
            announcedSlot=slot;
            announcedRace=race;
            listener.race201(race);
        }
        if(room.countdown)return;
        int chosen=requestedRace.getAndSet(-1);
        if(chosen<0 && changed && race==LobbyResolution201.SELECTABLE_RACE)
            chosen=ScrLanPeer200.RANDOM_RACE;
        if(chosen>=0)queue(new byte[]{0x41,8,(byte)chosen});
    }

    private void publishLobby() {
        if(room.countdown && countdownAt<0)countdownAt=now();
        int seconds=countdownAt<0?-1:Math.max(0,5-(int)((now()-countdownAt)/1000));
        if(seconds==lastCountdown && !room.rosterChanged)return;
        lastCountdown=seconds;room.rosterChanged=false;
        int local=provider.getLocalIdentifier();
        playerNames[local]=nickname;
        for(ProviderPeer peer:provider.getPeers()){
            int id=peer.getIdentifier();
            if(id>=0 && id<8)playerNames[id]=peer.getName();
        }
        ScrLanPeer200.LobbyView view=room.snapshot(local,seconds,playerNames);
        if(view.localSlot>=0)chatPhase=1;
        listener.lobby202(view);
        if(chatPhase==1 && room.slotFor(0)>=0 && room.seed<0){
            String hostName=playerNames[0]==null?"":playerNames[0];
            while(!closed && !earlyHostChat.isEmpty())
                listener.chat202(0,hostName,earlyHostChat.removeFirst());
        }
    }

    // A PC can host with map sharing switched off. The advertisement still identifies
    // an installed map by size, CRC and MD5. A live offer always takes precedence.
    private void checkMapSharing() throws IOException {
        if (mapTransfer == null || mapSettingsAt == 0 || room.mapBytes >= 0 || now() - mapSettingsAt < 3000) return;
        if (installedMap != null) {
            room.mapConfirmed = true;
            reportMapProgress();
        } else if (!askedToShare) {
            askedToShare = true;
            listener.status("Enable map sharing on the PC, or import its map on Android.");
        }
    }

    private void reportMapProgress() throws IOException {
        int progress = mapTransfer.percent();
        if (progress == reportedPercent) return;
        reportedPercent = progress;
        room.progress(provider.getLocalIdentifier(),progress);
        queue(new byte[]{0x3d, (byte)progress});
        listener.status(progress == 100 ? "Waiting for PC host" : "Receiving PC map: " + progress + "%");
    }

    synchronized boolean claimPrepared203(java.util.concurrent.atomic.AtomicBoolean mayEnter) {
        return !closed && mayEnter.compareAndSet(true,false);
    }

    // Runs on this session's socket thread. Service transport ACKs and departures while
    // the renderer opens the map. Gameplay commands still wait for native initialization.
    <T> T awaitPreparation203(java.util.concurrent.FutureTask<T> preparation) throws Exception {
        long deadline=now()+60000;
        while(!preparation.isDone()){
            if(closed)throw new IOException("PC session closed");
            if(now()>=deadline)throw new IOException("Loading the PC map and interface timed out.");
            receive(socket);
            provider.update();
            if(sendError!=null)throw sendError;
            if(now()-lastPeer>=20000)throw new IOException("The PC host stopped responding during map loading.");
            processEvents();
            if(originalHostLeft && provider.getCurrentPlayers()<2)throw new IOException("The PC host left during map loading.");
        }
        if(closed)throw new IOException("PC session closed");
        try{return preparation.get();}
        catch(java.util.concurrent.ExecutionException e){
            if(e.getCause() instanceof Exception)throw (Exception)e.getCause();
            throw e;
        }
    }

    private void beginGame() throws Exception {
        if (!room.mapConfirmed)throw new IOException("The PC room did not confirm the installed map.");
        LobbyResolution201.Result resolved=room.resolve(provider.getGameData());
        LobbyResolution201.PlayerRecord[] records=resolved.getRecords();
        int[] races=new int[8],controllers=new int[8],teams=new int[8],colors=resolved.getColorIds();
        gameSlotsByPeer=new int[8];Arrays.fill(gameSlotsByPeer,-1);
        int participants=0;
        for(int i=0;i<8;i++){
            LobbyResolution201.PlayerRecord slot=records[i];
            races[i]=slot.race;teams[i]=slot.team;
            if(colors[i]<0 || colors[i]>21)colors[i]=i;
            if(slot.type==1)throw new IOException("Joining PC rooms with computer opponents is unsupported.");
            if(slot.type!=2)continue;
            if(slot.peer<0 || slot.peer>=8 || gameSlotsByPeer[slot.peer]>=0)throw new IOException("Invalid PC lobby player assignment.");
            controllers[i]=1;gameSlotsByPeer[slot.peer]=i;participants++;
        }
        int local=gameSlotsByPeer[provider.getLocalIdentifier()];
        if(local<0 || gameSlotsByPeer[0]<0 || participants<2)throw new IOException("The PC host must assign both network players.");
        int[] peerSlots=new int[participants];
        int pos=0;
        for(int slot:gameSlotsByPeer)if(slot>=0)peerSlots[pos++]=slot;
        String[] namesBySlot=new String[8];
        for(int peer=0;peer<gameSlotsByPeer.length;peer++){
            int slot=gameSlotsByPeer[peer];
            if(slot>=0)namesBySlot[slot]=playerNames[peer];
        }
        listener.gameNames202(namesBySlot);
        listener.status("Starting PC game");
        listener.preparing203(this);
        listener.prepare201(installedMap,local,peerSlots,races,controllers,teams,colors,gameType,speed,turnRate,room.seed);
        lastCompleted=now();
        provider.setGameState(provider.getGameState()|ProviderSession.STATE_STARTED);
        earlyHostChat.clear();
        synchronized(this){chatSlots=gameSlotsByPeer.clone();chatLocalPeer=provider.getLocalIdentifier();chatPhase=2;}
        listener.status("Playing on LAN");
    }

    private void queue(byte[] command) throws IOException {
        if (pending.size() + command.length > 500) throw new IOException("PC lobby sent too many commands for one turn");
        pending.write(command, 0, command.length);
    }

    private static int lobbyLength(int operation) {
        switch (operation) {
            case 5: case 0x39: case 0x3c: case 0x54: case 0x5b: return 1;
            case 0x3d: case 0x42: case 0x43: return 2;
            case 0x41: case 0x44: case 0x45: case 0x67: case 0x68: return 3;
            case 0x38: return 4;
            case 0x3e: return 6;
            case 0x3f: return 8;
            case 0x48: return 13;
            case 0x69: return 154;
            case 0x40: return 364;
            default: return 0;
        }
    }
}
