# StarDroid 1.9.15

Fixed missing triggers in imported Classic UMS replays. When several players shared a force, 1.9.14 could skip triggers belonging to everyone except the force leader. Playback now runs each active player’s triggers.

Fixed how UMS maps count opponents for trigger conditions, including alliances and neutral or rescuable players.

Fixed Cartooned skin imports on partial Remastered installations. A valid skin can now supply a sprite missing from the base installation. Invalid replacements still fail validation.

Existing 1.9.14 recordings and earlier saves keep their previous trigger behavior. New saves use format 30 and Nearby multiplayer uses build 196.
