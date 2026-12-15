package org.openbw.androidtest;
import android.view.KeyEvent;
public final class EudPhysical95Test {
 static int checks;static void need(boolean okay,String why){++checks;if(!okay)throw new AssertionError(why);}
 public static void main(String[] args) {
  for(int i=0;i<26;i++)need(DesktopControls.virtualKey95(KeyEvent.KEYCODE_A+i)=='A'+i,"Letter VK shifted");
  for(int i=0;i<10;i++){need(DesktopControls.virtualKey95(KeyEvent.KEYCODE_0+i)=='0'+i,"Digit VK shifted");need(DesktopControls.virtualKey95(KeyEvent.KEYCODE_NUMPAD_0+i)==96+i,"Numpad VK shifted");}
  for(int i=0;i<12;i++)need(DesktopControls.virtualKey95(KeyEvent.KEYCODE_F1+i)==112+i,"Function VK shifted");
  need(DesktopControls.virtualKey95(KeyEvent.KEYCODE_ALT_LEFT)==18&&DesktopControls.virtualKey95(KeyEvent.KEYCODE_ALT_RIGHT)==18,"Larva Alt VK wrong");
  need(DesktopControls.virtualKey95(KeyEvent.KEYCODE_Z)==90,"Maze Z VK wrong");
  need(DesktopControls.virtualKey95(KeyEvent.KEYCODE_DPAD_LEFT)==37&&DesktopControls.virtualKey95(KeyEvent.KEYCODE_DPAD_DOWN)==40,"Arrow VK wrong");
  need(DesktopControls.virtualKey95(KeyEvent.KEYCODE_BACK)==-1&&DesktopControls.virtualKey95(KeyEvent.KEYCODE_VOLUME_UP)==-1,"Android system key hijacked");
  System.out.println("PASS "+checks+" physical EUD key mapping checks against AndroidSDK35 constants");
 }
}
