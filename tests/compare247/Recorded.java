// Extract time-indexed, nonvisual comparison digests from paired SC:R captures.
// The upstream offline reader validates the format and chunk checksums.
import java.util.*;
import java.util.zip.ZipFile;
import java.io.*;
import java.nio.file.*;
import org.fogofwarlabs.screcorder.format.recording.*;
import org.fogofwarlabs.screcorder.format.recording.observation.*;
import org.fogofwarlabs.screcorder.sample.*;
class Recorded {
    static <T extends Sample> byte[] value(Frame f, SampleDefinition<T> d, SampleDigester h) throws Exception {
        var o = f.getSampleObservation(d.getSampleClass());
        return o.getStorageMode() == StorageMode.DIGEST ? o.getDigest() : h.digest(d, f.getSample(d.getSampleClass()));
    }
    public static void main(String[] args) throws Exception {
        var dest = Path.of(args[1]);
        Files.createDirectories(dest);
        var h = new SampleDigester();
        try (var z = new ZipFile(args[0])) {
            for (var entry : z.stream().filter(e -> e.getName().contains("/replays/native/cwal/") && e.getName().endsWith(".screc")).toList()) {
                String key = Path.of(entry.getName()).getFileName().toString().replace(".screc", "");
                if (!key.matches("CWAL_[0-9]{8}")) throw new IOException("Unexpected capture name");
                try (var r = new RecordReader(z.getInputStream(entry));
                     var out = Files.newBufferedWriter(dest.resolve(key+".tsv"))) {
                    int total = 0, valid = 0;
                    for (Frame f; (f=r.readNextFrame())!=null; ) {
                        ++total;
                        if (f.getConsistency()!=CaptureConsistency.MARKER_STABLE) continue;
                        StringBuilder line = new StringBuilder(Long.toString(f.getFrameNumber()));
                        for (var d:r.getRecord().getDefinitions()) {
                            int id = d.getIdentifier();
                            if (id!=1 && id!=3 && id!=5 && id!=7) continue;
                            var o = f.getSampleObservation(d.getSampleClass());
                            if (o.getStatus()==SampleStatus.AVAILABLE && o.getSampledFrame()==f.getFrameNumber()) {
                                line.append(' ').append(id).append('=').append(HexFormat.of().formatHex(value(f,d,h)));
                            }
                        }
                        if (line.indexOf(" ")>0) {out.write(line.toString());out.newLine();valid++;}
                    }
                    System.out.println(key+" "+total+" "+valid);
                }
            }
        }
    }
}
