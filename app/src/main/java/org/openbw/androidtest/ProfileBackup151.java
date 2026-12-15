package org.openbw.androidtest;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.security.MessageDigest;
import java.util.*;
import java.util.zip.*;
import org.json.*;

/** Streaming, bounded profile archives; journaled replacement keeps saves and IDs together. */
final class ProfileBackup151 {
  static final int META_LIMIT=1048576, SAVE_LIMIT=324*1024*1024;
  static final long TOTAL_LIMIT=6L*SAVE_LIMIT+META_LIMIT;
  interface Preferences {
    JSONObject read() throws Exception;
    void write(JSONObject value) throws Exception;
  }
  private static String hex(byte[] bytes) {
    StringBuilder s=new StringBuilder();for(byte b:bytes)s.append(String.format(Locale.ROOT,"%02x",b&255));return s.toString();
  }
  private static String copy(InputStream in,OutputStream out,long limit) throws Exception {
    MessageDigest hash=MessageDigest.getInstance("SHA-256");byte[] b=new byte[65536];long total=0;
    for(int n;(n=in.read(b))!=-1;) {total+=n;if(total>limit)throw new IOException("Backup file is too large");hash.update(b,0,n);out.write(b,0,n);}
    return hex(hash.digest());
  }
  private static byte[] read(InputStream in,int limit) throws Exception {
    ByteArrayOutputStream out=new ByteArrayOutputStream();copy(in,out,limit);return out.toByteArray();
  }
  private static String slot(int i){return "slot-"+(i+1)+".obwsave";}
  static void validateProfiles(JSONObject p) throws Exception {
    JSONArray names=p.getJSONArray("profiles");String selected=p.getString("profile");
    if(names.length()>32)throw new IOException("Too many Player IDs");
    Set<String> unique=new HashSet<>(),exactNames=new HashSet<>();
    for(int i=0;i<names.length();i++) {
      String name=names.getString(i);
      if(name.isEmpty()||name.length()>24||java.util.regex.Pattern.compile("[\\p{Cntrl}]").matcher(name).find()||!unique.add(name.toLowerCase(Locale.ROOT)))
        throw new IOException("Invalid Player ID");
      exactNames.add(name);
    }
    boolean found=selected.isEmpty()&&names.length()==0;
    for(int i=0;i<names.length();i++)if(names.getString(i).equals(selected))found=true;
    if(!found)throw new IOException("Invalid selected Player ID");
    JSONObject progress=p.getJSONObject("campaign");
    if(progress.getInt("version")!=1)throw new IOException("Unsupported campaign progress");
    JSONArray players=progress.getJSONArray("players");Set<String> ids=new HashSet<>(),registered=new HashSet<>();
    if(players.length()!=names.length())throw new IOException("Campaign profile mismatch");
    for(int i=0;i<players.length();i++) {
      JSONObject player=players.getJSONObject(i);String name=player.getString("name"),id=player.getString("id");
      if(!exactNames.contains(name)||!registered.add(name.toLowerCase(Locale.ROOT))||!id.matches("[0-9a-f-]{36}")||!ids.add(id))
        throw new IOException("Invalid campaign profile");
      JSONArray completed=player.getJSONArray("completed");
      if(completed.length()>128)throw new IOException("Invalid campaign progress");
      for(int n=0;n<completed.length();n++)if(!CampaignCatalog.supported(completed.getString(n)))throw new IOException("Unknown campaign mission");
      // Version 1 backups made before progression options omit these fields.
      // Overrides grant access only; they must never manufacture completion.
      if(player.has("unlockAll") && !(player.get("unlockAll") instanceof Boolean))
        throw new IOException("Invalid campaign unlock option");
      if(player.has("unlocked")) {
        JSONArray unlocked=player.getJSONArray("unlocked");
        if(unlocked.length()>CampaignCatalog.ALL.length)throw new IOException("Too many unlocked missions");
        Set<String> missions=new HashSet<>();
        for(int n=0;n<unlocked.length();n++) {
          String mission=unlocked.getString(n);
          if(!CampaignCatalog.supported(mission)||!missions.add(mission))throw new IOException("Invalid unlocked campaign mission");
        }
      }
      if(player.has("startedCampaigns")) {
        JSONArray started=player.getJSONArray("startedCampaigns");
        if(started.length()>CampaignProgress.CAMPAIGNS.length)throw new IOException("Too many started campaigns");
        Set<String> campaigns=new HashSet<>();
        for(int n=0;n<started.length();n++) {
          String key=started.getString(n);
          if(!Arrays.asList(CampaignProgress.CAMPAIGNS).contains(key)||!campaigns.add(key))
            throw new IOException("Invalid started campaign");
        }
      }
    }
    if(p.has("statistics"))PlayerStatistics195.validateBackup(p.getJSONObject("statistics"),ids);
  }
  static void exportArchive(File files,Preferences prefs,OutputStream stream) throws Exception {
    recover(files,prefs);
    JSONObject profile=prefs.read();validateProfiles(profile);
    JSONArray saves=new JSONArray();
    try(ZipOutputStream zip=new ZipOutputStream(stream)) {
      // Saved games are already compressed; avoid recompressing hundreds of MB.
      zip.setLevel(0);
      for(int i=0;i<6;i++) {
        File file=new File(new File(files,"saves"),slot(i));
        File backup=new File(file.getPath()+".bak");if(backup.isFile())file=backup;
        if(!file.isFile())continue;
        if(file.length()>SAVE_LIMIT)throw new IOException("Saved game exceeds backup limit");
        zip.putNextEntry(new ZipEntry("saves/"+slot(i)));String hash;
        try(InputStream in=new FileInputStream(file)){hash=copy(in,zip,SAVE_LIMIT);}zip.closeEntry();
        saves.put(new JSONObject().put("name",slot(i)).put("bytes",file.length()).put("sha256",hash));
      }
      JSONObject manifest=new JSONObject().put("format","StarDroid-profile").put("version",1)
        .put("profile",profile).put("saves",saves);
      byte[] data=manifest.toString().getBytes(StandardCharsets.UTF_8);
      if(data.length>META_LIMIT)throw new IOException("Profile metadata is too large");
      zip.putNextEntry(new ZipEntry("manifest.json"));zip.write(data);zip.closeEntry();
    }
  }
  private static void writeJson(File path,JSONObject json) throws Exception {
    File temporary=new File(path.getPath()+".tmp");
    try(FileOutputStream out=new FileOutputStream(temporary)){out.write(json.toString().getBytes(StandardCharsets.UTF_8));out.getFD().sync();}
    move(temporary,path);
  }
  private static JSONObject readJson(File path) throws Exception {
    try(InputStream in=new FileInputStream(path)){return new JSONObject(new String(read(in,META_LIMIT),StandardCharsets.UTF_8));}
  }
  private static void move(File from,File to) throws IOException {
    if(!from.renameTo(to))throw new IOException("Could not replace saved games");
  }
  static void remove(File file) throws IOException {
    if(!file.exists())return;
    if(Files.isSymbolicLink(file.toPath()))throw new IOException("Unexpected link in profile folder");
    if(file.isDirectory()){File[] children=file.listFiles();if(children==null)throw new IOException("Cannot read profile folder");for(File child:children)remove(child);}
    if(!file.delete())throw new IOException("Cannot clean up profile folder");
  }
  static void recover(File files,Preferences prefs) throws Exception {
    File transaction=new File(files,"profile-restore151"),journal=new File(transaction,"journal.json");
    if(!journal.isFile()){remove(transaction);return;}
    JSONObject prior=readJson(journal);File saves=new File(files,"saves"),previous=new File(transaction,"previous");
    // A missing previous folder means the first rename had not happened yet.
    if(previous.exists()){remove(saves);move(previous,saves);}
    else if(!prior.getBoolean("hadSaves"))remove(saves);
    prefs.write(prior.getJSONObject("profile"));
    if(!journal.delete())throw new IOException("Could not finish profile recovery");
    remove(transaction);
  }
  static void importArchive(File files,Preferences prefs,InputStream stream) throws Exception {
    recover(files,prefs);
    File transaction=new File(files,"profile-restore151"),incoming=new File(transaction,"incoming"),journal=new File(transaction,"journal.json");
    if(!incoming.mkdirs())throw new IOException("Could not prepare profile import");
    try {
      Map<String,String> hashes=new HashMap<>();Map<String,Long> sizes=new HashMap<>();Set<String> seen=new HashSet<>();
      JSONObject manifest=null;long total=0;
      try(ZipInputStream zip=new ZipInputStream(stream)) {
        for(ZipEntry entry;(entry=zip.getNextEntry())!=null;) {
          String name=entry.getName();
          if(entry.isDirectory()||!seen.add(name)||seen.size()>7)throw new IOException("Invalid backup contents");
          if(name.equals("manifest.json"))manifest=new JSONObject(new String(read(zip,META_LIMIT),StandardCharsets.UTF_8));
          else {
            if(!name.matches("saves/slot-[1-6]\\.obwsave"))throw new IOException("Unexpected file in profile backup");
            File file=new File(incoming,name.substring(6));
            try(FileOutputStream out=new FileOutputStream(file)){hashes.put(file.getName(),copy(zip,out,SAVE_LIMIT));out.getFD().sync();}
            sizes.put(file.getName(),file.length());total+=file.length();if(total>TOTAL_LIMIT)throw new IOException("Backup exceeds size limit");
          }
          zip.closeEntry();
        }
      }
      if(manifest==null||!manifest.getString("format").equals("StarDroid-profile")||manifest.getInt("version")!=1)
        throw new IOException("This is not a supported StarDroid profile backup");
      JSONObject profile=manifest.getJSONObject("profile");validateProfiles(profile);
      JSONArray saves=manifest.getJSONArray("saves");Set<String> listed=new HashSet<>();
      if(saves.length()!=hashes.size())throw new IOException("Backup is incomplete");
      for(int i=0;i<saves.length();i++) {
        JSONObject s=saves.getJSONObject(i);String name=s.getString("name");
        if(!listed.add(name)||!hashes.containsKey(name)||!hashes.get(name).equals(s.getString("sha256"))||sizes.get(name)!=s.getLong("bytes"))
          throw new IOException("Saved game in backup is damaged");
      }
      File current=new File(files,"saves"),previous=new File(transaction,"previous");
      writeJson(journal,new JSONObject().put("hadSaves",current.exists()).put("profile",prefs.read()));
      if(current.exists())move(current,previous);
      move(incoming,current);
      prefs.write(profile);
      // Journal removal commits both profile IDs and saves. A process exit before
      // this point is recovered together on the next launch.
      if(!journal.delete())throw new IOException("Could not finish profile import");
    } catch(Exception error) {
      try {recover(files,prefs);}catch(Exception recovery){error.addSuppressed(recovery);}
      throw error;
    }
    try {remove(transaction);}catch(IOException ignored) { /* Committed; next recovery cleans stale work. */ }
  }
}
