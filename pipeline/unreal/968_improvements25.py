"""968: the user's list of 2026-12-07 (docs/improvements25.txt; the plan docs/improvements25_plan.md), its assets, by part.

    968_improvements25.py menu   PR 12, the hero menu's sounds and music (RD/RDHeroMenu20.cpp): "in the choose your hero menu, switching from
        option to option should have some kind of sound. there should also be some kind of music playing."
        - SourceArt/list25/menu25.json's sets, converted first by
              rdc_sound_prep.py SourceArt/list25/menu25.json SourceArt/list25/audio_menu25
          (the library's files: never in the repository; the folder is ignored), imported under /Game/RandomDungeon/Audio/Menu as
          SW_UI_Move_01 and SW_UI_Confirm_01 (one-shots, not looping);
        - on mistward_castle_select's RDHeroSelect: MenuMoveSound (UI.Move), MenuConfirmSound (UI.Confirm), MenuSoundVolume (UI.Move's
          "volume"), MenuMusicFadeOut 0.8 s;
        - the music: 885's SW_Music_Menu (VHCMusic's MENU-LOOP) checked there, looping, and set as MenuMusic at 0.8 if the actor had none
          (imported from SourceArt/mistward/audio_menu as 885 does when the asset is missing); said either way.
        No 869: sounds only (the menu's map names them, so the cook takes them).
Run on the editor with any level open (it opens mistward_castle_select and leaves it open, saved)."""
import unreal, sys, os, json, gc

ARGS = sys.argv[1].split(",") if len(sys.argv) > 1 else []
REPORT = []
eal = unreal.EditorAssetLibrary
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
MENU = "/Game/RandomDungeon/Maps/mistward_castle_select"
SCRATCH = "/Game/RandomLevel/Test/rl_scratch"
SA = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "SourceArt")
DEST = "/Game/RandomDungeon/Audio/Menu"


def folder(p):
    if not eal.does_directory_exist(p): eal.make_directory(p)


def selector():
    w = ues.get_editor_world()
    if not w.get_path_name().startswith(MENU + "."):
        # (5.9's load_level takes no unsaved-changes policy: the scratch level, left empty, is saved first so the load is not refused)
        if SCRATCH in w.get_path_name(): les.save_current_level()
        les.load_level(MENU)
        unreal.SystemLibrary.execute_console_command(None, "obj gc")
    w = ues.get_editor_world(); assert w.get_path_name().startswith(MENU + "."), w.get_path_name()
    s = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.RDHeroSelect)
    assert s, "968 menu: no RDHeroSelect on " + MENU
    return s[0]


def import_wave(path, name, loop):
    t = unreal.AssetImportTask(); t.set_editor_property("filename", path); t.set_editor_property("destination_path", DEST)
    t.set_editor_property("destination_name", name); t.set_editor_property("replace_existing", True); t.set_editor_property("automated", True)
    t.set_editor_property("save", True)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    w = unreal.load_asset(f"{DEST}/{name}")
    assert w, f"968 menu: {path} not imported as {DEST}/{name}"
    w.set_editor_property("looping", loop); eal.save_loaded_asset(w, False)
    return w


# ================================================================================================ PR 12: the hero menu's sounds and music
def menu():
    J = json.load(open(os.path.join(SA, "list25", "menu25.json"), encoding="utf-8"))
    d = os.path.join(SA, "list25", "audio_menu25")
    idx = os.path.join(d, "index.json")
    assert os.path.exists(idx), f"968 menu: no {idx} (run rdc_sound_prep.py SourceArt/list25/menu25.json SourceArt/list25/audio_menu25 first)"
    I = json.load(open(idx, encoding="utf-8"))
    folder(DEST)
    waves = {}
    for key in ("UI.Move", "UI.Confirm"):
        e = I.get(key)
        assert e and e["files"], f"968 menu: no file for {key} in {idx}"
        f = e["files"][0]
        waves[key] = import_wave(os.path.join(d, f), "SW_" + f[:-4], False)
        REPORT.append(f"menu: {key} -> {waves[key].get_path_name().split('.')[0]} ({round(waves[key].get_editor_property('duration'), 3)} s, from {e['source'][0]})")
    # (the music: 885's asset; imported as 885 does where the asset is missing)
    mus = unreal.load_asset(DEST + "/SW_Music_Menu")
    if not mus:
        md = os.path.join(SA, "mistward", "audio_menu")
        files = sorted(f for f in os.listdir(md) if f.startswith("Music_Menu_") and f.endswith(".wav")) if os.path.isdir(md) else []
        assert files, f"968 menu: no SW_Music_Menu and no {md} (rdc_sound_prep.py SourceArt/mistward/menu_sounds.json SourceArt/mistward/audio_menu)"
        mus = import_wave(os.path.join(md, files[0]), "SW_Music_Menu", True)
        REPORT.append(f"menu: SW_Music_Menu imported from {files[0]}")
    if not mus.get_editor_property("looping"): mus.set_editor_property("looping", True); eal.save_loaded_asset(mus, False)
    s = selector()
    s.set_editor_property("menu_move_sound", waves["UI.Move"]); s.set_editor_property("menu_confirm_sound", waves["UI.Confirm"])
    s.set_editor_property("menu_sound_volume", float(J["sets"]["UI.Move"].get("volume", 0.6)))
    s.set_editor_property("menu_music_fade_out", 0.8)
    had = s.get_editor_property("menu_music")
    if not had:
        s.set_editor_property("menu_music", mus); s.set_editor_property("menu_music_volume", 0.8)
    s.modify(); les.save_current_level()
    back = s.get_editor_property("menu_music")
    REPORT.append(f"menu: on {s.get_name()}: move {s.get_editor_property('menu_move_sound').get_name()}, confirm {s.get_editor_property('menu_confirm_sound').get_name()}, "
                  f"volume {s.get_editor_property('menu_sound_volume')}, fade out {s.get_editor_property('menu_music_fade_out')} s; music "
                  f"{back.get_name() if back else None} ({'kept' if had else 'set'}; {round(mus.get_editor_property('duration'), 1)} s, looping "
                  f"{mus.get_editor_property('looping')}) at {s.get_editor_property('menu_music_volume')}")
    del s, had, back, mus, waves


try:
    for part in ARGS:
        if part == "menu": menu()
        else: REPORT.append(f"968: no part {part}")
finally:
    for line in REPORT: print("RD968", line); unreal.log("RD968 " + line)
    gc.collect()
