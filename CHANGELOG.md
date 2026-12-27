# Changelog

## 4.7.0
- **Nine new Studio styles** in the slots of Blues, Lo-Fi Beats, Country, Reggae, Vibes, BPM, Jazz Quartet, Brass and Gospel (all removed): *Piano Classical*, *Piano Nocturne*, *Piano Cinema*, *Piano Easy*, *Jazz Piano*, *Jazz Vibes*, a new *BPM* (124 to 132) and two more of its kind, *BPM Trance* (136 to 142) and *BPM Deep* (110 to 118). Retro Synth is unchanged.
- **Grouped keys.** The Studio grid has one family per row: pianos, jazz and keys, grooves, night and air, concert and other.
- **Better pianos.** Two new piano voices join the Salamander grand: a brighter *Bright Grand* (Splendid Grand Piano, public domain) and a *Felt Piano* (Salamander, softened). The new piano styles pick between them. The bank grows to about 150 MB.
- **More variety in every Studio style.** Songs now vary their form (hook first, an extra solo, one verse fewer), the way they begin (full intro, tune first, groove first, cold open, a lone soloist, no intro), and some sections hand the melody to a second instrument. Long songs alternate verse and chorus. Hymn keeps its fixed form.
- Old song codes, saved songs and presets are cleared, since style numbers changed meaning.

## 4.6.1
- **Gospel is slower** (about 86 to 110 BPM) and leans harder into the southern gospel piano: rolling arpeggios, broken-chord rolls and syncopated block chords, picked at random per section.

## 4.6.0
- **Four new Studio styles.** *Jazz Quartet* (piano, upright bass and brushes with a sax, muted trumpet, vibes or guitar out front), *Brass* (a brass quartet: two trumpets, horn and trombone chords, tuba), *Hymn* (one congregational tune sung through in verses by organ, piano and choir, a lifted last verse and a plagal Amen) and *Gospel* (a southern gospel quartet: a driving piano, upright bass, organ, voices in harmony and a handclap backbeat).
- **Renamed:** Jazz Trio is now *Jazz* (a variety of instruments, leaning to piano), Blues Shuffle is *Blues*, Folk is *Country*, Pop is *Vibes* (also in Retro Synth).
- **New key layout:** Jazz Quartet and Brass take the old Blues Shuffle and Lo-Fi positions, Blues takes Chamber Strings' spot, Hymn and Gospel replace Celtic and Waltz, and Lo-Fi Beats moves to the last key. Chamber Strings, Celtic, Waltz and Studio Random are gone (Retro Synth keeps Random). Song codes of removed styles no longer work.
- Hymn and Gospel always have a wordless choir. The default presets were updated for the new styles.

## 4.5.0
- **Wordless voice.** In some songs of Power Ballad, Cinematic, Chamber Strings and Celtic, a choir or "ooh" voice joins in. It sings along with the melody in the choruses and bridge, doubles the strings as a choir, or both. It turns up randomly, so many songs have none.
- **Power Ballad lead is now a solo violin** (with a viola or second violin harmony, warmer strings and softer rhythm guitar) instead of the overdriven guitar, which sounded too electronic. The scoops and growing vibrato are kept.
- **Folk leans 80s country:** faster (100 to 128 BPM), a driving kick and snare, a ghost-note snare fill, more country progressions, and the fiddle or violin leads more often.

## 4.4.0
- **New Studio style: Power Ballad**, in the slot Arcade used to hold. Arcade is now Retro Synth only; Power Ballad has no Retro version.
  An 80s rock ballad: a slow half-time beat with a big snare, a clean guitar picking the chords under the verses, piano, a fingered bass, strings, an overdriven lead guitar that scoops up into long sustained notes and adds vibrato as it is held, a harmony guitar, and distorted power chords that come in for the choruses. The bridge is at full energy.
- **Two new voices in the engine** (clean picking guitar and power-chord guitar), so a style can use eight instruments instead of six. Other styles are unchanged.
- **Updates now install over the old app.** Every build is signed with the same key, so you no longer have to uninstall first. (One last uninstall is needed to switch from the old random key to the fixed one.)
- Presets and saved songs that pointed at Studio Arcade are cleaned up automatically; the default electronic preset uses Arcade in Retro Synth.

## 4.3.0
- Back and forward are now **tracks**. Back returns to the previous song (or the start of this one), forward plays the next. A song stays in its genre; the genre keys choose the genre.
- New song, Auto and Lock keys removed.
- **Presets:** four keys, each with up to six genres (Studio or Retro Synth), played in order or at random. Tap to start, tap again to stop, hold two seconds to choose the genres and the order mode. They also decide what plays when a song ends.
- The notification and lock screen get previous and next track.
- The display-look keys are centered and the "Display" label is gone.
- Fuller sound overall (more low end). Funk gains an organ bed, earlier horn stabs and a punchier bass. Folk gains a soft accordion pad and longer bass and fiddle notes, so it flows.

## 4.2.0
- Folk, Reggae and Funk rebuilt to sound like their genres.
- **Folk:** five-string open-position guitar with boom-chick, campfire strum and fingerpicked patterns; short plucked upright bass on one and three; fiddle or harmonica lead; banjo rolls in the choruses; a quieter kit (kick, shaker, rim, tambourine). The string pad is gone.
- **Reggae:** one-drop kick and rim on beat three, a rockers groove in the choruses, a short offbeat guitar skank (it was a long organ chord), an organ bubble, a deep round bass with space, melodica-style lead, a lazy pocket and dub echo.
- **Funk:** muted-guitar and clavinet chops with scratches between the hits, a choppy bass with ghost notes and octave pops, horn stabs that answer the melody, staccato riffs that repeat notes, tighter drums.
- New engine pieces: short stab chords, boom-chick guitar, horn and banjo layers, bass note gate and ghost notes, per-style voicing.

## 4.1.0
- Notes now ring and join: automatic sustain pedal for piano-type chords, legato on melodies, basses, strings, brass and pads, overlapping sustained chords.
- Minimum release (and attack, for bowed strings, brass and pads) for every General MIDI instrument family, so notes fade out instead of being cut.
- Retro Synth envelopes retuned.
- Funk, Reggae, Celtic, Arcade and BPM keep short staccato chords on purpose.

## 4.0.0 — Sonorine
- Renamed from Chiptune Box to Sonorine. The package id stays `app.chiptunebox`, so it installs over the old app.
- Two modes from one composer: **Studio** (20 styles, sampled instruments) and **Retro Synth** (8 styles, built-in synthesizer). Same song code, same notes.
- New styles: Arcade, Ambient, Night Drive, Classical, Deep Drone, BPM, Random. Bossa Nova removed. The old chip engine removed.
- New screen: carbon fibre, brushed steel, brass and wood, four display looks, everything on one screen, LED progress bar. Volume slider removed.
- Song codes are now version 2 (style, mode, 31-bit seed). Older codes and saved songs no longer work.
- Build workflow installs FFmpeg and can publish a GitHub Release from a version tag.

## 3.0.0
- Premium sampled bank: Salamander Grand Piano V3, Karoryfer upright and electric basses.
- More human performance: per-style timing, dynamics, chorus builds, ghost notes, fills, chord anticipations, melodic scoops, richer chords.

## 2.1.0
- Instant key highlight, sound stage dialog (width, space, tone).

## 2.0.0
- Studio styles: a note composer with real sampled instruments (GeneralUser GS) and a mastering chain. MIDI export.

## 1.0.0
- Chiptune Box for Android: 15 chip-synth styles, background player, save, share and WAV export.
