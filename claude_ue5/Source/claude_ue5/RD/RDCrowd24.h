// The user's list of 2026-12-05 (docs/improvements24.txt; the plan docs/improvements24_plan.md), PR 6: a market-day crowd in every city's
// square. ARDCrowd24 is one light actor a square: its members are components of it (a skinned body, its parts on the body's pose, no
// controller, no movement component, no townsfolk rules), each walking a line laid ahead of time across the square's free tiles and
// standing to browse or talk on a timer. Decisions in one pass five times a second; a frame only moves them along their lines. Bands by
// distance and sight every 0.25 s: near full, middle slower, far frozen, very far a pre-posed instance or not drawn.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RDTypes.h"
#include "RDCrowd24.generated.h"

class ARDDungeonGenerator;
class ARDSection;
class USkeletalMeshComponent;
class UCapsuleComponent;
class UInstancedStaticMeshComponent;

/** a member of the crowd */
USTRUCT()
struct FRDCrowdMember24
{
	GENERATED_BODY()
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Body = nullptr;
	UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> Parts;
	/** its look (an index of the generator's CrowdLooks24), its number (its draws' hash), how many draws it has made */
	int32 Look = -1; int32 Id = 0; uint32 Draws = 0;
	/** 0 walking its line, 1 browsing (a stand), 2 talking, 3 standing */
	uint8 State = 3;
	/** what its line goes to: 0 a stand, 1 the well, 2 a road's mouth, 3 a free tile */
	uint8 Goal = 3;
	TArray<FVector> Line; int32 Seg = 0;
	float Speed = 110.f, ClipSpeed = 150.f;
	/** standing until (game seconds); the yaw it faces while standing */
	float Until = 0.f; float FaceYaw = 0.f;
	/** 1 shown, 0 gone; +1 fading in, -1 out; its slots in faded copies */
	float Fade = 1.f; int8 FadeDir = 0; bool bFadeMats = false;
	FVector Pos = FVector::ZeroVector; float Yaw = 0.f;
	/** the band (0 near, 1 middle, 2 far frozen, 3 very far (instanced or not drawn), 4 dormant), its shadow, drawn, instanced, on screen */
	uint8 Band = 255; bool bShadow = false, bHidden = false, bInst = false, bOnScreen = false, bBlocked = false;
	int32 Capsule = -1; float Dist = 0.f;
	/** the clip playing: 0 idle, 1 walk, 2 talk, 3 clap (PR 8) */
	int8 Clip = -1;
	/** PR 8 (RDList24h.cpp): drawn to a ring round a performer or a preacher (its tag; -1 none), its place in the ring and the ring's
	 *  middle, until when it watches, whether it claps (and when it next starts or stops) */
	int32 Ring = -1; FVector RingAt = FVector::ZeroVector, RingMid = FVector::ZeroVector; float RingUntil = 0.f; bool bClap = false; float ClapAt = 0.f;
};

UCLASS()
class CLAUDE_UE5_API ARDCrowd24 : public AActor
{
	GENERATED_BODY()
public:
	ARDCrowd24();
	/** a frame of the crowd, from the generator's tick (q24: made at the town's entry, the actor's own tick left its number at 2 of 45 for 60 s;
	 *  stepped by the generator, which ticks every frame of a town) */
	void Step(float Dt);
	/** for the square of section S (its city's looks, the town's seed) */
	void Init(ARDDungeonGenerator* InGen, ARDSection* InSection, const FString& InCity, const TArray<int32>& InLooks, const TArray<float>& InWeights, uint32 InSeed);
	/** every member gone at once (no fade) */
	void Clear();

	TWeakObjectPtr<ARDSection> Section;
	TWeakObjectPtr<ARDDungeonGenerator> Gen;
	FString City;
	TArray<int32> Looks; TArray<float> Weights;
	uint32 TownSeed = 0;

	UPROPERTY() TArray<FRDCrowdMember24> Members;
	/** the far band's instances: one component a (look, pose), made as needed (index: look slot * 3 + pose) */
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Isms;
	/** the capsules near her (a pool, moved onto the nearest within 6 m) */
	UPROPERTY() TArray<TObjectPtr<UCapsuleComponent>> Capsules;

	/** the square's waypoints */
	TArray<FVector> PStalls, PWells, PMouths, PFree; TArray<float> PStallYaw;

	// (what the tests read)
	int32 Bands[5] = { 0, 0, 0, 0, 0 };
	/** FadedSlots: slots put in faded copies since it was made (a count of fades); FadedNow: slots drawn in a faded copy now, read off the
	 *  bodies each band pass (the PR 6 run's 267 at a steady noon was the first) */
	int32 Shadows = 0, Instances = 0, CapsOn = 0, FadingIn = 0, FadingOut = 0, LinesMade = 0, LinesRefused = 0, FadedSlots = 0, FadedNow = 0, FadedNowSteady = 0;
	double PassMs = 0.0, BandMs = 0.0;
	int32 Want = 0;
	float BornAt = 0.f;
	int32 Made = 0;
	/** (tests) frames stepped, decision passes, members it could not place; filled: the hour's number reached once since it was made (a
	 *  load's quick fill (two each 0.12 s, the leavers gone at once) only until then: q24's dusk ran it 4 s after a rebuild, two at a time) */
	int32 Steps = 0, Passes = 0, AddFails = 0; bool bFilled = false;
	bool bDormant = false;

	FString MemberLine(int32 I) const;

	// ---- PR 8 (RDList24h.cpp): rings of onlookers
	/** up to WantN members (two more a call at most: new ones come a few at a time) sent to stand round At at Radius cm, in the half facing
	 *  FaceYaw, watching for Secs seconds once there (clapping when bClap) and then drifting off; how many have the tag now */
	int32 Gather24(int32 Tag, const FVector& At, float FaceYaw, float Radius, int32 WantN, FVector2D Secs, bool bClap);
	/** the tag's members let go (those standing drift off, those on their way go on as to a free tile) */
	void Release24(int32 Tag);
	/** the tag's members standing in the ring now (their places) */
	int32 Watching24(int32 Tag, TArray<FVector>* Where = nullptr) const;
	/** members drawn to rings so far, and let go (tests) */
	int32 Gathered24 = 0, Drifted24 = 0;
	/** calls that found no place for one more, ways to a ring's place refused (tests) */
	int32 RingNone24 = 0, RingNoWay24 = 0;
	/** ring places no member found a way to, by tag (not offered again until RingBadReset24) */
	TMap<int32, TArray<FVector>> RingBad24; float RingBadReset24 = 0.f;

	/** the stage's bake (963 squares24 crowd): a skinned body posed at a clip's moment (its parts on its pose), for Geometry Script's copy */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") static bool PoseForBake24(USkeletalMeshComponent* Body, const TArray<USkeletalMeshComponent*>& Parts, UAnimationAsset* Anim, float Time);

private:
	float PassClock = 0.f, BandClock = 0.f, ChangeAt = 0.f;
	void Pass(float Now);
	void BandPass(float Now);
	bool AddMember(float Now, bool bEdge);
	void RemoveMember(int32 I);
	/** a new line from where it stands; false: none found (it stands a while) */
	bool MakeLine(FRDCrowdMember24& M, float Now);
	/** a line from where it stands to To (straight or over the square's free tiles), facing Face there; false: no way */
	bool SendTo24(FRDCrowdMember24& M, FVector To, float Face, uint8 Goal);
	void Arrive(FRDCrowdMember24& M, float Now);
	void SetClip(FRDCrowdMember24& M, int8 Clip);
	void PlaceBody(FRDCrowdMember24& M);
	void RestoreLook(FRDCrowdMember24& M);
	void ApplyBand(FRDCrowdMember24& M, uint8 B);
	UInstancedStaticMeshComponent* IsmFor(int32 LookSlot, int32 Pose);
	int32 LookSlot(int32 Look) const { return Looks.IndexOfByKey(Look); }
	uint32 Hash(const FRDCrowdMember24& M, uint32 Salt) const;
	float Rand01(FRDCrowdMember24& M, uint32 Salt);
};
