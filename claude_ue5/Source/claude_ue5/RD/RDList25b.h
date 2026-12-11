// The user's list of 2026-12-07 (docs/improvements25.txt; the plan docs/improvements25_plan.md), PR 2: animation and mesh settings for the
// towns' people (RDList25b.cpp). Every NPC body of the towns (the squares' crowd, the townsfolk and the squares' workers, the square's
// performers) is a URDNpcMesh25: a skinned mesh of the AnimationBudgetAllocator plugin's budgeted kind, registered with the world's
// allocator as it begins play (its parts (clothes, heads, hair on its pose) are the same class, never registered: they follow the body's
// pose and take its bounds). Each item is a switch of its own, so it can be measured with and without:
//   rd.AnimBudget25  the animation budget allocator (a.Budget.Enabled follows it; a.Budget.BudgetMs from the scalability groups'
//                    ViewDistanceQuality, Config/DefaultScalability.ini); the nearest at full rate (never skipped), the rest by distance
//   rd.URO25         update-rate optimisation's distance factors from rd.URODist25 and interpolation of skipped frames, where the budget does
//                    not drive a body (with the budget on the engine turns URO off for a registered body: the allocator replaces it)
//   rd.FixedBounds25 a body's bounds a box measured on its clips (970 bounds: the generator's NpcBounds25), not its physics bodies each frame
//   rd.NpcShadow25   townsfolk and workers past this many metres cast no dynamic shadow (0: always cast); rd.Contact25 the sun's contact shadows
#pragma once

#include "CoreMinimal.h"
#include "SkeletalMeshComponentBudgeted.h"
#include "RDList25b.generated.h"

class USkeletalMesh;
class UAnimationAsset;
class ARDDungeonGenerator;

/** 970 bounds: a body's box over a clip (Clip none: over every clip measured), in the mesh's own space (unscaled), its parts in it */
USTRUCT(BlueprintType)
struct FRDNpcBounds25
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USkeletalMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Clip = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector Min = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector Max = FVector::ZeroVector;
	/** the poses measured */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Samples = 0;
};

/** what an NPC body is (the rules differ a little) */
enum class ERDNpc25 : uint8 { Crowd = 0, Folk = 1, Fig = 2 };

/** an NPC's skinned body (or one of its parts): budgeted, its bounds a measured box while one is set */
UCLASS()
class CLAUDE_UE5_API URDNpcMesh25 : public USkeletalMeshComponentBudgeted
{
	GENERATED_BODY()
public:
	URDNpcMesh25(const FObjectInitializer& ObjectInitializer);
	virtual FBoxSphereBounds CalcBounds(const FTransform& LocalToWorld) const override;
	/** a part (on a body's pose): never registered with the allocator; its bounds the body's box while the body has one */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "RandomDungeon|List25") bool bPart25 = false;
	/** the measured box (the mesh's space) used for the bounds; off: the engine's own bounds */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "RandomDungeon|List25") bool bFixedOn25 = false;
	UPROPERTY(Transient, BlueprintReadOnly, Category = "RandomDungeon|List25") FBox FixedBox25 = FBox(ForceInit);
	/** the box set (none: off) */
	void SetFixedBox25(const FBox* Box);
	/** the list of 2026-12-07, PR 3 (RDList25c.cpp): idle in the pool (hidden, its tick off, not under the budget): the pass leaves it be */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "RandomDungeon|List25") bool bPooled25 = false;
	/** times it was taken from the pool (0: made for its first holder) */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "RandomDungeon|List25") int32 PoolUses25 = 0;

	/** URO's distance factor taken from the camera's distance (rd.UROOwn25): the renderer's (MaxDistanceFactor, the screen radius squared)
	 *  is written only in a frame whose main view draws the body (GetViewRelevance), and held from the last such frame otherwise: a body that
	 *  came near off screen, or one drawn only in the frames the renderer skipped it, kept a far rate while near (R25b: a townsperson 14 m off
	 *  at rate 4 for a whole probe). Set by the generator's pass every frame from the camera; below 0: the renderer's own */
	virtual bool UpdateLODStatus() override;
	float OwnDistFactor25 = -1.f;
	/** the renderer's own factor as last read in UpdateLODStatus (tests: the two side by side) */
	float EngineDistFactor25 = 0.f;
	/** the list of 2026-12-09, PR 4 (RDList26d.cpp): a crowd member's body whose member walks now (set by the crowd's band pass); the budget's
	 *  pass floors its significance and forces interpolation */
	bool bWalk26 = false;

	/** 970 bounds: the box of a mesh's bones (its own space) over a clip, evaluated on the CPU at Samples moments (no component, no pose
	 *  drawn, nothing made): [min x, y, z, max x, y, z], empty when the clip is no sequence or its skeleton is not the mesh's nor compatible */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") static TArray<float> NpcBoneBox25(USkeletalMesh* Mesh, UAnimationAsset* Clip, int32 Samples);
	/** 970 bounds: how far the skin reaches past the bones (cm) on each side: the body's and its parts' imported bounds past the body's
	 *  reference-pose bone box, [-x, -y, -z, +x, +y, +z] (each 0 or more) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") static TArray<float> NpcSkinMargin25(USkeletalMesh* Mesh, const TArray<USkeletalMesh*>& Parts);
	/** 970 bounds: the reference pose's bone box (the mesh's space), [min x, y, z, max x, y, z] (empty: no skeleton) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") static TArray<float> NpcRefBoneBox25(USkeletalMesh* Mesh);
};

/** a body for an NPC (registered with the budget as it begins play) and a part on its pose (not registered) */
URDNpcMesh25* RDNewNpcBody25(UObject* Outer);
URDNpcMesh25* RDNewNpcPart25(UObject* Outer);
/** after the body's mesh is set and it is registered: kept in the list the generator's pass (Tick25b) sets every rule from */
void RDSetupNpc25(USkeletalMeshComponent* Body, ERDNpc25 Kind);
/** the budget drives the body (rd.AnimBudget25 on and the body budgeted): its own tick interval must stay 0 (the allocator throttles; a tick
 *  interval under it loses the time of the frames it was queued for: AccumulatedDeltaTime is reset when it is queued, ticked or not) */
bool RDNpcBudgeted25(const USkeletalMeshComponent* C);
