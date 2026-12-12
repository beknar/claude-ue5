// The user's list of 2026-12-05 (docs/improvements24.txt; the plan docs/improvements24_plan.md), PR 6: a market-day crowd in every city's
// square. ARDCrowd24 is one light actor a square: its members are components of it (a skinned body, its parts on the body's pose, no
// controller, no movement component, no townsfolk rules), each walking a line laid ahead of time across the square's free tiles and
// standing to browse or talk on a timer. Decisions in one pass five times a second; a frame only moves them along their lines. Bands by
// distance and sight every 0.25 s: near full, middle slower, far frozen, very far a pre-posed instance or not drawn (the list of
// 2026-12-09, PR 4: a walker is never frozen while it moves; past 45 m the nearest walkers skinned, the rest held still: RDList26d.cpp).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UObject/ObjectKey.h"
#include "RDTypes.h"
#include "RDList25h.h"
#include "RDCrowd24.generated.h"

class USkeletalMesh;
class ARDDungeonGenerator;
class ARDSection;
class USkeletalMeshComponent;
class UCapsuleComponent;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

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
	/** the clip playing: 0 idle, 1 walk, 2 talk, 3 clap (PR 8), 4 a sack carried, 5 a horse led (PR 7) */
	int8 Clip = -1;
	/** PR 8 (RDList24h.cpp): drawn to a ring round a performer or a preacher (its tag; -1 none), its place in the ring and the ring's
	 *  middle, until when it watches, whether it claps (and when it next starts or stops) */
	int32 Ring = -1; FVector RingAt = FVector::ZeroVector, RingMid = FVector::ZeroVector; float RingUntil = 0.f; bool bClap = false; float ClapAt = 0.f;
	/** PR 7 (RDList24g.cpp): what it is: 0 the crowd, 1 a shopper, 2 a porter, 3 leading a horse, 4 pushing a trolley (Heaven); the clip it
	 *  walks with then (4 sack carry, 5 lead walk) */
	uint8 Kind = 0;
	/** a shopper: its stand (an index of the crowd's ShopStalls24) and its place in the queue (0 the first), its step (1 coming, 2 queued,
	 *  3 haggling, 4 leaving); when its haggling ends, its next raised call, the line over its head until */
	int32 Stall = -1, Slot = -1; uint8 Shop = 0;
	float ShopUntil = 0.f, CallAt = 0.f, SaidUntil = 0.f;
	/** a passer-through (and a leaving shopper): fades out as it comes to its line's end; held still (stepped aside from a cart) until */
	bool bFadeAtEnd = false; float AsideUntil = 0.f;
	/** the thing held (a TownProps name), the horse led and its rope, the trolley and its crate, the line over its head */
	FName HeldName;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Held = nullptr;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Horse = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Rope = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Trolley = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Crate = nullptr;
	UPROPERTY() TObjectPtr<UTextRenderComponent> Text = nullptr;
	/** the horse's origin in its leader's frame (forward, right; eased toward the bit over the fist), the horse's way (its yaw) */
	FVector2D HorseOff = FVector2D(-112.f, 52.f); float HorseYaw = 0.f;
	/** tests: the fist and the bit last placed (world) */
	FVector FistAt = FVector::ZeroVector, BitAt = FVector::ZeroVector;
	/** PR 11 (RDList24k.cpp): people reacting, no FSM: timers and eased numbers. Stepping off her path (its sideways speed now, the times it
	 *  began); a stagger when she ran into it (until, no other until, the way it was pushed, its lean in degrees now); its head and upper body
	 *  turned toward her (degrees now, wanted); a pair talking (the other's id, until, its next line's time, the lines said); a child (kind 6)
	 *  at play (whom it chases: -1 none, -2 her, -3 running off from her; whom it flees; until; no play again until); its voice (0 a man's,
	 *  1 a woman's, 2 a child's, 255 not read yet) */
	float AsideV24 = 0.f; int32 Asides24 = 0;
	float BumpUntil24 = 0.f, BumpCool24 = 0.f, Lean24 = 0.f; FVector BumpAway24 = FVector::ZeroVector;
	float Head24 = 0.f, HeadWant24 = 0.f;
	int32 Pair24 = -1; float PairUntil24 = 0.f, PairNext24 = 0.f; int32 PairSaid24 = 0;
	int32 Chase24 = -1, Flee24 = -1; float ChaseUntil24 = 0.f, CoolPlay24 = 0.f;
	uint8 Gender24 = 255;
	/** a child after her: when its nearing is next checked, how far off her it was then */
	float KidCheck24 = 0.f, KidLastD24 = 0.f;
	FString Said24;
	/** the list of 2026-12-07, PR 10 (RDList25h.cpp): a wanderer (kind 7): its street and lane (indices of the crowd's WanderWays25), its leg
	 *  (0 going out, 1 standing at the far end, 2 coming back, 3 at its place in the square), that place, its trips, when it came */
	int32 Way25 = -1, Lane25 = -1; uint8 Leg25 = 0; FVector Home25 = FVector::ZeroVector; int32 Trips25 = 0; float Born25 = 0.f;
	/** a wanderer's going: since when it has been out of her sight without a break (-1: seen, or not asked yet); watched every frame while set */
	float Unseen25 = -1.f;
	/** the list of 2026-12-09, PR 4 (RDList26d.cpp, rd.FarWalk26): its walk's rule from the band pass (0 none: not walking, or not decided
	 *  since it began; 1 animated in its band; 2 held where it stands (on screen past 45 m beyond rd.FarWalkers26); 3 walking on unseen); the
	 *  far walker's animation applied to its body now; its pre-posed copy (an index of Isms and its instance in it; -1 none) */
	uint8 FarRule26 = 0; bool bFarAnimOn26 = false;
	int32 InstIsm26 = -1, InstIx26 = -1;
	/** (g26g: moved by another's rule (a cart's push) until then: animated whatever the cap, its walk played while it is pushed (the clip it
	 *  had, put back after; -1 none); its body ticking its pose while drawn on screen though its own mesh is hidden by what stands before it */
	float FarMovedUntil26 = -1.f; int8 PushClip26 = -1; bool bTickAlways26 = false;
	/** (t26, w26: its clip's time at the last frame read, and whether it moved on in each of the last frames (a bit each, the newest lowest;
	 *  N of them recorded): a body's animation measured at its clip, not at its tick flag, which the budget turns on and off frame by frame) */
	float PrevClipT26 = -1.f; uint32 AdvBits26 = 0; uint8 AdvN26 = 0;
	/** (y26d: the band its record was begun in: the record starts again when its band changes, so a near body's frames are its frames near
	 *  (y26d's 16 frames reached back to before the camera was moved, when the same bodies stood in the middle band, throttled by design)) */
	uint8 AdvBand26 = 255;
};

/** PR 11 (RDList24k.cpp): a body whose head, neck and upper spine are turned after its animation (the bones' component-space transforms,
 *  rotated about the up axis once the pose is final: OnBoneTransformsFinalized) */
struct FRDReactHead24
{
	TWeakObjectPtr<USkeletalMeshComponent> Body;
	FDelegateHandle Handle;
	/** the turn now (degrees, about the up axis) and the head bone's pose before and after it was last turned (a pose not evaluated again
	 *  since is not turned twice) */
	float Angle = 0.f;
	FQuat Pre = FQuat::Identity;
	FTransform Last = FTransform::Identity;
	bool bApplied = false;
};

/** PR 11: a skeleton's bones turned (the upper spine, the neck, the head: -1 none) and each one's bones below it (itself first) */
struct FRDReactRig24
{
	int32 Bones[3] = { -1, -1, -1 };
	float Weights[3] = { 0.f, 0.f, 0.f };
	TArray<int32> Sub[3];
	int32 Num = 0;
	FName HeadName;
};

/** PR 11: an overheard line (963 barks: SourceArt/list24/barks24.json) */
struct FRDBark24
{
	int32 N = 0;
	FString Kind, City, Text;
	uint8 Gender = 0;
	FName Key;
};

/** the list of 2026-12-07, PR 6 (RDList25e.cpp): a covered wagon's parts and its running state (a cart of list 24 with bWagon25) */
USTRUCT()
struct FRDWagonRig25
{
	GENERATED_BODY()
	UPROPERTY() TObjectPtr<class UPoseableMeshComponent> Wagon = nullptr;
	UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> Horses;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Collars;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Driver = nullptr;
	UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> DriverParts;
	/** the reins (left hand to each horse's left ring, right hand to each right) then the traces (each horse's two) */
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Lines;
	/** the body's, the tongue's and each horse's collider (pawns only) */
	UPROPERTY() TArray<TObjectPtr<class UBoxComponent>> Boxes;
	/** the driver's look (a CrowdLooks24 index) */
	int32 Look = -1;
	/** the axles' last places (world), each wheel's turn (rad), the front axle's steer (deg), the body's yaw, its frame */
	bool bInit = false;
	FVector Front = FVector::ZeroVector, Rear = FVector::ZeroVector;
	float Roll[4] = { 0.f, 0.f, 0.f, 0.f };
	float Steer = 0.f, BodyYaw = 0.f, HorseYaw = 0.f, SteerMax = 0.f;
	FTransform BodyXf = FTransform::Identity;
	/** the ref pose's component-space transforms of the axle and the wheels (index as WheelBones; the axle last) */
	TArray<FTransform> RefCs;
};

/** PR 7: a cart drawn slowly along the main road through the square (the town's Town.Cart on a mover, a draught animal walking before it) */
USTRUCT()
struct FRDShopCart24
{
	GENERATED_BODY()
	/** the list of 2026-12-07, PR 6: the covered wagon in place of the cart (its parts in Rig25) */
	bool bWagon25 = false;
	UPROPERTY() FRDWagonRig25 Rig25;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Cart = nullptr;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Animal = nullptr;
	int32 Id = 0, AnimalDef = -1;
	/** its way (world, the road's line from beyond one edge of the square to beyond the other), how far along, its speed */
	FVector A = FVector::ZeroVector, Dir = FVector::ForwardVector; float Len = 0.f, S = 0.f, Speed = 100.f, SpeedNow = 0.f, ClipSpeed = 170.f;
	/** the cart's half length along its way and half width; the animal's half length; the rig's front (from the cart's middle) */
	float HalfL = 120.f, HalfW = 70.f, AnimalHalf = 140.f, Front = 400.f;
	/** where it is; held since (game s, -1 moving) and why; members it moved aside; the nearest any member came to its box (cm) */
	FVector Pos = FVector::ZeroVector; float Yaw = 0.f, HeldSince = -1.f; FString Why; int32 Pushed = 0; float MinGap = 1e9f; float Moved = 0.f;
	bool bDone = false;
	TSet<int32> PushedIds;
	/** members found inside its box after everything moved (moved out at once), and the first one's state (tests; v27) */
	int32 Intruders = 0, Cleared = 0; FString Intruder;
};

/** PR 7: a stand's queue (the square's stands: their fronts, keepers, the queue's places out from the counter) */
struct FRDShopStall24
{
	FVector At = FVector::ZeroVector; float Yaw = 0.f; int32 Trade = -1;
	FVector Keeper = FVector::ZeroVector;
	TArray<FVector> Slots;
	/** how many it wants by day (1 to 3, its places' number at most) and the member ids queued, in order */
	int32 Want = 0, WantMax = 0;
	TArray<int32> Queue;
	int32 Served = 0;
	/** why the plain line's first place was refused ("" it was not) (tests) */
	FString Why;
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
	/** the list of 2026-12-07, PR 11 (RDList25i.cpp; tests): a member of that look made now (its id, -1 none) */
	int32 AddLook25(int32 Look);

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
	/** the list of 2026-12-07, PR 3 (F25b's empty doomsayer's ring): what each tag's gathering met, for the tests. Calls; returned at once
	 *  (dormant); calls with the ring full already; calls with no member at leisure within 30 m; sent; and, over the members looked at, why
	 *  each was passed by: another kind, in a ring, fading, faded, watching, beyond 30 m. Stale: sent but not there by its ring's end,
	 *  let go (RDList25c.cpp's ring rule) */
	struct FRDRing25 { int32 Calls = 0, Dormant = 0, Full = 0, NoneNear = 0, Sent = 0, Kind = 0, InRing = 0, Fading = 0, Faded = 0, Watching = 0, Far = 0, Stale = 0; float LastAt = -1.f; FVector At = FVector::ZeroVector; };
	TMap<int32, FRDRing25> Ring25;
	/** the tag's record and its members' lines (884 events24) */
	TArray<FString> RingLines25(int32 Tag) const;
	/** a ring's member sent and not standing in it by its ring's end let go (rd.RingStale25) */
	void RingStale25(float Now);

	/** the stage's bake (963 squares24 crowd): a skinned body posed at a clip's moment (its parts on its pose), for Geometry Script's copy */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") static bool PoseForBake24(USkeletalMeshComponent* Body, const TArray<USkeletalMeshComponent*>& Parts, UAnimationAsset* Anim, float Time);

	// ---- PR 7 (RDList24g.cpp): shoppers at the stands and people passing through (members of other kinds: lines and timers, no FSM)
	TArray<FRDShopStall24> ShopStalls24;
	UPROPERTY() TArray<FRDShopCart24> Carts24;
	/** 0 a medieval city, 1 Heaven (bags and a trolley: no carts, horses or porters) */
	int32 ShopCity24 = 0;
	/** the main road's line through the square (a point on it, its way from the gate toward the castle), where it enters and leaves the
	 *  square (distances along it from MainA24); false: no main road crosses the square */
	bool bMain24 = false; FVector MainA24 = FVector::ZeroVector, MainDir24 = FVector::ForwardVector; float MainIn24 = 0.f, MainOut24 = 0.f;
	/** the roads' mouths at the square's edge with their way out, the cross roads' (across the main road) apart; the trades' doors near */
	TArray<FVector> MouthAt24, MouthOut24; TArray<int32> CrossMouths24;
	TArray<FVector> TradeDoors24;
	/** tests: shoppers come and gone (with a thing in hand), raised calls (shown to her within 12 m; with no sound), passers made by kind,
	 *  carts made, members moved aside by carts */
	int32 Joined24 = 0, Left24 = 0, LeftHolding24 = 0, Calls24 = 0, CallsShown24 = 0, CallsSilent24 = 0, Porters24 = 0, Riders24 = 0, Trolleys24 = 0, CartsMade24 = 0, Pushed24 = 0;
	float NextPasser24 = 0.f, NextCart24 = 0.f, NextJoin24 = 0.f, SlotsAt24 = 0.f;
	int32 ShopCounter24 = 0;
	/** why the last passer asked for was or was not made (tests) */
	FString PasserWhy24;
	/** the list of 2026-12-07, PR 10: why the last cart asked for was refused, each way ("<+|->: her within 12 m" or "<n> carts within 15 m,
	 *  <n> members, <n> wanderers on its start"), "made" when one set off */
	FString CartWhy24;
	/** the camera and her this frame (the lines over heads face the camera; a call is shown to her within 12 m) */
	FVector ShopCam24 = FVector::ZeroVector, ShopHer24 = FVector::ZeroVector;
	TArray<FString> ShopMissing24;
	/** tests: "stall|...", "member|...", "cart|...", "shop|..." (RDList24g.cpp) */
	TArray<FString> ShopLines24() const;
	/** tests: a cart (or a passer of a kind: 2 porter, 3 leader, 4 trolley) set going now; false: none can be here */
	bool ForceCart24();
	bool ForcePasser24(uint8 Kind);
	/** the list of 2026-12-11, PR 8 (RDList27h.cpp): a member shoved out of her way for Secs: its walk held, a stagger's lean, its walk clip
	 *  played while it moves (its place is set by the shove) */
	void Shoved27(FRDCrowdMember24& M, float Now, float Secs, const FVector& Dir);
	// ---- the list of 2026-12-07, PR 6 (RDList25e.cpp; rd.Wagon25): the covered wagon in place of the ox cart
	/** the wagon is wanted and can be made here (its data on the generator, the pack's horse) */
	bool Wagon25Want() const;
	/** a wagon set going along the main road (ShopCart24's ends and refusals); false: none made */
	bool ShopWagon25(float Now);
	/** its parts placed for this frame (after the cart's own rules moved it along its way); bMoving: not held */
	void Wagon25Place(FRDShopCart24& C, float Dt, bool bMoving);
	/** its parts taken away */
	void Wagon25Free(FRDShopCart24& C);
	TArray<FString> Wagon25Lines() const;
	/** tests: every wagon held where it is */
	bool bWagon25Hold = false;
	int32 Wagons25 = 0;
	/** the crowd's own members (kind 0) */
	int32 CrowdNum24() const;
	/** the list of 2026-12-07, PR 4 (RDList25d.cpp, rd.Solid25): the blockers of the carts, their animals and the led horses (pawns only, never
	 *  the camera), placed after the frame's moves; each one's kind ("cart", "animal", "horse") and its cart's or member's id */
	UPROPERTY() TArray<TObjectPtr<class UBoxComponent>> Solids25;
	TArray<FName> SolidKinds25; TArray<int32> SolidIds25;

	// ---- PR 11 (RDList24k.cpp; rd.React24, rd.Barks24): people reacting to her and to each other. Kind 6: a child at play
	/** tests: "state|...", "member|...", "folk|...", "pair|..." (RDList24k.cpp) */
	TArray<FString> ReactLines24() const;
	/** tests: every line said, "<t>|<kind>|<who>|<id>|<n>|<sound key>|<voiced 0/1>|<shown 0/1>|<her distance cm>|<voice>|<line>" */
	TArray<FString> BarkLog24;
	/** tests: "pair" a pair near her now, "kids" the children made now, "kidchase" two children chasing, "chaseher" the nearest child after her */
	bool ForceReact24(FName What);
	/** a body's head and upper body turned (degrees about the up axis; 0 lets it go); false: its skeleton has no head bone */
	bool HeadTurn24(USkeletalMeshComponent* Body, float Angle);
	/** the head's turn as its bone stands now against its pose before the turn (degrees; read off the component's pose) */
	float HeadMeasured24(const USkeletalMeshComponent* Body) const;
	/** a body's voice by its mesh's path and its look's name (0 man, 1 woman, 2 child) */
	uint8 VoiceOf24(const USkeletalMesh* Mesh, const FString& LookName, uint32 Salt) const;
	/** a line said by a member (its kind: talk, mutter, child): over its head within 12 m, spoken within 15 m; false none */
	bool SayMember24(FRDCrowdMember24& M, const FString& Kind);
	bool SayFolk24(class ARDTownsfolk* T, const FString& Kind);
	int32 Asides24 = 0, Bumps24 = 0, Mutters24 = 0, MuttersShown24 = 0, Pairs24 = 0, PairLines24 = 0, BarksShown24 = 0, BarksVoiced24 = 0, BarksSilent24 = 0,
		AsideBlocked24 = 0, KidWays24 = 0, KidWaysFailed24 = 0, KidsMade24 = 0, KidChases24 = 0, KidChaseHer24 = 0, KidRunOff24 = 0, FolkSteps24 = 0, FolkBumps24 = 0, HeadsNow24 = 0, FolkHeadsNow24 = 0;
	bool bArmed24 = false;

	// ---- the list of 2026-12-07, PR 10 (RDList25h.cpp; rd.Wander25, rd.WanderStep25): the wanderers on the main streets, members of kind 7
	/** a frame of the wanderers, from the generator's town tick every frame (the crowd's own Step may come at the significance manager's
	 *  interval: the wanderers walk the whole town, not the square) */
	void WanderStep25(float Dt);
	/** the streets, their lanes and numbers (made over a few frames once the town is built; again when what stands on them changes) */
	TArray<FRDWanderWay25> WanderWays25;
	/** every wanderer gone and the streets forgotten (made again) */
	void WanderReset25();
	/** the crowd made again on the same town (RebuildCrowd24: list 24 does it when the Crowd line changes or the square's clutter is laid
	 *  again): the wanderers, their streets and counts kept before this crowd goes, and taken over by the new one in the same frame (each
	 *  where it stood, with its number, look and walk): none vanishes where she can see it */
	void WanderKeep25();
	void WanderAdopt25();
	/** tests: "<rd.Wander25>|<streets>|<want>|<standing>|<fading out>|<dormant>|<filled once>|<ms a frame (mean of the last second)>|<appeared>|
	 *  <went unseen>|<went while seen (by its own test)>|<appeared seen>|<faded out at night>|<hour>|<the Crowd line's scale>|<not placed>|
	 *  <events logged>|<streets made>|<the street's ground key>|<frames stepped>|<passes>|<why none>" */
	FString WanderState25() const;
	/** tests: "way|<i>|<name>|<main>|<base>|<want>|<standing>|<lanes>|<length cm>|<x0>|<y0>|<x1>|<y1>|<why>" and a member a line,
	 *  "m|<id>|<way>|<lane>|<leg>|<state>|<x>|<y>|<z>|<fade>|<fade dir>|<band>|<hidden>|<trips>|<yaw>|<line points>|<seg>|<look>" */
	TArray<FString> WanderLines25() const;
	/** tests: the events from the N-th on, "<n>|<game s>|<event: in, out, fade, gone, on, turn>|<id>|<way>|<seen by its own test>|<x>|<y>|<z>|
	 *  <standing>|<want>" */
	TArray<FString> WanderLog25(int32 From) const;
	float BandAt25 = -1.f;
	bool bWanderDormant25 = false;
	int32 WanderInitAt25 = -1;          // (-1 not begun; 0..N-1 the street whose lanes are made next; N done)
	bool bWanderPave25 = false, bWanderFilled25 = false, bWanderReady25 = false;
	uint32 WanderKey25 = 0;
	float WanderBorn25 = 0.f, WanderPassClock25 = 0.f, WanderLeaveAt25 = 0.f, WanderComeAt25 = 0.f, WanderKeyAt25 = 0.f, WanderReach25 = 0.f;
	FVector WanderMid25 = FVector::ZeroVector;
	int32 WanderWant25 = 0, WanderLive25 = 0, WanderFading25 = 0, WanderAppeared25 = 0, WanderGone25 = 0, WanderGoneSeen25 = 0, WanderAppearedSeen25 = 0,
		WanderNightFades25 = 0, WanderAddFails25 = 0, WanderSteps25 = 0, WanderPasses25 = 0;
	float WanderScale25 = 1.f;
	double WanderMsAcc25 = 0.0, WanderMs25 = 0.0; int32 WanderMsN25 = 0; float WanderMsAt25 = 0.f;
	TArray<FString> WanderEvents25; int32 WanderEventsBase25 = 0;
	FString WanderNot25 = TEXT("not stepped yet");

private:
	// ---- PR 11
	void React24Tick(float Dt, float Now);
	void React24Pass(float Now);
	void React24Arrive(FRDCrowdMember24& M, float Now);
	void React24Gone(FRDCrowdMember24& M);
	void React24Clear();
	void React24Read();
	void HeadBones24(TWeakObjectPtr<USkeletalMeshComponent> Body);
	const FRDReactRig24* Rig24(const USkeletalMesh* Mesh);
	void Bump24(FRDCrowdMember24& M, const FVector& Away, float Now);
	bool KidStep24(FRDCrowdMember24& M, FVector Dir, float Speed, float Dt);
	/** a point on a cart's way: its box and the beast before it, 75 cm round */
	bool OnCartWay24(const FVector& Q) const;
	/** a child after her that came no nearer: a way over the free tiles to her */
	void KidWay24(FRDCrowdMember24& M);
	/** its body or a part drawn in the last second */
	static bool Drawn24(const FRDCrowdMember24& M);
	void KidFadeOut24(FRDCrowdMember24& M);
	bool TryPair24(float Now, const FVector* Near);
	int32 AddKid24(float Now, bool bNear);
	const FRDBark24* PickBark24(const FString& Kind, uint8 Gender, uint32 Salt) const;
	bool Say24(const FRDBark24* B, const FVector& Head, float Pitch, const FString& Who, int32 Id, uint8 Gender, FString& OutShown);
	TMap<TObjectKey<USkeletalMeshComponent>, FRDReactHead24> Heads24;
	TMap<TObjectKey<USkeletalMesh>, FRDReactRig24> Rigs24;
	TArray<FRDBark24> Barks24;
	bool bBarksRead24 = false;
	FString BarkCity24;
	TArray<int32> KidLooks24;
	TArray<TWeakObjectPtr<class ARDTownsfolk>> Folk24;
	FVector HerAt24 = FVector::ZeroVector, HerVel24 = FVector::ZeroVector, Cam24 = FVector::ZeroVector;
	float HerR24 = 42.f;
	float FolkAt24 = 0.f, ArmedAt24 = 0.f, BarkBusy24 = 0.f, NextPair24 = 0.f, NextKids24 = 0.f, NextHerChase24 = 0.f;
	uint32 BarkSalt24 = 0;
	TSet<int32> HeadSet24;

private:
	// ---- PR 10 of the list of 2026-12-07 (RDList25h.cpp)
	bool WanderInit25(float Now);
	void WanderLanes25(FRDWanderWay25& W) const;
	void WanderPass25(float Now);
	int32 WanderSpawn25(int32 Way, float Now, bool bAnywhere);
	void WanderArrive25(FRDCrowdMember24& M, float Now);
	void WanderNext25(FRDCrowdMember24& M, float Now);
	/** its trip out from its place in the square (or from where it stands on the lane, at S cm along it) to the far end; back from where it
	 *  stands to its place in the square */
	bool WanderOut25(FRDCrowdMember24& M, float S, bool bFromHome);
	bool WanderBack25(FRDCrowdMember24& M, float S);
	/** a point S cm along a lane (and the index of the lane's point after it) */
	FVector WanderAt25(const TArray<FVector>& Lane, float S, int32& After) const;
	/** a body at its feet with its height (cm) seen from her camera: inside the view's cone (a little wider than the picture) and a line from
	 *  the camera to its head, middle or feet clear of the world's static things */
	bool WanderSeen25(const FVector& Feet, float Height) const;
	float WanderHeight25(const FRDCrowdMember24& M) const;
	/** gone at once (unseen), its event logged */
	void WanderRemove25(int32 I, const TCHAR* Ev, bool bSeen);
	void WanderLog25Add(const TCHAR* Ev, const FRDCrowdMember24& M, bool bSeen);
	FVector WanderHome25(const FRDWanderWay25& W, FRDCrowdMember24& M);

	// ---- the list of 2026-12-09, PR 4 (RDList26d.cpp; rd.FarWalk26): far people walk
	/** a frame: true holds a walker where it stands (FarRule26 2, or a pre-posed copy whose walk began since the last band pass); one that
	 *  began walking skinned in a far band is animated at once */
	bool FarWalkHold26(FRDCrowdMember24& M);
	/** the band pass's end: every member's walk rule (the nearest rd.FarWalkers26 walkers on screen past 45 m animated, the rest held; the
	 *  unseen walk on), its body's band applied again where the rule changed */
	void FarWalkPass26();
	/** a frame: the pre-posed copies of walkers that walk on placed where they now are */
	void FarInstFrame26();
	/** a crowd step: each body's clip read, and whether it moved on since the last step recorded (AdvBits26) */
	void TrackClip26();
	/** (the frame TrackClip26 last read: a guard only, the crowd steps once a frame at most (the generator's tick, slowed by SigStepDt25)) */
	uint64 TrackFrame26 = 0;
	/** a member moved by another's rule (a cart's push): its walk played while it moves, and in a far band animated at once */
	void FarWalkMoved26(FRDCrowdMember24& M, float Now);
	/** rd.FarWalkRate26: a far walker's animation interval where the budget does not drive its body */
	static float FarWalkRate26();

	float PassClock = 0.f, BandClock = 0.f, ChangeAt = 0.f;
	void Pass(float Now);
	void BandPass(float Now);
	/** a member made (bEdge: at a road's mouth; At: there; ForceLook: that look (a CrowdLooks24 index)); its index in Members, or -1 */
	int32 AddMember(float Now, bool bEdge, uint8 Kind = 0, const FVector* At = nullptr, int32 ForceLook = -1);
	// ---- PR 7
	void ShopInit24();
	void ShopSlots24(FRDShopStall24& St) const;
	/** a point on a cart's way (from behind its box to 5 m before its animal, 1.5 m beside it): nobody is made there */
	bool ShopOnCartWay24(const FVector& P) const;
	/** a point within 3 m of the main road's middle in the square (the carts' way): no queue place there */
	bool ShopOnMainWay24(const FVector& P) const;
	void ShopClear24();
	void ShopPass24(float Now);
	void ShopTick24(float Dt, float Now);
	void ShopArrive24(FRDCrowdMember24& M, float Now);
	void ShopPlace24(FRDCrowdMember24& M, float Dt);
	void ShopBand24(FRDCrowdMember24& M);
	void ShopGone24(FRDCrowdMember24& M);
	void ShopFadeOut24(FRDCrowdMember24& M);
	void ShopHold24(FRDCrowdMember24& M, FName Prop);
	void ShopSay24(FRDCrowdMember24& M, const FString& Line, float Secs);
	bool ShopJoin24(int32 StallIx, float Now, bool bAtSlot);
	bool ShopLeave24(FRDCrowdMember24& M, float Now);
	bool ShopPasser24(uint8 Kind, float Now);
	bool ShopCart24(float Now);
	void ShopTickCart24(FRDShopCart24& C, float Dt, float Now);
	int32 ShopLook24(uint8 Kind, uint32 Salt) const;
	int32 FindMember24(int32 Id) const;
	uint32 ShopHash24(uint32 A, uint32 B = 0) const;
	float ShopU24(uint32 A, uint32 B = 0) const { return (float)(ShopHash24(A, B) & 0xFFFFFF) / 16777216.f; }
	/** a way from a road's mouth (its index) out of the square along its road, as far as the road's ground goes (up to Max cm) */
	FVector ShopRoadOut24(int32 Mouth, float Max) const;
	/** from P along D, the walkable ground's reach (cm, up to Max) */
	float ShopReach24(const FVector& P, const FVector& D, float Max) const;
	static uint8 WalkClip24(const FRDCrowdMember24& M) { return M.Kind == 2 ? 4 : M.Kind == 3 ? 5 : 1; }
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
