package org.openbw.androidtest;

import java.io.File;
import java.io.IOException;
import java.io.RandomAccessFile;

/** Bound ZIP/ZIP64 metadata before ZipFile allocates its entry/name tables. */
final class ZipImportBounds {
  private static final long MAX_DIRECTORY = 32L << 20;

  private static int u16(byte[] b, int at) {
    return (b[at] & 255) | ((b[at + 1] & 255) << 8);
  }
  private static long u32(byte[] b, int at) {
    return u16(b, at) | ((long) u16(b, at + 2) << 16);
  }
  private static long u64(byte[] b, int at) throws IOException {
    long value = u32(b, at) | (u32(b, at + 4) << 32);
    if (value < 0) throw invalid();
    return value;
  }
  private static IOException invalid() {
    return new IOException("The ZIP is incomplete or unsupported. Create a normal ZIP and try again.");
  }

  static void check(File archive, int maximumEntries, long maximumBytes) throws IOException {
    try (RandomAccessFile file = new RandomAccessFile(archive, "r")) {
      long length = file.length();
      if (length < 22 || length > maximumBytes) throw invalid();
      byte[] tail = new byte[(int) Math.min(length, 65557L)];
      long tailStart = length - tail.length;
      file.seek(tailStart);
      file.readFully(tail);
      int end = -1;
      for (int at = tail.length - 22; at >= 0; --at) {
        if (u32(tail, at) == 0x06054b50L && at + 22 + u16(tail, at + 20) == tail.length) {
          end = at;
          break;
        }
      }
      if (end < 0 || u16(tail, end + 4) != 0 || u16(tail, end + 6) != 0) throw invalid();
      long count = u16(tail, end + 10);
      long directoryBytes = u32(tail, end + 12);
      long directoryOffset = u32(tail, end + 16);
      long directoryEnd = tailStart + end;
      boolean zip64 = count == 0xffff || u16(tail, end + 8) == 0xffff
          || directoryBytes == 0xffffffffL || directoryOffset == 0xffffffffL;
      if (zip64) {
        if (directoryEnd < 20) throw invalid();
        byte[] locator = new byte[20];
        file.seek(directoryEnd - locator.length);
        file.readFully(locator);
        if (u32(locator, 0) != 0x07064b50L || u32(locator, 4) != 0 || u32(locator, 16) != 1)
          throw invalid();
        long recordOffset = u64(locator, 8);
        if (recordOffset > directoryEnd - 76) throw invalid();
        byte[] record = new byte[56];
        file.seek(recordOffset);
        file.readFully(record);
        long recordBytes = u64(record, 4);
        if (u32(record, 0) != 0x06064b50L || recordBytes < 44 || recordBytes > (1L << 20)
            || recordOffset + 12 + recordBytes != directoryEnd - 20
            || u32(record, 16) != 0 || u32(record, 20) != 0) throw invalid();
        long extendedCount = u64(record, 32);
        if (u64(record, 24) != extendedCount
            || (count != 0xffff && count != extendedCount)
            || (u16(tail, end + 8) != 0xffff && u16(tail, end + 8) != extendedCount)) throw invalid();
        long extendedBytes = u64(record, 40), extendedOffset = u64(record, 48);
        if ((directoryBytes != 0xffffffffL && directoryBytes != extendedBytes)
            || (directoryOffset != 0xffffffffL && directoryOffset != extendedOffset)) throw invalid();
        count = extendedCount;
        directoryBytes = extendedBytes;
        directoryOffset = extendedOffset;
        directoryEnd = recordOffset;
      } else if (count != u16(tail, end + 8)) {
        throw invalid();
      }
      if (count > maximumEntries || directoryBytes > MAX_DIRECTORY)
        throw new IOException("The ZIP contains too many files or oversized file names.");
      if (directoryBytes > directoryEnd || directoryOffset != directoryEnd - directoryBytes)
        throw invalid();
      file.seek(directoryOffset);
      byte[] header = new byte[46];
      for (long i = 0; i < count; ++i) {
        long at = file.getFilePointer();
        if (directoryEnd - at < header.length) throw invalid();
        file.readFully(header);
        int nameBytes = u16(header, 28), extraBytes = u16(header, 30), commentBytes = u16(header, 32);
        if (u32(header, 0) != 0x02014b50L || nameBytes == 0 || nameBytes > 1024
            || u16(header, 34) != 0 || (u16(header, 8) & 1) != 0
            || (u16(header, 10) != 0 && u16(header, 10) != 8)) throw invalid();
        int unixType = (int)(u32(header, 38) >>> 16) & 0xf000;
        if (unixType != 0 && unixType != 0x8000 && unixType != 0x4000)
          throw new IOException("Archive links and special files are not supported.");
        long next = at + header.length + nameBytes + extraBytes + commentBytes;
        if (next > directoryEnd) throw invalid();
        file.seek(next);
      }
      if (file.getFilePointer() != directoryEnd) throw invalid();
    }
  }

  private ZipImportBounds() {}
}
