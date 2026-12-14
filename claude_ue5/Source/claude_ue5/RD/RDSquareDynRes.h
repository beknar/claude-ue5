// The user's of 2026-12-13 (docs/square_dynres_plan.md): the engine's dynamic resolution on near a city's square only, with TSR.
// RDSquareDynRes.cpp. While she stands within rd.SquareDynResBand of a city's square (its rectangle in plan), with TSR the upscaler, the
// engine's dynamic resolution is forced on (r.DynamicRes.OperationMode 2) between rd.SquareDynResMin and the share TSR draws there today
// (the engine's static rule at the window's size: 50 % at 4K), aiming under rd.SquareDynResBudget; everywhere else it is put back as it was.
//   rd.SquareDynRes 0 off, 1 near the squares, 2 everywhere (for measuring); -RDSquareDynRes=<n> on the command line.
//   URDSquareDynResLib: the tests' lines (884 dynres27, 888 dynres27w, 868 dynres27) and the square map's A/B.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RDSquareDynRes.generated.h"

/** rd.SquareDynRes as it stands (0, 1 or 2) */
int32 RDSquareDynResMode();
/** the engine's dynamic resolution now: "<status>|<primary fraction now>|<its upper bound>" (status: Unsupported, Disabled, Paused, Enabled,
 *  DebugForceEnabled; fractions -1 where the engine gives none) */
/** the main view's drawn share in the last frame read (-1 none yet; read every frame while rd.SquareDynRes or rd.SquareDynResProbe is on) */
float RDSquareDynResDrawnLast();
/** whether the rule holds the engine's dynamic resolution now (armed, on or easing back; not parked) */
bool RDSquareDynResHolds();
/** whether the rule is parked: she left, the engine's dynamic resolution left Enabled at the static share until a cover hides its switch off */
bool RDSquareDynResParked();
/** whether the rule has the engine's values at all (holding or parked) */
bool RDSquareDynResActive();
FString RDSquareDynResEngine();
/** the rule let go at once, the engine's dynamic resolution disabled in this frame (not at the next frame's start): called before DLSS is
 *  chosen (RDUpscaler31.cpp), whose evaluation asserted on a dynamic share (NGX InvalidParameter at 35 % in DLAA: the editor crashed) */
void RDSquareDynResStopNow(const TCHAR* Why);

UCLASS()
class CLAUDE_UE5_API URDSquareDynResLib : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** "sqdyn|<mode>|<holds>|<why>|<engine status>|<fraction now>|<its bound>|<OperationMode>|<MinScreenPercentage>|<MaxScreenPercentage>|
	 *  <FrameTimeBudget>|<saved OperationMode>|<saved min>|<saved max>|<saved budget>|<changes>|<her distance past the square's rectangle, m
	 *  (-1 no square)>|<the static share now, %>|<TSR 0/1>|<evaluations>|<least fraction since it took hold (-1 none)>|<wanted>|<phase: 0 off,
	 *  1 armed (the bound set, the mode two frames later), 2 on, 3 easing back after she left, 4 parked (Enabled at the static share until a
	 *  cover hides the switch off; <holds> 1 then too: the rule still has the engine's values)>|<drawn: the last main view's drawn width over its
	 *  output width (the scene colour's rectangle before depth of field, at render resolution)>|<drawn max since it took hold>|<drawn least
	 *  since it took hold or the least's reset>|<the first drawn after it took hold>|<drawn frames counted since it took hold>|<drawn max while
	 *  off (from 4 frames after it let go)>|<drawn least while off>":
	 *  the values as the engine reads them now; saved -1 where the rule holds nothing; drawn -1 none read (read while rd.SquareDynRes is not 0, or rd.SquareDynResProbe is 1) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|SquareDynRes")
	static FString GetSquareDynRes();

	/** every change made since play started (the last 32): "change|<n>|<on or off>|<why>|<frames 2 s before: mean ms>|<3 s after: mean ms>|
	 *  <after: max ms>|<done (8 s after)>|<3 to 8 s after: mean ms>|<frames over 80 ms in the 8 s after>" (the ease's start is one too:
	 *  "off", "left, easing"; parking "off", "<why>, parked") */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|SquareDynRes")
	static TArray<FString> GetSquareDynResChanges();

	/** the least fraction's record started again (a test reads the least from now on) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|SquareDynRes")
	static void ResetSquareDynResLeast();

	/** the GPU's time for the last frame it reports, ms (RHIGetGPUFrameCycles: what the square map's "gpu ms" reads) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|SquareDynRes")
	static float GetGpuMs();

	/** the static share the rule would take as its bound now, in % (the engine's rule at the game viewport's size) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|SquareDynRes")
	static float GetStaticShare();
};
