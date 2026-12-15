package org.openbw.androidtest;

import java.io.File;
import java.nio.charset.Charset;
import java.util.LinkedHashMap;
import java.util.Map;

/** Campaign captions come from authored title cards, never map-editor/internal names. */
final class CampaignTitles192 {
  interface Reader { byte[] read() throws Exception; }
  private final Map<String,String> captions=new LinkedHashMap<String,String>(96,.75f,true) {
    protected boolean removeEldestEntry(Map.Entry<String,String> entry){return size()>96;}
  };
  private final Map<String,byte[]> coreHistory = new LinkedHashMap<>();
  void clear(){captions.clear(); histories.clear(); coreHistory.clear();}

  // The original MPQ history table is one-based and includes display prefixes.
  // The menu builds its own localized prefix, so retain only the authored name.
  private static String titlePart(String label, int row) {
    String value = StockText143.stockValue149(label).replaceFirst("^\\s*[0-9]+[\\p{L}]?[.、．)]\\s*", "")
        .trim();
    boolean prefixed = row == 1 || row >= 12 && row <= 15 || row >= 27 && row <= 30 ||
        row >= 42 && row <= 45 || row >= 85 && row <= 87;
    return prefixed ? value.replaceFirst("^[^:：]{1,24}[:：]\\s*", "") : value;
  }

  static String tableTitle(byte[] data, int row, String locale) {
    if (data == null || data.length < 4 || data.length > 1 << 20 || row < 1) return "";
    int count = (data[0] & 255) | (data[1] & 255) << 8;
    if (row > count || 2 + 2 * count > data.length) return "";
    int offset = (data[2*row] & 255) | (data[2*row+1] & 255) << 8;
    if (offset < 2 + 2 * count || offset >= data.length) return "";
    int end = offset;
    while (end < data.length && end - offset <= 1024 && data[end] != 0) end++;
    if (end >= data.length || end - offset > 1024) return "";
    return titlePart(NativeScenarioText.decode(data, offset, end-offset, GameLanguage.charsetFor116(locale)), row);
  }

  String coreTitle(int slot, int row, String locale, Reader reader) {
    if (row < 1) return "";
    String key = slot + "|" + locale;
    byte[] table = coreHistory.get(key);
    if (table == null) {
      try { table = reader.read(); } catch(Exception invalid) { table = null; }
      if (table == null || table.length > 1 << 20) table = new byte[0];
      coreHistory.put(key, table);
    }
    return tableTitle(table, row, locale);
  }

  static int filmRow(String name) {
    switch (name) {
      case "smk/terran1.smk": return 12;
      case "smk/terran2.smk": return 13;
      case "smk/terran3.smk": return 14;
      case "smk/terran4.smk": return 15;
      case "smk/protoss1.smk": return 27;
      case "smk/protoss2.smk": return 28;
      case "smk/protoss3.smk": return 29;
      case "smk/protoss4.smk": return 30;
      case "smk/zerg1.smk": return 42;
      case "smk/zerg2.smk": return 43;
      case "smk/zerg3.smk": return 44;
      case "smk/zerg4.smk": return 45;
      case "smk/xzerg.smk": return 85;
      case "smk/xprotoss.smk": return 86;
      case "smk/xterran.smk": return 87;
      default: return 0;
    }
  }
  String title(File source,String resource,String locale,String fallback,Reader reader) {
    if(source==null||!source.isFile())return fallback;
    String identity=source.getAbsolutePath()+"|"+source.length()+"|"+source.lastModified()+"|"+resource+"|"+locale;
    String caption=captions.get(identity);
    if(caption==null) {
      try {caption=storyTitle(reader.read(),GameLanguage.charsetFor116(locale));}
      catch(Exception unavailable){caption="";}
      captions.put(identity,caption);
    }
    return caption.isEmpty()||caption.equalsIgnoreCase(fallback)?fallback:caption;
  }
  // Episode record numbers in the installed gluHist table. Branch variants
  // with their own entries have separate rows; omitted branches use title cards.
  static int historyRow(int code) {
    if (code == 50) return 1;
    if (code >= 1 && code <= 6) return code + 1;
    if (code == 8 || code == 9) return code;
    if (code == 11 || code == 12) return code - 1;
    if (code >= 101 && code <= 110) return code - 69;
    if (code >= 201 && code <= 210) return code - 184;
    if (code >= 301 && code <= 308) return code - 244;
    if (code >= 401 && code <= 405) return code - 336;
    if (code == 415) return 70;
    if (code >= 406 && code <= 408) return code - 335;
    if (code >= 501 && code <= 509) return code - 427;
    if (code == 510) return 84;
    if (code == 599) return 83;
    if (code >= 514 && code <= 554 && code % 10 == 4) return 77;
    return 0;
  }

  private static String historyKey(int row) {
    if (row <= 11) return "histTERRAN_" + (row - 1);
    if (row >= 17 && row <= 26) return "histPROTOSS_" + (row - 16);
    if (row >= 32 && row <= 41) return "histZERG_" + (row - 31);
    if (row >= 57 && row <= 64) return "histEXPPROTOSS_" + (row - 56);
    if (row >= 65 && row <= 73) {
      if (row == 69 || row == 70) return row == 69 ? "histEXPTERRAN_5a" : "histEXPTERRAN_5b";
      return "histEXPTERRAN_" + (row <= 68 ? row - 64 : row - 65);
    }
    if (row >= 74 && row <= 82) return "histEXPZERG_" + (row - 73);
    return row == 84 ? "histEXPZERG_10" : "";
  }

  private final Map<String, org.json.JSONArray> histories = new LinkedHashMap<>();
  String historyTitle(File source, int row) {
    if (row < 1 || source.length() > 2 * 1024 * 1024) return "";
    String key = source.getAbsolutePath() + "|" + source.length() + "|" + source.lastModified();
    org.json.JSONArray rows = histories.get(key);
    if (rows == null) {
      try {
        byte[] bytes = java.nio.file.Files.readAllBytes(source.toPath());
        String json = new String(bytes, java.nio.charset.StandardCharsets.UTF_8);
        rows = new org.json.JSONArray(json.startsWith("\uFEFF") ? json.substring(1) : json);
      } catch (Exception invalid) {
        rows = new org.json.JSONArray();
      }
      if (histories.size() >= 12) histories.clear();
      histories.put(key, rows);
    }
    String expected = historyKey(row);
    boolean keyed = false;
    org.json.JSONObject entry = null;
    for (int i = 0; i < rows.length(); i++) {
      org.json.JSONObject item = rows.optJSONObject(i);
      if (item == null) continue;
      String id = item.optString("Key", item.optString("id"));
      if (id.isEmpty()) continue;
      keyed = true;
      if (id.equalsIgnoreCase(expected)) { entry = item; break; }
    }
    // Some older exports stripped every key but retained the original row order.
    if (!keyed) entry = rows.optJSONObject(row - 1);
    // Cinematic keys differ by exporter. Verify original table ordering
    // against a known adjacent campaign block before using its ordinal.
    if (entry == null && expected.isEmpty()) {
      int anchor = row <= 15 ? 2 : row <= 30 ? 17 : row <= 45 ? 32 : 84;
      org.json.JSONObject known = rows.optJSONObject(anchor - 1);
      if (known != null && historyKey(anchor).equalsIgnoreCase(known.optString("Key",known.optString("id"))))
        entry = rows.optJSONObject(row - 1);
    }
    if (entry == null || !(entry.opt("Value") instanceof String)) return "";
    String title = titlePart(entry.optString("Value"), row);
    return title.length() <= 256 ? title : "";
  }

  // A mixed Classic import may contain translated menu titles but only the
  // original CD's story text. Replace the exact quoted mission heading while
  // preserving the location, paragraph breaks, quotation style and timing.
  static String localizeHeading(String text,String original,String translated) {
    if (text==null || original.isEmpty() || translated.isEmpty() || original.equalsIgnoreCase(translated)) return text;
    int end=text.indexOf('\n');
    String line=end<0?text:text.substring(0,end);
    if (line.length()<3) return text;
    String pairs="\"\"“”«»„“「」『』＂＂";
    for (int i=0;i<pairs.length();i+=2) {
      if (line.charAt(0)!=pairs.charAt(i) || line.charAt(line.length()-1)!=pairs.charAt(i+1)) continue;
      String name=line.substring(1,line.length()-1).trim().replace('’','\'');
      if (name.equalsIgnoreCase(original.replace('’','\'')))
        return line.charAt(0)+translated+line.charAt(line.length()-1)+(end<0?"":text.substring(end));
    }
    return text;
  }
  static String storyTitle(byte[] script,Charset fallback) {
    if(script==null||script.length>262144)return "";
    String found="";
    for(StoryScript151.Page page:StoryScript151.parse(NativeScenarioText.decode(script,0,script.length,fallback))) {
      // The title is the first, quoted line on the establishing-shot title card.
      // Narrative pages and internal CHK/SPRP titles are not display captions.
      if(!page.lower||page.text.isEmpty())continue;
      String line=page.text.split("\n",2)[0].trim();
      if(line.length()<3)continue;
      String pairs="\"\"“”«»„“「」『』＂＂";boolean quoted=false;
      for(int i=0;i<pairs.length();i+=2)
        if(line.charAt(0)==pairs.charAt(i)&&line.charAt(line.length()-1)==pairs.charAt(i+1)){quoted=true;break;}
      if(!quoted)continue;
      String title=line.substring(1,line.length()-1).replaceAll("[\\x00-\\x1f\\x7f]"," ").trim().replaceAll("\\s+"," ");
      if(title.isEmpty()||title.length()>256)continue;
      if(!found.isEmpty()&&!found.equals(title))return "";
      found=title;
    }
    return found;
  }
  static String fileLocale(File source,File generation,String fallback) {
    if(source!=null&&generation!=null) {
      String relative=generation.toPath().relativize(source.toPath()).toString().replace('\\','/');
      String[] parts=relative.split("/");
      if(parts.length>2&&parts[0].equals("locales")) {
        String code=GameLocales149.code(parts[1]);if(!code.isEmpty()&&!code.equals("auto"))return code;
      }
    }
    return fallback;
  }
}
