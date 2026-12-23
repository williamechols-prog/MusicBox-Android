# Chiptune Box for Android

The generative chiptune engine from the desk box, as a phone app. 15 styles, background playback with a
lock-screen/notification player, save / share / export songs.

## Build the APK (GitHub Actions, nothing to install)
1. Unzip this into the root of your repo (you get `android/` and `.github/workflows/android-apk.yml`).
2. Commit and push.
3. GitHub -> Actions -> "Build Android APK" -> Run workflow (it also runs on every push).
4. When it finishes, open the run, download the artifact **ChiptuneBox-apk**, unzip, copy `app-debug.apk` to the phone.
5. Open it on the phone and allow "install unknown apps" when asked.

If you have Android Studio instead: open the `android/` folder; it will fetch Gradle itself.

## Using it
- Play/Pause, New song, previous/next style, Auto (changes style on its own) or Locked.
- Every song has a code like `4R00-QQHH` (style + seed). The same code makes the same song on any phone.
- Save keeps the song in My songs (tap plays, long-press deletes). Share sends the code and a
  `chiptunebox://song/...` link. Enter a code pastes one in. Make WAV renders 1/2/3/5 minutes to Music/ChiptuneBox.

## Status
The C++ engine is tested on a computer (determinism, no clipping, export matches live). The Java/Gradle/CMake
layer was written without being able to compile it, so the first CI run may need a small fix; send me the log.

## Version 2: Studio styles (real instruments)

The app now has two sound families:

- **Studio** (14 styles): a new composer writes full arrangements (intro, verse, chorus, bridge, outro, key change) and plays them with real sampled instruments from the GeneralUser GS sound bank (piano, strings, bass, drums, guitar, brass and more), through reverb, delay, EQ and a bus compressor.
- **Chip** (15 styles): the original retro synth styles, unchanged.

The sound bank is about 32 MB and is not in the zip. The GitHub Actions build downloads it and checks its checksum. If you build in Android Studio instead, download `GeneralUser-GS.sf2` from https://github.com/mrbumpy409/GeneralUser-GS and put it in `android/app/src/main/assets/`. Without it the app still runs and only the Chip styles work.

**Make MIDI** (Studio songs only) saves the song's notes as a MIDI file in Music/ChiptuneBox, so you can open it in any music app and change the instruments.

**Status.** The C++ engine was tested on a PC (same code gives the same song, memory and undefined-behavior checks, no clipping, switching between families). The Java, Gradle and CMake layer has not been compiled yet, so the first Actions run may need a fix. How the Studio songs sound has only been checked with numbers, so tune it by ear.

**Sound stage** (button under the song tools): Width (0 = mono, 100 = normal, up to 200 = wide), Space (room and echo) and Tone (darker or brighter). Width works on every style; Space and Tone are for the Studio styles. The settings are saved and are also used by Make WAV.
