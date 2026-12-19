// Play in the editor in a window of its own, for the tests on brokenspire (2026-11-08b: play in the editor's 4K viewport ran
// the 12 GB GPU out of memory four times; the editor's own play mode cannot be chosen from Python, its setting is protected).
// The view's size decides most of a frame's own GPU memory (the TSR history alone was 322 MB at the viewport's size): a
// window of WxH, with the level editor's viewports no longer drawn live while it plays. Editor only: in a game it does nothing.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RDEditorPlay.generated.h"

UCLASS()
class URDEditorPlay : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** asks the editor to play the open level in a new window of W x H (false: no editor, or play is on already) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Editor") static bool PlayInNewWindow(int32 W = 1280, int32 H = 720);
	/** the level editor's viewports drawn live or not (they are put back to live with true) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Editor") static int32 SetLevelViewportsRealtime(bool bOn);
	/** (UE 5.9: systems saved by 5.8 hold compiled data of the old version, so every session compiled them again when play
	 * asked (952)): asks each to compile and waits for it; returns how many were asked. The caller saves them. */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Editor") static int32 CompileNiagaraSystems(const TArray<class UNiagaraSystem*>& Systems, bool bForce = false);
	/** how many loaded Niagara systems still wait on a compile: the test drivers wait for 0 before arming (a 5.9 session's first play
	 * compiles for minutes, and a step begun in it read a town still building) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Editor") static int32 NiagaraCompilesPending();
	/** (2026-12-10) how many asset compiles (meshes, textures, skinned assets...) are left: while any is, UE 5.9's editor ticks no play world
	 * (FAssetCompilingManager holds Slate's responsive mode), so play stands still; settle_play.py waits for 0 */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Editor") static int32 AssetCompilesLeft();
	/** (the list of 2026-12-17, PR 6, the review of PR #285) every shader and asset compile finished before it returns (the shader compiling
	 *  manager's and the asset compiling manager's FinishAllCompilation, their results taken in): a stage that draws a material it has just
	 *  compiled (887 edge29) draws its own shaders, not the default material's. Returns how many asset compiles were left before */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Editor") static int32 FinishAssetCompiles();
};
