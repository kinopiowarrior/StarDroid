package org.openbw.androidtest;

import java.util.*;
import java.io.*;
import java.nio.charset.StandardCharsets;

/** Indexed stock interface text. Original map/EUD strings never enter this
 * resolver. Archive language controls byte decoding, not the interface choice. */
final class StockText143 {
  // Stable unit IDs from the pinned OpenBW bwenums.h (see THIRD_PARTY.md).
  static final String[] UNITS = {
    "Terran Marine", // 0
    "Terran Ghost", // 1
    "Terran Vulture", // 2
    "Terran Goliath", // 3
    "Goliath Turret", // 4
    "Terran Siege Tank", // 5
    "Tank Turret", // 6
    "Terran SCV", // 7
    "Terran Wraith", // 8
    "Terran Science Vessel", // 9
    "Gui Montag", // 10
    "Terran Dropship", // 11
    "Terran Battlecruiser", // 12
    "Vulture Spider Mine", // 13
    "Nuclear Missile", // 14
    "Terran Civilian", // 15
    "Sarah Kerrigan", // 16
    "Alan Schezar", // 17
    "Alan Turret", // 18
    "Jim Raynor", // 19
    "Jim Raynor", // 20
    "Tom Kazansky", // 21
    "Magellan", // 22
    "Edmund Duke", // 23
    "Duke Turret", // 24
    "Edmund Duke", // 25
    "Duke Turret", // 26
    "Arcturus Mengsk", // 27
    "Hyperion", // 28
    "Norad II", // 29
    "Terran Siege Tank", // 30
    "Tank Turret", // 31
    "Terran Firebat", // 32
    "Scanner Sweep", // 33
    "Terran Medic", // 34
    "Zerg Larva", // 35
    "Zerg Egg", // 36
    "Zerg Zergling", // 37
    "Zerg Hydralisk", // 38
    "Zerg Ultralisk", // 39
    "Zerg Broodling", // 40
    "Zerg Drone", // 41
    "Zerg Overlord", // 42
    "Zerg Mutalisk", // 43
    "Zerg Guardian", // 44
    "Zerg Queen", // 45
    "Zerg Defiler", // 46
    "Zerg Scourge", // 47
    "Torrasque", // 48
    "Matriarch", // 49
    "Infested Terran", // 50
    "Infested Kerrigan", // 51
    "Unclean One", // 52
    "Hunter Killer", // 53
    "Devouring One", // 54
    "Kukulza", // 55
    "Kukulza", // 56
    "Yggdrasill", // 57
    "Terran Valkyrie", // 58
    "Cocoon", // 59
    "Protoss Corsair", // 60
    "Protoss Dark Templar", // 61
    "Zerg Devourer", // 62
    "Protoss Dark Archon", // 63
    "Protoss Probe", // 64
    "Protoss Zealot", // 65
    "Protoss Dragoon", // 66
    "Protoss High Templar", // 67
    "Protoss Archon", // 68
    "Protoss Shuttle", // 69
    "Protoss Scout", // 70
    "Protoss Arbiter", // 71
    "Protoss Carrier", // 72
    "Protoss Interceptor", // 73
    "Dark Templar", // 74
    "Zeratul", // 75
    "Tassadar/Zeratul", // 76
    "Fenix", // 77
    "Fenix", // 78
    "Tassadar", // 79
    "Mojo", // 80
    "Warbringer", // 81
    "Gantrithor", // 82
    "Protoss Reaver", // 83
    "Protoss Observer", // 84
    "Protoss Scarab", // 85
    "Danimoth", // 86
    "Aldaris", // 87
    "Artanis", // 88
    "Rhynadon", // 89
    "Bengalaas", // 90
    "Unused", // 91
    "Unused", // 92
    "Scantid", // 93
    "Kakaru", // 94
    "Ragnasaur", // 95
    "Ursadon", // 96
    "Zerg Lurker Egg", // 97
    "Raszagal", // 98
    "Samir Duran", // 99
    "Alexei Stukov", // 100
    "Map Revealer", // 101
    "Gerard DuGalle", // 102
    "Zerg Lurker", // 103
    "Infested Duran", // 104
    "Disruption Field", // 105
    "Terran Command Center", // 106
    "Terran Comsat Station", // 107
    "Terran Nuclear Silo", // 108
    "Terran Supply Depot", // 109
    "Terran Refinery", // 110
    "Terran Barracks", // 111
    "Terran Academy", // 112
    "Terran Factory", // 113
    "Terran Starport", // 114
    "Terran Control Tower", // 115
    "Terran Science Facility", // 116
    "Terran Covert Ops", // 117
    "Terran Physics Lab", // 118
    "Unused Terran Bldg", // 119
    "Terran Machine Shop", // 120
    "Unused Terran Bldg", // 121
    "Terran Engineering Bay", // 122
    "Terran Armory", // 123
    "Terran Missile Turret", // 124
    "Terran Bunker", // 125
    "Norad II", // 126
    "Ion Cannon", // 127
    "Uraj Crystal", // 128
    "Khalis Crystal", // 129
    "Infested Command Center", // 130
    "Zerg Hatchery", // 131
    "Zerg Lair", // 132
    "Zerg Hive", // 133
    "Zerg Nydus Canal", // 134
    "Zerg Hydralisk Den", // 135
    "Zerg Defiler Mound", // 136
    "Zerg Greater Spire", // 137
    "Zerg Queen's Nest", // 138
    "Zerg Evolution Chamber", // 139
    "Zerg Ultralisk Cavern", // 140
    "Zerg Spire", // 141
    "Zerg Spawning Pool", // 142
    "Zerg Creep Colony", // 143
    "Zerg Spore Colony", // 144
    "Unused Zerg Bldg", // 145
    "Zerg Sunken Colony", // 146
    "Zerg Overmind", // 147
    "Zerg Overmind", // 148
    "Zerg Extractor", // 149
    "Mature Crysalis", // 150
    "Zerg Cerebrate", // 151
    "Zerg Cerebrate Daggoth", // 152
    "Unused Zerg Bldg 5", // 153
    "Protoss Nexus", // 154
    "Protoss Robotics Facility", // 155
    "Protoss Pylon", // 156
    "Protoss Assimilator", // 157
    "Protoss Unused", // 158
    "Protoss Observatory", // 159
    "Protoss Gateway", // 160
    "Protoss Unused", // 161
    "Protoss Photon Cannon", // 162
    "Protoss Citadel of Adun", // 163
    "Protoss Cybernetics Core", // 164
    "Protoss Templar Archives", // 165
    "Protoss Forge", // 166
    "Protoss Stargate", // 167
    "Stasis Cell/Prison", // 168
    "Protoss Fleet Beacon", // 169
    "Protoss Arbiter Tribunal", // 170
    "Protoss Robotics Support Bay", // 171
    "Protoss Shield Battery", // 172
    "Khaydarin Crystal Formation", // 173
    "Protoss Temple", // 174
    "Xel'Naga Temple", // 175
    "Mineral Field", // 176
    "Mineral Field", // 177
    "Mineral Field", // 178
    "Cave", // 179
    "Cave-in", // 180
    "Cantina", // 181
    "Mining Platform", // 182
    "Independent Command Center", // 183
    "Independent Starport", // 184
    "Jump Gate", // 185
    "Ruins", // 186
    "Kyadarin Crystal Formation", // 187
    "Vespene Geyser", // 188
    "Warp Gate", // 189
    "Psi Disrupter", // 190
    "Zerg Marker", // 191
    "Terran Marker", // 192
    "Protoss Marker", // 193
    "Zerg Beacon", // 194
    "Terran Beacon", // 195
    "Protoss Beacon", // 196
    "Zerg Flag Beacon", // 197
    "Terran Flag Beacon", // 198
    "Protoss Flag Beacon", // 199
    "Power Generator", // 200
    "Overmind Cocoon", // 201
    "Dark Swarm", // 202
    "Floor Missile Trap", // 203
    "Floor Hatch (UNUSED)", // 204
    "Left Upper Level Door", // 205
    "Right Upper Level Door", // 206
    "Left Pit Door", // 207
    "Right Pit Door", // 208
    "Floor Gun Trap", // 209
    "Left Wall Missile Trap", // 210
    "Left Wall Flame Trap", // 211
    "Right Wall Missile Trap", // 212
    "Right Wall Flame Trap", // 213
    "Start Location", // 214
    "Flag", // 215
    "Young Chrysalis", // 216
    "Psi Emitter", // 217
    "Data Disc", // 218
    "Khaydarin Crystal", // 219
    "Mineral Chunk", // 220
    "Mineral Chunk", // 221
    "Vespene Orb", // 222
    "Vespene Orb", // 223
    "Vespene Sac", // 224
    "Vespene Sac", // 225
    "Vespene Tank", // 226
    "Vespene Tank", // 227
  };
  private static final Map<Integer,String> LABELS = new HashMap<>();
  static {
    for(int i=0;i<3;i++) {
      LABELS.put(814+i,"Provided:"); LABELS.put(817+i,"Total:");
      LABELS.put(820+i,"Used:"); LABELS.put(823+i,"Max:");
      LABELS.put(770+i,i==0?"Morphing":i==1?"Building":"Opening Warp Gate"); LABELS.put(773+i,i==0?"Morphing":"Building");
      LABELS.put(798+i,i==0?"Mutating":i==1?"Under Construction":"Opening Warp Rift");
    }
    LABELS.put(830,"Detector"); LABELS.put(831,"Hallucination");
    LABELS.put(826,"Parasite Detected");
    LABELS.put(827,"Disabled"); LABELS.put(828,"Disabled"); LABELS.put(829,"Unpowered");
    LABELS.put(1298,"Blind"); LABELS.put(1299,"Acid Spores");
    // The unit DAT sublabel and rank-increase choose these original slots.
    String[] ranks={"Recruit","Private","Private","1st Lieutenant","Corporal","Specialist","Sergeant","First Sergeant","Master Sergeant","Warrant Officer","Captain","Major","First Sergeant","Sergeant Major","Colonel","Commodore","Lt Commander","Marshall","Lieutenant","General","Captain Raynor","General Duke","Admiral"};
    for(int i=0;i<ranks.length;i++)LABELS.put(1301+i,ranks[i]);
    LABELS.put(570,"Admiral"); LABELS.put(571,"Tassadar");
    LABELS.put(228,"Gauss Rifle");
    LABELS.put(229,"Gauss Rifle");
    LABELS.put(230,"C-10 Canister Rifle");
    LABELS.put(231,"C-10 Canister Rifle");
    LABELS.put(232,"Fragmentation Grenade");
    LABELS.put(233,"Fragmentation Grenade");
    LABELS.put(234,"Twin Autocannons");
    LABELS.put(235,"Hellfire Missile Pack");
    LABELS.put(236,"Twin Autocannons");
    LABELS.put(237,"Hellfire Missile Pack");
    LABELS.put(238,"Arclite Cannon");
    LABELS.put(239,"Arclite Cannon");
    LABELS.put(240,"Fusion Cutter");
    LABELS.put(241,"Fusion Cutter");
    LABELS.put(242,"Gemini Missiles");
    LABELS.put(243,"Burst Lasers");
    LABELS.put(244,"Gemini Missiles");
    LABELS.put(245,"Burst Lasers");
    LABELS.put(246,"ATS Laser Battery");
    LABELS.put(247,"ATA Laser Battery");
    LABELS.put(248,"ATS Laser Battery");
    LABELS.put(249,"ATA Laser Battery");
    LABELS.put(250,"ATS Laser Battery");
    LABELS.put(251,"ATA Laser Battery");
    LABELS.put(252,"Flame Thrower");
    LABELS.put(253,"Flame Thrower");
    LABELS.put(254,"Arclite Shock Cannon");
    LABELS.put(255,"Arclite Shock Cannon");
    LABELS.put(256,"Longbolt Missile");
    LABELS.put(257,"Nuclear Strike");
    LABELS.put(258,"EMP Shockwave");
    LABELS.put(259,"Claws");
    LABELS.put(260,"Claws");
    LABELS.put(261,"Claws");
    LABELS.put(262,"Needle Spines");
    LABELS.put(263,"Needle Spines");
    LABELS.put(264,"Kaiser Blades");
    LABELS.put(265,"Kaiser Blades");
    LABELS.put(266,"Toxic Spores");
    LABELS.put(267,"Spines");
    LABELS.put(268,"Acid Spray");
    LABELS.put(269,"Acid Spray");
    LABELS.put(270,"Acid Spore");
    LABELS.put(271,"Acid Spore");
    LABELS.put(272,"Glave Wurm");
    LABELS.put(273,"Glave Wurm");
    LABELS.put(274,"Venom");
    LABELS.put(275,"Venom");
    LABELS.put(276,"Suicide");
    LABELS.put(277,"Seeker Spores");
    LABELS.put(278,"Subterranean Tentacle");
    LABELS.put(279,"Suicide");
    LABELS.put(280,"Particle Beam");
    LABELS.put(281,"Psi Blades");
    LABELS.put(282,"Psi Blades");
    LABELS.put(283,"Warp Blades");
    LABELS.put(284,"Warp Blades");
    LABELS.put(285,"Phase Disruptor");
    LABELS.put(286,"Phase Disruptor");
    LABELS.put(287,"Psi Assault");
    LABELS.put(288,"Psi Assault");
    LABELS.put(289,"Psionic Shockwave");
    LABELS.put(290,"Psionic Shockwave");
    LABELS.put(292,"Dual Photon Blasters");
    LABELS.put(293,"Anti-matter Missiles");
    LABELS.put(294,"Dual Photon Blasters");
    LABELS.put(295,"Anti-matter Missiles");
    LABELS.put(296,"Phase Disruptor Cannon");
    LABELS.put(297,"Phase Disruptor Cannon");
    LABELS.put(298,"Pulse Cannon");
    LABELS.put(299,"STS Photon Cannon");
    LABELS.put(300,"STA Photon Cannon");
    LABELS.put(301,"Scarab");
    LABELS.put(302,"Missiles");
    LABELS.put(303,"Laser Battery");
    LABELS.put(304,"Tormentor Missiles");
    LABELS.put(305,"Bombs");
    LABELS.put(306,"Raider Gun");
    LABELS.put(307,"Flechette Grenade");
    LABELS.put(308,"Twin Autocannons");
    LABELS.put(309,"Hellfire Missile Pack");
    LABELS.put(310,"Flame Thrower");
    LABELS.put(312,"Stim Packs");
    LABELS.put(313,"Lockdown");
    LABELS.put(314,"EMP Shockwave");
    LABELS.put(315,"Spider Mines");
    LABELS.put(316,"Scanner Sweep");
    LABELS.put(317,"Tank Siege Mode");
    LABELS.put(318,"Defensive Matrix");
    LABELS.put(319,"Irradiate");
    LABELS.put(320,"Yamato Gun");
    LABELS.put(321,"Cloaking Field");
    LABELS.put(322,"Personnel Cloaking");
    LABELS.put(355,"Burrowing");
    LABELS.put(356,"Infestation");
    LABELS.put(357,"Spawn Broodling");
    LABELS.put(358,"Dark Swarm");
    LABELS.put(359,"Parasite");
    LABELS.put(360,"Plague");
    LABELS.put(361,"Consume");
    LABELS.put(362,"Ensnare");
    LABELS.put(389,"Psionic Storm");
    LABELS.put(390,"Hallucination");
    LABELS.put(391,"Recall");
    LABELS.put(392,"Stasis Field");
    LABELS.put(393,"Archon Warp");
    LABELS.put(410,"Terran Infantry Armor");
    LABELS.put(411,"Terran Vehicle Plating");
    LABELS.put(412,"Terran Ship Plating");
    LABELS.put(413,"Zerg Carapace");
    LABELS.put(414,"Zerg Flyer Carapace");
    LABELS.put(415,"Protoss Armor");
    LABELS.put(416,"Protoss Plating");
    LABELS.put(417,"Terran Infantry Weapons");
    LABELS.put(418,"Terran Vehicle Weapons");
    LABELS.put(419,"Terran Ship Weapons");
    LABELS.put(420,"Zerg Melee Attacks");
    LABELS.put(421,"Zerg Missile Attacks");
    LABELS.put(422,"Zerg Flyer Attacks");
    LABELS.put(423,"Protoss Ground Weapons");
    LABELS.put(424,"Protoss Air Weapons");
    LABELS.put(425,"Protoss Plasma Shields");
    LABELS.put(426,"U-238 Shells");
    LABELS.put(427,"Ion Thrusters");
    LABELS.put(428,"Burst Lasers");
    LABELS.put(429,"Titan Reactor");
    LABELS.put(430,"Ocular Implants");
    LABELS.put(431,"Moebius Reactor");
    LABELS.put(432,"Apollo Reactor");
    LABELS.put(433,"Colossus Reactor");
    LABELS.put(434,"Ventral Sacs");
    LABELS.put(435,"Antennae");
    LABELS.put(436,"Pneumatized Carapace");
    LABELS.put(437,"Metabolic Boost");
    LABELS.put(438,"Adrenal Glands");
    LABELS.put(439,"Muscular Augments");
    LABELS.put(440,"Grooved Spines");
    LABELS.put(441,"Gamete Meiosis");
    LABELS.put(442,"Metasynaptic Node");
    LABELS.put(443,"Singularity Charge");
    LABELS.put(444,"Leg Enhancements");
    LABELS.put(445,"Scarab Damage");
    LABELS.put(446,"Reaver Capacity");
    LABELS.put(447,"Gravitic Drive");
    LABELS.put(448,"Sensor Array");
    LABELS.put(449,"Gravitic Boosters");
    LABELS.put(450,"Khaydarin Amulet");
    LABELS.put(451,"Apial Sensors");
    LABELS.put(452,"Gravitic Thrusters");
    LABELS.put(453,"Carrier Capacity");
    LABELS.put(454,"Khaydarin Core");
    LABELS.put(1236,"Halo Rockets");
    LABELS.put(1237,"Corrosive Acid");
    LABELS.put(1238,"Subterranean Spines");
    LABELS.put(1239,"Neutron Flare");
    LABELS.put(1240,"Mind Control");
    LABELS.put(1241,"Healing");
    LABELS.put(1242,"Restoration");
    LABELS.put(1243,"Optical Flare");
    LABELS.put(1251,"Lurker Aspect");
    LABELS.put(1254,"Disruption Web");
    LABELS.put(1255,"Mind Control");
    LABELS.put(1256,"Dark Archon Meld");
    LABELS.put(1257,"Feedback");
    LABELS.put(1258,"Maelstrom");
    LABELS.put(1274,"Caduceus Reactor");
    LABELS.put(1275,"Charon Booster");
    LABELS.put(1276,"Anabolic Synthesis");
    LABELS.put(1277,"Chitinous Plating");
    LABELS.put(1278,"Argus Jewel");
    LABELS.put(1279,"Argus Talisman");
  }
  // Stock translations are deliberately separate from PortText's general
  // dictionary. A map-authored unit called "Marine" or "Private" is not UI.
  private static volatile Map<String,String[]> translations=Collections.emptyMap();
  private static volatile Map<String,String> installed149=Collections.emptyMap();
  /** Named JSON keys preserve the legacy IDs even when a localized export is reordered. */
  static void selectInstalled149(java.io.File generation,String[] locales) {
    Map<String,String> selected=new LinkedHashMap<>();
    String preferred=locales.length==0?"":GameLocales149.code(locales[0]);
    if(generation!=null)for(String locale:locales) {
      if(!locale.matches("[a-z]{4}"))continue;
      if(!locale.equals(locales[0])&&!preferred.equals("en")&&GameLocales149.builtin150(preferred))continue;
      for(java.io.File source:GameLocales149.localizedAssets(generation,locale,"rez/stat_txt.json")) {
        if(source.length()>4*1024*1024)continue;
        try {
          org.json.JSONArray rows=new org.json.JSONArray(new String(java.nio.file.Files.readAllBytes(source.toPath()),StandardCharsets.UTF_8).replace("\ufeff",""));
          if(rows.length()>20000)continue;
          Map<String,String> keyed=new HashMap<>();
          for(int i=0;i<rows.length();i++) {
            org.json.JSONObject row=rows.optJSONObject(i);if(row==null)continue;
            String key=row.optString("Key",row.optString("id")).toLowerCase(Locale.ROOT),value=stockValue149(row.optString("Value"));
            if(!key.isEmpty()&&!value.isEmpty())keyed.put(key,value);
          }
          for(int i=0;i<UNITS.length;i++) {
            String key=i==0?"first_unit_string":i==227?"last_unit_string":"first_unit_string-"+i;
            String value=keyed.get(key);if(value!=null)selected.putIfAbsent(UNITS[i],value);
          }
          for(Map.Entry<Integer,String> row:InstalledLanguageKeys149.STOCK.entrySet()) {
            String value=keyed.get(row.getValue()),label=LABELS.get(row.getKey());
            if(value!=null&&label!=null)selected.putIfAbsent(label,value);
          }
        }catch(Exception invalid){ /* Partial/invalid optional translations fall through. */ }
      }
      for(java.io.File table:GameLocales149.localizedAssets(generation,locale,"rez/stat_txt.tbl")) {
        if(table.length()>1024*1024)continue;
        try {
          byte[] bytes=java.nio.file.Files.readAllBytes(table.toPath());
          java.nio.charset.Charset encoding=GameLanguage.charsetFor116(GameLocales149.code(locale));
          for(int i=0;i<UNITS.length;i++){String v=tableValue149(bytes,i,encoding);if(!v.isEmpty())selected.putIfAbsent(UNITS[i],v);}
          for(Map.Entry<Integer,String> row:LABELS.entrySet()){String v=tableValue149(bytes,row.getKey(),encoding);if(!v.isEmpty())selected.putIfAbsent(row.getValue(),v);}
        }catch(IOException invalid){ }
      }
    }
    installed149=Collections.unmodifiableMap(selected);
  }
  private static String tableValue149(byte[] data,int index,java.nio.charset.Charset charset) {
    if(data.length<2)return "";int count=(data[0]&255)|((data[1]&255)<<8);
    if(index<0||index>=count||2+count*2>data.length)return "";
    int at=2+index*2,p=(data[at]&255)|((data[at+1]&255)<<8);
    if(p<2+count*2||p>=data.length)return "";
    int end=p;while(end<data.length&&end-p<4096&&data[end]!=0)end++;
    return stockValue149(NativeScenarioText.decode(data,p,end-p,charset));
  }
  static String stockValue149(String value) {
    if(value.length()>16384)return "";
    for(int pass=0;pass<2;pass++) {
      StringBuilder out=new StringBuilder();
      for(int i=0;i<value.length();i++) {
        char c=value.charAt(i);
        if(c=='\\'&&i+1<value.length()) {
          char next=value.charAt(i+1);
          if(next=='\\'){out.append('\\');i++;continue;}
          if(next=='u'&&i+5<value.length())try{out.append((char)Integer.parseInt(value.substring(i+2,i+6),16));i+=5;continue;}catch(NumberFormatException ignored){}
          if(next=='n'||next=='r'||next=='t'){out.append(next=='n'?'\n':next=='r'?'\r':'\t');i++;continue;}
        }
        out.append(c);
      }
      value=out.toString();
    }
    int nul=value.indexOf('\0');if(nul>=0)value=value.substring(0,nul);
    // Stock HUD names exclude a command-dispatch prefix and help-text lines.
    if(value.length()>1&&value.charAt(0)>=32&&value.charAt(1)==4)value=value.substring(1);
    int line=value.indexOf('\n');if(line>=0)value=value.substring(0,line);
    return plain(value);
  }
  static void load(InputStream input) throws IOException {
    Map<String,String[]> next=new HashMap<>(translations);
    try(BufferedReader reader=new BufferedReader(new InputStreamReader(input,StandardCharsets.UTF_8))) {
      String line;
      while((line=reader.readLine())!=null) {
        if(line.isEmpty()||line.startsWith("#"))continue;
        String[] cells=line.split("\t",-1);
        if(cells.length!=9)throw new IOException("Invalid stock UI translation row");
        for(String cell:cells)if(cell.isEmpty())throw new IOException("Empty stock UI translation");
        next.put(cells[0],cells);
      }
    }
    translations=Collections.unmodifiableMap(next);
  }
  static String known(String key) {
    String local=installed149.get(key);if(local!=null)return local;
    String[] row=translations.get(key);
    if(row==null)return PortText.known(key);
    String[] languages={"en","ru","de","es","fr","zh","zh-TW","ko","ja"};
    for(int i=0;i<languages.length;i++)if(languages[i].equals(PortText.language))return row[i];
    return row[0];
  }
  private final String[] imported;
  private final Map<String,String> stockAliases = new HashMap<>();
  private final Set<String> ambiguousAliases = new HashSet<>();
  StockText143(String[] names) {
    imported=names==null?new String[0]:names;
    for(int i=0;i<Math.min(UNITS.length,imported.length);i++)alias(imported[i],UNITS[i]);
    for(Map.Entry<Integer,String> row:LABELS.entrySet())
      if(row.getKey()<imported.length)alias(imported[row.getKey()],row.getValue());
  }
  private static String plain(String value) {
    return value==null?"":value.replaceAll("[\\x00-\\x09\\x0b-\\x1f]","").trim();
  }
  private void alias(String source,String key) {
    String value=plain(source);
    if(value.isEmpty()||value.equals("?")||ambiguousAliases.contains(value))return;
    String previous=stockAliases.get(value);
    if(previous!=null&&!previous.equals(key)) {
      stockAliases.remove(value);ambiguousAliases.add(value);
    } else stockAliases.put(value,key);
  }
  static String unit(int type,String fallback) {
    if(type<0||type>=UNITS.length||UNITS[type].contains("Unused")||UNITS[type].contains("UNUSED"))return fallback;
    return caption(UNITS[type]);
  }
  static String caption(String key) {
    String local=installed149.get(key);if(local!=null)return local;
    if(translations.containsKey(key))return known(key);
    for(String race:new String[]{"Terran","Zerg","Protoss"})if(key.startsWith(race+" ")) {
      String unit=known(key.substring(race.length()+1));
      // CJK does not require a space, but retaining one is harmless and keeps
      // the compact stock console readable in every supported font.
      return PortText.known(race)+" "+unit;
    }
    return known(key);
  }
  String string(int index,String fallback) {
    if(index>=0&&index<UNITS.length)return unit(index,fallback);
    String key=LABELS.get(index);
    if(key!=null)return known(key);
    // Unknown/custom DAT labels remain supplied by the data, not guessed.
    return index>=0&&index<imported.length&&!imported[index].isEmpty()?imported[index]:fallback;
  }
  /** Native status/requirement fields contain stock table labels, sometimes
   * with a count or several requirements. Call only at those HUD boundaries. */
  String resolve(String value) {
    if(value==null||value.isEmpty())return value;
    String clean=plain(value),key=stockAliases.get(clean);
    if(key==null&&translations.containsKey(clean))key=clean;
    if(key==null&&clean.equals("Stim Pack"))key="Stim Packs";
    if(key==null&&clean.equals("Spawn Broodlings"))key="Spawn Broodling";
    if(key!=null) {
      String color=value.charAt(0)<32?value.substring(0,1):"";
      return color+caption(key);
    }
    if(clean.matches(".* \\([0-9]+\\)$")) {
      int at=clean.lastIndexOf(" (");key=stockAliases.get(clean.substring(0,at));
      if(key!=null)return caption(key)+clean.substring(at);
    }
    if(value.contains(", ")) {
      String[] parts=value.split(", ",-1);
      for(int i=0;i<parts.length;i++)parts[i]=resolve(parts[i]);
      return String.join(", ",parts);
    }
    if(clean.matches("[0-9]+ .+")) {
      int at=clean.indexOf(' ');key=stockAliases.get(clean.substring(at+1));
      if(key!=null)return clean.substring(0,at+1)+caption(key);
    }
    return value;
  }
}
