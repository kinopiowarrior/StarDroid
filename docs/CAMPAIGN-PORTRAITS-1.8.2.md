# Brood War building-selection portraits

## Original behavior

The recovered StarCraft 1.16.1 `setBuildingSelPortrait` routine reads the unit's effective `units.dat` portrait. With Brood War campaign state, it replaces portrait38 (Overmind) with the portrait of unit152 (Daggoth), and portrait60 (Protoss Advisor) with that of unit78 (Fenix Dragoon). In the stock data those replacements are35 and51. It does not inspect the unit owner, alliances, hero deaths or dialogue. The current imported DAT values remain authoritative rather than hardcoding the replacement graphics.

Primary evidence:

- [GPTP's recovered 1.16.1 selection-portrait routine](https://github.com/BoomerangAide/GPTP/blob/ce321f0fa83174aee741b91f1b2eaec30300773e/GPTP/hooks/interface/status_display/unit_portrait.cpp).
- [Independent 1.17 executable investigation](https://github.com/n0madic/KopruluSector/blob/a595e624de83461cd360b1b91f1de1f8d8c85b3e/docs/research/native-audiovisual.md), “Portrait resolution and campaign state”.

The source routine's variable comments are tentative; its numerical comparisons and DAT lookups are explicit. Both sources agree on those lookups. This update applies the verified Brood War behavior only. It does not expand the change into original StarCraft campaign missions.

## All built-in Brood War maps

The same rule applies to all33 physical maps in StarDroid's campaign catalog, for every owner. This includes maps without a normally selectable building of one race, units created later, rescued buildings and mind-controlled buildings.

| Episode | Catalog mission codes | Physical maps | Generic Zerg portrait | Generic Protoss portrait |
|---|---|---:|---|---|
| IV: Protoss |301–308|8|Daggoth|Fenix Dragoon|
| V: Terran |401–408,415|9|Daggoth|Fenix Dragoon|
| VI: Zerg |501–510,514,524,534,544,554|15|Daggoth|Fenix Dragoon|
| Dark Origin |599|1|Daggoth|Fenix Dragoon|

Terran405/415 are the two versions of Emperor's Fall. Zerg504/514/524/534/544/554 cover the six versions of The Liberation of Korhal. Terran408, To Chain the Beast, and Zerg508, To Slay the Beast, use the same generic Zerg replacement, including the Overmind cocoon's generic portrait. They do not get an invented faction exception.

The owned campaign CHK audit found no portrait field in UNIS/UNIx. These sections hold unit statistics and name overrides, so those maps cannot supply this selection-portrait correction on their own. The engine's campaign presentation rule supplies it.

## Boundaries

- Only ordinary selected-unit portrait resolution changes. Briefing and transmission targets continue through the existing character resolver.
- Only the two generic portrait IDs are substituted. Aldaris59, Zasz34, Daggoth35, Infested Command Center33 and other distinct portraits remain intact.
- Custom and multiplayer sessions have no built-in mission identity and are not changed. Their EUD/DAT overrides remain intact.
- The portrait's imported Classic, Remastered or Carbot asset is chosen by the existing graphics loader.
- No simulation, AI, save schema, multiplayer protocol or replay format changes.

The release validation records distinguish host regression coverage from physical-device testing; no physical Android run is claimed.
