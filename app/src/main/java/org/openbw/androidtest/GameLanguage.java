package org.openbw.androidtest;

import java.nio.charset.Charset;
import java.io.File;
import java.util.*;
import java.nio.ByteBuffer;
import java.text.Normalizer;
import java.nio.charset.*;

/** The archive's encoding and the player's UI language are independent. */
final class GameLanguage {
  static final Charset WESTERN = Charset.forName("windows-1252");
  static final Charset RUSSIAN = Charset.forName("windows-1251");
  static final Charset POLISH149 = Charset.forName("windows-1250");
  static final Charset KOREAN = Charset.forName("x-windows-949");
  static final Charset JAPANESE = Charset.forName("windows-31j");
  static final Charset CHINESE = Charset.forName("GB18030");
  static final Charset TRADITIONAL_CHINESE = Charset.forName(Charset.isSupported("x-windows-950") ? "x-windows-950" : "Big5");
  static volatile boolean russianData;
  private static volatile String dataLanguage = "en";
  private static volatile boolean unicodeFonts149;
  private static volatile String customMapText = "auto";
  static String dataCode() { return russianData ? "ru" : dataLanguage; }
  static Charset charset() { return russianData ? RUSSIAN : charsetFor116(dataLanguage); }
  static void selectDataLanguage(String code) {
    dataLanguage = code == null ? "en" : code;
    russianData = "ru".equals(dataLanguage);
  }
  static void selectDataTable149(byte[] table) {
    selectDataLanguage(detect(table));
    boolean unicode=false;
    for(byte[] sample:tableSamples116(table)) {
      boolean high=false;for(byte b:sample)high|=b<0;
      if(high&&strict116(sample,StandardCharsets.UTF_8)!=null){unicode=true;break;}
    }
    // A UTF-8 string table is not evidence that byte-oriented FONT glyphs use
    // that language's legacy codepage. Render those codepoints as Unicode.
    unicodeFonts149=unicode;
  }
  static Charset campaignCharset149() {return charsetFor116(GameLocales149.campaignCode());}
  static Charset charsetFor116(String code) {
    code=GameLocales149.code(code);
    if ("ru".equals(code)) return RUSSIAN;
    if ("pl".equals(code)) return POLISH149;
    if ("ko".equals(code)) return KOREAN;
    if ("ja".equals(code)) return JAPANESE;
    if ("zh".equals(code)) return CHINESE;
    if ("zh-TW".equals(code)) return TRADITIONAL_CHINESE;
    return WESTERN;
  }
  static void selectMapText(String code) {
    customMapText = "ko".equals(code) || "ja".equals(code) || "zh".equals(code) || "zh-TW".equals(code) || "western".equals(code) || "ru".equals(code) ? code : "auto";
  }
  static String mapTextCode() { return customMapText; }
  /** Legacy map text need not use the encoding of the installed game archives. */
  static Charset mapCharset() {
    switch (customMapText) {
      case "ko": return KOREAN;
      case "ja": return JAPANESE;
      case "zh": return CHINESE;
      case "zh-TW": return TRADITIONAL_CHINESE;
      case "western": return WESTERN;
      case "ru": return RUSSIAN;
      default: return charset();
    }
  }
  static String decode(byte[] data) { return data == null ? "" : NativeScenarioText.decode(data, 0, data.length, charset()); }

  private static byte[] stringBytes116(byte[] data, int at, int end, int limit) {
    if (at < 0 || at >= end) return new byte[0];
    int stop = at;
    while (stop < end && stop - at < limit && data[stop] != 0) stop++;
    return Arrays.copyOfRange(data, at, stop);
  }

  static List<byte[]> tableSamples116(byte[] table) {
    ArrayList<byte[]> samples = new ArrayList<byte[]>();
    if (table == null || table.length < 2 || table.length > 1024 * 1024) return samples;
    int count = (table[0] & 255) | (table[1] & 255) << 8;
    if (2 + count * 2 > table.length) return samples;
    for (int i = 0; i < Math.min(count, 512); i++) {
      int at = 2 + i * 2, offset = (table[at] & 255) | (table[at + 1] & 255) << 8;
      if (offset >= 2 + count * 2) samples.add(stringBytes116(table, offset, table.length, 512));
    }
    return samples;
  }

  static Charset tableCharset116(byte[] table, Charset fallback) {
    return detectTextCharset116(tableSamples116(table), fallback);
  }

  /** Capture one decoding policy for a map. Raw CHK/EUD bytes never change.
   * Legacy encodings overlap, so only positive language evidence replaces the
   * selected fallback. Ambiguous EUD maps retain their established CP949 default. */
  static Charset scenarioCharset116(byte[] data, NativeMapInfo.Scan scan, boolean eud, Charset fallback) {
    return scenarioCharset116(data, scan, eud, fallback, true);
  }
  static Charset scenarioCharset116(byte[] data, NativeMapInfo.Scan scan, boolean eud, Charset fallback, boolean mapPreference) {
    Charset preferred = eud ? KOREAN : fallback;
    if (mapPreference && !"auto".equals(customMapText)) return mapCharset();
    NativeMapInfo.Section version = scan.last.get("VER ");
    int ver = version != null && version.length >= 2 ? NativeMapInfo.u16(data, version.offset) : 0;
    boolean wide = NativeMapInfo.useWideStrings(scan, ver);
    NativeMapInfo.Section section = wide ? scan.wideStrings : scan.strings;
    if (section == null) return preferred;
    int word = wide ? 4 : 2;
    long declared = wide ? NativeMapInfo.u32(data, section.offset) : NativeMapInfo.u16(data, section.offset);
    int count = (int)Math.min(declared, (section.length - word) / word);
    ArrayList<byte[]> samples = new ArrayList<byte[]>();
    HashSet<Integer> seen = new HashSet<Integer>();
    // Both entries and inspected bytes are bounded, including ASCII/binary
    // strings. Huge STRx offset tables cannot turn language detection into an
    // unbounded scan or duplicate-offset allocation.
    LinkedHashSet<Integer> indices = new LinkedHashSet<Integer>();
    NativeMapInfo.Section properties = scan.last.get("SPRP"), forces = scan.last.get("FORC");
    if (properties != null && properties.length >= 4) {
      indices.add(NativeMapInfo.u16(data, properties.offset)); indices.add(NativeMapInfo.u16(data, properties.offset + 2));
    }
    if (forces != null && forces.length >= 16) for (int i = 0; i < 4; i++) indices.add(NativeMapInfo.u16(data, forces.offset + 8 + i * 2));
    for (int i = 1; i <= Math.min(count, 512); i++) indices.add(i);
    int step = Math.max(1, (count + 2047) / 2048);
    for (int i = 1; i <= count; i += step) indices.add(i);
    int budget = 65536;
    for (int i : indices) {
      if (budget <= 0) break;
      if (i <= 0 || i > count) continue;
      int pointer = section.offset + i * word;
      long offset = wide ? NativeMapInfo.u32(data, pointer) : NativeMapInfo.u16(data, pointer);
      if (offset < word + (long)count * word || offset >= section.length || !seen.add((int)offset)) continue;
      byte[] value = stringBytes116(data, section.offset + (int)offset, section.offset + section.length, Math.min(512, budget));
      boolean high = false; for (byte b : value) high |= b < 0;
      budget -= Math.max(1, value.length);
      if (high) samples.add(value);
    }
    return detectTextCharset116(samples, preferred);
  }

  private static String strict116(byte[] data, Charset charset) {
    try { return charset.newDecoder().onMalformedInput(CodingErrorAction.REPORT)
        .onUnmappableCharacter(CodingErrorAction.REPORT).decode(ByteBuffer.wrap(data)).toString(); }
    catch (CharacterCodingException invalid) { return null; }
  }

  private static final String COMMON_KO116 = "이가은는을를에의와과도으로서한하대지있없수일그너나우우리다니시스게게임플레이어공격방어포커디펜스작생명유닛선택명령확인취소임무승리패배테란프로토저크건물미네랄가스시작종료동맹적군중국일본언어설정도움말구매업그레이드카드시간분초번개조합가능부족자원마법체력보호막완료필요경고구역이동";
  private static final String COMMON_ZH116 = "的一了是我不在人们們有来來他这這上着著个個地到大里裡说說去子得也和那要下看天时時过過出小么麼起你她好都为為会會可没沒能对對成只如事与與用还還多进進于於开開发發回同最前后後生作从從日军軍者无無全力关關方头頭知问問道长長国國学學间間内外心以战戰星际際争爭霸玩家单位單位攻击攻擊防御防禦任务任務选择選擇开始開始游戏遊戲胜利勝利失败失敗取消确认確認建筑建築神族虫蟲族人类類矿礦物护護盾生命能源指令卡牌扑克撲克升级升級所需不足时间時間分钟分鐘秒随机隨機奖励獎勵";
  private static final String[] MARKERS_KO116 = {"게임", "플레이어", "공격", "방어", "유닛", "선택", "취소", "시작", "승리", "프로토스", "테란", "저그", "카드", "미네랄", "디펜스", "포커"};
  private static final String[] MARKERS_JA116 = {"ゲーム", "プレイヤー", "攻撃", "防御", "ユニット", "選択", "キャンセル", "スタート", "ミッション", "テラン", "ザーグ", "プロトス", "マリーン", "マリン", "ゴースト", "カード", "ミネラル", "ポーカー", "ディフェンス"};
  private static final String[] MARKERS_ZH116 = {"星际", "星際", "争霸", "爭霸", "游戏", "遊戲", "玩家", "单位", "單位", "攻击", "攻擊", "防御", "防禦", "任务", "任務", "选择", "選擇", "取消", "胜利", "勝利", "矿物", "礦物", "卡牌", "生命"};

  // A scenario can retain CP1251 strings while its core, menu and voice assets
  // come from different languages. Count complete Russian words: high bytes
  // alone also occur in Western and CJK text and are not encoding evidence.
  private static final Set<String> RUSSIAN_WORDS192 = new HashSet<String>(Arrays.asList(
      "добро", "пожаловать", "уничтожьте", "противника", "здания", "здание", "постройте",
      "построить", "создайте", "соберите", "ресурсы", "необходимые", "командный", "центр",
      "должен", "должна", "выжить", "приведите", "защитите", "зератула", "зератул",
      "керриган", "рейнор", "терран", "терраны", "зерг", "зерги", "протосс", "протоссы",
      "морпех", "призрак", "трутень", "зонд", "гидралиск", "минералы", "минералов",
      "здоровье", "броня", "атака", "атаке", "боевую", "единицу", "нажмите", "выбрать",
      "задание", "задания", "миссия", "цели", "победа", "поражение", "игрок", "игрока",
      "сохранить", "загрузить", "игру", "отмена", "настройки", "скорость", "время",
      "все", "всех", "вас", "вам", "ваши", "ваших", "наши", "наших", "этот", "это",
      "чтобы", "только", "снова", "будет", "нужно", "можно", "есть", "для", "как", "что"));
  private static boolean russianEvidence192(List<byte[]> samples) {
    int letters = 0, cyrillic = 0, matchedLetters = 0;
    HashSet<String> matched = new HashSet<String>();
    for (byte[] raw : samples) {
      String text = strict116(raw, RUSSIAN);
      if (text == null) continue;
      text = text.toLowerCase(Locale.ROOT);
      for (int i = 0; i < text.length(); i++) {
        char c = text.charAt(i);
        if (Character.isLetter(c)) letters++;
        if (c >= 'а' && c <= 'я' || c == 'ё') cyrillic++;
      }
      for (String word : text.split("[^а-яё]+"))
        if (RUSSIAN_WORDS192.contains(word) && matched.add(word)) matchedLetters += word.length();
    }
    return matched.size() >= 2 && matchedLetters >= 10 && cyrillic >= 10
        && cyrillic * 2 >= letters;
  }

  /** Language evidence, not “first decoder that accepts the bytes”: CP949,
   * Shift-JIS and Chinese encodings share many valid byte sequences. */
  static Charset detectTextCharset116(List<byte[]> samples, Charset fallback) {
    // Modern strings decode per string. Test UTF-8 once across all legacy candidates.
    List<byte[]> legacy = new ArrayList<>();
    for (byte[] raw : samples) {
      for (byte b : raw) if (b < 0) {
        if (strict116(raw, StandardCharsets.UTF_8) == null) legacy.add(raw);
        break;
      }
    }
    if (legacy.isEmpty()) return fallback == null ? WESTERN : fallback;
    if (russianEvidence192(legacy)) return RUSSIAN;
    Charset[] candidates = {KOREAN, JAPANESE, CHINESE, TRADITIONAL_CHINESE};
    Charset selected = fallback == null ? WESTERN : fallback;
    long best = 0, second = 0;
    for (int language = 0; language < candidates.length; language++) {
      long score = 0; int letters = 0, common = 0, kana = 0, words = 0;
      for (byte[] raw : legacy) {
        String text = strict116(raw, candidates[language]);
        if (text == null) { score -= Math.min(16, raw.length / 2); continue; }
        for (int i = 0; i < text.length();) {
          int cp = text.codePointAt(i); i += Character.charCount(cp);
          if (cp < 128) continue;
          boolean hangul = cp >= 0xac00 && cp <= 0xd7a3;
          boolean han = cp >= 0x3400 && cp <= 0x9fff || cp >= 0x20000 && cp <= 0x3134f;
          boolean japanese = cp >= 0x3041 && cp <= 0x30ff;
          if (language == 0 && hangul) { letters++; score++; if (COMMON_KO116.indexOf(cp) >= 0) {common++; score += 8;} }
          else if (language == 1 && japanese) { letters++; kana++; score += 5; }
          else if (language >= 2 && han) { letters++; score++; if (COMMON_ZH116.indexOf(cp) >= 0) {common++; score += 8;} }
          else if (language == 1 && han) { letters++; score++; }
          else if (cp >= 0xff61 && cp <= 0xff9f) score -= 3;
          else if (hangul || han || japanese || cp >= 0x80 && cp < 0xa0) score -= 2;
        }
        String evidenceText = language == 1 ? Normalizer.normalize(text, Normalizer.Form.NFKC) : text;
        for (String marker : language == 0 ? MARKERS_KO116 : language == 1 ? MARKERS_JA116 : MARKERS_ZH116)
          if (evidenceText.contains(marker)) { words++; score += 24; }
      }
      boolean evidence = language == 1 ? kana >= 3 || words >= 2 : common >= 3 && common * 5 >= letters || words >= 2;
      if (!evidence || score < 24) continue;
      if (score > best) { second = best; best = score; selected = candidates[language]; }
      else if (score > second) second = score;
    }
    // A near tie is inherently ambiguous. Keep the map/archive's established
    // fallback rather than silently replacing readable text with another codepage.
    return best > 0 && (second == 0 || best >= second + Math.max(12, second / 8)) ? selected : fallback == null ? WESTERN : fallback;
  }


  private static String unicodeLanguage116(List<byte[]> samples) {
    int hangul = 0, kana = 0, han = 0, traditional = 0, simplified = 0;
    for (byte[] raw : samples) {
      String text = strict116(raw, StandardCharsets.UTF_8); if (text == null) continue;
      for (int i = 0; i < text.length();) {
        int cp = text.codePointAt(i); i += Character.charCount(cp);
        if (cp >= 0xac00 && cp <= 0xd7a3) hangul++;
        if (cp >= 0x3041 && cp <= 0x30ff || cp >= 0xff66 && cp <= 0xff9d) kana++;
        if (cp >= 0x3400 && cp <= 0x9fff) han++;
        if ("際爭戲單擊禦務選擇勝敗礦護軍單蟲開關設體語國龍".indexOf(cp) >= 0) traditional++;
        if ("际争戏单击御务选择胜败矿护军虫开关设体语国龙".indexOf(cp) >= 0) simplified++;
      }
    }
    if (hangul >= 3 && hangul >= kana) return "ko";
    if (kana >= 3) return "ja";
    if (han >= 4) return traditional > simplified ? "zh-TW" : "zh";
    return null;
  }

  /** Detect the installed text, not the phone locale or the archive filename. */
  static String detect(byte[] table) {
    long start = LaunchTiming205.begin("Language text", "Detect table language");
    try { return detectFromTable(table); }
    finally { LaunchTiming205.end("Language text", "Detect table language", start); }
  }

  private static String detectFromTable(byte[] table) {
    if (isRussian(table)) return "ru";
    List<byte[]> samples = tableSamples116(table);
    String unicode = unicodeLanguage116(samples);
    if (unicode != null) return unicode;
    Charset cjk = detectTextCharset116(samples, WESTERN);
    if (cjk.equals(RUSSIAN)) return "ru";
    if (cjk.equals(KOREAN)) return "ko";
    if (cjk.equals(JAPANESE)) return "ja";
    if (cjk.equals(CHINESE)) return "zh";
    if (cjk.equals(TRADITIONAL_CHINESE)) return "zh-TW";
    if (table == null || table.length < 6 || table.length > 1024 * 1024) return "en";
    int count = (table[0] & 255) | (table[1] & 255) << 8;
    if (count < 100 || 2 + count * 2 > table.length) return "en";
    StringBuilder names = new StringBuilder();
    for (int i = 0; i < Math.min(count, 228); i++) {
      int at = 2 + i * 2, p = (table[at] & 255) | (table[at + 1] & 255) << 8;
      if (p < 2 + count * 2 || p >= table.length) continue;
      int end = p; while (end < table.length && end - p < 200 && table[end] != 0) end++;
      names.append(NativeScenarioText.decode(table, p, end - p, WESTERN)).append('\n');
    }
    String text = names.toString().toLowerCase(Locale.ROOT);
    String[][] markers = {
      {"it", "carro d'assedio", "carro d’assedio", "incrociatore", "zelota", "idralisca", "ultralisca", "sonda protoss", "spettro", "avvoltoio", "fanteria", "infestatore", "cantiere navale"},
      {"pl", "duch", "sęp", "czołg", "krążownik", "robotnik", "hydralisk", "mroczny templariusz", "zwiadowca", "nadzorca", "pancernik", "ogniomiot"},
      {"pt-BR", "fuzileiro", "tanque de cerco", "cruzador de batalha", "fanático protoss", "hidralisca", "suserano", "zangão", "vulto", "incubadora", "mutalisca", "ultralisca", "assimilador", "estaleiro", "canhão de fótons"},
      {"es", "fantasma", "buitre", "goliat", "asedio", "crucero", "zángano", "hidralisco", "fanático", "sonda", "criadero", "superamo"},
      {"de", "feuerfresser", "belagerung", "kreuzer", "berserker", "goliath", "drohne", "brutstätte", "schleicher", "räuber"},
      {"fr", "fantôme", "vautour", "siège", "croiseur", "zélote", "dominant", "couveuse", "aiguille", "saboteur"}
    };
    StringBuilder polishNames=new StringBuilder();
    for(byte[] raw:samples)polishNames.append(NativeScenarioText.decode(raw,0,raw.length,POLISH149)).append('\n');
    String polish=polishNames.toString().toLowerCase(Locale.ROOT);
    String result = "en"; int best = 1;
    for (String[] language : markers) {
      int matches = 0;
      for (int i = 1; i < language.length; i++) if ((language[0].equals("pl")?polish:text).contains(language[i])) matches++;
      if (matches > best) { best = matches; result = language[0]; }
    }
    return result;
  }

  static boolean isRussian(byte[] table) {
    if (table == null || table.length < 6 || table.length > 1024 * 1024) return false;
    int count = (table[0] & 255) | (table[1] & 255) << 8;
    if (count < 100 || 2 + count * 2 > table.length) return false;
    StringBuilder names = new StringBuilder();
    for (int i = 0; i < Math.min(count, 228); i++) {
      int at = 2 + i * 2, p = (table[at] & 255) | (table[at + 1] & 255) << 8;
      if (p < 2 + count * 2 || p >= table.length) continue;
      int end = p; while (end < table.length && end - p < 200 && table[end] != 0) end++;
      names.append(NativeScenarioText.decode(table,p,end-p,RUSSIAN)).append('\n');
    }
    String text = names.toString().toLowerCase(Locale.ROOT); int matches = 0;
    for (String word : new String[]{"морпех", "пехота", "призрак", "привидение", "трутень", "зерг", "терран", "зонд", "зилот", "гидралиск"})
      if (text.contains(word)) matches++;
    return matches >= 3;
  }

  static boolean installedRussian(File directory) {
    return installedLanguage(directory).equals("ru");
  }

  static String installedLanguage(File directory) {
    for (String name : new String[]{"patch_rt.mpq", "BROODAT.MPQ", "STARDAT.MPQ"}) {
      File archive = new File(directory, name);
      if (!archive.isFile()) {
        File[] entries = directory == null ? null : directory.listFiles();
        if (entries != null) for (File candidate : entries) if (candidate.getName().equalsIgnoreCase(name) && candidate.isFile()) { archive = candidate; break; }
      }
      if (!archive.isFile()) continue;
      try {
        long start = LaunchTiming205.begin("Language text", "Read preferred MPQ text table");
        byte[] table;
        try { table = NativeBridge.archiveText(archive.getPath()); }
        finally { LaunchTiming205.end("Language text", "Read preferred MPQ text table", start); }
        if (table != null && table.length > 0) return detect(table);
      } catch (RuntimeException ignored) { }
    }
    return "en";
  }

  static int glyphCode(int code) {
    if (code < 128) return code;
    if(unicodeFonts149)return -1;
    Charset selected = charset();
    if (selected.equals(KOREAN) || selected.equals(JAPANESE) || selected.equals(CHINESE) || selected.equals(TRADITIONAL_CHINESE)) return -1;
    if (!Character.isValidCodePoint(code) || code >= 0xd800 && code <= 0xdfff) return -1;
    String letter = new String(Character.toChars(code));
    byte[] encoded = letter.getBytes(charset());
    if (encoded.length != 1 || !new String(encoded, charset()).equals(letter)) return -1;
    int glyph = encoded[0] & 255;
    // Original Western FONT files have placeholder artwork in the C1 slots,
    // even though Windows-1252 assigns punctuation there (including • and …).
    // Use the existing styled Unicode fallback instead of a wrong native glyph.
    // Localized Russian fonts use these slots for their own CP1251 alphabet.
    return !russianData && glyph >= 0x80 && glyph <= 0x9f ? -1 : glyph;
  }
}
