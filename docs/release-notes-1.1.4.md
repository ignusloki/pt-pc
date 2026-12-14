# P.T. PC Port 1.1.4

This release integrates [LoreanXavier’s 1.1.3 update](https://github.com/LoreanXavier/pt-pc/releases/tag/v1.1.3).

- **VHS filter** is available under PC Settings → Extras. It adds colour bleed, picture wobble and tracking noise to the scene while keeping menus and subtitles clear. The effect updates at 30 Hz independently of the game frame rate. It starts off and remembers your choice. On Mac it works with both Original and Enhanced rendering.
- **Hallway loading** now uses textures as they become ready and batches model uploads to reduce pauses near the red hallway clock and between loops.
- **Windows** defers background module checks while speech recognition starts to avoid a stall near the final door.
- **Discord Rich Presence** uses the updated application ID.

Keep your existing game archives and saves when updating. Each player supplies their own game files. See the [Mac](https://github.com/ignusloki/pt-pc/blob/v1.1.4/docs/macos.md), [iPhone and iPad](https://github.com/ignusloki/pt-pc/blob/v1.1.4/docs/mobile.md) and [Android](https://github.com/ignusloki/pt-pc/blob/v1.1.4/docs/android-installation.md) guides. On Windows, extract the portable ZIP and run `pt.exe`.

[Built on Hallway Engine by LoreanXavier](https://github.com/LoreanXavier/pt-pc).
