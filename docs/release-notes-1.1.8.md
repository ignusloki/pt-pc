# P.T. PC Port 1.1.8

This release brings [LoreanXavier’s DirectX 12 fixes](https://github.com/LoreanXavier/pt-pc/releases/tag/v1.1.7) to Windows and improves **Survive the Night** on iPhone and iPad.

## What changed on iPhone and iPad

- Fixed missed **RELOAD** taps on all five guns, including taps immediately after firing or during a shove. The larger button shows when a reload is queued, in progress or unavailable.
- Added **HOUSE** beside **RETRY** and **HUB** after defeat. During a wave, open **II** or **PC**, tap **HOUSE** and confirm with **X**. The street pause menu now labels **QUIT** separately.
- Fixed missed quick taps on menu buttons and reduced memory use on devices with up to 4 GB of RAM to help prevent crashes when returning to the house.

## What changed on Windows

- Fixed a DirectX 12 crash when starting **Concept Movie (TGS 2014)**, even with ray tracing turned off.
- Fixed a second crash when restarting the loop in the same session. The renderer now clears references to the previous run’s animation buffers before freeing them.
- Improved `pt.log` reporting when the graphics device stops responding at the start of a frame.

If you switched to Vulkan to avoid these crashes, you can try DirectX 12 again.

## Updating

Keep your game files, saves and settings. Each player supplies their own game archives. See the [asset credits and license exceptions](https://github.com/ignusloki/pt-pc/blob/v1.1.8/NOTICE).

- **Windows x64** — Extract the portable ZIP and run `pt.exe`.
- **[Mac](https://github.com/ignusloki/pt-pc/blob/v1.1.8/docs/macos.md)** — Choose `arm64` for Apple silicon or `x64` for Intel. Use the Setup ZIP for installation or the portable ZIP or DMG for the app. Mac builds are ad hoc signed.
- **[iPhone and iPad](https://github.com/ignusloki/pt-pc/blob/v1.1.8/docs/mobile.md)** — The unsigned IPA requires sideloading and device signing.
- **[Android](https://github.com/ignusloki/pt-pc/blob/v1.1.8/docs/android-installation.md)** — Install the signed arm64 APK over the existing beta to keep your data. Leave the existing app installed.

[Built on Hallway Engine by LoreanXavier](https://github.com/LoreanXavier/pt-pc).
