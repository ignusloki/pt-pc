# P.T. PC Port 1.1.5

This release brings [LoreanXavier’s 1.1.4 update](https://github.com/LoreanXavier/pt-pc/releases/tag/v1.1.4) and [1.1.5 fixes](https://github.com/LoreanXavier/pt-pc/releases/tag/v1.1.5) to Windows, both Mac architectures, iPhone and iPad, and Android.

- **Game+** starts off on a new installation. After finishing the game, you can turn it on in **PC settings → Extras**. The update preserves an existing Game+ preference.
- **Concept Movie loop** is available at the end of New Game+ 3. If you already finished that run, enable Game+ and open **PC settings → Extras → Loop browser** to play it without resetting your save. The extra content makes this download larger. See the [asset credits and exceptions](https://github.com/ignusloki/pt-pc/blob/v1.1.5/NOTICE).
- **Survive the Night** has updated weapons, finishes and shooting mechanics.
- **Loop browser** fits all 19 rows on screen with Game+ enabled. It now respects the Game+ switch and completion requirements. All previews are bundled.
- **Mac and mobile** — Both Mac renderers respect the fixed framing during the new loop. Mobile devices and GPUs reporting a memory budget of 5 GiB or less use smaller textures for this loop to reduce memory pressure.

Keep your game archives, saves and settings when updating. Each player supplies their own game files.

## Downloads

- **Windows x64** — Extract the portable ZIP and run `pt.exe`.
- **[Mac](https://github.com/ignusloki/pt-pc/blob/v1.1.5/docs/macos.md)** — Choose `arm64` for Apple silicon or `x64` for Intel. Use the Setup ZIP for installation or the portable ZIP or DMG for the app. Mac builds are ad hoc signed.
- **[iPhone and iPad](https://github.com/ignusloki/pt-pc/blob/v1.1.5/docs/mobile.md)** — The unsigned IPA requires sideloading and device signing.
- **[Android](https://github.com/ignusloki/pt-pc/blob/v1.1.5/docs/android-installation.md)** — Install the signed arm64 APK over the existing beta to keep your data. Leave the existing app installed.

On-device gameplay testing for this mobile release is pending.

[Built on Hallway Engine by LoreanXavier](https://github.com/LoreanXavier/pt-pc).
