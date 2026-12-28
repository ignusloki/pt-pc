# P.T. PC Port 1.1.8

This release merges [LoreanXavier’s 1.1.7 update](https://github.com/LoreanXavier/pt-pc/releases/tag/v1.1.7) with [our 1.1.7 mobile and Survival fixes](https://github.com/ignusloki/pt-pc/releases/tag/v1.1.7).

## What changed on Windows

- Fixed a DirectX 12 crash when starting **Concept Movie (TGS 2014)**, even with ray tracing turned off.
- Fixed a second crash when restarting the loop in the same session. The renderer now clears references to the previous run’s animation buffers before freeing them.
- Improved `pt.log` reporting when the graphics device stops responding at the start of a frame.

If you switched to Vulkan to avoid these crashes, you can try DirectX 12 again. Mac, iOS and Android builds keep the previous release’s fixes, including lower memory use on iOS and the AIM and FIRE controls for Survive the Night on iPhone and iPad.

## Updating

Keep your game files, saves and settings. Each player supplies their own game archives. See the [asset credits and license exceptions](https://github.com/ignusloki/pt-pc/blob/v1.1.8/NOTICE).

- **Windows x64** — Extract the portable ZIP and run `pt.exe`.
- **[Mac](https://github.com/ignusloki/pt-pc/blob/v1.1.8/docs/macos.md)** — Choose `arm64` for Apple silicon or `x64` for Intel. Use the Setup ZIP for installation or the portable ZIP or DMG for the app. Mac builds are ad hoc signed.
- **[iPhone and iPad](https://github.com/ignusloki/pt-pc/blob/v1.1.8/docs/mobile.md)** — The unsigned IPA requires sideloading and device signing.
- **[Android](https://github.com/ignusloki/pt-pc/blob/v1.1.8/docs/android-installation.md)** — Install the signed arm64 APK over the existing beta to keep your data. Leave the existing app installed.

[Built on Hallway Engine by LoreanXavier](https://github.com/LoreanXavier/pt-pc).
