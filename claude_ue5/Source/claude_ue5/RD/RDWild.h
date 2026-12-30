// The wilderness around Brokenspire (the user's spec of 2026-11-03, docs/wilderness.txt): a continent of 300 x 300 km
// generated from one seed as she comes to it. FRDWildWorld is the world's model: pure functions of the seed (the
// continent's coast, the biome regions and their blending, the heights, the ground's colours, rivers, lakes, ponds,
// marsh pools, roads, towns and places), safe to call from worker threads once Init has run. The chunks (ARDWildChunk,
// RDWildChunk.cpp) and the map's tiles (RDWildMap.cpp) are made from it; nothing of the terrain is stored but what she
// has revealed and found (the save game, RDSave.cpp).
//
// Frames: the world is in metres (double) in the game's axes, X north and Y east, Brokenspire's middle at (0, 0). A
// height h is metres above the sea; the game's Z is (h - BaseH) * 100 cm, so that Brokenspire's ground is at z 0.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RD/RDTypes.h"
#include "RDWild.generated.h"

class UStaticMesh;
class UMaterialInterface;
class UNiagaraSystem;
class UProceduralMeshComponent;
class UHierarchicalInstancedStaticMeshComponent;
class ARDDungeonGenerator;
class ARDMonster;

/** the list of 2026-12-14's PR 2 (RDList28a.cpp, rd.WildLayers28; SourceArt/wilderness/layers28.json, keyed "<biome>|<mesh>", written by
 *  887 data and 977 layers onto the biome's own copy of an entry): the scatter's local rules on one foliage entry, each inert unless its
 *  bUse... is set (CullM and FarCullM inert at 0). A rule multiplies the point's chance to be kept (never adds a point), so with rules the
 *  instances are a subset of the same entry's without them (the same salted hash). PR 3's neighbourhood rules come after these fields */
USTRUCT(BlueprintType)
struct FRDWildLayer28
{
	GENERATED_BODY()
	/** density by noise: kept by 0.5 + (n - NoiseThreshold) * NoiseContrast (clamped 0-1), n Perlin at 1 / NoiseScaleM with a second
	 *  octave at about twice the frequency weighted NoiseOctave2 (n the world's Perlin, about -1 to 1, most of it within 0.6 of 0) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bUseNoise = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NoiseScaleM = 40.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NoiseContrast = 2.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NoiseThreshold = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NoiseOctave2 = 0.f;
	/** a band of the ground's height (metres above the sea), eased over HeightSoftM past each edge; HeightPrefer 1 grows only in it, 0.5
	 *  half as many outside it, 0 everywhere alike */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bUseHeight = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HeightMinM = -1000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HeightMaxM = 10000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HeightSoftM = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HeightPrefer = 1.f;
	/** a band of the ground's slope (degrees, the 2 m grid's, as SlopeMax reads it), the same way */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bUseSlope = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SlopeMinDeg = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SlopeMaxDeg = 90.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SlopeSoftDeg = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SlopePrefer = 1.f;
	/** its scale times ScaleMulMin to ScaleMulMax by a noise at 1 / ScaleNoiseM (neighbours alike: patches of tall and short) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bUseScale = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ScaleNoiseM = 30.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ScaleMulMin = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ScaleMulMax = 1.f;
	/** a colour shift of -ColorAmount to ColorAmount by a noise at 1 / ColorNoiseM, in each instance's custom data float 0 (no wild material
	 *  reads it yet: PR 14's) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bUseColor = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ColorNoiseM = 30.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ColorAmount = 0.f;
	/** its own cull distance (m; 0 the entry's CullDistance): its instances on a component of their own */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CullM = 0.f;
	/** a far form (the tall grasses: 5 to 6 m of cull left every meadow bare past 10 m): FarShare of its instances on a component of their own
	 *  culled at FarCullM (up to 40 m), the rest at the near cull, so past the near cull it stands at FarShare of its density */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FarCullM = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FarShare = 0.f;
	// ---- PR 3, the neighbourhood rules: each looks past the plant's own point, by the world's functions and the candidates of a margin
	// round the chunk (RDList28a.cpp's FRDWScatter28), so a chunk's edge has no seam whatever order the chunks are made in
	/** hollows and rises: the ground's curvature (the mean of BareHeight CurveRadiusM each way less its own, m; > 0 a hollow), full at
	 *  CurveDepthM; CurveSign 1 favours the hollows, -1 the rises: the other side keeps 1 - CurveAmount (the flat 1 - CurveAmount / 2);
	 *  its scale times CurveRiseScale on a full rise (shorter grass on the rises) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bUseCurve = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CurveRadiusM = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CurveDepthM = 0.3f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CurveAmount = 0.8f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CurveSign = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CurveRiseScale = 1.f;
	/** near water (the world's water on its 4 m lattice, up to 25 m): WaterNear kept within WaterDistM, eased over WaterSoftM to
	 *  WaterFar beyond */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bUseWater = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WaterDistM = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WaterSoftM = 5.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WaterNear = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WaterFar = 0.3f;
	/** near trees (the trees of every biome round it, up to 30 m, decided as their own chunks decide them): the same way; ignored on a
	 *  tree */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bUseTrees = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TreeDistM = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TreeSoftM = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TreeNear = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TreeFar = 0.3f;
	/** off paths: none within PathDistM of a road's or track's line (PR 5's trails join), thinning to the whole over PathSoftM */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bUsePaths = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PathDistM = 4.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PathSoftM = 4.f;
	/** least distance between the mesh's plants (m, 16 at most; 0 none): of two within it (the larger of their entries' distances, every
	 *  biome's entry of the mesh together) the one of the higher hash stays */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LeastM = 0.f;
	/** edges of fields (the sample's Field, which falls off at a field's edge) or of the biome's patch (bEdgeBiome: its blend weight):
	 *  EdgeNear kept in the band [EdgeLo, EdgeHi] (eased over EdgeSoft), EdgeFar outside it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bUseEdge = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bEdgeBiome = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EdgeLo = 0.02f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EdgeHi = 0.3f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EdgeSoft = 0.05f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EdgeNear = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float EdgeFar = 0.3f;
	// ---- PR 12 (RDList28j.cpp, rd.Savannah28): the savannahs' shrubs and rocks near the trees and the animal trails, the acacias apart
	/** near trails (PR 5's trails only, not the roads: their lines less their half widths, up to 30 m; none with rd.Trails28 0 as the job was
	 *  asked): NearTrailNear kept within NearTrailDistM, eased over NearTrailSoftM to NearTrailFar beyond. With bUseTrees too, the nearer of
	 *  the two counts and the tree rule's TreeNear and TreeFar are the factor's (near a tree or a trail, not both needed) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bUseNearTrails = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NearTrailDistM = 4.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NearTrailSoftM = 4.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NearTrailNear = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NearTrailFar = 0.3f;
	/** the least distance taken across every entry with the same group's name instead of the mesh's alone ("" the mesh's: two acacias of
	 *  two meshes stood 2 m apart under a least distance of each) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString LeastGroup;
	// ---- PR 10 (RDList28h.cpp): grasslands and meadows
	/** near the landmarks (the open lands' broken towers and the regions' landmarks, the world's own sites: FRDWildWorld::LandmarksIn28):
	 *  LandmarkNear kept within LandmarkDistM of one, eased over LandmarkSoftM to LandmarkFar beyond (400 m at most); a draw of the point's
	 *  own after the other rules */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bUseLandmark = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LandmarkDistM = 120.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LandmarkSoftM = 40.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LandmarkNear = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LandmarkFar = 0.3f;
	/** with the curve rule: on a rise, leaning down the world's prevailing wind (RDWildPrevailing28) by up to CurveLeanDeg on a full rise */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CurveLeanDeg = 0.f;
};

/** the list of 2026-12-14's PR 11 (RDList28i.cpp, rd.Forests28; SourceArt/wilderness/forests28.json, keyed "<biome>|<mesh>" or
 *  "<biome>|*<kind>", written by 977 forests through wild_layers28.apply_forests): the forests' rule on one biome's copy of an entry. It is
 *  read only into the forests' table of rules (RDWildLayers28Build's bForests28), which a chunk's job is given when rd.Forests28 is on as
 *  it is asked (StampWildJob28); with the switch at 0 (or rd.WildLayers28 0) nothing here is read and the forests are as before. bAdded:
 *  an entry 977 forests appended (its own Density 0, so with the switch off it lays nothing; the stage takes it away and appends again) */
USTRUCT(BlueprintType)
struct FRDWildForest28
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bOn = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bAdded = false;
	/** its density with the switch on (a hectare; 0: the entry's own) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Density = 0.f;
	/** rules laid over the entry's Layer28: each group set here (its bUse..., a cull, a far form, a least distance) replaces Layer28's */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FRDWildLayer28 Layer;
	/** the share kept where the forest opens (a clearing: RDWildForestOpen28 1) and where it is closed (0), eased between */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float OpenIn = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float OpenOut = 1.f;
	/** debris lying along the slope: turned to the drawn triangle's normal, its +X turned by DebrisYawDeg along the contour (within
	 *  DebrisJitterDeg either way, and either end first), its box's bottom DebrisSink (cm at scale 1: the mesh's lowest z plus its
	 *  embedding, measured by the stage) under its pivot along that normal */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bDebris = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DebrisYawDeg = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DebrisJitterDeg = 25.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DebrisSink = 0.f;
	/** its reach from its pivot across (cm at scale 1: the farthest corner of its box in plan, measured by the stage): kept that much
	 *  farther off a trail than its kind, so no piece lies across one */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DebrisReach = 0.f;
};

/** a kind of plant, rock or prop a biome scatters */
USTRUCT(BlueprintType)
struct FRDWildFoliage
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Mesh = nullptr;
	/** "tree", "bush", "grass", "flower", "reed", "rock", "ice", "crop", "log" (the map draws trees and rocks) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Kind;
	/** how many a hectare where the biome is whole */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Density = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ScaleMin = 0.8f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ScaleMax = 1.2f;
	/** the steepest ground it grows on, degrees */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SlopeMax = 30.f;
	/** sunk into the ground, cm (a rock's foot, a trunk's flare) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Sink = 5.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CullDistance = 60000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bCollision = false;
	/** leans with the slope (rocks, grass) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bAlign = false;
	/** only in the chunks round her (grass, flowers: dense and short-sighted) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bNearOnly = false;
	/** clumped: grows in patches (a noise mask) rather than evenly */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Clump = 0.f;
	/** grows only near water (reeds, lily pads: < 0 on the water itself) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NearWater = 0.f;
	/** the list of 2026-11-04: its materials instead of its mesh's (by slot; the grass's and bushes' that sway in the wind) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<UMaterialInterface>> Materials;
	/** the list of 2026-11-07: a field crop (its biome's Crops index): planted in its field's rows, StepM apart along them
	 *  (Density then weighs it against the crop's other kinds); -1 scattered as before */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Crop = -1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float StepM = 0.8f;
	/** the list of 2026-11-11 ("meadows should have clusters of trees, strips of trees and clearings free of trees"): how much the
	 *  world's grove pattern (FRDWildWorld::Grove: clusters, strips, clearings) decides where it grows (0 everywhere alike, 1 only
	 *  in the groves) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Grove = 0.f;
	/** the list of 2026-12-14 (RDList28a.cpp): the scatter's rules on this biome's copy of the entry (layers28.json) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FRDWildLayer28 Layer28;
	/** the list of 2026-12-14's PR 13 (RDList28k.cpp, 977 jungle): which side of rd.Jungle28 lays it: 0 either (every entry before the PR),
	 *  1 only with the switch on (the jungle's dressing, appended after PR 4's entries), 2 only with it off (PR 4's forest stand-ins). A job
	 *  reads the switch once as it is asked (FRDWChunkData::Jungle28) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Jungle28 = 0;
	/** (PR 13) its layer of the jungle's dressing ("canopy", "understorey", "fern", "vine", "ground", "rock", "log"; none for every other
	 *  entry): the test's counts by layer */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName JungleLayer28;
	/** the list of 2026-12-14's PR 12 (RDList28j.cpp, rd.Savannah28; SourceArt/wilderness/savannah28.json, written by 977 savannah): an entry
	 *  appended for the savannahs, laid only with rd.Savannah28 on (bSavannahOnly28; off, as if it were not there), and the rule taken
	 *  instead of Layer28 with rd.Savannah28 on (bSavannahRule28, SavannahLayer28); off, Layer28 as before */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bSavannahOnly28 = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bSavannahRule28 = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FRDWildLayer28 SavannahLayer28;
	/** the list of 2026-12-14's PR 11 (RDList28i.cpp): the forests' rule on this biome's copy of the entry (forests28.json), read only with
	 *  rd.Forests28 on */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FRDWildForest28 Forest28;
	/** the list of 2026-12-14's PR 10 (RDList28h.cpp, layers28.json's "gated28", 977 meadows): the switch the entry answers to ("Grass28":
	 *  rd.Grass28, "Meadows28": rd.Meadows28; "" none). With it on the jobs take Layer28Gated (the entry's rule with the switch's own merged
	 *  in) instead of Layer28; bGateOnly28 (an entry 977 meadows appended) is laid only with its switch and rd.WildLayers28 on */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Gate28;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bGateOnly28 = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FRDWildLayer28 Layer28Gated;
	/** the list of 2026-12-14's PR 14 (RDList28l.cpp, 977 blend): its materials blend their foot toward the ground's colour at the root, which
	 *  its instances carry in their custom data (with rd.Blend28 1); set by 977 blend on the grasses, flowers and reeds it gave the blend */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bBlend28 = false;
	/** the list of 2026-12-17's PR 13b (RDList29x.cpp, 978 burned): which side of rd.Lava29 lays it: 0 either (every entry before the PR), 1 only
	 *  with the switch on (the burned land's dead trees, dead bushes and burned grass appended to the volcanic biomes), 2 a volcanic biome's
	 *  green entry: with the switch on Lava29Keep of its plants kept by a draw of their own, every one with it off. A job reads the switch
	 *  once as it is asked (FRDWChunkData::Lava29) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Lava29 = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Lava29Keep = 1.f;
	/** the list of 2026-12-24, PR 3 (RDList31b.cpp, 983 plants): a low plant of the volcanic biomes held to the drawn ground by its outline
	 *  with rd.Clump31 on, and that outline: the low vertices of its mesh farthest out (cm in the mesh's frame at scale 1), read by the stage */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bClump31 = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FVector> Foot31;
	/** the list of 2026-12-28, PR 15 (RDList34h.cpp, 987 steppes, SourceArt/list34/steppes34.json): an entry appended to the dinosaur steppes, laid
	 *  only with rd.Steppes34 on (1; 0 every other entry). How far it keeps to the woods (1 only there, 0 anywhere, -1 only in the open:
	 *  RDSteppes34Wood), its range from a pool's edge (metres, negative over the water; X and Y alike: anywhere), and whether it stands on the
	 *  bed in the shallows as well as on the bank (reeds, cattails) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Steppes34 = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Wood34 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D Shore34 = FVector2D::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bWade34 = false;
	/** (PR 15) its group in the json ("canopy", "understorey", "fern", "flower", "water", "log", "rock", ...): the test's counts */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Group34;
	/** the list of 2026-11-27 (RDList18.cpp): its mesh's box across and up (cm at scale 1), read on the game thread when the world is asked
	 *  for (the chunks are made on workers, which read no mesh) */
	float Radius18 = 0.f, Height18 = 0.f;
};

/** the list of 2026-12-14's PR 10 (RDList28h.cpp, meadows28.json's "groups", written by 977 meadows): a kind of group laid whole (a
 *  grassland's outcrop of three to seven rocks, a lone tree, a cluster of trees, a meadow's rock-and-bush group): one at most in each
 *  CellM square of the world, by its hash, Chance of them, in its biomes, by a noise, a band of slope, off water, roads, fields, terraces,
 *  places and PathM of a road's, track's or trail's bed, Chance raised near water and the landmarks; its design one of Designs (members
 *  "<slot>,<dx m>,<dy m>,<scale>,<yaw>;..." made offline by the stage), each member an instance of the biome's entry of Meshes[slot] */
USTRUCT(BlueprintType)
struct FRDWildGroup28
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Name;
	/** the switch it answers to ("Grass28", "Meadows28") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Gate;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Biomes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<UStaticMesh>> Meshes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Designs;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CellM = 80.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Chance = 0.2f;
	/** the biome's weight at the site at least this */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MinWeight = 0.7f;
	/** kept by 0.5 + (n - NoiseThreshold) * NoiseContrast, n the world's Perlin at 1 / NoiseScaleM (NoiseScaleM 0: none) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NoiseScaleM = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NoiseThreshold = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NoiseContrast = 2.f;
	/** the slope at the site (degrees, the world's height 2 m each way) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SlopeMinDeg = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SlopeMaxDeg = 30.f;
	/** Chance times WaterMul within WaterM of water (0: none), times LandmarkMul within LandmarkM of a landmark (0: none); 1 at most */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WaterM = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WaterMul = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LandmarkM = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LandmarkMul = 1.f;
	/** none within PathM (plus the design's reach) of a road's, track's or trail's bed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PathM = 4.f;
};
class FRDWildWorld;
/** (PR 10, RDList28h.cpp) the landmarks' rules given to the world before its Init: the open lands' biomes (the generator's
 *  WildLandmarkBiomes) and each region kind's biomes (RegionLandmarkLines15's second field, in its order) */
void RDWildLandmarks28Set(FRDWildWorld& W, const TArray<FString>& TowerBiomes, const TArray<FString>& RegionLines);
/** the list of 2026-11-27 (RDList18.cpp, rd.Scrub18): a bush's extra sink on a slope (its downhill edge at the ground), and the steepest
 *  ground a plant grows on under that rule */
bool RDScrub18On();
float RDScrub18ExtraSink(const FRDWildFoliage& F, float Sc, const FVector& N);
bool RDScrub18Align(const FRDWildFoliage& F);

/** the list of 2026-11-07 ("the farm terrain should have regular lines of crops, like corn, cabbages, potatoes, pumpkins"): a
 *  field's crop, its rows RowM apart; seen from afar its ground is Soil with Leaf over Cover of it, and the ground material
 *  draws its rows (ToRows: the field's way and crop in the ground mesh's UV0, its weight in UV3's V) */
USTRUCT(BlueprintType)
struct FRDWildCrop
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FLinearColor Soil = FLinearColor(0.20f, 0.14f, 0.08f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FLinearColor Leaf = FLinearColor(0.16f, 0.27f, 0.07f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Cover = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RowM = 1.f;
	/** how often a field grows it, against the others' (the list of 2026-11-08b: the commonest medieval crops first) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Weight = 1.f;
};

/** one of the user's terrain templates (docs/wilderness.txt), as data: 887 writes the table from biomes.json */
USTRUCT(BlueprintType)
struct FRDWildBiome
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Name;
	/** the shape of its ground (ERDWShape) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Shape = 0;
	/** its ground's height above the sea and how much it varies, metres */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Base = 60.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Amp = 20.f;
	/** its ground seen from above: two colours mixed by a noise, the rock of its slopes */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FLinearColor ColorA = FLinearColor(0.25f, 0.33f, 0.12f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FLinearColor ColorB = FLinearColor(0.32f, 0.36f, 0.16f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FLinearColor Rock = FLinearColor(0.32f, 0.31f, 0.29f);
	/** snow on it whatever its height (0 none, 1 all of it) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Snow = 0.f;
	/** its forest's canopy (0 open, 1 closed): how dark and grainy the map draws it, how many trees */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Canopy = 0.f;
	/** ponds a 4 km cell (and marsh pools for the marsh shapes) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Ponds = 0.f;
	/** steam vents a 4 km cell (the caldera's hot springs) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Steam = 0.f;
	/** the list of 2026-11-14 ("rolling swales that hide what's over the next rise"; "gentle verticality: small rises and dips control
	 *  what the player can see"): low rises a few hundred metres apart over its shape, metres high (0 none) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Swale = 0.f;
	/** the list of 2026-12-14, PR 4 (the defaults are the land as it was): the swales' spacing (m); how much of the land's large relief
	 *  (LandRelief's ridges and hollows of kilometres) it flattens, as a plain flattens 0.55 of it (0-1, added to the shape's own);
	 *  how much of the local relief (its rises of 30 to 420 m) it takes off (0-1); its drainage lines, shallow dry beds along the zero
	 *  lines of a warped noise, broken: DrainM their depth (m, 0 none), DrainLenM their spacing, DrainW their width (of the noise) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SwaleM = 420.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ReliefFlat = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LocalFlat = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DrainM = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DrainLenM = 1100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DrainW = 0.09f;
	/** the ground's layers for the terrain material (0-1 each): rock, snow, sand, mud; the rest is grass or soil */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector4 Layers = FVector4(0, 0, 0, 0);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FRDWildFoliage> Foliage;
	/** its fields' crops (the farms'; none elsewhere) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FRDWildCrop> Crops;
};

/** a town of the continent (Brokenspire and the three the spec places) */
USTRUCT(BlueprintType)
struct FRDWildTown
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly) FString Name;
	/** world metres */
	UPROPERTY(BlueprintReadOnly) FVector2D Site = FVector2D::ZeroVector;
	/** its ground above the sea, metres */
	UPROPERTY(BlueprintReadOnly) float H = 0.f;
	UPROPERTY(BlueprintReadOnly) int32 Seed = 0;
	/** 0 Brokenspire (the castle, the quests), 1 a small town */
	UPROPERTY(BlueprintReadOnly) int32 Style = 1;
	/** the place's symbol: "town" or "city" */
	UPROPERTY(BlueprintReadOnly) FString Kind = TEXT("town");
	/** its size in tiles (0: the generator's small town, WildSmallTownTiles) */
	UPROPERTY(BlueprintReadOnly) int32 Tiles = 0;
	/** the list of 2026-11-16's twelfth phase: how far its region is eased to its ground (m: a city among mountains, ice or a volcano
	 *  wider, its edge a slope, not a cliff) and how far its named region's site stands from it (m; 0: 5 km at 300 km's scale) */
	UPROPERTY(BlueprintReadOnly) float EaseM = 1150.f;
	UPROPERTY(BlueprintReadOnly) float BiomeSiteM = 0.f;
	/** its plan (the generator's TownPlan): 0 Brokenspire's (the gate, the square, a castle at the far wall), 1 a holy city
	 *  (Vel Morrath, the user's of 2026-11-06: the cathedral at its middle over the catacombs) */
	UPROPERTY(BlueprintReadOnly) int32 Plan = 0;
	/** the region it stands at the edge of, when the spec names one (Ashenreach's "burned plain", 2026-11-07): that biome over
	 *  its cell, the region's middle 5 km north of the town, and over the cell north of it; empty: the region by its kind */
	UPROPERTY(BlueprintReadOnly) FString Biome;
};

/** a point of interest: its kind, place, name; its id is its cell's and kind's */
USTRUCT(BlueprintType)
struct FRDWildPlace
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly) int32 Id = 0;
	/** village, camp, house, spawn, ruins, ritual, cave, lair, town, city */
	UPROPERTY(BlueprintReadOnly) FString Kind;
	UPROPERTY(BlueprintReadOnly) FString Name;
	UPROPERTY(BlueprintReadOnly) FVector2D At = FVector2D::ZeroVector;
	UPROPERTY(BlueprintReadOnly) float H = 0.f;
	UPROPERTY(BlueprintReadOnly) int32 Tier = 1;
	UPROPERTY(BlueprintReadOnly) int32 Biome = 0;
	/** a town's index into the world's towns, else -1 */
	UPROPERTY(BlueprintReadOnly) int32 Town = -1;
	/** its yaw (degrees): the props face the way to her approach */
	UPROPERTY(BlueprintReadOnly) float Yaw = 0.f;
	/** a quest's place (the captain's of Brokenspire, 2026-11-07): "wolves" (the den on the mill road), "patrol" (the old
	 *  watchtower); empty for the others */
	UPROPERTY(BlueprintReadOnly) FString Quest;
	/** the seventh phase: a small point of interest's kind (its index into PoiKinds; -1: a place) */
	UPROPERTY(BlueprintReadOnly) int32 Poi = -1;
	/** the list of 2026-11-12's fifth phase: a structure's kind (its index into SiteKinds; -1: none) */
	UPROPERTY(BlueprintReadOnly) int32 Site = -1;
	/** the list of 2026-11-14: a piece of a biome's scenery (its index into SceneryKinds; -1: none) */
	UPROPERTY(BlueprintReadOnly) int32 Scenery = -1;
	/** the list of 2026-12-25 (RDList32a.cpp): a village's kind: 0 as every village before, 1 a steampunk forge village (after Ashenreach), 2 a
	 *  holy one (after Vel Morrath), 3 an arcane one (after Kethrys Spire); known before its houses' slots, which leave its landmarks' pads free */
	UPROPERTY(BlueprintReadOnly) int32 Style32 = 0;
};

/** the list of 2026-12-14's PR 7 (RDList28e.cpp, rd.WildDecals28; SourceArt/wilderness/layers28.json's "decals", written by 977 decals): a
 *  kind of decal laid on the wilds' ground round her. Its places are a pure function of the world's seed and the kind's name (32 m cells,
 *  each candidate hashed by its cell, the kind and its number), so the same marks lie at the same places at every visit */
USTRUCT(BlueprintType)
struct FRDWildDecal28
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	/** a deferred decal's material (977 decals: a pack's own instance when its domain is the deferred decal and it compiles, else ours) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UMaterialInterface> Material = nullptr;
	/** where: "road" (along a dirt road's line), "road_edge" (along a major road's shoulders), "gate" (a farmstead's gate: where its own
	 *  way leaves its yard), "trees" (under a canopy or in a grove), "water" (dry ground near water), "hollow" (a hollow of the ground),
	 *  "field_edge" (a field's headland), "trail" (PR 5's trails: RDWildTrailDist28), "any" */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString At = TEXT("any");
	/** the biomes' names it is laid in (a point's biome is its sample's first); empty: every biome */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Biomes;
	/** an area kind's candidates a hectare (before its placement's test) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PerHa = 10.f;
	/** a line kind's candidates a 100 m of line ("road", "road_edge"); a gate's decals a farmstead */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PerLine = 3.f;
	/** its size across (m, drawn between the two by its hash); its length is Size x Aspect */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SizeMinM = 1.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SizeMaxM = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Aspect = 1.f;
	/** the box's least depth along the ground's normal (m; deeper where the ground under it is not flat, up to 2.5 m) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DepthM = 0.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SlopeMaxDeg = 30.f;
	/** a line kind's distance across its line (m: "road" up to this either side of the middle, "road_edge" this far out on one side); a
	 *  gate's spread round the gate */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float OffsetM = 0.f;
	/** a line kind's turn off its line's way (degrees, either side); an area kind's turn is any */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float YawJitterDeg = 8.f;
	/** the placement's number: "trees" the least canopy or grove (0-1), "water" the farthest water (m), "hollow" the least depth (m, the
	 *  curvature over 6 m), "field_edge" the most field weight (a headland's), "trail" the farthest from a trail (m), "gate" the yard's
	 *  radius (m) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Param = 0.f;
	/** "water" the nearest water (m: none on the water's own edge), "hollow" the curvature's radius (m; 0: 6) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Param2 = 0.f;
	/** clumped by a noise of this scale (m; 0: none): a candidate is kept by 0.5 + n x 1.5 (n the world's Perlin) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NoiseScaleM = 0.f;
};

/** the shapes of ground a biome can have */
namespace ERDWShape
{
	enum Type : int32 { Plains = 0, Rolling, Hills, Moor, Mountains, Peaks, Glacial, Mesa, Canyon, CanyonNet, Volcano, Caldera, LavaField, Marsh, Coastal, RockyCoast, Steppe, Dunes, Count };
}

/** everything the world knows of one point */
struct FRDWSample
{
	float H = 0.f;              // metres above the sea, the ground's surface
	float Water = -1e9f;        // the water's surface there (metres) when it is under water, else -1e9
	int32 WaterKind = 0;        // 0 none, 1 sea, 2 lake, 3 river, 4 pond, 5 marsh pool, 6 hot spring
	FLinearColor Color;         // the ground seen from above (linear)
	FLinearColor RockColor;     // its regions' rock (the steep slopes)
	float Rock = 0.f, Snow = 0.f, Sand = 0.f, Mud = 0.f, Road = 0.f, Field = 0.f, Lava = 0.f;
	float Cobble = 0.f;         // (the list of 2026-11-16's fourteenth phase) a major road's cobbles (0-1; Road holds its whole bed)
	float Canopy = 0.f;         // the forest's closeness there (0-1)
	int32 Biome = 0;            // the biome with the most weight
	int32 Biome2 = 0;           // the second (for the transitions)
	float W1 = 1.f;             // the first's weight (0.5-1)
	float SlopeHint = 0.f;      // set by callers that know the slope
	// (the list of 2026-11-07: the field it is in, when Field > 0: its cell, its crop (the farms biome's Crops), its rows' way)
	FIntPoint FieldCell = FIntPoint(MIN_int32, MIN_int32);
	int32 FieldCrop = -1;
	float FieldAng = 0.f;
	// (the list of 2026-11-08b's medieval farms: the great field's kind there (FRDWFarm::Kind; 4 a farmstead's yard), and an
	// open field's strips: their width across FieldAng's way and where they start (metres), 0 where it has none)
	uint8 FarmKind = 0;
	float StripW = 0.f, StripOff = 0.f;
	uint8 FieldStage = 0;             // (the list of 2026-11-14: its field's stage (FRDWFarm::Stage))
	// (the list of 2026-11-14: a dry channel's bed there (an arroyo, a creek bed, a slot canyon): 0-1 toward its middle, its kind)
	float Chan = 0.f; int32 ChanKind = -1;
	// (the list of 2026-11-20's seventh phase: a village's terrace there: 1 on its level ground, falling to 0 over its edge's band)
	float Terrace = 0.f;
	// (the list of 2026-12-14's PR 6: the jungles biome's share of the blend there (every region of it summed, as FarmWeight sums the
	// farms'): the ground's wet soil and moss, RDList28d.cpp)
	float Jungle28 = 0.f;
	// (the list of 2026-12-17, PR 13a (RDList29l.cpp): the lava rivers' share there (drawn as ribbons, not as the chunk's lava sheet), the
	// lava pools' share, and the share the chunk's lava sheet draws (the cones' gullies and the pools); -1: Lava's, as before)
	float LavaRiver29 = 0.f, LavaPool29 = 0.f, LavaSheet29 = -1.f;
	float Sheet29() const { return LavaSheet29 < 0.f ? Lava : LavaSheet29; }
	// (the list of 2026-12-17, PR 11 (RDList29j.cpp): the marshes' wet ground, 0 to 1, round their pools and in wet spots: the
	// ground's wet layer and the marsh decals; 0 where the world was made without them (bMarsh29))
	float Marsh29 = 0.f;
};

/** the list of 2026-11-20 (item 26, "cut flat ledges into the hillsides"): a village's level ground: a house's or its square's
 *  rectangle (its middle, its turn: +X its front, toward the square; its half sizes) held at H (the natural ground at its middle) */
struct FRDWPad { FVector2D C = FVector2D::ZeroVector; float Yaw = 0.f; FVector2D Half = FVector2D(8.f, 12.f); float H = 0.f; uint8 Kind = 0; };
struct FRDWTerraces { FVector2D Mid = FVector2D::ZeroVector; double R = 0.0; int32 VillageId = -1; TArray<FRDWPad> Pads; };
/** while one is in scope on a thread, the ground is the land without the villages' terraces (a village is placed on it, and its pads'
 *  heights read from it: no terrace may ask for itself) */
struct FRDWNoTerrace { FRDWNoTerrace(); ~FRDWNoTerrace(); static bool On(); };

/** the list of 2026-12-17, PR 11 (RDList29j.cpp): while one is in scope on a thread, the marshes are the list of 2026-12-14's (their
 *  old pools, no new ones), whatever the world was made with: the test hook's and the probe's "before" on the same world */
struct FRDWNoMarsh29 { FRDWNoMarsh29(); ~FRDWNoMarsh29(); static bool On(); };
/** rd.Marsh29 (read as the wilds' world is made: FRDWildWorld::bMarsh29) and rd.WaterFx29 (the pack's water effects, read live) */
int32 RDWildMarsh29Switch();
int32 RDWildWaterFx29Switch();
class FRDWildWorld;
/** RDWildProbe -Marsh29: the marsh cells' water against the world before (Wo: made without the pools), into Txt; false when a world is not ready */
bool RDWildMarsh29Probe(const FRDWildWorld& Wn, const FRDWildWorld& Wo, int32 Squares, double HalfM, double StepM, FString& Txt);

/** a ground vertex as the ground material reads it: its colour (the lava in its alpha), UV0 the field rows' way and crop, UV1
 *  rock and snow, UV2 sand and mud, UV3 the road and the field's weight. One rule for the chunks (RDWildChunk.cpp) and the far
 *  land drawn as the ground (RDSkyFar.cpp: "textured the same way it would be textured when approached", PR #45's review) */
struct FRDWGroundVertex
{
	FLinearColor C;
	FVector2D UV0, UV1, UV2, UV3;
	float Slope = 0.f;          // degrees from level
};
/** the list of 2026-12-14's PR 6 (RDList28d.cpp): the ground's three new layers at a vertex (0-1): leaf litter under the forests' and
 *  jungles' canopy, wet soil and moss (the jungles, the banks of fresh water), tilled soil (a field's ground between its rows, a fallow
 *  field). RDWildGroundVertex carries each as the negative side of a channel an old layer holds on its positive side: the litter UV1's U
 *  (the rock's), the wet UV1's V (the snow's), the tilled UV2's V (the mud's); a new layer gives way to that old one where it is 0.3 or
 *  more, so a channel crossing from one to the other passes through 0 and every weight interpolates cleanly across a triangle */
struct FRDWGroundLayers28 { float Litter = 0.f, Wet = 0.f, Tilled = 0.f; };
/** the sample's ground vertex at a normal: rock where it is steep, the snow sliding off the steepest; with ForestShare the colour
 *  goes toward Forest by the canopy first (the far land, which grows no crowns); with Layers28 (the chunks with rd.Ground28 1) the
 *  new layers (none given: every channel as before the list of 2026-12-14, the far land's and the landforms' too) */
CLAUDE_UE5_API FRDWGroundVertex RDWildGroundVertex(const FRDWSample& Q, const FVector& Nr, const FLinearColor& Forest = FLinearColor::Black, float ForestShare = 0.f, const FRDWGroundLayers28* Layers28 = nullptr);

/** the farms' layout at a point (the list of 2026-11-08b: "make the farms in the wilderness look more like medieval farms, with
 *  different sizes of farms, from the croft to the strip"): the farms are great fields (a warped Voronoi about 420 m across),
 *  each an open field of unfenced strips (one crop the whole field, its furlongs each their own way, the strips divided by
 *  furrows and ploughed into ridges), a farmstead's crofts (small plots round its yard, each its own crop or grass) or
 *  pasture (grass over old ridges) */
struct FRDWFarm
{
	/** 0 none, 1 open field, 2 crofts, 3 pasture, 4 a farmstead's yard */
	uint8 Kind = 0;
	FIntPoint Great = FIntPoint::ZeroValue;   // the great field's cell
	FIntPoint Plot = FIntPoint::ZeroValue;    // the furlong's (open field) or the plot's (crofts)
	FVector2D Site = FVector2D::ZeroVector;   // the great field's point (a croft field's farmstead stands there)
	int32 Crop = -1;                          // -1 grass
	float Field = 0.f;                        // how much the crop's ground it is (0-1: the edges, the headlands and furrows less)
	float Fade = 0.f;                         // the great field's own fade (the farms' edge, its own edge)
	float Ang = 0.f;                          // its rows' and strips' way (radians, 0-PI)
	float StripW = 0.f, StripOff = 0.f;       // the strips' width and start (metres, along the way across)
	int32 Strip = 0;                          // which strip
	float Furrow = 0.f;                       // 1 in the furrow between two strips
	float Ridge = 0.f;                        // metres over the ground (ridge-and-furrow)
	float Shade = 1.f;                        // the strip's own shade (each strip ploughed and sown by another hand)
	/** the list of 2026-11-14 ("fields at different stages: fallow, sprouting, ripe, burned"): 0 ripe, 1 sprouting, 2 fallow, 3 burned */
	uint8 Stage = 0;
};

struct FRDWTrailSet28;          // (the list of 2026-12-14, PR 5: RDList28c.cpp)
struct FRDWTrailCache28;
/** the list of 2026-12-17, PR 13a (RDList29l.cpp): rd.Lava29 (1: the lava rivers and pools, their light and harm; 0: the volcanoes as before) */
int32 RDLava29Switch();
/** the list of 2026-12-25, PR 2 (RDList32a.cpp): rd.Biomes32 (1: the dinosaur steppes, the wasteland and the village kinds are in the world; 0:
 *  the world before), read as the wilds' world is made and as a save's world is compared */
int32 RDBiomes32Switch();

/** the world's model (see the file's head) */
class CLAUDE_UE5_API FRDWildWorld
{
public:
	// ---- the continent's frame (metres): 150 x 150 km since the list of 2026-11-16 ("reduce the size of the continent to 150km x
	// 150km"; 300 x 300 km before), Brokenspire 40 km from its south edge, mid-way across
	double Xs = -40000.0, Xn = 110000.0, Yw = -75000.0, Ye = 75000.0;
	double CellM = 14000.0 * (110000.0 + 40000.0) / 300000.0;      // a biome region's cell: 14 km times WorldK() (Init sets it so: as many regions, each a quarter of the ground)
	/** the continent's scale against the 300 km it was made at: every distance and wavelength of the continent's own (its coast, its
	 *  climate, its relief's ranges, the cities' places, the port's easing) is the 300 km world's times this; local scales (a hill, a
	 *  town's ground, a road's bed) are not */
	double WorldK() const { return (Xn - Xs) / 300000.0; }
	float SeaDepth = 60.f;

	uint32 Seed = 1;
	bool bReady = false;
	TArray<FRDWildBiome> Biomes;     // the table (names, shapes, colours; meshes are read on the game thread only)
	TMap<FString, int32> BiomeIndex;
	int32 FarmsBiome = -1;           // the farms' (its fields' crops), -1 none
	// ---- the list of 2026-12-25, PR 2 (RDList32a.cpp): the two biomes' cells and the villages' kinds
	bool bBiomes32 = false;          // (set before Init from rd.Biomes32, as bLava29 is; false: neither biome has a cell, every village is as before)
	TArray<int32> CellBiomeOld32;    // the cells before the two took theirs (the rivers' sources and the lakes are asked of these, so each keeps its number)
	TMap<FIntPoint, int32> StylePins32;          // (place cell -> kind: the three villages nearest Brokenspire that can hold a kind, one each)
	void TakeCells32();
	void PinVillages32();
	int32 VillageStyle32(FIntPoint Cell, const FRDWildPlace& V) const;
	int32 JunglesBiome28 = -1;       // (the list of 2026-12-14's PR 6) the jungles' (FRDWSample::Jungle28), -1 none
	TArray<float> CropCum;           // the farms' crops' weights as running sums (Init)
	/** the most crops the ground's rows can tell apart: the chunk packs a field's crop in UV0's v as (crop + 0.5) / MaxCrops and
	 *  887's ground material reads floor(v x MaxCrops) (887 and Init check the farms' table against it) */
	static constexpr int32 MaxCrops = 16;
	/** a sample's field's crop's name ("" outside a field, or at a field's edge under MinField of its weight) */
	FString CropName(const FRDWSample& S, float MinField = 0.f) const;
	/** the farms' layout at a point given the farms' weight there (FRDWFarm) */
	void FarmAt(double X, double Y, float FarmW, FRDWFarm& Out) const;
	/** the farms biome's weight at a point (Blend's) */
	float FarmWeight(double X, double Y) const;
	/** a crop drawn by the crops' weights from a hash (-1 with none) */
	int32 PickCrop(int32 A, int32 B, uint32 S) const;
	/** the farmsteads whose middle is in a box (world metres): one at each croft field's point that is dry, off the roads and
	 *  level; places of kind "farmstead", ids FarmIdBase + (great cell x & 1023) << 10 | (y & 1023) (none on the map) */
	void FarmsteadsIn(double X0, double Y0, double X1, double Y1, TArray<FRDWildPlace>& Out) const;
	static constexpr double GreatFieldM = 420.0;
	static constexpr int32 FarmIdBase = 1 << 28;
	TArray<FRDWildTown> Towns;
	float BaseH = 0.f;               // Brokenspire's ground (the game's z 0)
	/** where a town's roads leave it (world metres, just outside its section), when its gate is known before Init */
	TMap<int32, FVector2D> GateOut;

	// ---- made by Init
	int32 CellsX = 0, CellsY = 0;
	TArray<int32> CellBiome;         // per cell
	TArray<FVector2D> CellSite;      // per cell, world metres
	struct FRiver { TArray<FVector2D> P; TArray<float> S; TArray<float> W; FBox2D Box; };   // points, water surface, width
	TArray<FRiver> Rivers;
	struct FLake { FVector2D C; float R = 300.f; float Level = 0.f; float Depth = 6.f; int32 Kind = 2; uint32 Shape = 0; };
	TArray<FLake> Lakes;             // lakes made at Init (ponds are found per cell, by Ponds())
	/** a major road between two towns (cobbled and raised since the list of 2026-11-16's fourteenth phase); or (bTrack, bMinor) a
	 *  minor road, dirt, from a place (its Dest, at P[0]) to what it joins (a major road, a village, another minor road: Join the road
	 *  joined, -1 a village), whose signs name Up (UpM metres past its end) the other way (From, To -1) */
	struct FRoad
	{
		TArray<FVector2D> P; TArray<float> Z; FBox2D Box; int32 From = -1, To = -1; bool bTrack = false; bool bMinor = false;
		FString Dest, DestKind, Up; int32 DestId = -1, Join = -1, JoinSeg = -1, ParentVillage = -1; double JoinT = 0.0; double UpM = 0.0;
	};
	TArray<FRoad> Roads;
	/** a sign post (the fourteenth phase): Kind 0 a major road's (every 2 km), 1 a minor road's (every 1 km), 2 at a minor road's
	 *  join; its +Y (Yaw) along the road toward A (Am metres), its second arm toward B (none when empty) */
	struct FRDWildSign { FVector2D At = FVector2D::ZeroVector; float Yaw = 0.f; FString A, B; float Am = 0.f, Bm = 0.f; uint8 Kind = 0; int32 Road = -1; };
	TArray<FRDWildSign> Signs;
	TMultiMap<FIntPoint, int32> SignHash;          // (500 m cells)
	FString MinorStats;
	void SignsNear(const FVector2D& P, double R, TArray<int32>& Out) const;
	/** the roads whose segments the hash holds in a box (bMinor: the minor ones, else the major ones) */
	void RoadsIn(const FBox2D& B, bool bMinor, TArray<int32>& Out) const;
	TArray<int32> MajorRoadIdx;
	static FString SignDistText(double M);
	double RoadAlong(int32 Ri, int32 Seg, double T) const;
	double RoadLength(int32 Ri) const;
	/** the nearest point within R of a road (bMajorOnly: of a road between towns) */
	bool NearestRoadPoint(const FVector2D& P, double R, bool bMajorOnly, int32& OutRoad, int32& OutSeg, double& OutT, FVector2D& OutAt, const TBitArray<>* Allowed = nullptr) const;
	/** what a way joining road Ri at (Seg, T) leads on to, and how far past the join */
	void RoadUp(int32 Ri, int32 Seg, double T, FString& OutName, double& OutM) const;
	/** a spatial hash of river and road segments: (2 km cell) -> (kind << 30 | index << 16 | segment) */
	TMultiMap<FIntPoint, uint32> SegHash;
	TMultiMap<FIntPoint, int32> LakeHash;
	TArray<FLake> Ponds;             // every 4 km cell's ponds and hot springs (Init)
	TMultiMap<FIntPoint, int32> PondHash;
	double HashM = 2000.0;
	double InitSeconds = 0.0;

	void Init(uint32 InSeed, const TArray<FRDWildBiome>& InBiomes);

	// ---- queries (any thread once bReady)
	/** the land's measure: > 0 land, < 0 sea; about 0.06 a 9 km */
	float Continent(double X, double Y) const;
	void Climate(double X, double Y, float& T, float& M) const;
	/** the biome regions' weights at a point: up to 4 (index, weight, its cell's site) */
	int32 Blend(double X, double Y, int32* Idx, float* W, FVector2D* Site) const;
	/** the ground before rivers, lakes, ponds, roads and towns */
	float BaseHeight(double X, double Y) const;
	/** the ground as she walks it (metres above the sea) */
	float Height(double X, double Y) const;
	/** the same ground with no farm on it (no ridge-and-furrow: tests) */
	float BareHeight(double X, double Y) const;
	/** everything at a point (the chunk's vertices, the map's pixels); bDetail: the fine noise too */
	void Sample(double X, double Y, FRDWSample& Out, bool bDetail = true, float PixelM = 0.f) const;
	/** the game's z (cm) of a height in metres, and back */
	float ToZ(float H) const { return (H - BaseH) * 100.f; }
	float FromZ(float Z) const { return Z / 100.f + BaseH; }
	FString BiomeName(int32 B) const { return Biomes.IsValidIndex(B) ? Biomes[B].Name : FString(); }
	int32 BiomeAt(double X, double Y) const;
	/** the places of interest in a 4 km cell (deterministic); towns are places too */
	void PlacesIn(FIntPoint Cell, TArray<FRDWildPlace>& Out) const;
	// (the list of 2026-11-16's thirteenth phase: "2.5 times the density": the places' cells 2 km (4 km before; a village and another
	// place in each), the points', structures' and scenery's cells smaller by the root of 2.5)
	static constexpr double PlaceCellM = 2000.0;
	/** a cell's village and its chance (none on the arctic or glaciers); the other place's chance, more within 1 km of a road between towns */
	float VillageChance = 0.85f, PlaceChance = 0.30f, PlaceChanceByRoad = 0.48f;
	/** whether a road between towns (not a track) passes within R metres of P */
	bool NearTownRoad(const FVector2D& P, double R) const;
	FIntPoint PlaceCellOf(double X, double Y) const { return FIntPoint(FMath::FloorToInt((X - Xs) / PlaceCellM), FMath::FloorToInt((Y - Yw) / PlaceCellM)); }
	bool FindPlace(int32 Id, FRDWildPlace& Out) const;
	/** the ponds (and hot springs) of a 4 km cell */
	void PondsIn(FIntPoint Cell, TArray<FLake>& Out) const;
	/** the ponds' cells: 4 km, their own (the places' became 2 km with the list of 2026-11-16's density: the ponds stay as they were) */
	static constexpr double PondCellM = 4000.0;
	/** the places of a cell as made (PlacesIn caches them: the denser points, scenery and farmsteads ask for them at every try) */
	void PlacesInCell(FIntPoint Cell, TArray<FRDWildPlace>& Out) const;
	/** the nearest town and its distance (metres) */
	int32 NearestTown(double X, double Y, double& Dist) const;
	/** the place's tier (the monsters' strength): along the chain of towns (TierChain), from the tier of the town a leg leaves to
	 *  the next one's, on the leg nearest the point (the list of 2026-11-08b: Brokenspire 1, Vel Morrath 5, Ashenreach 10,
	 *  Graymourne 15, Kethrys Spire 20, Heaven 25; towns not in this world are left out of the chain) */
	int32 TierAt(double X, double Y) const;
	/** the chain's towns this world has (their sites) and their tiers, in order (Init) */
	TArray<FVector2D> TierSites;
	TArray<float> TierValues;
	void MakeTierChain();
	/** a name for a place */
	FString NameFor(const FString& Kind, uint32 H) const;
	/** a town's place id is TownIdBase + its index: far above any other place's ((cell x << 14) | (cell y << 4) | k, under
	 *  2^24; the 1000000 it was first collided with the places of the northern cells, x 62 and on) */
	static constexpr int32 TownIdBase = 1 << 30;
	/** the quests' places (Brokenspire's captain: the wolves' den, the old watchtower): QuestIdBase + their index, between
	 *  the places' ids (under 2^24) and the towns' */
	static constexpr int32 QuestIdBase = 1 << 29;
	/** the seventh phase's small points of interest (PoisIn): a 120 m grid, one in most of its cells, of the kinds of the
	 *  region (PoiKinds, set after Init from the generator's WildPoiKinds); their ids PoiIdBase + (cell x << 12 | cell y) (the
	 *  continent is 2500 cells across), in the free range under the farms' 2^28 */
	static constexpr int32 PoiIdBase = 1 << 24;
	static constexpr double PoiCellM = 76.0;          // (120 m before the list of 2026-11-16's density)
	TArray<FRDWildPoiKind> PoiKinds;
	float PoiFill = 0.8f;
	FIntPoint PoiCellOf(double X, double Y) const { return FIntPoint(FMath::FloorToInt((X - Xs) / PoiCellM), FMath::FloorToInt((Y - Yw) / PoiCellM)); }
	void PoisIn(FIntPoint Cell, TArray<FRDWildPlace>& Out) const;
	/** the list of 2026-11-12's fifth phase: the structures of the wilds (SitesIn): a 2.5 km grid, one in half its cells, of the
	 *  kinds of the region (SiteKinds, set before Init from the generator's WildSiteKinds), a water kind on its water's shore;
	 *  places of kind "site", ids SiteIdBase + (cell x << 12 | cell y), in the free range between the points of interest's and
	 *  the farms' */
	static constexpr int32 SiteIdBase = 1 << 27;
	static constexpr double SiteCellM = 1580.0;          // (2500 m before the list of 2026-11-16's density)
	TArray<FRDWildSiteKind> SiteKinds;
	float SiteFill = 0.5f;
	/** the list of 2026-12-24: the structures this near the port (m) that stand by the sea are mostly shipwrecks (0: as they are drawn) */
	double WreckCoastM31 = 30000.0;
	/** added to such a wreck's id (above the cell's 24 bits, which SiteById masks out): in a save made before it, what was looted, killed or
	 *  promised at the structure that stood there is not the wreck's */
	static constexpr int32 WreckIdBit31 = 1 << 24;
	FIntPoint SiteCellOf(double X, double Y) const { return FIntPoint(FMath::FloorToInt((X - Xs) / SiteCellM), FMath::FloorToInt((Y - Yw) / SiteCellM)); }
	void SitesIn(FIntPoint Cell, TArray<FRDWildPlace>& Out) const;
	/** each cell's structures, worked out once (a water kind's search is 800 samples, and a chunk asks the 3 x 3 cells round it):
	 *  shared by the worker threads behind a lock, emptied at Init */
	struct FSiteCache { FCriticalSection Lock; TMap<FIntPoint, TArray<FRDWildPlace>> Cells; };
	TSharedPtr<FSiteCache> SiteCache = MakeShared<FSiteCache>();
	TSharedPtr<FSiteCache> PlaceCache2 = MakeShared<FSiteCache>();
	void SitesInCell(FIntPoint Cell, TArray<FRDWildPlace>& Out) const;
	/** the list of 2026-11-14 (docs/improvements13.txt, the biomes' scenery): a 600 m grid, one in SceneryFill of its cells, of the
	 *  kinds of the region (SceneryKinds, set before Init from the generator's WildSceneryKinds), beside a road, at a crossroads, on a
	 *  rise or by water as its kind asks; places of kind "scenery", ids SceneryIdBase + (cell x << 10 | cell y) (500 cells across), in
	 *  the free range between the points of interest's (to 2^24 + 2^24) and the structures' (2^27) */
	static constexpr int32 SceneryIdBase = 1 << 26;
	static constexpr double SceneryCellM = 380.0;          // (600 m before the list of 2026-11-16's density)
	TArray<FRDWildSceneryKind> SceneryKinds;
	float SceneryFill = 0.6f;
	FIntPoint SceneryCellOf(double X, double Y) const { return FIntPoint(FMath::FloorToInt((X - Xs) / SceneryCellM), FMath::FloorToInt((Y - Yw) / SceneryCellM)); }
	void SceneryIn(FIntPoint Cell, TArray<FRDWildPlace>& Out) const;
	TSharedPtr<FSiteCache> SceneryCache = MakeShared<FSiteCache>();
	void SceneryInCell(FIntPoint Cell, TArray<FRDWildPlace>& Out) const;
	/** the list of 2026-12-26, PR 7 (RDList33f.cpp): the wasteland's plain villages of their own kind, Style32 4 (set before Init from rd.Village33) */
	bool bVillages33 = false;
	/** the list of 2026-12-26, PR 6 (RDList33e.cpp): the big forts and camps (set before Init from rd.Forts33); room for one in a scenery's cell: the levellest of BigTries33 spots */
	bool bForts33 = false; int32 BigTries33 = 160; float BigClear33 = 22.f, BigRiseX33 = 1.f; mutable TArray<int32> BigWhy33;          // (its search; RDWildProbe -Forts33 counts what refused a spot: ground, town, slope, places, taken)
	bool BigSpot33(const FRDWildSceneryKind& K, FIntPoint Cell, int32 Land, TFunctionRef<bool(const FVector2D&, double)> Clear, FVector2D& At, FRDWSample& S) const;
	/** the list of 2026-11-20's tenth phase (idea 2, RDList15i.cpp): a lookout in each region's cell (CellM), a watchtower on dry, gentle
	 *  ground off the roads, fields and water, 1.5 km from a town and 150 m from every other place, structure, point of interest and
	 *  scenery (so nothing else moves); places of kind "lookout", ids LookoutIdBase + (cell x << 10 | cell y), in the quests' range above
	 *  their own; worked out once a cell, behind a lock (none: Id 0) */
	static constexpr int32 LookoutIdBase = (1 << 29) + (1 << 28);
	FIntPoint LookoutCellOf(double X, double Y) const { return FIntPoint(FMath::FloorToInt((X - Xs) / CellM), FMath::FloorToInt((Y - Yw) / CellM)); }
	bool LookoutOf(FIntPoint Cell, FRDWildPlace& Out) const;
	void LookoutsIn(double X0, double Y0, double X1, double Y1, TArray<FRDWildPlace>& Out) const;
	/** a point R metres from every place, structure, point of interest, scenery, farmstead and quest's place (and, asked, every lookout):
	 *  the layers of the list of 2026-11-20's tenth phase stand clear of all of them (PR #102's review) */
	bool ClearOfPlaces15(const FVector2D& S, double R, bool bLookouts, bool bPois = true) const;
	struct FLookoutCache { FCriticalSection Lock; TMap<FIntPoint, FRDWildPlace> Cells; };
	/** the list of 2026-12-14, PR 5 (RDList28c.cpp): the trails (a farmstead's footpaths to its plots' gates, the animal trails between
	 *  cover and water, the forest paths and their clearings), no height of their own and on no map: each farmstead's made when first asked
	 *  (its great field's cell), the others per TrailCellM28 cell, kept behind locks (never at Init: Init empties them); any thread */
	void TrailsIn28(const FBox2D& B, TArray<TSharedPtr<const struct FRDWTrailSet28>>& Out) const;
	static constexpr double TrailCellM28 = 4000.0;
	TSharedPtr<struct FRDWTrailCache28> TrailCache28;
	static TSharedPtr<struct FRDWTrailCache28> NewTrailCache28();
	/** the list of 2026-12-28, PR 15 (RDList34h.cpp): the dinosaur steppes' pools and lakes, a late layer Sample does not know, worked out once a
	 *  cell behind a lock (emptied at Init) */
	TSharedPtr<struct FRDWPools34Cache> Pools34Cache = NewPools34Cache();
	static TSharedPtr<struct FRDWPools34Cache> NewPools34Cache();
	TSharedPtr<FLookoutCache> LookoutCache = MakeShared<FLookoutCache>();
	/** the list of 2026-12-14, PR 10 (RDList28h.cpp): the landmarks' sites as the world's own functions, so a chunk's worker reads them (the
	 *  generator's WildTowerSite13 and RegionLandmarkOf15 ask these): the open lands' broken tower of a LandmarkCellM28 square (on dry
	 *  ground off the roads in one of LandmarkBiomes28, 1.5 km from a town), and a region's cell's two landmarks (a kind whose biomes,
	 *  RegionLmBiomes28 in the generator's RegionLandmarkLines15's order, name the region's; its index, or -1). Both set before Init from
	 *  the generator's WildLandmarkBiomes and RegionLandmarkLines15 (RDWildLandmarks28Set); worked out once and kept, any thread */
	static constexpr double LandmarkCellM28 = 6000.0;
	TArray<FString> LandmarkBiomes28;
	TArray<TArray<FString>> RegionLmBiomes28;
	bool TowerSite28(int32 I, int32 J, FVector2D& S) const;
	int32 RegionLandmark28(FIntPoint Cell, int32 Slot, FVector2D& S, float& Yaw) const;
	/** every landmark's site within the box (world m) */
	void LandmarksIn28(const FBox2D& B, TArray<FVector2D>& Out) const;
	TSharedPtr<struct FRDWLandmarkCache28> LandmarkCache28 = NewLandmarkCache28();
	static TSharedPtr<struct FRDWLandmarkCache28> NewLandmarkCache28();
	/** the list of 2026-11-20's sixteenth phase (RDList15o.cpp): a waystone beside the major road nearest each region's cell's middle, 12 m
	 *  off it, 1.5 km from a town and 80 m from every other place; places of kind "waystone", ids WaystoneIdBase + (cell x << 10 | cell y),
	 *  above the lookouts'; worked out once a cell (none: Id 0) */
	static constexpr int32 WaystoneIdBase = (1 << 29) + (1 << 28) + (1 << 27);
	bool WaystoneOf(FIntPoint Cell, FRDWildPlace& Out) const;
	TSharedPtr<FLookoutCache> WaystoneCache = MakeShared<FLookoutCache>();
	/** the generator's own layers a waystone keeps clear of (its region landmarks): set by it in play, asked on the game thread */
	TFunction<bool(const FVector2D&)> WaystoneVeto;
	/** where two roads meet (Init): the crossroads a scenery kind of Place "crossroads" stands at */
	TArray<FVector2D> Crossroads;
	/** the dry channels cut into the land (Init, from ChannelRules): arroyos and creek beds, slot canyons, crevasses, fissures; each a
	 *  line of points, its width and depth (metres) and its kind (ChannelRules' index); its segments hashed on their own (ChanHash:
	 *  2 km cell -> index << 16 | segment), apart from the rivers' (whatever reads SegHash takes a river for water) */
	struct FChannel { TArray<FVector2D> P; float W = 10.f; float D = 3.f; float Wall = 0.5f; int32 Kind = 0; FBox2D Box; };
	TArray<FChannel> Channels;
	TMultiMap<FIntPoint, uint32> ChanHash;
	/** the channel nearest a point within its reach: its index (-1 none), its distance from the middle line and how far along (0-1) */
	int32 NearestChannel(double X, double Y, double& Dist, double& Along) const;
	/** a kind of channel: "biomes=a,b;n=<per region cell>;len=lo-hi;w=lo-hi;d=lo-hi;wall=<0 a soft trough .. 1 sheer walls>;turn=<deg a
	 *  20 m step>;name=.." (set before Init from the generator's WildChannelRules) */
	TArray<FString> ChannelRules;
	TArray<FString> ChannelNames;
	void MakeChannels();
	TArray<FRDWildPlace> QuestPlaces;
	/** a quest goal's place ("wild:wolves" -> the den), or null */
	const FRDWildPlace* QuestPlaceFor(const FString& Goal) const;

	// ---- the noise (public for the map and the chunks)
	static float Perlin(double X, double Y, uint32 S);
	/** the list of 2026-11-11: the groves of an open land at a point (metres): 1 in a cluster of trees (60-150 m across) or a strip
	 *  of them (about 15 m wide, broken), 0 between them, and 0 over the clearings (large areas a few hundred metres across) */
	float Grove(double X, double Y) const;
	/** the list of 2026-11-11 ("in graymourne, the terrain should be shoreline, with the water extending out into an ocean"): set
	 *  before Init (the generator's bPortWaterOpen): the port stands on its coast, its harbour open to the sea, and the land and
	 *  sea round it are lifted so the sea is at the harbour's water (PortLift); its coast blends in wider (Blend) */
	bool bPortSea = false;
	// ---- the list of 2026-12-17, PR 13a (RDList29l.cpp): lava rivers and pools in the volcanic biomes (Volcano, Caldera, LavaField shapes),
	// made at Init after the rivers, lakes and ponds are hashed, behind bLava29 (set before Init from rd.Lava29, as bPortSea is; false: none,
	// the world as before). The save's world version counts it with PR 11's pools (URDSaveGame::WorldVersionFor29: 8 with both)
	bool bLava29 = false;
	/** a lava river: its line (world m), its width and running length at each point; Pool the pool it ends in (-1 none) */
	struct FLavaRiver29 { TArray<FVector2D> P; TArray<float> W; TArray<float> L; FBox2D Box = FBox2D(ForceInit); int32 Pool = -1; };
	/** a lava pool: its middle, radius (its edge wavers by a noise, LavaPoolR29), the lava's level (m) and its noise's seed */
	struct FLavaPool29 { FVector2D C = FVector2D::ZeroVector; float R = 10.f; float Level = 0.f; uint32 Shape = 0; };
	TArray<FLavaRiver29> LavaRivers29;
	TArray<FLavaPool29> LavaPools29;
	TMultiMap<FIntPoint, uint32> LavaSegHash29;          // (HashM cells) river << 16 | segment
	TMultiMap<FIntPoint, int32> LavaPoolHash29;
	FString LavaStats29;
	void MakeLava29();
	/** a pool's edge at a point (m) */
	float LavaPoolR29(const FLavaPool29& Pl, double X, double Y) const;
	/** the lava rivers' and pools' shares at a point (0-1 each); OutRiver / OutSeg the nearest river's index and segment (-1 none) */
	void LavaShare29(double X, double Y, float& OutRiver, float& OutPool, int32* OutRi = nullptr, int32* OutSeg = nullptr) const;
	/** whether a point lies in a lava river or pool grown by MarginM (the monsters' keep-out; the cones' gullies are not asked) */
	bool LavaAt29(double X, double Y, float MarginM = 0.f) const;
	/** whether a lava river or pool comes within RadiusM of a point (a place's, a structure's, a point of interest's or a scenery's footprint:
	 *  the distance to the rivers' segments and the pools' circles, pure; false in a world made without them) */
	bool LavaNear29(double X, double Y, double RadiusM) const;
	/** the ground under the lava (Feature's): a pool's floor at its level, its bank eased; a river's shallow trough. The shares out */
	float LavaFeature29(double X, double Y, float H, float& OutRiver, float& OutPool) const;
	/** whether fresh water (a river, a lake, a pond) or the sea lies within M metres (Init's: the lava keeps off water) */
	bool NearWater29(const FVector2D& P, double M) const;
	/** the list of 2026-12-17, PR 11 (RDList29j.cpp; "marshes do not appear to wet at all, they should have more wet spots and places
	 *  that are still water"): set before Init from rd.Marsh29 (the save's world version 8): the marshes' pools, wider, deeper (to
	 *  wade, up to 1 m) and in the walked ground too, and their wet spots (FRDWSample::Marsh29). Off: list 28's marshes */
	bool bMarsh29 = false;
	/** the marshes' ground at a point (m): H (the land after the coast) lowered under a pool; its still water's face (or -1e9) and
	 *  kind 5 in OutWater / OutKind, the wet share in OutWet. Marsh is the marsh shapes' weight there. One function for LandHeight
	 *  (walked, roads, rivers) and Sample (drawn) */
	float MarshPools29(double X, double Y, float Marsh, float H, float* OutWater, float* OutWet) const;
	/** whether the pools are on here and now (bMarsh29, and no FRDWNoMarsh29 on this thread) */
	bool Marsh29On() const;
	// ---- the list of 2026-11-20's seventh phase (RDList15f.cpp): the villages' terraces (the generator's bVillageTerraces15), on only
	// once Init has made the world (its roads are made from heights before every place is final)
	bool bTerraces15 = false, bTerracesReady = false;
	bool bTerraceGroundOff = false;          // (the probe's -NoTerraces: the villages placed and laid out the same, the ground left as the land)
	/** how far from a village's middle its ways start (the list of 2026-11-20: past its outer ring of pads, 63 m, and the road bed's own
	 *  easing: a bed run through the pads, the land's coarse height smoothed, stood up to 58 m off a mountain village's terraces) */
	double VillageWayInsetM() const { return bTerraces15 ? 85.0 : 45.0; }
	TMultiMap<FIntPoint, FVector2D> VillageDots15;          // (the villages' middles while the minor roads are made: ways keep 100 m clear of them)
	static constexpr int32 VillageHousesMin = 8;
	static constexpr int32 VillageHousesMax = 15;
	static constexpr float TerraceMaxStepM = 7.f;
	static constexpr float TerraceRampRun = 3.f;
	static constexpr float VillageInnerRingM = 36.f;          // (the slots' rings round the square)
	static constexpr float VillageOuterRingM = 60.f;          // (an 8 m yard between the rings: at 55 m an outer house's door faced an inner house's back 3 m off, up 1.4 m in a metre)          // (a door side's earth ramp: metres along for a metre up)          // (a village whose pads would stand more than this off the land is not placed)
	/** a village's pads (no heights): its square, then 8 to 15 of its 15 slots (seven on a ring at 33 m, eight at 55 m, facing the
	 *  square) where a house can stand (the land within TerraceMaxStepM of the pad's middle over it, no water), in order; the number
	 *  of slots that can (from the place's own hash: its count and jitters drawn whatever the land) */
	int32 VillageSlots(const FRDWildPlace& V, TArray<FRDWPad>* Out) const;          // (Out: the square and the slots kept, their heights as tested)
	/** the terraces of the village of the place cell holding (X, Y), worked out once a cell (null where none) */
	TSharedPtr<const FRDWTerraces> TerracesAt(double X, double Y) const;
	/** the cell's village's terraces recorded where the village is placed (PlacesInCell), so the pads are those its placing tested:
	 *  the places are made during Init, before the minor roads whose beds change the ground (worked out afterwards, two of six
	 *  villages placed had no pads) */
	void StoreTerraces(FIntPoint Cell, const FRDWildPlace* V, const TArray<FRDWPad>* Pads) const;
	uint32 TerraceGen = 0;          // (counted up at each Init: a thread's last cell asked for is kept by it)
	/** the ground with no terraces, before the port's lift (Feature's frame) */
	float NaturalHeight(double X, double Y) const;
	/** where a pad's height is read: a house's front door's edge, the square's middle */
	static FVector2D PadRef(const FRDWPad& Pd);
	/** a sample's height with the terraces: H on a pad, eased to the land over its band (a door side's ramp, a long side's wall); Terrace 0-1 */
	float ApplyTerrace(double X, double Y, float H, float& Terrace) const;
	struct FTerraceCache { FCriticalSection Lock; TMap<FIntPoint, TSharedPtr<const FRDWTerraces>> Cells; };
	TSharedPtr<FTerraceCache> TerraceCache = MakeShared<FTerraceCache>();
	FVector2D PortSite = FVector2D(1e12, 1e12);
	float PortLiftM = 0.f;
	/** how much the land and the sea are lifted at a point (metres): PortLiftM within 2.5 km of the port, easing to 0 by 40 km */
	float PortLift(double X, double Y) const;
	/** the port plan's harbour (RDTownPlan.cpp's bPort) in its frame's tiles: from PortHarbourDepthTiles before the frame's far
	 *  edge to it, PortHarbourSideTiles in from each side; the frame PortFrameMarginTiles in from the section's edge, a tile
	 *  PortTileM; the frame's G 0 puts the sea at +X. The world's sea bed out of the harbour's mouth is cut by the same numbers */
	static constexpr int32 PortHarbourDepthTiles = 26;
	static constexpr int32 PortHarbourSideTiles = 24;
	static constexpr int32 PortFrameMarginTiles = 4;
	static constexpr float PortTileM = 3.f;
	/** the swimming's depths (cm), one set (2026-11-12; PR #53's review: they must change together): she swims once her feet are
	 *  SwimDepthCm under the face (the generator's SwimDepth's default), so every swum floor lies deeper than that and its 15 cm
	 *  way out: the wilds' floor under deep water down to SwimFloorWildCm (RDWildChunk.cpp), the open harbour's floor
	 *  SwimFloorHarbourCm under its water (RDPort.cpp's HarbourFloorZ), and the bed out of the harbour's mouth SwimBedMouthCm
	 *  under the sea at the section's edge (RDWildWorld.cpp), so the harbour's floor and the wilds' meet there */
	static constexpr float SwimDepthCm = 120.f;
	static constexpr float SwimFloorWildCm = 145.f;
	static constexpr float SwimFloorHarbourCm = 140.f;
	static constexpr float SwimBedMouthCm = 150.f;
	static_assert(SwimFloorWildCm > SwimDepthCm + 15.f && SwimFloorHarbourCm > SwimDepthCm + 15.f, "a swum floor deeper than the swim's start and its way out");
	static_assert(SwimBedMouthCm >= SwimFloorWildCm && SwimBedMouthCm >= SwimFloorHarbourCm, "the mouth's bed under both floors it joins");
	/** the land's height over the shore scaled down round the port (35 % within 9 km, the whole by 30 km): the uplands rise
	 *  from its coast over kilometres (LandHeight and Sample alike, before the coast) */
	float PortFlatten(double X, double Y, float H) const;
	static float Fbm(double X, double Y, double Freq, int32 Oct, uint32 S, float Gain = 0.5f);
	static float Ridged(double X, double Y, double Freq, int32 Oct, uint32 S);
	static uint32 Hash(int32 X, int32 Y, uint32 S);
	static float Rand01(int32 X, int32 Y, uint32 S) { return (Hash(X, Y, S) & 0xFFFFFF) / 16777216.f; }

private:
	float ShapeHeight(int32 B, double X, double Y, const FVector2D& Site, bool bDetail) const;
	float LandRelief(double X, double Y, bool bDetail, const int32* Bi, const float* W, int32 N) const;
	/** the list of 2026-12-14, PR 4 (RDList28b.cpp): a biome's swales and drainage lines at a point (m, unweighted), one function for
	 *  LandHeight (walked) and Sample (drawn); 0 for a biome with neither */
	float SwaleDrain28(int32 B, double X, double Y) const;
public:
	/** the drainage lines' depth alone at a point (m, the regions' weights applied): RDWildProbe's measure */
	float DrainDepth28(double X, double Y) const;
private:
	float LandHeight(double X, double Y, bool bDetail, int32* OutB = nullptr, int32* OutB2 = nullptr, float* OutW = nullptr, float* OutC = nullptr, float* OutFarm = nullptr) const;
	void AssignBiomes();
	void PlaceTowns();
	void MakeRivers();
	void MakeLakes();
	void MakeRoads();
	void MakeQuestPlaces();
	void MakeCrossroads();
	/** the list of 2026-11-16's fourteenth phase (RDWildRoads14.cpp): the minor roads, dirt, to every village (down to the major roads),
	 *  place, structure and farmstead near a road; they took the tracks' place (the crossroads are where they leave a major road) */
	void MakeMinorRoads();
	bool MinorPath(const FVector2D& A, const FVector2D& B, uint32 Sk, const TMultiMap<FIntPoint, FVector2D>& Dots, const FVector2D& OwnA, const FVector2D& OwnB, TArray<FVector2D>& Out) const;
	void MakeSigns();
	/** where a major road runs within 30 m of an earlier one (two roads out of one gate: Brokenspire's to Ashenreach and to Vel Morrath ran
	 *  side by side 7 m apart for kilometres), it takes the earlier one's line and bed, eased in over 30 to 60 m */
	void MergeMajorRoads();
	void HashSegments();
	float Feature(double X, double Y, float H, FRDWSample* S) const;   // rivers, lakes, ponds, roads, towns on H
	int32 Biome(const TCHAR* Name) const { const int32* I = BiomeIndex.Find(Name); return I ? *I : 0; }
};

/** a wild animal (the user's list of 2026-11-04; RDWildLife.cpp): the generator's WildFauna kind on its clips, no controller.
 *  It stands, grazes and walks about where it was put; when she comes within its own flee distance (1-3 m) it runs off
 *  away from her for a while, then calms and grazes again. It keeps to the ground (the world's height) and to dry land. */
UCLASS()
class CLAUDE_UE5_API ARDWildAnimal : public AActor
{
	GENERATED_BODY()
public:
	ARDWildAnimal();
	void Init(ARDDungeonGenerator* InGenerator, int32 InDef, uint32 InSeed);
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Wild") int32 Def = -1;
	/** 0 standing, 1 grazing, 2 walking, 3 fleeing */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild") int32 GetState() const { return State; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild") float GetFleeDistance() const { return FleeR; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild") int32 GetTimesFled() const { return Fled; }
	FVector Home = FVector::ZeroVector;
	// ---- the list of 2026-11-07: "player should be able to kill the animals wandering in the wilderness and get appropriate
	// crafting materials from them": her blows and bolts hurt it (its kind's Health), struck it runs off; at 0 it falls on its
	// side where it stood and its things lie by it (its kind's Drops, taken with F as a harvest); the body goes after a while
	/** a blow or bolt of Dmg from From: true when it kills */
	bool TakeHit(float Dmg, const FVector& From);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild") bool IsDead() const { return bDead; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild") float GetHealth() const { return Health; }
	/** its body's middle (world) and how far round it a blow or a bolt meets it */
	FVector BodyCenter() const;
	float BodyRadius() const;
	float Health = 1.f, DeadAt = -1.f, FallYaw = 0.f;
	bool bDead = false;
	/** the list of 2026-11-14 (a herd's migration, its stampede): walked or run toward To for Seconds, as its own wandering does; a herd's
	 *  beast (HerdId >= 0) keeps to its herd and is not dropped with the loose animals round her */
	void Drive(const FVector& To, bool bRun, float Seconds);
	int32 HerdId = -1, HerdIndex = -1;
	/** a herd's beast far from her rests: its tick and its body's off (TickWildScenery13) */
	void SetDormant(bool bDormant);
	bool bDormant = false;
protected:
	virtual void Tick(float Dt) override;
private:
	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<class USkeletalMeshComponent> Body;
	UPROPERTY(Transient) TObjectPtr<ARDDungeonGenerator> Gen;
	FRandomStream R;
	int32 State = 0, Fled = 0;
	float Until = 0.f, FleeR = 200.f;
	FVector To = FVector::ZeroVector;
	UAnimationAsset* CurAnim = nullptr;
	void SetState(int32 S, float Now, const FVector& Away = FVector::ZeroVector);
	void Play(UAnimationAsset* A, float Rate);
};

/** one chunk of the wilderness: its ground (a procedural mesh with collision), its water, its plants and rocks, its places'
 *  props. Made by ARDDungeonGenerator::TickWild from data a worker thread computed, destroyed when she is far. */
UCLASS()
class CLAUDE_UE5_API ARDWildChunk : public AActor
{
	GENERATED_BODY()
public:
	ARDWildChunk();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UProceduralMeshComponent> Ground;
	/** the list of 2026-11-20 (item 22): the hearths of its houses and farmhouses, heard crackling (Env.Hearth) as the dungeon's are */
	TArray<FVector> HearthPoints15;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UProceduralMeshComponent> WaterMesh;
	/** the plants and rocks, one component per mesh */
	UPROPERTY() TArray<TObjectPtr<UHierarchicalInstancedStaticMeshComponent>> Foliage;
	/** those that are only round her (grass): made and dropped as she comes and goes */
	UPROPERTY() TArray<TObjectPtr<UHierarchicalInstancedStaticMeshComponent>> NearFoliage;
	/** the places' monsters (destroyed with it) */
	UPROPERTY() TArray<TObjectPtr<AActor>> Props;
	/** the places' props (its components) */
	UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> PlaceProps;
	UPROPERTY(BlueprintReadOnly) FIntPoint Coord = FIntPoint::ZeroValue;
	UPROPERTY(BlueprintReadOnly) int32 Instances = 0;
	/** of those, the trees (the test checks every biome whose table has trees has some) */
	UPROPERTY(BlueprintReadOnly) int32 Trees = 0;
	UPROPERTY(BlueprintReadOnly) int32 Triangles = 0;
	UPROPERTY(BlueprintReadOnly) bool bNear = false;
	UPROPERTY(BlueprintReadOnly) bool bCollisionOn = false;
	/** still being made over frames (the generator's WildBuilding): its near plants wait */
	UPROPERTY(BlueprintReadOnly) bool bMaking = false;
	/** the ground's collision (hidden, BlockAll, the whole 2 m grid); cooked on a worker unless she was running fast when it was asked */
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> GroundCollision = nullptr;
	/** the list of 2026-11-22's third phase: the drawn ground's every-n-th vertex (1, 2, 4), the ticket it was asked at (a ground-only job
	 *  for an older chunk of the same place is not applied), a ground-only job on its way */
	UPROPERTY(BlueprintReadOnly) int32 DrawEvery16 = 1;
	int32 Ticket16 = 0, RegridSeq16 = 0;
	bool bRegrid16 = false;
	/** the list of 2026-11-10: its houses' doors (a leaf on its hinge: F opens and shuts it) and its houses (their insides) */
	struct FDoor
	{
		TWeakObjectPtr<USceneComponent> Pivot; FVector At = FVector::ZeroVector; FVector Out = FVector::ForwardVector; float OutYaw = -90.f; float OpenYaw = -90.f; float Alpha = 0.f; float Target = 0.f;
		/** the list of 2026-11-11's fourth phase: a container (AddWildBox): its lid or doors turn about Axis from Closed by Angle
		 *  (a wardrobe's second door Pivot2); its kind, the key the game keeps it looted under, what it gives */
		bool bBox = false;
		TWeakObjectPtr<USceneComponent> Pivot2;
		FVector Axis = FVector::RightVector; FQuat Closed = FQuat::Identity, Closed2 = FQuat::Identity; float Angle = 0.f, Angle2 = 0.f;
		FName Kind; int64 Key = 0; FString Loot;
		/** the list of 2026-12-03 (RDList22f.cpp): a palisade gate's half width along its line (F's reach is measured to the passage's
		 *  line, not its middle, and it is found whether or not its chunk is near her: a village's chunk can lie 250 m from its gate); 0
		 *  for every other door */
		float Span = 0.f;
	};
	TArray<FDoor> Doors;
	struct FHouse { FVector C = FVector::ZeroVector; FVector2D H = FVector2D::ZeroVector; float Yaw = 0.f; int32 Doors = 0; int32 Furniture = 0; int32 PropsGone = 0; bool bLit = false; float FloorZ = 0.f; FString Of;
		// (the list of 2026-11-20's eighth phase: its beds (each bed's middle on the floor, its yaw: the foot +X) and its first door, outside
		// on the ground and inside on the floor, for a household (RDList15g.cpp))
		TArray<FTransform> Beds15; FVector DoorOut15 = FVector::ZeroVector, DoorIn15 = FVector::ZeroVector; bool bDoor15 = false;
		// (the list of 2026-12-17, PR 4 (RDList29c.cpp): the household's walk point, past its first door's flight's foot (DoorOut15 with no
		// flight or rd.Steps29 0); DoorOut15 stays the door's own point (its lamp: PR #288's review))
		FVector DoorFoot29 = FVector::ZeroVector;
	FVector RoomC15 = FVector::ZeroVector;          // (the room's middle, on the floor (PR #100's review: its mesh's origin is not it))
	};
	TArray<FHouse> Houses;
	/** ground kept clear of plants (a house's inside): its middle and half sizes (cm, the chunk's frame) and its yaw; the near grass
	 *  made as she comes leaves it out */
	struct FClear
	{
		FVector2D C = FVector2D::ZeroVector; FVector2D H = FVector2D::ZeroVector; float Yaw = 0.f;
		bool Contains(const FVector& L, float Pad = 0.f) const
		{
			const FVector2D D(L.X - C.X, L.Y - C.Y);
			const float S = FMath::Sin(FMath::DegreesToRadians(-Yaw)), Co = FMath::Cos(FMath::DegreesToRadians(-Yaw));
			return FMath::Abs(D.X * Co - D.Y * S) <= H.X + Pad && FMath::Abs(D.X * S + D.Y * Co) <= H.Y + Pad;
		}
	};
	TArray<FClear> Clears;
	bool IsClear(const FVector& Local) const;
	/** the list of 2026-11-16's fifth phase: its stations (the alchemist's and librarian's tables, a farmhouse's oven): where each
	 *  stands (world cm), its yaw, its kind ("Alchemist", "Librarian", "Oven") and its place's or farm's id (a farm taken away takes
	 *  its own) */
	struct FStation14 { FVector At = FVector::ZeroVector; float Yaw = 0.f; FName Kind; int32 Owner = -1; TWeakObjectPtr<class UPrimitiveComponent> Comp; };
	TArray<FStation14> Stations14;
	/** the list of 2026-12-17, PR 4 (RDList29c.cpp): its houses' and farm buildings' step cubes (each a box: its middle and turn, its half
	 *  sizes in cm as the scale) and their flights (the foot on the ground past the last step, the top of the step by the door) */
	TArray<FTransform> Steps29;
	struct FStair29 { FVector Foot = FVector::ZeroVector, Top = FVector::ZeroVector; };
	TArray<FStair29> Stairs29;
	virtual void Destroyed() override;
};

/** the list of 2026-12-28: a chunk's plant groups registered when all its plants are in them (RDDegen28.cpp, rd.PlantsFull34): Hold instead of RegisterComponent, Done after the last */
void RDPlantsHold34(UHierarchicalInstancedStaticMeshComponent* H);
void RDPlantsDone34(const TArray<TObjectPtr<UHierarchicalInstancedStaticMeshComponent>>& Hs);
/** the list of 2026-12-28, PR 15: a small point of interest whose spot a steppe pool took (its props within 10 m of the water): not laid, not listed (RDList34h.cpp) */
bool RDPool34Drowns(const FRDWildWorld& W, const FVector2D& M);
