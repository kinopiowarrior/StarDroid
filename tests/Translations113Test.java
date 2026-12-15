package org.openbw.androidtest;
import java.nio.file.*;import java.io.*;import java.util.*;
final class Translations113Test {
 public static void main(String[]args)throws Exception{
  PortText.load(new FileInputStream(args[0]));List<String> keys=Files.readAllLines(Paths.get(args[1]));int checks=0;
  for(String code:new String[]{"en","ru","de","es","fr"}){PortText.select(code);for(String key:keys){String value=PortText.text(key);if(value==null||value.isEmpty()||value.indexOf('\uFFFD')>=0)throw new AssertionError("Broken translation: "+key+" "+code);if(code.equals("en")&&!value.equals(key))throw new AssertionError("English changed");checks++;}}
  System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+"}");
 }
}
