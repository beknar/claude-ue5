---
name: sound-by-measurement
description: Choose, convert, import and verify claude-ue5's sounds and music when nobody can hear them, by name and measurement. Covers the library survey, the sound set json, rdc_sound_prep.py's conversion and levelling, the stage's import, and the game's own recordings read by rdc_sound_check.py or a submix recording compared with the set on and off. Use when a list asks for new sounds, music, voices or ambience.
when_to_use: New sound sets (footsteps, splashes, thunder, city noise, menu clicks, barks), music choices, or checking a sound actually plays and is placed.
---

# Sounds chosen by measurement

Nobody here hears a sound or watches a video. A sound is chosen by name and measurement and verified by a recording,
and the report says so.

## The pipeline

1. **Find candidates** in the library `I:\game assets`. It is read only and licensed: never copy it into the
   repository. Search by file names and pack names. Measure the candidates' length, level and spectrum, for example
   a splash's burst against its tail.
2. **Write the set's json** (`SourceArt/<area>/<name>.json`, committed). It names the files only: `from` entries
   (path, optionally start), `level` (RMS dBFS), `volume`, `max_len`, `cut`, `fade`, `loop`, `stereo`. A pack may be
   a .zip of the library's.
3. **Convert:** `python pipeline/blender_numpy/rdc_sound_prep.py <json> <out_dir>` (numpy and imageio_ffmpeg: the
   amv-maker venv). It writes mono 44.1 kHz 16-bit WAVs, trims silence, levels each set, leaves loops whole, and
   writes `index.json`. The out_dir is an ignored `audio_*` folder.
4. **Import** with the area's stage (for example `797`, `932 sounds`, `946 life`, `963 sounds`).
5. **Voices** come from Piper (`E:\tools\piper\venv\Scripts\python.exe`, voices in `E:\tools\piper\voices`), as
   `barks24.py` does. They are converted the same way.

## Verifying

- **The game's self test:** `pipeline\unreal\799_rdc_sound_test.ps1 <dir>` plays a flat sound and the same placed
  sound round her, and records the device's output. `rdc_sound_check.py <dir>` checks that it is there, louder on
  its side, and quieter with distance.
- **In a level test:** record through the submix, with the game's other sounds silent and the set on against off.
  Compare the recording's loudest 30 % of tenth-second windows. A whole recording's level hid a splash as +0.3 dB.
  The loud-window comparison showed +12.5 dB. A before / after window fails for events closer together than the
  window.
- Wait until the recording file can be opened. It is still being written after the stop.
- A game without the focus is silent by default. The tests turn that off for themselves.
- **Music:** report the track by its name and measures (tempo, level, length), never by how it "sounds".
