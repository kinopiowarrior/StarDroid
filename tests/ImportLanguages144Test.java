package org.openbw.androidtest;
import java.nio.file.*;import java.util.*;
public class ImportLanguages144Test {
 static int checks;static void need(boolean value,String why){checks++;if(!value)throw new AssertionError(why);}
 public static void main(String[] args)throws Exception{
  PortText.load(Files.newInputStream(Paths.get(args[0])));
  String[] keys=new String[]{"Import StarCraft installation","StarCraft installation folder (Data + .build.info)","StarCraft installation ZIP or RAR","Original MPQ files, Install.exe, ZIP or RAR","Import a complete StarCraft: Remastered installation (Data + .build.info) to install Classic game data and the included campaigns too.","Or use original files: StarDat.mpq, BrooDat.mpq, Patch_rt.mpq","StarCraft folder (recommended)","StarCraft ZIP or RAR (Data + .build.info)","Classic cinematic movies are available from this installation.","Import your StarCraft installation to add Remastered graphics, Carbot artwork when included, and any included classic game content. Include Data and .build.info. ZIP and RAR archives are accepted; select every part of a split RAR together.","Original Install.exe files and ZIP or RAR packs are also accepted. For split RARs, select all parts together."};
  String[] languages={"en","ru","de","es","fr","zh","zh-TW","ko","ja"};
  for(String lang:languages){PortText.select(lang);
   for(String key:keys){String translated=PortText.text(key);need(translated!=null&&!translated.isEmpty(),"Empty "+lang+key);need(lang.equals("en")||!translated.equals(key),"English fallback "+lang+key);need(translated.equals(PortText.known(key)),"Not exact translation "+lang+key);need(PortText.text(translated).equals(translated),"Translated twice "+lang+key);}
   String paragraph=keys[4]+"\n\n"+keys[5]+"\nStarCraft campaign and movies: StarCraft.mpq\nBrood War campaign and movies: BroodWar.mpq\n"+keys[10];
   String translated=PortText.text(paragraph);need(translated.startsWith(PortText.text(keys[4])+"\n\n"),"Multiline introduction "+lang);need(translated.endsWith(PortText.text(keys[10])),"Multiline RAR explanation "+lang);
   need(translated.contains("StarDat.mpq")&&translated.contains("BroodWar.mpq"),"Import filenames changed "+lang);
  }
  PortText.select("es");String es=PortText.text(keys[0]);PortText.select("en");need(PortText.text(keys[0]).equals(keys[0]),"Stale Spanish label");PortText.select("es");need(PortText.text(keys[0]).equals(es),"Spanish roundtrip");
  System.out.println("PASS "+checks+" checks;11 import strings ×9 UI languages, idempotence, multiline instructions, filenames and language switching");
 }
}
