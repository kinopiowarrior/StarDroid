package org.openbw.androidtest;

/** Portable app tips use the interface language, independently of game archives. */
final class InterfaceTips {
  private static final String[] KEYS = {
    "Use Next Tip to read more. Open Game Menu, then StarCraft Tips, to return here.",
    "Build workers to gather minerals and Vespene Gas. Keep training units while you explore.",
    "Tap a friendly unit to select it.",
    "Workers move, gather and build.",
    "Tap or drag the minimap to move the camera.",
    "Two fingers always pan, even with zoom off.",
    "Tap a production icon to cancel it.",
    "Back cancels targeting or opens this menu."
  };

  static String[] keys() { return KEYS.clone(); }
  private InterfaceTips() { }
}
