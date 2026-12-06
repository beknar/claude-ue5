"""The list of 2026-12-05 (docs/improvements24.txt, "People stop in pairs to talk, with the existing role lines spoken aloud as overheard
barks"; the plan docs/improvements24_plan.md, PR 11): the squares' overheard lines voiced.

The lines (kind, city, voice, text):
  * talk: the existing role lines (SourceArt/brokenspire/role_lines_*.json, SourceArt/heaven/role_lines.json) a city's crowd would say:
    every medieval town's Townsfolk (city ""), Vel Morrath's Pilgrim and Monk, Graymourne's Sailor, Dockhand and Fisher, Ashenreach's Worker,
    Heaven's own Townsfolk and Worker; the shorter ones (110 characters or less) in their files' order; Kethrys Spire has no role of its own:
    ten lines written here;
  * mutter: what one she ran into says (medieval and Heaven's, each in a man's and a woman's voice);
  * child: what a child after her shouts (medieval and Heaven's).
A talk line's voice: "my husband" a woman's, "my wife" a man's, else by its place in its pool (half and half; seven in ten men among
sailors, dockhands, workers and monks).
The voices (no voice is downloaded: the plan's review): a man's from Piper's en_US-ryan-high (one speaker; its length scale and a pitch shift
varied) and the Windows voice David; a woman's from the Windows voice Zira (rate and pitch varied); a child's from Zira slowed and raised (x1.2 to
x1.28). A pitch shift here is a resampling (the line a little quicker as it rises).

Writes claude_ue5/SourceArt/list24/audio_barks_raw/b24_<nnn>_<kind>.wav (ignored: made, not licensed, but media) and
claude_ue5/SourceArt/list24/barks24.json: the lines, the bodies' voices by a part of their mesh's path ("genders": the vendors23.json
looks' and the packs' names; a body without one takes a voice by a hash of its mesh in the game) and the sound sets for rdc_sound_prep.py
(one set a line, "Town.Bark24.<n>", and Town.Mutter24 of every mutter).

Usage (Piper's own venv: piper and numpy):
  E:\\tools\\piper\\venv\\Scripts\\python.exe pipeline\\blender_numpy\\barks24.py [--voices E:\\tools\\piper\\voices] [--json-only]
then, from claude_ue5 (a Python with numpy and imageio_ffmpeg):
  python ..\\pipeline\\blender_numpy\\rdc_sound_prep.py SourceArt/list24/barks24.json SourceArt/list24/audio_barks
then the editor: pipeline/unreal/963_squares24.py barks
"""
import sys, os, json, wave, subprocess, tempfile, zlib
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
SA = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt"))
OUT_DIR = os.path.join(SA, "list24", "audio_barks_raw")
OUT_JSON = os.path.join(SA, "list24", "barks24.json")
VOICES = sys.argv[sys.argv.index("--voices") + 1] if "--voices" in sys.argv else r"E:\tools\piper\voices"
JSON_ONLY = "--json-only" in sys.argv
MAXLEN = 110

# (city, role, role file's town, how many)
POOLS = [("", "Townsfolk", "", 24),
         ("Vel Morrath", "Pilgrim", "", 10), ("Vel Morrath", "Monk", "", 8),
         ("Graymourne", "Sailor", "", 8), ("Graymourne", "Dockhand", "", 6), ("Graymourne", "Fisher", "", 6),
         ("Ashenreach", "Worker", "", 12),
         ("Heaven", "Townsfolk", "Heaven", 20), ("Heaven", "Worker", "Heaven", 8)]
MOSTLY_MEN = {"Sailor", "Dockhand", "Worker", "Monk"}
KETHRYS = [
    "The tower hummed all night again. Nobody on our street slept a wink.",
    "My apprentice turned the cat blue. The cat seems pleased about it.",
    "Don't buy charms from the stalls by the gate. Half of them are painted pebbles.",
    "The archmage hasn't been seen in a month. They say the black tower eats its own.",
    "Mind the rune circles. Step in the wrong one and you'll smell colours for a week.",
    "Ink prices doubled since the library sealed its lower stacks.",
    "Twelve years of study to light a candle with a word. My son does it with a flint.",
    "Something walks the tower's stairs at night. The wards only keep it inside.",
    "Crystal dust in the bread again. The bakers swear it's good for focus.",
    "If you're going up the spire, leave me your boots. You won't need them after.",
]
MUTTERS = {"": ["Oi! Watch where you're going!", "Mind yourself, will you?", "Clumsy oaf.", "Hey! I was standing here!",
                "Look where you're running!", "Ow! My foot!", "Some folk have no manners.", "Easy there, you'll knock someone flat.",
                "Gods above, slow down!", "Running about like the castle's on fire."],
           "Heaven": ["Hey! Watch it!", "Excuse you!", "Look where you're going!", "Ow! What's the rush?", "Unbelievable.",
                      "Do you mind?", "Slow down, it's a plaza, not a track.", "Some people, honestly."]}
CHILD = {"": ["Tag! You're it!", "Can't catch me!", "Are you a real knight? Show us your sword!", "Wait for me!", "Race you to the well!",
              "Mama says I'm not to bother strangers!", "Got you! Ha!", "Do a trick, stranger!"],
         "Heaven": ["Tag! You're it!", "Can't catch me!", "Is that a real sword? Cool!", "Wait up!", "Race you to the kiosk!",
                    "Mom says don't talk to strangers!"]}
# (a body's voice by a part of its mesh's path: vendors23.json's judged-by-thumbnail looks (unverified there), the packs by their names;
# the first part that matches wins)
GENDERS = [["NPC_Kids_Pack", "child"], ["_Kid_", "child"],
           ["NPC_Distopia_Full_01", "female"], ["NPC_Distopia_Full_02", "female"], ["NPC_Distopia_Full_03", "female"], ["NPC_Distopia_Full_08", "female"],
           ["NPC_Distopia_Full_04", "male"], ["NPC_Distopia_Full_05", "male"], ["NPC_Distopia_Full_06", "male"], ["NPC_Distopia_Full_07", "male"],
           ["NPC_Old_gangster", "male"], ["NPC_Sailor_custom", "male"]]
# (voice, its setting, pitch): piper's length scale; SAPI's rate (-10..10)
MALE = [("piper", 1.0, 1.0), ("piper", 0.95, 0.93), ("sapi:David", 0, 1.0), ("piper", 1.05, 1.06), ("sapi:David", 1, 0.94), ("piper", 0.9, 0.97)]
FEMALE = [("sapi:Zira", 0, 1.0), ("sapi:Zira", -1, 0.95), ("sapi:Zira", 1, 1.05), ("sapi:Zira", 0, 1.09)]
# (a child's from Zira only, slower before it is raised: Piper raised x1.35 ran 7 words a second, and it says a short "Tag!" in 0.3 s)
KID = [("sapi:Zira", 0, 1.2), ("sapi:Zira", -1, 1.28), ("sapi:Zira", -2, 1.24)]


def role_lines():
    out = {}
    for f in ("brokenspire/role_lines_a.json", "brokenspire/role_lines_b.json", "brokenspire/role_lines_c.json", "heaven/role_lines.json"):
        for e in json.load(open(os.path.join(SA, f), encoding="utf-8"))["lines"]:
            out[(e["role"], e.get("town", ""))] = e["lines"]
    return out


def lines():
    R = role_lines(); L = []
    def add(kind, city, role, gender, text): L.append({"n": len(L) + 1, "kind": kind, "city": city, "role": role, "gender": gender, "text": text})
    for city, role, town, count in POOLS:
        pool = [t for t in R.get((role, town), []) if len(t) <= MAXLEN][:count]
        for i, t in enumerate(pool):
            low = t.lower()
            if "my husband" in low: g = "female"
            elif "my wife" in low: g = "male"
            elif role in MOSTLY_MEN: g = "male" if i % 10 < 7 else "female"
            else: g = "male" if i % 2 == 0 else "female"
            add("talk", city, role, g, t)
    for i, t in enumerate(KETHRYS): add("talk", "Kethrys Spire", "Townsfolk", "male" if i % 2 == 0 else "female", t)
    for city, ts in MUTTERS.items():
        for t in ts:
            for g in ("male", "female"): add("mutter", city, "", g, t)
    for city, ts in CHILD.items():
        for t in ts: add("child", city, "Child", "child", t)
    # (a voice each: cycled within its kind of voice)
    k = {"male": 0, "female": 0, "child": 0}
    for e in L:
        bank = MALE if e["gender"] == "male" else FEMALE if e["gender"] == "female" else KID
        v = bank[k[e["gender"]] % len(bank)]; k[e["gender"]] += 1
        e["voice"] = {"engine": v[0], "setting": v[1], "pitch": v[2]}
        e["file"] = "b24_%03d_%s.wav" % (e["n"], e["kind"])
    return L


def read_wav(path):
    with wave.open(path, "rb") as w:
        sr, ch, sw, n = w.getframerate(), w.getnchannels(), w.getsampwidth(), w.getnframes()
        raw = w.readframes(n)
    assert sw == 2, "16 bit only: " + path
    x = np.frombuffer(raw, dtype="<i2").astype(np.float64) / 32768.0
    if ch > 1: x = x.reshape(-1, ch).mean(axis=1)
    return x, sr


def write_wav(path, x, sr):
    pcm = np.clip(np.round(x * 32767.0), -32768, 32767).astype("<i2")
    with wave.open(path, "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(sr); w.writeframes(pcm.tobytes())


def pitch(path, p):
    """raised (or lowered) by p by resampling: the line p times quicker"""
    if abs(p - 1.0) < 1e-3: return
    x, sr = read_wav(path)
    t = np.arange(0.0, len(x) - 1, p)
    write_wav(path, np.interp(t, np.arange(len(x)), x), sr)


def run_sapi(jobs):
    """every Windows-voice line in one PowerShell (System.Speech): voice, rate, text, file"""
    if not jobs: return
    tmp = tempfile.mkdtemp(prefix="barks24_")
    jp = os.path.join(tmp, "jobs.json"); ps = os.path.join(tmp, "sapi.ps1")
    json.dump(jobs, open(jp, "w", encoding="utf-8"), ensure_ascii=False)
    open(ps, "w", encoding="utf-8-sig").write(
        "Add-Type -AssemblyName System.Speech\n"
        "$jobs = Get-Content -Raw -Encoding UTF8 '%s' | ConvertFrom-Json\n"
        "$s = New-Object System.Speech.Synthesis.SpeechSynthesizer\n"
        "foreach ($j in $jobs) { $s.SelectVoice($j.voice); $s.Rate = [int]$j.rate; $s.SetOutputToWaveFile($j.file); $s.Speak($j.text); $s.SetOutputToNull() }\n"
        "$s.Dispose()\n" % jp.replace("'", "''"))
    r = subprocess.run(["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", ps], capture_output=True, text=True)
    if r.returncode != 0: raise RuntimeError("SAPI: " + r.stderr[-800:])


def make(L):
    os.makedirs(OUT_DIR, exist_ok=True)
    for f in os.listdir(OUT_DIR):
        if f.endswith(".wav"): os.remove(os.path.join(OUT_DIR, f))
    piper_jobs = [e for e in L if e["voice"]["engine"] == "piper"]
    if piper_jobs:
        from piper import PiperVoice
        from piper.config import SynthesisConfig
        model = os.path.join(VOICES, "en_US-ryan-high.onnx")
        voice = PiperVoice.load(model)
        for e in piper_jobs:
            cfg = SynthesisConfig(length_scale=float(e["voice"]["setting"]), noise_scale=0.667, noise_w_scale=0.8)
            with wave.open(os.path.join(OUT_DIR, e["file"]), "wb") as wf:
                voice.synthesize_wav(e["text"], wf, syn_config=cfg)
    names = {"sapi:David": "Microsoft David Desktop", "sapi:Zira": "Microsoft Zira Desktop"}
    run_sapi([{"voice": names[e["voice"]["engine"]], "rate": int(e["voice"]["setting"]), "text": e["text"], "file": os.path.join(OUT_DIR, e["file"])}
              for e in L if e["voice"]["engine"].startswith("sapi:")])
    for e in L:
        p = os.path.join(OUT_DIR, e["file"])
        assert os.path.exists(p) and os.path.getsize(p) > 2000, "no voice for line %d: %s" % (e["n"], p)
        pitch(p, float(e["voice"]["pitch"]))
        x, sr = read_wav(p)
        e["seconds"] = round(len(x) / float(sr), 2)


def main():
    L = lines()
    if not JSON_ONLY: make(L)
    sets = {}
    for e in L:
        sets["Town.Bark24.%d" % e["n"]] = {"from": [["raw", "^%s$" % e["file"].replace(".", "\\.")]], "level": -19, "volume": 0.9, "pitch_var": 0.0,
                                           "inner": 300, "falloff": 1200, "max_len": 12, "fade": [0.005, 0.05]}
    sets["Town.Mutter24"] = {"from": [["raw", "_mutter\\.wav$"]], "level": -19, "volume": 0.9, "pitch_var": 0.04, "inner": 300, "falloff": 1200,
                             "max_len": 6, "fade": [0.005, 0.05]}
    J = {"_about": ("the list of 2026-12-05, PR 11 (docs/improvements24_plan.md): the squares' overheard lines, written by "
                    "pipeline/blender_numpy/barks24.py (its docstring: the pools, the voices). 'lines': n, kind (talk, mutter, child), city (empty: every "
                    "medieval town), role, gender (the voice: male, female, child), voice (piper: its length scale; sapi: its rate; the pitch "
                    "resampled), file, seconds, text. 'genders': a body's voice by a part of its mesh's path (the vendors23 looks were judged by "
                    "thumbnail and are unverified; a body with none takes one by a hash of its mesh). 'sets': the sound sets for "
                    "rdc_sound_prep.py (run from claude_ue5: SourceArt/list24/barks24.json SourceArt/list24/audio_barks), one a line "
                    "'Town.Bark24.<n>' and Town.Mutter24, imported by pipeline/unreal/963_squares24.py barks. The WAVs are ignored."),
         "root": "SourceArt/list24", "packs": {"raw": "audio_barks_raw"},
         "genders": GENDERS, "lines": L, "sets": sets}
    with open(OUT_JSON, "w", encoding="utf-8", newline="\n") as f:
        json.dump(J, f, ensure_ascii=True, indent=1)          # (rdc_sound_prep.py reads it in the system's code page)
    kinds = {}
    for e in L: kinds[(e["kind"], e["gender"])] = kinds.get((e["kind"], e["gender"]), 0) + 1
    print("BARKS24 %d lines %s -> %s" % (len(L), {"%s/%s" % k: v for k, v in sorted(kinds.items())}, OUT_JSON))
    if not JSON_ONLY: print("BARKS24 %.1f s of speech in %s" % (sum(e["seconds"] for e in L), OUT_DIR))


if __name__ == "__main__":
    main()
