package org.openbw.androidtest;

/** Turn EUD multiplayer menu transitions into ordered game commands.
 * Background suspension remains a separate transport/lifecycle operation. */
final class EudPause104 {
  private boolean menuOpen;
  int update(boolean enabled,boolean open) {
    if(!enabled){menuOpen=false;return 0;}
    if(menuOpen==open)return 0;
    menuOpen=open;return open?16:17;
  }
}
