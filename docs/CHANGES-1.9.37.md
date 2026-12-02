# StarDroid 1.9.37

Build 218 fixes two causes of unit dialogue playing in the wrong language. [Issue #24](https://github.com/kinopiowarrior/StarDroid/issues/24)

- New conversions track the source language of stock unit recordings separately from the game text. A conversion with English text and German Marine recordings previously counted those recordings as English.
- When an identified recording in the selected language is already in the installed game archives, a later graphics import in another language can no longer override it. A recording explicitly imported for the selected language still takes priority. This covers 768 stock unit dialogue paths on new conversions.
- Older conversions use the recordings StarDroid can identify. If speech still sounds wrong after updating, open **App Options → Campaign and voices** and reselect the language. If **Unit voices** is listed as missing, import game data containing recordings in that language. **Use available data** lets you continue with the installed fallback voices.

Tests compared decoded Marine and Zealot recordings from the playback engine and checked that custom maps could still play their own audio. The language tests covered all 169 combinations of text and voice settings.

Install the APK over your existing app to keep your imported data and saves. The signed APK, matching developer source ZIP and SHA-256 checksums are on the [release page](https://github.com/kinopiowarrior/StarDroid/releases/tag/v1.9.37).
