package org.openbw.androidtest;

import java.nio.file.*;
import java.util.*;

public final class MenuLanguage143Test {
  static int checks;
  static void need(boolean ok, String why) { checks++; if (!ok) throw new AssertionError(why); }
  static String plain(String value) { return value.replaceAll("[\\x01-\\x08\\x0b-\\x1f]", ""); }
  static NativeArt.Widget widget(String text, boolean dispatch) {
    NativeArt.Widget w = new NativeArt.Widget(); w.text = text; w.flags = dispatch ? 0x200 : 0; return w;
  }
  public static void main(String[] args) throws Exception {
    PortText.load(Files.newInputStream(Paths.get(args[0])));
    String[][] languages = {
      {"en", "Start", "Cancel", "Replay", "Objectives"},
      {"ru", "Начать", "Отмена", "Повторить", "Цели"},
      {"de", "Starten", "Abbrechen", "Wiederholen", "Ziele"},
      {"es", "Iniciar", "Cancelar", "Repetir", "Objetivos"},
      {"fr", "Commencer", "Annuler", "Rejouer", "Objectifs"},
      {"zh", "开始", "取消", "重播", "目标"},
      {"zh-TW", "開始", "取消", "重播", "目標"},
      {"ko", "시작", "취소", "다시 재생", "목표"},
      {"ja", "開始", "キャンセル", "再生", "目標"}
    };
    int[] ids = {13,14,20,65535};
    String[] ru = {"1Начать [\u00041\u0001]", "2Отмена [\u00042\u0001]", "3Повторить [\u00043\u0001]", "Задачи"};
    for (String[] language : languages) {
      PortText.select(language[0]);
      for (String race : new String[]{"t","z","p"}) for (int i=0;i<ids.length;i++) {
        String label = MenuLabels.forWidget("glurdy"+race, ids[i], widget(ru[i], i<3), null);
        need(plain(label).equals(language[i+1]), "Imported briefing caption: "+language[0]+"/"+race+"/"+ids[i]+" = "+label);
        need(PortText.text(label).equals(label), "Caption translates twice: "+language[0]+"/"+ids[i]);
      }
      // Stock actions on other dialogs must not inherit the archive locale.
      String[] dialogs = {"glucustm","gluload","gluconn","glujoin","gluchat"};
      int[] cancelIds = {13,5,10,14,8};
      for (int i=0;i<dialogs.length;i++)
        need(plain(MenuLabels.forWidget(dialogs[i],cancelIds[i],widget("xОтменить",true),null)).equals(language[2]),
            "Stock cancel leaks imported language: "+dialogs[i]+"/"+language[0]);
      need(plain(MenuLabels.forWidget("glurdyt",13,widget(ru[0],true),"Ready")).equals(PortText.text("Ready")), "Multiplayer ready override ignored");
      need(MenuLabels.forDialog("custom-authored",51,"Соберите 100 минералов.").equals("Соберите 100 минералов."), "Authored unknown dialog content changed");
    }
    PortText.select("en");
    need(MenuLabels.forWidget("glurdyt",20,widget("r\u0004R\u0001eplay",true),null).equals("\u0004R\u0001eplay"), "Original Replay mnemonic lost");
    need(MenuLabels.forWidget("glurdyt",65525,widget("Соберите 100 минералов.",false),null).equals("Соберите 100 минералов."), "Authored objective body replaced");
    need(MenuLabels.forWidget("glurdyt",65526,widget("Welcome, Magistrate.",false),null).equals("Welcome, Magistrate."), "Authored briefing body replaced");

    // Execute the actual NativeSurface tip method, not a copied implementation.
    SurfaceTips143 surface = new SurfaceTips143();
    String[] immutable = InterfaceTips.keys(); immutable[0] = "MUTATED";
    need(!InterfaceTips.keys()[0].equals("MUTATED"), "Callers can change shared tips");
    need(surface.tips.length > 1, "No tip navigation");
    for (String[] language : languages) {
      PortText.select(language[0]);
      for (int i=0;i<surface.tips.length;i++) {
        surface.tipIndex=i; String translated = surface.tipText();
        need(translated != null && !translated.isEmpty(), "Missing tip "+language[0]+"/"+i);
        if (!language[0].equals("en")) need(!translated.equals(surface.tips[i]), "Untranslated tip "+language[0]+"/"+i);
        need(PortText.text(translated).equals(translated), "Tip translated twice "+language[0]+"/"+i);
      }
    }
    surface.tipIndex=0; PortText.select("es"); String spanish=surface.tipText();
    need(spanish.startsWith("Usa «Consejo siguiente»"), "Spanish tip navigation text missing");
    PortText.select("en"); need(surface.tipText().startsWith("Use Next Tip"), "Spanish tip cached after selecting English");
    PortText.select("ru"); need(surface.tipText().startsWith("Нажмите"), "English tip cached after selecting Russian");
    PortText.select("es"); need(surface.tipText().equals(spanish), "Spanish tip changed after a language cycle");
    surface.previous(); need(surface.tipIndex==surface.tips.length-1, "Previous tip does not wrap");
    surface.next(); need(surface.tipIndex==0, "Next tip does not wrap");
    surface.tipIndex=Integer.MIN_VALUE; need(!surface.tipText().isEmpty(), "Tip index overflow failed");
    System.out.println("PASS "+checks+" checks: imported briefing actions for all3 races and9 UI languages; stock dialog buttons; authored content; real tip method; language switching and tip navigation");
  }
}
