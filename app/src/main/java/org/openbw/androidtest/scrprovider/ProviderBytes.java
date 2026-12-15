package org.openbw.androidtest.scrprovider;

import java.io.ByteArrayOutputStream;

final class ProviderBytes {
    private ProviderBytes() {}
    static int readUnsigned16(byte[] data, int at) {
        return (data[at] & 255) | ((data[at + 1] & 255) << 8);
    }
    static int readInt32(byte[] data, int at) {
        return readUnsigned16(data, at) | (readUnsigned16(data, at + 2) << 16);
    }
    static void writeInt16(byte[] data, int at, int value) {
        data[at] = (byte)value;
        data[at + 1] = (byte)(value >>> 8);
    }
    static void writeInt32(byte[] data, int at, int value) {
        writeInt16(data, at, value);
        writeInt16(data, at + 2, value >>> 16);
    }
    static void append(ByteArrayOutputStream stream, byte[] data) {
        stream.write(data, 0, data.length);
    }
}
