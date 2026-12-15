# StarDroid 1.9.23

- A paused match turns grayscale only while at least two active human players are connected. Campaigns, skirmishes, replays and a human playing against computers keep their colors. Resuming restores the original image.
- The title's Loading caption is visible for 0.75 seconds, then hidden for 0.75 seconds. Tap to continue stays visible. The menu reuses its launch-time language scan. Battlefield sprite checks run once when first entering gameplay with installed HD data.
- Remastered GPU rendering has an optional bloom setting under Game Menu → Options → Video Options. Enable Enhanced lighting & effects first. Bloom is off by default.
- A StarDroid host can offer four observer places alongside up to eight player slots. Enable Observers in the lobby. Guests choose Join as observer before countdown. A full player roster stays visible as Observers only while the host has a spectator place available. Observers see the whole map, move the camera and follow the synchronized match. Orders, player whispers, saving checkpoints and pausing are reserved for players.
- Multiplayer → Select Connection → Internet opens StarDroid Internet rooms. Network setup accepts a directly reachable host or a shared directory seed. The signed directory can distribute room advertisements across multiple seeds. Internet sessions authenticate the selected host and encrypt chat, maps and game turns. Ordered UDP delivery handles lost or out-of-order packets, including a change of network while the peer is still reachable within the match timeout.
- Internet rooms try direct UDP hole punching. If it fails, they can use a third reachable match participant or a configured external relay. Public seed and relay addresses are operator-supplied. See [Internet room setup](internet-rooms204.md) and [running a relay](internet-relay204.md).
- A versioned C++ rule API supports trusted content, training permissions and recruitment commands. The existing Hero Mode uses it. See [custom rules](custom-rules204.md).

## SC4J checklist

| Item | Implemented in this build |
| --- | --- |
| 99 | Optional Remastered bloom |
| 101 | Android Internet match transport rebinds after a network or address change |
| 102 | Real observer-only participants in StarDroid rooms |
| 106 | Ordered, reliable UDP delivery with fragmentation and retransmission |
| 107 | Persistent Internet identity and authenticated, encrypted game sessions |
| 108 | Signed introductions and UDP hole punching |
| 109 | Relaying through a reachable player in the same match |
| 110 | Configurable operator-run game relay and standalone server |
| 112 | Decentralized discovery with signed room records, expiry and withdrawal |
| 115 | Trusted compiled rule and command hooks |

See the [1.9.22 review](SC4J-91-115.md) for the original checklist. These additions are for StarDroid rooms. Remastered PC LAN still uses its existing game protocol.

## Cold launch history

Version 1.9.15 prepared the main menu before it first showed the title. From 1.9.18 the Loading caption covered that preparation and Tap to continue waited for a menu frame to be drawn. Version 1.9.19 loaded the imported title artwork first. Version 1.9.20 also opened the core and interface archives for the game font and read the imported title music before continuing. The main menu subsequently opens those archives for its own use. These changes explain why Loading now covers a different part of startup. Per-stage durations depend on the phone and the imported data.

## Existing HD imports

Upgrading a working 1.9.22 installation to 1.9.23 does not require another game-data import. The 1.9.14 partial-import test omitted `hd2/effect/water_normal_1.dds.grp`, a texture for animated Remastered water. The base terrain still renders when that optional file is missing. Reimport the complete Remastered installation to recover the water effect if the original import lacks it.
