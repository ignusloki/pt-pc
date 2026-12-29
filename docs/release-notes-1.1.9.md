# P.T. PC Port 1.1.9

This release brings [LoreanXavier’s performance improvements](https://github.com/LoreanXavier/pt-pc/releases/tag/v1.1.8) to **Concept Movie (TGS 2014)**.

## What changed

- The loop now respects your ray tracing setting. It previously forced full ray tracing on supported hardware.
- Smoke, haze and lamp mist render at half resolution and use scene depth to preserve edges. Both Original and Enhanced graphics on Mac use the new rendering path.
- Low shadow quality reduces the cost of shadows, especially during the centipede swarm.
- Integrated GPUs and the Reduced texture setting now limit textures in this loop to 1024 pixels. The stricter mobile memory limits still apply.

## Updating

Keep your game files, saves and settings. Each player supplies their own game archives. See the [asset credits and license exceptions](https://github.com/ignusloki/pt-pc/blob/v1.1.9/NOTICE).

- **Windows x64** — Extract the portable ZIP and run `pt.exe`.
- **[Mac](https://github.com/ignusloki/pt-pc/blob/v1.1.9/docs/macos.md)** — Choose `arm64` for Apple silicon or `x64` for Intel. Use the Setup ZIP for installation or the portable ZIP or DMG for the app. Mac builds are ad hoc signed.
- **[iPhone and iPad](https://github.com/ignusloki/pt-pc/blob/v1.1.9/docs/mobile.md)** — The unsigned IPA requires sideloading and device signing.
- **[Android](https://github.com/ignusloki/pt-pc/blob/v1.1.9/docs/android-installation.md)** — Install the signed arm64 APK over the existing beta to keep your data. Leave the existing app installed.

[Built on Hallway Engine by LoreanXavier](https://github.com/LoreanXavier/pt-pc).
