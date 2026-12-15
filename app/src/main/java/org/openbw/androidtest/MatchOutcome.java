package org.openbw.androidtest;

/** Keep scenario Draw distinct from victory and defeat across all presentation. */
final class MatchOutcome {
  static String label(int outcome){return outcome==4?"Match ended":outcome==1?"Victory":outcome==3?"Draw":"Defeat";}
  static String scoreLabel159(int outcome){return outcome==1?"Victory!":label(outcome);}
  static String message(int outcome){return outcome==4?"The match has ended.":outcome==1?"Congratulations!\nYou are victorious!":outcome==3?"The game ended in a draw.":"You have been defeated.";}
  static String sound(int outcome){return outcome==4?"":outcome==1?"youwin":outcome==3?"":"youlose";}
  static String music(int outcome){return outcome==4?"title":outcome==1?"victory":outcome==3?"title":"defeat";}
}
