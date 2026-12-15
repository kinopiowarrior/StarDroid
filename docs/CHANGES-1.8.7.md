# StarDroid 1.8.7

- Consolidate game-data import into one button. Choose an installation folder or files/archives; ZIP and RAR contents are detected automatically. Split RAR imports still accept all parts together.
- Separate **App and game text** from **Campaign and voices**. Keep downloaded language files from Remastered installations, detect actual available content, and fall back to English or another installed language when needed. Russian UTF-8 text and additional imported languages retain their correct locale.
- Keep campaign gameplay data intact while applying compatible localized text and audio. Map-authored resources and EUD overrides retain priority.
- Add **Controls → Selection settings → Lower selection button**. The cursor and its touch area move together, with space kept clear of the minimap and command card. The option works in Classic and Remastered, on either screen edge.
- Put explanatory text below its controls and improve spacing within existing settings panels, including EUD and match options.

Install over the existing app without clearing data. To recover languages omitted by an older importer, reimport your complete StarCraft installation with the desired language packs already downloaded. StarDroid cannot supply language files absent from that installation. An incompatible localized campaign file falls back to the existing campaign.

App language changes are applied from the main menu. Existing saves, replays and multiplayer formats remain unchanged. Earlier fixes are retained. Automated host checks do not replace physical Android testing; this build was not tested on a phone.
