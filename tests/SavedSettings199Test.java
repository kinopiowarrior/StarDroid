package org.openbw.androidtest;

import java.io.IOException;
import org.json.JSONObject;

/** Save and lobby metadata share their validated match setup. */
public final class SavedSettings199Test {
  private static final String OLD_ID =
      "test.harvest@1.0.0#d26fa8635e11eba154e29b3f290c26c8dc0ebd23b01f9f915ee5de27467645da";

  private static void require(boolean condition, String message) {
    if (!condition) throw new AssertionError(message);
  }

  public static void main(String[] args) throws Exception {
    for (boolean multiplayer : new boolean[]{false, true}) {
      for (int rules = 0; rules <= MatchSetup.MATCH_OPTIONS_MASK113; rules++) {
        MatchSetup original = new MatchSetup(multiplayer);
        original.matchOptions113 = rules;
        JSONObject old = original.json().put("gameplayPack", OLD_ID);
        MatchSetup restored = MatchSetup.read(old, multiplayer);
        require(restored.matchOptions113 == rules, "Legacy match options changed");
        JSONObject resaved = restored.copy().json();
        require(!resaved.has("gameplayPack"), "Obsolete metadata was written back");
        require(MatchSetup.read(resaved, multiplayer).matchOptions113 == rules, "Resave changed options");
      }
      JSONObject invalid = new MatchSetup(multiplayer).json().put("gameplayPack", OLD_ID)
          .put("matchOptions113", MatchSetup.MATCH_OPTIONS_MASK113 + 1);
      try {
        MatchSetup.read(invalid, multiplayer);
        throw new AssertionError("Invalid match options accepted");
      } catch (IOException expected) {
        require(expected.getMessage().contains("match options"), expected.toString());
      }
      require(new MatchSetup(multiplayer).matchOptions113 == 0, "Stale default rules");
    }
    System.out.println("PASS all 16 match-option masks with legacy metadata in solo and multiplayer, resaves and invalid-rule controls");
  }
}
