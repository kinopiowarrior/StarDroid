# Built-in UMS feature laboratories

Choose either **StarDroid** lab in Custom Game and select **Use Map Settings**.
Both are single-player sandboxes without a victory or defeat condition. Leave
through the normal game menu when finished. The scenarios contain only original
map data, are CC0-1.0, and require your imported game files.

## Names / Text / Carrier Lab

- Select the Carrier. Its name is **Interceptor Test Carrier**. Four Interceptors
  are supplied and attack a durable Command Center automatically. The **Attack**
  button should remain highlighted throughout fighter combat.
- Select the Marine. Its custom name is **Café Test Marine**, including the accent.
- After the opening instructions, **REFRESH A** and **REFRESH B** alternate. Each
  message begins with blank lines to clear the previous display. Older text
  should disappear while the latest three lines remain visible.

The target has 30,000 HP and is periodically healed. It remains vulnerable so
normal attack acquisition and Interceptor damage are exercised.

## Lights / Stacking Lab

1. Select the **Stacking Probe** during the first ten seconds of light. You can
   also assign it to a control group.
2. Watch where the center Pylon stands. When **LIGHTS OFF** appears, keep the
   Probe selected or recall its control group.
3. Choose **Build → Pylon** and place it over that center Pylon. This lab gives
   ample resources and makes Pylon construction quick.
4. The lights return automatically after ten seconds, revealing the stack.
   A further overlapping placement should be blocked while the area is lit.

The ten-second ON/OFF cycle repeats. The scripts modify self shared vision;
they do not use a cheat or a special building-placement command.

## Reproducing the maps

`python3 tests/create_ums_fixtures90.py --update-manifest` regenerates the exact
archives and hashes. `tests/native_ums_labs90.cpp` opens those bundled files and
checks real Interceptor damage, attack-card feedback, both refresh phases,
timed vision changes, ordinary Probe construction over the existing Pylon,
control-group recall and save/load.
