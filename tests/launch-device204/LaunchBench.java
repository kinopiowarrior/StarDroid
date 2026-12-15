package bench;
import android.os.SystemClock;
import com.android.uiautomator.core.Configurator;
import com.android.uiautomator.core.UiObject;
import com.android.uiautomator.core.UiSelector;
import com.android.uiautomator.testrunner.UiAutomatorTestCase;
import java.io.*;

public class LaunchBench extends UiAutomatorTestCase {
  private void command(String... commands) throws Exception {
    Process p = new ProcessBuilder(commands).redirectErrorStream(true).start();
    byte[] buffer = new byte[1024];
    try (InputStream s = p.getInputStream()) { while (s.read(buffer) != -1) {} }
    if(p.waitFor()!=0) throw new IOException("Command failed: "+commands[0]);
  }
  public void testLaunch() throws Exception {
    String pkg = "org.openbw.androidtest";
    command("am","force-stop",pkg);
    Configurator.getInstance().setWaitForIdleTimeout(0).setWaitForSelectorTimeout(0);
    UiObject ready = new UiObject(new UiSelector().description("Tap to continue").packageName(pkg));
    UiObject loading = new UiObject(new UiSelector().description("Loading…").packageName(pkg));
    long start=SystemClock.elapsedRealtime(), firstLoading=-1;
    command("am","start","-n",pkg+"/.MainActivity");
    while (SystemClock.elapsedRealtime()-start<240000) {
      if(ready.exists()) {
        System.out.println("LAUNCH_READY_MS "+(SystemClock.elapsedRealtime()-start)+" LOADING_SEEN_MS "+firstLoading);
        return;
      }
      if(firstLoading<0 && loading.exists()) firstLoading=SystemClock.elapsedRealtime()-start;
      SystemClock.sleep(100);
    }
    throw new AssertionError("Ready caption did not become available");
  }
}
