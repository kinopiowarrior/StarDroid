"""Verify retail briefing actions and Boot Camp navigation with the production parser/UI methods."""
import argparse
from pathlib import Path
import os
import subprocess
import tempfile

from run_lobby_ui94 import method

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "app/src/main/java/org/openbw/androidtest"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--java-home", type=Path, required=True)
    parser.add_argument("--json-jar", type=Path, required=True)
    args = parser.parse_args()
    classes = ["NativeCampaign", "NativeMapInfo", "NativeScenarioText", "MapExpansion116", "GameLanguage"]
    sources = [SRC / (c + ".java") for c in classes]
    surface = (SRC / "NativeSurface.java").read_text()
    glue = (SRC / "NativeGlue.java").read_text()
    with tempfile.TemporaryDirectory() as out:
        fixture = Path(out) / "TutorialMenu222.java"
        fixture.write_text("""
package org.openbw.androidtest;
import org.json.JSONObject;
class TutorialMenu222 {
    static class Canvas {}
    static class Glue {
        int backgrounds;
        void drawTutorialButton(Canvas c){backgrounds++;}
    }
    Object nearby; boolean replayGame,multiplayerGame,available=true;
    int missionCode=50,widget; String campaignProfile="Profile";
    NativeCampaign campaign=retail_briefing222.mission(13,true,7,1000);
    JSONObject currentMission=new JSONObject(),next=new JSONObject(),loaded;
    String loadedOwner,notice; boolean continuation;
    Runnable click;
    Glue glue=new Glue();
    JSONObject nextCampaignMission152(){return next;}
    boolean installed(JSONObject m){return available;}
    void navigate(Runnable r){r.run();}
    void loadMission152(JSONObject m,String owner,boolean continuing){loaded=m;loadedOwner=owner;continuation=continuing;}
    void message(String text){notice=text;}
    void button(Canvas c,String t,int x,int y,int w,int h,Runnable r,boolean enabled){click=r;}
    void glueButton(Canvas c,int id,String label,Runnable r){widget=id;click=r;}
""" + "\n".join(method(surface, n) for n in ("canSkipTutorial", "drawTutorialSkip", "skipTutorial")) + """
    static void check(boolean ok){if(!ok)throw new AssertionError("Incorrect Skip Tutorial routing");}
    public static void main(String[] args) {
        TutorialMenu222 ui=new TutorialMenu222();Canvas canvas=new Canvas();
        ui.campaign.replay();ui.campaign.tick(0);ui.drawTutorialSkip(canvas);check(ui.click==null);
        ui.campaign.tick(1000);ui.replayGame=true;ui.drawTutorialSkip(canvas);check(ui.click==null);
        ui.replayGame=false;ui.multiplayerGame=true;ui.drawTutorialSkip(canvas);check(ui.click==null);
        ui.multiplayerGame=false;ui.nearby=new Object();ui.drawTutorialSkip(canvas);check(ui.click==null);
        ui.nearby=null;ui.missionCode=0;ui.drawTutorialSkip(canvas);check(ui.click==null);
        ui.missionCode=50;ui.drawTutorialSkip(canvas);check(ui.widget==19 && ui.glue.backgrounds==1 && ui.click!=null);
        ui.available=false;ui.click.run();check(ui.loaded==null && ui.notice!=null);
        ui.available=true;ui.click.run();check(ui.loaded==ui.next && ui.continuation && "Profile".equals(ui.loadedOwner));
        ui.glue=null;ui.click=null;ui.drawTutorialSkip(canvas);check(ui.click!=null);
        System.out.println("PASS 9 Boot Camp navigation checks");
    }
}
""")
        assert "drawTutorialSkip(c)" in surface
        assert "65523" in method(glue, "drawTutorialButton")
        compiler = args.java_home / "bin/javac"
        test = ROOT / "tests"
        subprocess.run([compiler, "--release", "8", "-encoding", "UTF-8", "-cp", args.json_jar, "-d", out,
                        *sources, test / "PausedTransmission219Test.java", test / "retail_briefing222.java", fixture],
                       check=True)
        for name in ("retail_briefing222", "TutorialMenu222", "PausedTransmission219Test"):
            subprocess.run([args.java_home / "bin/java", "-cp", out + os.pathsep + str(args.json_jar),
                            "org.openbw.androidtest." + name], check=True)


if __name__ == "__main__":
    main()
