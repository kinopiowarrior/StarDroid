package org.openbw.androidtest;

import java.nio.charset.Charset;
import java.nio.charset.StandardCharsets;

/** Exercises the real map decoder; no map names or assumed language detection. */
public final class OptionsDefaults111Test {
  private static int checks;
  private static void check(boolean ok,String message) {
    ++checks;if(!ok)throw new AssertionError(message);
  }
  private static String decode(byte[] bytes,Charset fallback) {
    return NativeScenarioText.decode(bytes,0,bytes.length,fallback);
  }
  public static void main(String[] args) {
    Charset[] encodings={GameLanguage.WESTERN,GameLanguage.RUSSIAN,GameLanguage.KOREAN};
    String ascii="Mind Control [C] - Player 1",unicode="한국어 / Élite / Привет";
    for(Charset fallback:encodings) {
      check(decode(ascii.getBytes(StandardCharsets.US_ASCII),fallback).equals(ascii),"ASCII English changed: "+fallback);
      check(decode(unicode.getBytes(StandardCharsets.UTF_8),fallback).equals(unicode),"Valid UTF-8 lost priority: "+fallback);
    }
    String korean="부대를 지키십시오.",western="Élite – défense",russian="Привет, командир";
    byte[] ko=korean.getBytes(GameLanguage.KOREAN),we=western.getBytes(GameLanguage.WESTERN),ru=russian.getBytes(GameLanguage.RUSSIAN);
    check(decode(ko,GameLanguage.KOREAN).equals(korean),"CP949 text did not decode");
    check(!decode(ko,GameLanguage.WESTERN).equals(korean),"Korean sample does not distinguish code pages");
    check(decode(we,GameLanguage.WESTERN).equals(western),"CP1252 text did not decode");
    check(!decode(we,GameLanguage.KOREAN).equals(western),"Forcing Korean unexpectedly preserves CP1252 sample");
    check(decode(ru,GameLanguage.RUSSIAN).equals(russian),"CP1251 text did not decode");
    check(!decode(ru,GameLanguage.KOREAN).equals(russian),"Forcing Korean unexpectedly preserves CP1251 sample");
    GameLanguage.russianData=false;GameLanguage.selectMapText("auto");
    check(GameLanguage.mapCharset().equals(GameLanguage.WESTERN),"Automatic Western archive default changed");
    GameLanguage.russianData=true;
    check(GameLanguage.mapCharset().equals(GameLanguage.RUSSIAN),"Automatic Russian archive default changed");
    GameLanguage.selectMapText("ko");
    check(GameLanguage.mapCharset().equals(GameLanguage.KOREAN),"Explicit Korean override missing");
    check(GameLanguage.charset().equals(GameLanguage.RUSSIAN),"Map override changes archive language");
    GameLanguage.selectMapText("auto");GameLanguage.russianData=false;
    System.out.println("RESULT {\"passed\":true,\"checks\":"+checks+",\"asciiCompatible\":true,\"utf8AlwaysFirst\":true,\"forcedKoreanConflicts\":[\"windows-1252\",\"windows-1251\"]}");
  }
}
