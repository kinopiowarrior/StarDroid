package org.openbw.androidtest;

/** Authored HD console coordinates, expressed in the console's 2x texture grid. */
final class PortraitLayout134 {
  // Registered against each console_right DDS. The separate conover texture is
  // 128 square; it is not the Classic 60x56 portrait stretched to a new skin.
  private static final int[] RIM_LEFT = {828, 809, 818};
  static final int RIM_TOP = 824, RIM_SIZE = 128;
  static final int VIDEO_WIDTH = 112, VIDEO_HEIGHT = 120;

  static int rimLeft(int race) { return RIM_LEFT[race]; }
  static int videoLeft(int race) { return rimLeft(race) + 8; }
  static int videoTop() { return RIM_TOP + 4; }

  // Retail Cartooned conover is registered at (472,196) inside its right
  // console piece. The 112-square video lies inside the rounded alpha opening.
  static int rimLeft(int race, boolean cartoon) { return cartoon ? 824 : rimLeft(race); }
  static int videoLeft(int race, boolean cartoon) { return cartoon ? 840 : videoLeft(race); }
  static int videoTop(boolean cartoon) { return cartoon ? 832 : videoTop(); }
  static int videoHeight(boolean cartoon) { return cartoon ? 112 : VIDEO_HEIGHT; }

  private PortraitLayout134() {}
}
