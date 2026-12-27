# Sonorine for Android

A generative music player for your phone. It writes its own songs, plays them with real sampled instruments (Studio)
or with a built-in synthesizer (Retro Synth), keeps playing in the background, and can save, share and export songs.
(The package id is still `app.chiptunebox`, so this installs over the older Chiptune Box.)

## Version 4.1: notes that ring and join
Notes used to stop exactly where the score ends, which sounded on-and-off. Now: automatic sustain pedal for piano-type chords (held until the chord changes),
legato on melodies, basses, strings, brass and pads (each note flows into the next), sustained pads and strings overlap their changes, and every General MIDI instrument family has a minimum release
(and attack for bowed strings, brass and pads) so notes fade out instead of being cut. Funk, Reggae, Celtic, Arcade and BPM keep their short stabs on purpose. Retro Synth envelopes were retuned too.

## Version 4: Sonorine
- **Two modes, one composer.** *Studio* has 20 styles played by sampled instruments. *Retro Synth* has 8 of them
  (Arcade, Ambient, Night Drive, Pop, Classical, Deep Drone, BPM, Random) played by oscillators and noise drums.
  Same song code, same notes: switching mode plays the same composition with a different voice.
- **New styles:** Arcade, Ambient, Night Drive, Classical, Deep Drone, BPM (dance/techno), and Random (mixes harmony, rhythm and instruments from the other styles for each song).
  Bossa Nova is gone. The old chip engine is gone.
- **New screen:** carbon fibre, brushed steel, brass and wood; four display looks (red LED, amber CRT, green LCD, grey LCD); the whole app fits on one screen. No volume slider: use the phone's volume buttons.
- **Song codes changed** (version 2: style, mode, 31-bit seed). Codes from older versions no longer work, and saved songs from older versions are cleared.
- Retro Synth needs no SoundFont. If the sound bank is missing, everything plays in Retro Synth.
- Fonts: Cinzel, Doto, VT323, Share Tech Mono, Orbitron (SIL Open Font License, from Google Fonts).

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

## Version 3: premium sampled instruments and a more human performance

**Premium bank.** On top of GeneralUser GS, the build now makes a second bank, `StudioBank.sf2` (about 107 MB), from three free libraries:
a multi-layer concert grand (Salamander Grand Piano V3), an upright bass (Karoryfer Meatbass) and a fingered/jazz electric bass (Karoryfer Growlybass).
Piano and bass are the instruments you hear most, so Jazz, Bossa, Blues, Lo-Fi, Ballad, Folk, Waltz, Pop and Funk use them. Everything else still comes from GeneralUser GS.
The GitHub build downloads the libraries at fixed commits and converts them (`bank/build_bank.py`, needs Python, numpy and ffmpeg, all present on the runner). The bank is not in the zip (too large for GitHub).
If the bank is missing the app falls back to the General MIDI piano and basses, and the same song code still plays the same notes.
Memory: roughly 140 MB while a Studio song plays.

**Performance.** Per-style timing "pocket" (who plays ahead of or behind the beat), phrase-level dynamics, a lift and drum build into each chorus, ghost notes and varied fills per genre,
chord anticipations, melodic scoops, and richer chords and progressions (6/9, m9, 7b9, 13, minor-major 7 and more). Songs made with older code numbers will sound different from v2.

## Credits and licenses
- **Salamander Grand Piano V3**, Alexander Holm, licensed CC BY 3.0 (https://creativecommons.org/licenses/by/3.0/). Converted and trimmed for this app.
- **Splendid Grand Piano** (Akai Steinway), Versilian Studios, public domain. Used for the Bright Grand voice.
- **Karoryfer Meatbass** and **Karoryfer Growlybass**, Karoryfer Samplings, CC0.
- **GeneralUser GS**, S. Christian Collins, free to use in software.
- **TinySoundFont**, Bernhard Schelling, MIT / zlib style license.
