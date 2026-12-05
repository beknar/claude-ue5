"""The list of 2026-12-05, PR 10 (docs/improvements24_plan.md, 'clutter, animals and sound'): the squares' spoken sounds and the made ones.

Reads claude_ue5/SourceArt/list24/sounds24.json ("hawkers", "argue", "voices", "voiced", "made") and work24.json's fishmongers' cries, and
writes into claude_ue5/SourceArt/list24/audio_voices (ignored; the voices' raw takes kept in SourceArt/list24/voices_raw, also ignored):
  * every stand's hawker by its trade: "Town.Hawk24.<trade>" (the medieval cities') and "Heaven.Hawk24.<trade>" (Heaven's), the fishmonger's
    "Town.Hawk24.Fish" / "Heaven.Hawk24.Fish" (sounds24.json's lines with work24.json's cries); each trade spoken by two voices of
    sounds24.json's "voices" by turns (a man and a woman where the list gives one), so a stand's calls are a pair's;
  * "Town.Argue24": the quarrels' lines, a voice each by turns;
  * "Town.Cart24": a cart's wheels over cobbles, made (the library has no cart): grains of the library's gravel footsteps laid densely and
    lowered (the rolling), a few wood creaks over them (the axle), faded in and out over "seconds".
The voices: Piper (E:/tools/piper/venv, en_US-ryan-high: one man's voice; its length scale per voice) and the Windows voices through
System.Speech (David, Zira: a woman's voice; their rate per voice); each voice's pitch moved by "semitones" (resampled: its rate moves with
it). Each take trimmed, faded and levelled as rdc_sound_prep.py does (mono, 44.1 kHz, 16 bit, the set's level), and index.json written in
rdc_sound_prep's form (files, seconds, source, gain_db, with each file's voice and words), which 963 squares24 sounds reads. A take is spoken
again only when its words or voice changed (its name is their hash). No voice is downloaded.

Usage (a Python with numpy and imageio_ffmpeg, the amv-maker venv on this machine):
    python pipeline/blender_numpy/voices24.py [--piper E:/tools/piper/venv/Scripts/python.exe] [--voice E:/tools/piper/voices/en_US-ryan-high.onnx]
"""
import sys, os, json, re, zlib, wave, subprocess, argparse, importlib.util
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
SA = os.path.normpath(os.path.join(HERE, "..", "..", "claude_ue5", "SourceArt", "list24"))
OUT = os.path.join(SA, "audio_voices")
RAW = os.path.join(SA, "voices_raw")
SR = 44100

ap = argparse.ArgumentParser()
ap.add_argument("--piper", default="E:/tools/piper/venv/Scripts/python.exe")
ap.add_argument("--voice", default="E:/tools/piper/voices/en_US-ryan-high.onnx")
ARGS = ap.parse_args()

# (rdc_sound_prep.py's decoding, trimming, fading, levelling and writing, as it does them)
_spec = importlib.util.spec_from_file_location("rdc_sound_prep", os.path.join(HERE, "rdc_sound_prep.py"))
_argv = sys.argv; sys.argv = [sys.argv[0]]
P = importlib.util.module_from_spec(_spec); _spec.loader.exec_module(P)
sys.argv = _argv

J = json.load(open(os.path.join(SA, "sounds24.json"), encoding="utf-8"))
W = json.load(open(os.path.join(SA, "work24.json"), encoding="utf-8"))
VOICES = {v["id"]: v for v in J["voices"]}
ORDER = [v["id"] for v in J["voices"]]


def crc(s): return format(zlib.crc32(s.encode("utf-8")) & 0xffffffff, "08x")


# ================================================================================================ what is spoken
def jobs():
    """(set key, words, voice id) for every take"""
    out = []
    trades = list(J["hawkers"].keys())
    for ti, trade in enumerate(trades):
        for era, pre in (("medieval", "Town.Hawk24."), ("heaven", "Heaven.Hawk24.")):
            lines = list(J["hawkers"][trade].get(era, []))
            if trade == "Fish":
                lines += W.get("cries", {}).get("" if era == "medieval" else "Heaven", [])
            # (two voices a trade by turns: a pair at each stand; the pair moves along the voices' list trade by trade)
            # (the list alternates men and women: two five apart are one of each, but for the last)
            base = ti * 3 + (0 if era == "medieval" else 1)
            pair = [ORDER[base % len(ORDER)], ORDER[(base + 5) % len(ORDER)]]
            for li, words in enumerate(lines):
                out.append((pre + trade, words, pair[li % 2]))
    for li, words in enumerate(J.get("argue", [])):
        out.append(("Town.Argue24", words, ORDER[(li * 3) % len(ORDER)]))
    return out


def raw_path(words, vid):
    v = VOICES[vid]
    key = json.dumps([words, v["engine"], v.get("voice", ""), v.get("length", 1.0), v.get("rate", 0)], sort_keys=True)
    return os.path.join(RAW, f"{v['engine']}_{crc(key)}.wav")


def speak_piper(todo):
    """the Piper takes in one process (the voice loaded once)"""
    if not todo: return
    jf = os.path.join(RAW, "piper_jobs.json")
    json.dump([{"text": t, "out": p, "length": l} for t, p, l in todo], open(jf, "w", encoding="utf-8"), indent=0)
    code = ("import json, sys, wave\n"
            "from piper import PiperVoice, SynthesisConfig\n"
            "v = PiperVoice.load(sys.argv[1])\n"
            "for j in json.load(open(sys.argv[2], encoding='utf-8')):\n"
            "    with wave.open(j['out'], 'wb') as w: v.synthesize_wav(j['text'], w, syn_config=SynthesisConfig(length_scale=j['length']))\n"
            "    print('PIPER', j['out'])\n")
    r = subprocess.run([ARGS.piper, "-c", code, ARGS.voice, jf], capture_output=True, text=True)
    if r.returncode != 0: raise RuntimeError("piper: " + r.stderr[-800:])
    print("VOICES24 piper: %d takes" % len(todo))


def speak_sapi(todo):
    """the Windows voices' takes in one PowerShell (System.Speech: David, Zira)"""
    if not todo: return
    jf = os.path.join(RAW, "sapi_jobs.json")
    json.dump([{"text": t, "out": p, "voice": v, "rate": r} for t, p, v, r in todo], open(jf, "w", encoding="utf-8"), indent=0)
    ps = os.path.join(RAW, "sapi_jobs.ps1")
    with open(ps, "w", encoding="utf-8-sig") as f:
        f.write("param([string]$Jobs)\n"
                "Add-Type -AssemblyName System.Speech\n"
                "$s = New-Object System.Speech.Synthesis.SpeechSynthesizer\n"
                "$fmt = New-Object System.Speech.AudioFormat.SpeechAudioFormatInfo(22050, [System.Speech.AudioFormat.AudioBitsPerSample]::Sixteen, [System.Speech.AudioFormat.AudioChannel]::Mono)\n"
                "foreach ($j in (Get-Content -Raw -Encoding UTF8 $Jobs | ConvertFrom-Json)) {\n"
                "  $s.SelectVoice($j.voice); $s.Rate = [int]$j.rate; $s.Volume = 100\n"
                "  $s.SetOutputToWaveFile($j.out, $fmt); $s.Speak($j.text); $s.SetOutputToNull()\n"
                "  Write-Output ('SAPI ' + $j.out)\n"
                "}\n"
                "$s.Dispose()\n")
    r = subprocess.run(["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", ps, "-Jobs", jf], capture_output=True, text=True)
    if r.returncode != 0: raise RuntimeError("sapi: " + (r.stderr or r.stdout)[-800:])
    print("VOICES24 sapi: %d takes" % len(todo))


def shift(x, semitones):
    """the pitch moved by resampling (its rate moves with it)"""
    if abs(semitones) < 0.01: return x
    f = 2.0 ** (semitones / 12.0)
    n = max(2, int(round(len(x) / f)))
    t = np.linspace(0.0, len(x) - 1.0, n)
    return np.stack([np.interp(t, np.arange(len(x)), x[:, c]) for c in range(x.shape[1])], axis=1)


# ================================================================================================ the cart, made
def made_cart(spec, k, rng):
    """a cart rolling over cobbles: the library's gravel footsteps as grains every 45 to 90 ms, lowered, an axle's creak now and then"""
    root = J["root"]
    def listing(pack, rx):
        base = os.path.join(root, J["packs"][pack]); out = []
        for d, _, fs in os.walk(base):
            for f in fs:
                rel = os.path.relpath(os.path.join(d, f), base).replace("\\", "/")
                if f.lower().endswith(".wav") and re.search(rx, rel): out.append(os.path.join(d, f))
        return sorted(out)
    grains = [P.trim(P.decode(p, 1)) for p in listing(*spec["grains"])]
    creaks = [P.trim(P.decode(p, 1)) for p in listing(*spec["creaks"])]
    assert grains, "voices24: no gravel footsteps for the cart (sounds24.json made.Town.Cart24.grains)"
    n = int(SR * float(spec["seconds"]))
    y = np.zeros((n, 1))
    t = 0
    while t < n:
        g = grains[rng.integers(len(grains))]
        g = shift(g, -rng.uniform(5.0, 9.0))[: int(SR * 0.25)]
        g = P.fade(g, 0.002, 0.05) * rng.uniform(0.5, 1.0)
        e = min(n, t + len(g)); y[t:e] += g[: e - t]
        t += int(SR * rng.uniform(0.045, 0.09))
    for _ in range(int(rng.integers(2, 4))):
        if not creaks: break
        c = creaks[rng.integers(len(creaks))]
        c = shift(c, -rng.uniform(0.0, 4.0)) * rng.uniform(0.3, 0.6)
        s = int(rng.uniform(0.1, 0.7) * n); e = min(n, s + len(c)); y[s:e] += c[: e - s]
    # (a duller rumble: a short moving average, then the whole faded in and out as it passes)
    k_ = 9; y[:, 0] = np.convolve(y[:, 0], np.ones(k_) / k_, mode="same")
    env = np.sin(np.linspace(0.0, np.pi, n)) ** 0.8
    return y * env[:, None]


# ================================================================================================ main
def main():
    os.makedirs(OUT, exist_ok=True); os.makedirs(RAW, exist_ok=True)
    for f in os.listdir(OUT):
        if f.endswith(".wav"): os.remove(os.path.join(OUT, f))
    J_ = jobs()
    pip, sap = [], []
    for key, words, vid in J_:
        p = raw_path(words, vid)
        if os.path.exists(p) and os.path.getsize(p) > 1000: continue
        v = VOICES[vid]
        if v["engine"] == "piper": pip.append((words, p, float(v.get("length", 1.0))))
        else: sap.append((words, p, v["voice"], int(v.get("rate", 0))))
    speak_piper(pip); speak_sapi(sap)
    index = {}
    spec_of = lambda key: J["voiced"]["argue" if key.startswith("Town.Argue") else "hawk"]
    counts = {}
    for key, words, vid in J_:
        v = VOICES[vid]; p = raw_path(words, vid)
        x = P.decode(p, 1)
        x = shift(x, float(v.get("semitones", 0.0)))
        x = P.trim(x)
        if len(x) < SR * 0.1: print("VOICES24 SHORT", key, words); continue
        x = P.fade(x, 0.004, 0.03)
        x, g = P.level(x, spec_of(key).get("level", -20.0))
        counts[key] = counts.get(key, 0) + 1
        name = "%s_v%02d.wav" % (key.replace(".", "_"), counts[key])
        P.write(os.path.join(OUT, name), x)
        e = index.setdefault(key, {"files": [], "seconds": [], "source": [], "gain_db": [], "voice": [], "words": []})
        e["files"].append(name); e["seconds"].append(round(len(x) / SR, 3)); e["source"].append(f"{v['engine']}: {v.get('voice', 'en_US-ryan-high')}")
        e["gain_db"].append(round(float(g), 1)); e["voice"].append(vid); e["words"].append(words)
    rng = np.random.default_rng(2412)
    for key, spec in J.get("made", {}).items():
        for k in range(int(spec.get("count", 3))):
            x = made_cart(spec, k, rng)
            x, g = P.level(x, spec.get("level", -20.0))
            name = "%s_m%02d.wav" % (key.replace(".", "_"), k + 1)
            P.write(os.path.join(OUT, name), x)
            e = index.setdefault(key, {"files": [], "seconds": [], "source": [], "gain_db": []})
            e["files"].append(name); e["seconds"].append(round(len(x) / SR, 3)); e["source"].append("made: gravel footsteps and wood creaks")
            e["gain_db"].append(round(float(g), 1))
    json.dump(index, open(os.path.join(OUT, "index.json"), "w", encoding="utf-8"), indent=1)
    for key in sorted(index):
        s = index[key]["seconds"]
        print("%-26s %2d files  %5.2f - %5.2f s" % (key, len(s), min(s), max(s)))
    total = sum(len(e["files"]) for e in index.values())
    print("VOICES24 %d sets, %d files -> %s" % (len(index), total, OUT))


if __name__ == "__main__":
    main()
