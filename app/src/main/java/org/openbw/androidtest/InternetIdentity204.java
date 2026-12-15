package org.openbw.androidtest;

import java.io.*;
import java.nio.channels.FileLock;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.security.*;
import java.security.spec.*;
import java.util.Arrays;
import javax.crypto.Cipher;
import javax.crypto.KeyAgreement;
import javax.crypto.spec.GCMParameterSpec;
import javax.crypto.spec.SecretKeySpec;

/** Long-lived room signing identity; each connection uses a separate ephemeral ECDH key pair. */
final class InternetIdentity204 {
    private InternetIdentity204() {}
    static final int KEY_MAX=128;
    static synchronized KeyPair open(File directory) throws IOException, GeneralSecurityException {
        if (!directory.isDirectory() && !directory.mkdirs()) throw new IOException("Cannot open the internet identity folder");
        File file=new File(directory,"room-identity-v1"),lock=new File(directory,"room-identity.lock");
        try (RandomAccessFile locking=new RandomAccessFile(lock,"rw"); FileLock ignored=locking.getChannel().lock()) {
            if (file.exists()) {
                if (file.length()>512) throw new IOException("Invalid saved internet identity");
                try (DataInputStream in=new DataInputStream(new FileInputStream(file))) {
                    if (in.readInt()!=0x53444931) throw new IOException("Invalid saved internet identity");
                    PublicKey pub=publicKey(field(in,KEY_MAX));
                    PrivateKey priv=KeyFactory.getInstance("EC").generatePrivate(new PKCS8EncodedKeySpec(field(in,256)));
                    if (in.read()!=-1 || !verify(pub,"identity",new byte[0],sign(priv,"identity",new byte[0])))
                        throw new IOException("Internet identity key pair does not match");
                    return new KeyPair(pub,priv);
                }
            }
            KeyPair pair=RoomWire198.identity();
            File temporary=File.createTempFile("identity-",".part",directory);
            try {
                try (FileOutputStream raw=new FileOutputStream(temporary); DataOutputStream out=new DataOutputStream(raw)) {
                    out.writeInt(0x53444931); field(out,pair.getPublic().getEncoded());
                    field(out,pair.getPrivate().getEncoded()); out.flush(); raw.getFD().sync();
                }
                Files.move(temporary.toPath(),file.toPath(),StandardCopyOption.ATOMIC_MOVE);
            } finally { temporary.delete(); }
            return pair;
        }
    }
    static PublicKey publicKey(byte[] key) throws GeneralSecurityException {
        java.security.interfaces.ECPublicKey pub=(java.security.interfaces.ECPublicKey)KeyFactory.getInstance("EC").generatePublic(new X509EncodedKeySpec(key));
        if (!Arrays.equals(pub.getEncoded(),key) || pub.getParams().getCurve().getField().getFieldSize()!=256
                || !pub.getParams().getOrder().equals(P256_ORDER))
            throw new InvalidKeyException("Expected P-256 room key");
        return pub;
    }
    private static final java.math.BigInteger P256_ORDER=new java.math.BigInteger("ffffffff00000000ffffffffffffffffbce6faada7179e84f3b9cac2fc632551",16);
    static void field(DataOutputStream out,byte[] b)throws IOException {out.writeShort(b.length);out.write(b);}
    static byte[] field(DataInputStream in,int max)throws IOException {
        int n=in.readUnsignedShort();
        if(n<1 || n>max || n>in.available())throw new IOException("Invalid room field length");
        byte[] bytes=new byte[n];in.readFully(bytes);return bytes;
    }
    static byte[] fingerprint(PublicKey key)throws GeneralSecurityException {return RoomWire198.fingerprint(key.getEncoded());}
    private static void domain(Signature s,String role,byte[] text)throws SignatureException {
        s.update(("StarDroid Internet room v1 "+role+"\0").getBytes(StandardCharsets.US_ASCII));s.update(text);
    }
    static byte[] sign(PrivateKey key,String role,byte[] text)throws GeneralSecurityException {
        Signature s=Signature.getInstance("SHA256withECDSA");s.initSign(key);domain(s,role,text);return s.sign();
    }
    static boolean verify(PublicKey key,String role,byte[] text,byte[] proof)throws GeneralSecurityException {
        Signature s=Signature.getInstance("SHA256withECDSA");s.initVerify(key);domain(s,role,text);return s.verify(proof);
    }
    static byte[] hash(byte[]... parts)throws GeneralSecurityException {
        MessageDigest d=MessageDigest.getInstance("SHA-256");for(byte[] p:parts)d.update(p);return d.digest();
    }
    static final class Keys {
        final byte[] tx,rx,proof;
        Keys(PrivateKey ours,PublicKey theirs,byte[] transcript,boolean host)throws GeneralSecurityException {
            KeyAgreement exchange=KeyAgreement.getInstance("ECDH");
            exchange.init(ours);exchange.doPhase(theirs,true);
            byte[] shared=exchange.generateSecret();
            byte[] prk=LocalTransport.mac(transcript,shared);Arrays.fill(shared,(byte)0);
            tx=expand(prk,host?"host send":"guest send");
            rx=expand(prk,host?"guest send":"host send");
            proof=expand(prk,"room admission");
            Arrays.fill(prk,(byte)0);
        }
        // A single RFC 5869 expansion block for each independent key.
        private static byte[] expand(byte[] key,String use)throws GeneralSecurityException {
            return LocalTransport.mac(key,("StarDroid Internet v1 "+use+"\1").getBytes(StandardCharsets.US_ASCII));
        }
    }
    static byte[] gcm(byte[] key,long sequence,byte[] header,byte[] bytes,int mode)throws GeneralSecurityException {
        byte[] nonce=java.nio.ByteBuffer.allocate(12).putInt(0).putLong(sequence).array();
        Cipher c=Cipher.getInstance("AES/GCM/NoPadding");
        c.init(mode,new SecretKeySpec(key,"AES"),new GCMParameterSpec(128,nonce));c.updateAAD(header);return c.doFinal(bytes);
    }
}
