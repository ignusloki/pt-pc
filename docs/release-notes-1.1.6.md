# P.T. PC Port 1.1.6

This release brings [LoreanXavier’s 1.1.6 update](https://github.com/LoreanXavier/pt-pc/releases/tag/v1.1.6) to Windows, both Mac architectures, iPhone and iPad, and Android.

- **Concept Movie loading** starts work in parallel and shows a spinning icon while the loop loads.
- **Video memory** determines the texture size for the loop. The game uses fewer material slots and releases the loop’s models and textures when you leave. Mobile builds keep their 1024 px ceiling and can use smaller textures when memory is tight.
- **Classroom door** accepts a wider viewing angle after about eight seconds. Walk away and you’ll hear the ball again. After about twelve seconds, looking toward the kneeling figure is enough to continue.

Keep your game archives, saves and settings when updating. Each player supplies their own game files. See the [Concept Movie asset credits and license exceptions](https://github.com/ignusloki/pt-pc/blob/v1.1.6/NOTICE).

## Downloads

- **Windows x64** — Extract the portable ZIP and run `pt.exe`.
- **[Mac](https://github.com/ignusloki/pt-pc/blob/v1.1.6/docs/macos.md)** — Choose `arm64` for Apple silicon or `x64` for Intel. Use the Setup ZIP for installation or the portable ZIP or DMG for the app. Mac builds are ad hoc signed.
- **[iPhone and iPad](https://github.com/ignusloki/pt-pc/blob/v1.1.6/docs/mobile.md)** — The unsigned IPA requires sideloading and device signing.
- **[Android](https://github.com/ignusloki/pt-pc/blob/v1.1.6/docs/android-installation.md)** — Install the signed arm64 APK over the existing beta to keep your data. Leave the existing app installed.

On-device gameplay testing for this mobile release is pending.

[Built on Hallway Engine by LoreanXavier](https://github.com/LoreanXavier/pt-pc).
