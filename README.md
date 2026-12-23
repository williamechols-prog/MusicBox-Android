# Sonorine

**Endless original music for your Android phone.** Sonorine writes its own songs, plays them with real sampled instruments or a built-in synthesizer, and keeps going in the background with a lock-screen player. Every song has a short code, so the same code makes the same song on any phone.

> The name comes from the *sonorine*, a French "talking postcard" from 1905 that carried a recorded message.

<!-- Add a screenshot here: docs/screenshot.png -->

## What it does

- **20 styles, written fresh every time.** A composer builds full arrangements (intro, verses, choruses, bridge, key change, ending) with chord progressions, melodies, bass lines, drum grooves and fills that suit each genre.
- **Two ways to hear the same song.**
  - **Studio** plays it with sampled instruments: a concert grand piano, upright and electric basses, and a full General MIDI orchestra, through reverb, delay, EQ and a bus compressor.
  - **Retro Synth** plays the *same notes* with oscillators and noise drums, in three voicings: chip, analog and soft.
- **Tracks and presets.** The back and forward keys move between tracks, and each song stays in its genre until you change it. Four preset keys each hold up to six genres and play them in order or at random. Tap a preset to start it, hold it for two seconds to choose its genres.
- **Plays in the background**, with a media notification, lock-screen controls and Bluetooth/headset buttons.
- **Song codes.** Each song is a recipe like `4R00-QQHH` (style, mode, seed). Save it, share it, type it in, and the same song comes back.
- **Export.** Render a song to a WAV file, or save its notes as a standard MIDI file to edit in any music app.
- **Sound stage.** Width, space and tone controls for the stereo picture.
- **A device-style screen.** Carbon fibre, brushed steel, brass and wood, with four selectable display looks (red LED, amber CRT, green LCD, grey LCD). It fits on one screen.

## Styles

| Studio (20) | | | |
|---|---|---|---|
| Jazz Trio | Blues Shuffle | Lo-Fi Beats | Piano Ballad |
| Chamber Strings | Cinematic | Folk | Reggae |
| Synthwave | Celtic | Waltz | Funk |
| Pop | Power Ballad | Ambient | Night Drive |
| Classical | Deep Drone | BPM | Random |

**Retro Synth (8):** Arcade, Ambient, Night Drive, Pop, Classical, Deep Drone, BPM, Random.
*Random* mixes harmony, rhythm and instruments from the other styles, differently for each song.

## Get the app

There is no store listing. You build it yourself with GitHub Actions, and nothing needs installing on a computer:

1. Fork or clone this repository (or push your own copy).
2. Open **Actions → Build Android APK → Run workflow**. It also runs on every push to `main` that touches `android/`.
3. When the run finishes, download the **Sonorine-apk** artifact, unzip it, and copy `app-debug.apk` to your phone.
4. Open it and allow "install unknown apps" when asked.

Tag a commit `v4.1.0` (or any `v*` tag) and the build also publishes the APK as a GitHub Release.

Building in Android Studio instead: open the `android/` folder. You need `GeneralUser-GS.sf2` in `android/app/src/main/assets/`; the optional `StudioBank.sf2` is made by `android/bank/build_bank.py` (see [docs/ENGINE.md](docs/ENGINE.md)). Without the SoundFont the app still runs, in Retro Synth only.

## Requirements

- Android 10 (API 29) or newer, 64-bit or 32-bit ARM.
- About 140 MB of memory while a Studio song plays, and roughly 140 MB of storage for the sound banks.

## How it works

A deterministic composer turns `(style, seed)` into note events. Those notes go to either a SoundFont sampler (TinySoundFont) or the built-in synthesizer, one voice set per instrument role, then through a shared mix chain. The same seed always gives the same notes. The engine is portable C++ with a thin Java layer for the app, service and notification. [docs/ENGINE.md](docs/ENGINE.md) explains the design, the song-code format and the tests.

## Repository layout

```
android/                 the Android project
  app/src/main/cpp/      engine: composer, styles, Retro Synth, TinySoundFont
  app/src/main/java/     screen, service, song codes
  bank/                  builds the premium piano and bass sound bank
  tools/                 PC test programs for the engine
.github/workflows/       the APK build
docs/                    design notes
```

## Credits and licenses

Sonorine is released under the [MIT License](LICENSE). The sounds, fonts and libraries it uses have their own licenses, listed in [NOTICE.md](NOTICE.md). The Salamander piano requires attribution (CC BY 3.0), which the app shows on its main screen.

## Status

Personal project, built and tested on a phone from a terminal. Songs are judged by ear; the engine's behaviour (determinism, levels, no clipping, memory) is covered by the tests in `android/tools/`. Issues and ideas are welcome.
