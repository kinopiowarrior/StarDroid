package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.security.*;
import java.security.spec.*;
import java.util.*;
import javax.crypto.KeyAgreement;

/** Room-scoped admission over a fresh Bluetooth or LAN link secret. */
final class RoomWire198 {
    static class PasswordException extends IOException {
        PasswordException(String message) {super(message);}
    }
    static final class PasswordRequest199 extends PasswordException {
        final boolean retry;
        PasswordRequest199(boolean retry) {
            super(retry ? "Room password was not accepted" : "Room password required");
            this.retry=retry;
        }
    }
    // Reserved zero proof asks whether the selected room needs a password. It grants no access.
    private static final byte[] PASSWORD_INQUIRY199=new byte[32];
    static final int MAGIC = 0x53445231;
    static long now() { return System.nanoTime() / 1000000; }
    static final class Budget {
        final int burst, refill;
        double tokens;
        long last;
        Budget(int burst, int refill, long now) {
            this.burst = burst; this.refill = refill; this.tokens = burst; this.last = now;
        }
        synchronized boolean take(long now) {
            tokens = Math.min(burst, tokens + Math.max(0L, now-last) * (refill / 1000.0));
            last = Math.max(now, last);
            if (tokens < 1) return false;
            tokens--; return true;
        }
    }
    static final class Admission {
        private final Budget total = new Budget(24, 8, now());
        private final LinkedHashMap<String,Budget> peers = new LinkedHashMap<>();
        synchronized boolean allow(String address, long time) {
            Budget b = peers.get(address);
            if (b == null) {
                peers.entrySet().removeIf(e -> time-e.getValue().last > 60000);
                if (peers.size() >= 128) return false;
                b = new Budget(5, 1, time);
                peers.put(address, b);
            }
            return b.take(time) && total.take(time);
        }
    }
    static KeyPair identity() throws GeneralSecurityException {
        KeyPairGenerator g = KeyPairGenerator.getInstance("EC");
        g.initialize(new ECGenParameterSpec("secp256r1")); return g.generateKeyPair();
    }
    static byte[] fingerprint(byte[] key) throws GeneralSecurityException {
        return MessageDigest.getInstance("SHA-256").digest(key);
    }
    private static byte[] field(DataInputStream in, int limit) throws IOException {
        int n = in.readUnsignedShort();
        if (n == 0 || n > limit) throw new IOException("Invalid room key");
        byte[] b = new byte[n]; in.readFully(b); return b;
    }
    static byte[] exchange(InputStream input, OutputStream output, boolean host,
                           KeyPair own, byte[] expected) throws Exception {
        DataInputStream in = new DataInputStream(input);
        DataOutputStream out = new DataOutputStream(output);
        byte[] key = own.getPublic().getEncoded();
        out.writeInt(MAGIC); out.writeShort(key.length); out.write(key); out.flush();
        if (in.readInt() != MAGIC) throw new IOException("Incompatible LAN connection");
        byte[] other = field(in, 128);
        if (!host && !MessageDigest.isEqual(fingerprint(other), expected))
            throw new IOException("The advertised room has changed");
        PublicKey remote = KeyFactory.getInstance("EC").generatePublic(new X509EncodedKeySpec(other));
        KeyAgreement agreement = KeyAgreement.getInstance("ECDH");
        agreement.init(own.getPrivate()); agreement.doPhase(remote, true);
        ByteArrayOutputStream binding = new ByteArrayOutputStream();
        binding.write("StarDroid LAN 198".getBytes(StandardCharsets.US_ASCII));
        binding.write(host ? key : other); binding.write(host ? other : key);
        return LocalTransport.mac(agreement.generateSecret(), binding.toByteArray());
    }
    static byte[] proof(byte[] secret, byte[] nonce, String role, String password) throws Exception {
        byte[] pw = password.getBytes(StandardCharsets.UTF_8);
        if (pw.length > 256) throw new PasswordException("Room password is too long");
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        DataOutputStream out = new DataOutputStream(bytes);
        out.writeUTF("StarDroid room admission 198 " + role); out.write(nonce); out.writeShort(pw.length); out.write(pw);
        return LocalTransport.mac(secret, bytes.toByteArray());
    }
    static LocalTransport.Pair paired(InputStream input, OutputStream output, boolean host,
                                      String player, boolean wifi, String password) throws Exception {
        LocalTransport.Pair initial=LocalTransport.bluetooth(input,output,host,player,wifi,2);
        return new LocalTransport.Pair(admit(input,output,host,initial.secret,password),initial.name,initial.wifi);
    }
    static byte[] admit(InputStream input, OutputStream output, boolean host, byte[] secret, String password) throws Exception {
        DataInputStream in = new DataInputStream(input);
        DataOutputStream out = new DataOutputStream(output);
        byte[] nonce = new byte[32], peerProof = new byte[32];
        if (host) {
            LocalTransport.RANDOM.nextBytes(nonce);
            out.writeBoolean(!password.isEmpty()); out.write(nonce); out.flush(); in.readFully(peerProof);
            if (!password.isEmpty() && MessageDigest.isEqual(peerProof,PASSWORD_INQUIRY199)) throw new PasswordRequest199(false);
            if (!MessageDigest.isEqual(proof(secret, nonce, "guest", password), peerProof)) {
                out.writeBoolean(false); out.flush(); throw new PasswordException("Room password was not accepted");
            }
            out.writeBoolean(true); out.write(proof(secret, nonce, "host", password)); out.flush();
        } else {
            boolean locked = in.readBoolean(); in.readFully(nonce);
            if (password == null) {
                if (locked) {
                    out.write(PASSWORD_INQUIRY199); out.flush();
                    throw new PasswordRequest199(false);
                }
                password="";
            }
            if (!locked && !password.isEmpty()) {
                // Never authenticate an open room using a password the user intended for a private host.
                out.write(LocalTransport.random(32)); out.flush();
                throw new PasswordException("Room password protection changed. Select the host and join again.");
            }
            out.write(proof(secret, nonce, "guest", password)); out.flush();
            if (!in.readBoolean()) throw new PasswordRequest199(true);
            in.readFully(peerProof);
            if (!MessageDigest.isEqual(proof(secret, nonce, "host", password), peerProof))
                throw new PasswordException("Room authentication failed");
        }
        return proof(secret, nonce, "stream", password);
    }
}
