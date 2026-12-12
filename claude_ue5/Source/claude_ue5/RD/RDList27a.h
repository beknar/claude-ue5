// The user's list of 2026-12-11 (docs/improvements27.txt; the plan docs/improvements27_plan.md), PR 1: the light lowered where it costs most.
// RDList27a.cpp. The scalability groups Global Illumination (Lumen's GI), Reflections (Lumen's reflections) and Shadows (the virtual shadow
// maps) lowered from Epic (3) to High (2) while she is in a city (a town's section stands and she is inside its walls, or in a Closed
// Structures building's level) or in the wilds' worst biomes (rd.QualityBiomes27: the volcanoes, the glacial land, the temperate autumn
// forests), put back as they were when she leaves, when play ends, when the switch is turned off and on world cleanup.
//   rd.Quality27 0 off, 1 the cities and the worst biomes (the default), 2 everywhere (for measuring); -RDQuality27=<n> on the command line.
//   URDQuality27Lib: the tests' lines (884 quality27, 888 quality27w).
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RDList27a.generated.h"

/** -RDPerf's line for a place (RDList16.cpp): "<mode>|<active>|<why>|<gi>|<refl>|<shadow>" as it stands now */
FString RDQuality27Line();
/** -RDPerf's lines for the changes whose frames have been measured (3 s after each) and not yet written: "<n>|<t>|<down or up>|<why [groups]>|
 *  <before>|<after>|<set ms>|<cover>|<before max ms>|<before mean>|<after max ms>|<after mean>|<after frames>|<done>|<step>" (as GetQuality27Changes) */
TArray<FString> RDQuality27TakeDone();
/** rd.Quality27 as it stands (0, 1 or 2) */
int32 RDQuality27Mode();
/** a save (or apply) of the game's user settings made with the player's own levels: the groups the rule holds lowered put back (and the
 *  settings' ScalabilityQuality given them) for the call, lowered again after it, so the saved file never holds the rule's High */
void RDQuality27AroundSave(class UGameUserSettings* Gs, TFunctionRef<void()> Do);

UCLASS()
class CLAUDE_UE5_API URDQuality27Lib : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** "quality27|<mode>|<active>|<why>|<gi>|<refl>|<shadow>|<saved gi>|<saved refl>|<saved shadow>|<changes>|<s since the last change>|
	 *  <biome under her>|<wanted>|<cover up>|<gap s>|<evaluations so far>|<spread frames>|<a spread change under way>": the groups as the engine reads them now (Scalability::GetQualityLevels), what the rule
	 *  saved (-1: not lowered by it), why it holds them lowered (city, building, biome, everywhere, or none) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List27")
	static FString GetQuality27();

	/** the engine's own variables the three groups set: "light27|<r.Lumen.ScreenProbeGather.DownsampleFactor>|<r.Lumen.Reflections.DownsampleFactor>|
	 *  <r.Shadow.Virtual.MaxPhysicalPages>|<r.Shadow.Virtual.ResolutionLodBiasDirectional>|<r.LumenScene.Radiosity.ProbeSpacing>|
	 *  <r.Lumen.TraceMeshSDFs.Allow>|<r.Lumen.HardwareRayTracing.HitLighting.Allowed>|<r.VolumetricFog.GridPixelSize>|<r.SSR.Quality>|
	 *  <r.Shadow.Virtual.SMRT.RayCountLocal>" (as strings: "-" where the variable is not found) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List27")
	static FString GetEngineLight27();

	/** every change made since play started (the last 32): "change|<n>|<s since the first frame seen>|<down or up>|<why [the groups changed]>|<gi refl shadow before>|
	 *  <after>|<set ms (the call itself)>|<cover up>|<before max ms>|<before mean ms>|<after max ms>|<after mean ms>|<after frames>|<done>|<step>":
	 *  the frames' times 2 s before the change and 3 s after it (done 1 once the 3 s have passed, 2 cut short by the world's cleanup, 0 not yet);
	 *  step 1: the next group of a change spread over frames (rd.QualitySpread27), not a change of its own */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List27")
	static TArray<FString> GetQuality27Changes();

	/** tests: the changes' record emptied */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List27")
	static void ClearQuality27Changes();
};
