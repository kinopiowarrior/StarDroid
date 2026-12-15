package org.openbw.androidtest;

import java.io.IOException;
import org.json.JSONArray;
import org.json.JSONObject;

public class RuleManifest204Test {
  static void check(boolean condition, String message) {
    if (!condition) throw new AssertionError(message);
  }
  static void reject(JSONObject setup, JSONObject manifest) throws Exception {
    JSONObject changed=new JSONObject(setup.toString()).put("customRules",manifest);
    try {
      MatchSetup.read(changed,true);
    } catch (IOException expected) {
      return;
    }
    throw new AssertionError("Accepted incompatible custom rules "+manifest);
  }
  static JSONObject manifest(Object api,Object id,Object revision) throws Exception {
    return new JSONObject().put("api",api).put("active",new JSONArray().put(new JSONArray().put(id).put(revision)));
  }
  public static void main(String[] args) throws Exception {
    MatchSetup settings=new MatchSetup(true);
    settings.controllers[1]=1;
    check(!settings.json().has("customRules"),"Vanilla room gained a custom-rule manifest");
    settings.heroMode=true;
    JSONObject packet=settings.json();
    check(MatchSetup.read(new JSONObject(packet.toString()),true).heroMode,"Current manifest lost Hero Mode");
    JSONObject legacy=new JSONObject(packet.toString());legacy.remove("customRules");
    check(MatchSetup.read(legacy,true).heroMode,"A supported pre-hook room lost its rule");
    reject(packet,manifest(2,1,1));
    reject(packet,manifest(1,9,1));
    reject(packet,manifest(1,1,2));
    reject(packet,manifest("1",1,1));
    reject(packet,new JSONObject().put("api",1).put("active",new JSONArray()));
    reject(packet,new JSONObject().put("api",1).put("active",new JSONArray().put(new JSONArray().put(1).put(1)).put(new JSONArray().put(1).put(1))));
    settings.heroMode=false;
    reject(settings.json(),manifest(1,1,1));
    check(MatchSetup.read(settings.json(),true).heroMode==false,"Vanilla room activated a custom rule");
    System.out.println("PASS legacy and current room manifests, disabled rules, unknown schemas/IDs/revisions and duplicate activation");
  }
}
