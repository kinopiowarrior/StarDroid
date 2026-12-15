# StarDroid 1.9.25

- Credits → Copy includes a startup breakdown. It shows elapsed time for each milestone and individual timings for the title, audio, language, archives, menu and first frame. Repeated operations show their total and longest duration. Nested timings can overlap.
- The report identifies the selected graphics and language paths, optional assets and cache hits. It records the work performed on that launch so a Classic-only install can be compared with one using HD graphics.
- Menu startup skips the effects palette when the main menu layout has no glass panels. The cinematic video catalog waits until the game lists or plays a movie.
- Language detection checks each non-ASCII text sample for UTF-8 once before testing legacy encodings.
- The language check stops reading lower-priority archive voice indexes once it finds all required voice markers. It still checks each archive for text. Diagnostics separates reading the indexes, decrypting them and searching for speech.
