package org.openbw.androidtest;

import java.util.Arrays;
import java.util.LinkedHashMap;
import java.util.Map;

/** Per-HUD, bounded caches of presentation data; never owns simulation state. */
final class HudCache165 {
  private HudCache165() {}

  static final class Rows {
    private String source;
    String[] lines;
    String[][] fields;
    private String tail;

    Rows read(String text) {
      if (text.equals(source)) return this;
      source = text;
      lines = text.split("\n");
      fields = new String[lines.length][];
      for (int i = 0; i < lines.length; i++) fields[i] = lines[i].split("\t", -1);
      tail = String.join("\n", Arrays.copyOfRange(lines, Math.min(1, lines.length), lines.length));
      return this;
    }

    String[] fields(String[] input, int row) {
      return input == lines ? fields[row] : input[row].split("\t", -1);
    }

    String tail(String[] input) {
      return input == lines ? tail : String.join("\n", Arrays.copyOfRange(input, 1, input.length));
    }
  }

  static final class Fields {
    private String source;
    private String[] fields;
    String[] read(String text) {
      if (!text.equals(source)) { source = text; fields = text.split("\t"); }
      return fields;
    }
  }

  static final class Tiles {
    private final Object[] images;
    private final String[] states;
    Tiles(int count) { images = new Object[count]; states = new String[count]; }
    boolean matches(int index, Object image, String state) {
      return image != null && images[index] == image && state.equals(states[index]);
    }
    void remember(int index, Object image, String state) {
      images[index] = image; states[index] = state;
    }
    void clear() { Arrays.fill(images, null); Arrays.fill(states, null); }
  }
  /** A small LRU bounded by entries and retained UTF-16 characters. */
  static final class Text<V> {
    private static final int MAX_ENTRIES = 64, MAX_CHARS = 8192;
    private final LinkedHashMap<Key, Entry<V>> values = new LinkedHashMap<>(16, .75f, true);
    private int characters;
    V get(String text, int width) {
      Entry<V> entry = values.get(new Key(text, width));
      return entry == null ? null : entry.value;
    }
    V put(String text, int width, V value, int retainedCharacters) {
      int weight = Math.max(1, retainedCharacters);
      if (weight > MAX_CHARS) return value;
      Key key = new Key(text, width);
      Entry<V> previous = values.put(key, new Entry<>(value, weight));
      characters += weight - (previous == null ? 0 : previous.characters);
      while (values.size() > MAX_ENTRIES || characters > MAX_CHARS) {
        Map.Entry<Key, Entry<V>> oldest = values.entrySet().iterator().next();
        characters -= oldest.getValue().characters; values.remove(oldest.getKey());
      }
      return value;
    }
    void clear() { values.clear(); characters = 0; }
    private static final class Entry<V> {
      final V value; final int characters;
      Entry(V value, int characters) { this.value=value; this.characters=characters; }
    }
    private static final class Key {
      final String text; final int width;
      Key(String text, int width) { this.text=text; this.width=width; }
      public int hashCode() { return 31 * text.hashCode() + width; }
      public boolean equals(Object other) {
        if (!(other instanceof Key)) return false;
        Key key=(Key)other; return width == key.width && text.equals(key.text);
      }
    }
  }

}
