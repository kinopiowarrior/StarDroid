package org.fogofwarlabs.sc4j.scr.game.golden;

import java.io.*;
import java.nio.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.security.MessageDigest;
import java.util.*;
import org.fogofwarlabs.sc4j.scr.data.format.chk.ChkFile;
import org.fogofwarlabs.sc4j.scr.data.format.replay.ReplayFile;
import org.fogofwarlabs.sc4j.scr.game.replay.ReplayRuntime;
import org.fogofwarlabs.sc4j.scr.game.state.Game;
import org.fogofwarlabs.sc4j.scr.game.state.GameData;
import org.fogofwarlabs.screcorder.format.recording.Frame;
import org.fogofwarlabs.screcorder.format.recording.RecordReader;
import org.fogofwarlabs.screcorder.format.recording.SampleDigester;
import org.fogofwarlabs.screcorder.format.recording.observation.CaptureConsistency;
import org.fogofwarlabs.screcorder.format.recording.observation.SampleStatus;
import org.fogofwarlabs.screcorder.sample.Sample;
import org.fogofwarlabs.screcorder.sample.SampleDefinition;
import org.fogofwarlabs.screcorder.sample.SampleDefinitions;

/** Exports only raw sample bodies whose SCREC-STATE digest equals the Windows observation. */
public final class WindowsValues203 {
    record Body(int id, byte[] bytes) {}

    private static <S extends Sample> byte[] encode(SampleDefinition<S> definition, Sample sample)
            throws IOException {
        S typed = definition.getSampleClass().cast(sample);
        ByteBuffer buffer = ByteBuffer.allocate(definition.getEncodedSize(typed)).order(ByteOrder.LITTLE_ENDIAN);
        definition.getWriter().write(buffer, typed);
        if (buffer.hasRemaining()) throw new IOException("Incomplete canonical sample " + definition.getName());
        return buffer.array();
    }

    static byte[] digest(int id, byte[] raw) throws Exception {
        MessageDigest sha = MessageDigest.getInstance("SHA-256");
        sha.update("SCREC-STATE".getBytes(StandardCharsets.US_ASCII));
        sha.update(ByteBuffer.allocate(8).order(ByteOrder.LITTLE_ENDIAN)
                       .putShort((short)0).putShort((short)1).putInt(id).array());
        return sha.digest(raw);
    }

    private static <S extends Sample> byte[] expected(SampleDefinition<S> definition, Frame frame)
            throws IOException {
        var observation = frame.getSampleObservation(definition.getSampleClass());
        if (observation.getStatus() != SampleStatus.AVAILABLE || observation.getSampledFrame() != frame.getFrameNumber()) return null;
        if (observation.getDigest() != null) return observation.getDigest();
        return new SampleDigester().digest(definition, frame.getSample(definition.getSampleClass()));
    }

    public static void main(String[] args) throws Exception {
        if (args.length != 5) throw new IllegalArgumentException("Install directory, replay, SCREC, frames or first, output file");
        Path replayPath = Path.of(args[1]);
        byte[] replayBytes = Files.readAllBytes(replayPath);
        TreeSet<Long> requested = new TreeSet<>();
        boolean firstOnly = args[3].equals("first");
        if (!firstOnly) for (String value : args[3].split(",")) {
            if (Long.parseLong(value) < 1) throw new IllegalArgumentException("Frame zero is still loading on Windows");
            requested.add(Long.parseLong(value));
        }

        TreeMap<Long, Map<SampleDefinition<?>, byte[]>> captures = new TreeMap<>();
        try (RecordReader reader = RecordReader.open(Path.of(args[2]))) {
            byte[] requestedDigest = reader.getRecord().getMetadata().getRequestedReplayDigest();
            byte[] replayDigest = MessageDigest.getInstance("SHA-256").digest(replayBytes);
            if (!Arrays.equals(requestedDigest, replayDigest)) throw new IOException("Windows capture belongs to a different replay");
            Frame frame;
            while ((frame = reader.readNextFrame()) != null) {
                long number = frame.getFrameNumber();
                if (number < 1 || frame.getConsistency() != CaptureConsistency.MARKER_STABLE) continue;
                if (!(firstOnly ? captures.isEmpty() : requested.contains(number))) continue;
                var hashes = new LinkedHashMap<SampleDefinition<?>, byte[]>();
                for (var definition : reader.getRecord().getDefinitions()) {
                    if (!SampleDefinitions.getComparisonDefinitions().contains(definition)) continue;
                    byte[] value = expected(definition, frame);
                    if (value != null) hashes.put(definition, value);
                }
                if (!hashes.isEmpty()) captures.put(number, hashes);
            }
            if (reader.getSummary() == null || captures.isEmpty() ||
                (!firstOnly && !captures.keySet().equals(requested))) {
                throw new IOException("Missing complete marker-stable checkpoints. Captured " + captures.keySet());
            }
        }

        ReplayFile replay = ReplayFile.parse(replayBytes);
        int verified = 0, observed = 0;
        try (GameData data = GameData.loadFrom(Path.of(args[0]));
             DataOutputStream sink = new DataOutputStream(new BufferedOutputStream(Files.newOutputStream(Path.of(args[4]))))) {
            ReplayRuntime runtime = new ReplayRuntime(replay, ChkFile.parseTolerant(replay.getMapData()), data, 640, 480, 100000);
            runtime.setSourceFile(org.fogofwarlabs.sc4j.scr.game.replay.GameSourceFile.create(replayPath, replayBytes));
            runtime.start(0, 0);
            if (runtime.getFailure() != null) throw runtime.getFailure();
            Game game = runtime.getGame();
            GameSampleCheck check = new GameSampleCheck(0, 0, 0, 1);
            sink.writeBytes("SDSTATE1");
            for (var checkpoint : captures.entrySet()) {
                int target = Math.toIntExact(checkpoint.getKey());
                while (game.getCurrentFrame() < target) {
                    int before = game.getCurrentFrame();
                    runtime.step(0, before * runtime.getFrameDuration());
                    if (runtime.getFailure() != null) throw runtime.getFailure();
                    if (game.getCurrentFrame() != before + 1) throw new IOException("Stalled or skipped a simulation frame " + before);
                }
                List<Body> bodies = new ArrayList<>();
                for (var entry : checkpoint.getValue().entrySet()) {
                    var definition = entry.getKey();
                    int id = definition.getIdentifier();
                    Sample projected = check.project(definition, game);
                    byte[] raw = projected == null ? null : encode(definition, projected);
                    boolean equal = raw != null && MessageDigest.isEqual(digest(id, raw), entry.getValue());
                    System.out.printf("SAMPLE\t%d\t%d\t%s\t%s\t%s%n", target, id, definition.getName(),
                                      equal ? "verified" : "unverified", HexFormat.of().formatHex(entry.getValue()));
                    observed++;
                    if (equal) {
                        bodies.add(new Body(id, raw));
                        verified++;
                    }
                }
                sink.writeInt(Integer.reverseBytes(target));
                sink.writeShort(Short.reverseBytes((short)bodies.size()));
                for (Body body : bodies) {
                    sink.writeShort(Short.reverseBytes((short)body.id()));
                    sink.writeInt(Integer.reverseBytes(body.bytes().length));
                    sink.write(body.bytes());
                }
            }
        }
        System.out.printf("VERIFIED\t%d\t%d%n", verified, observed);
    }
}
