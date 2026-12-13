// The user's list of 2026-12-05 (docs/improvements24.txt; the plan docs/improvements24_plan.md), PR 6: the squares' crowd (see RDCrowd24.h).
//   "the crowd density solution should not involve the typical FSM or goal trees ... this crowd should fade away one by one when night
//   comes": a member is a body on a line and a timer; at dusk one fades out where it stands every rd.CrowdStep24 s, in the morning one
//   fades in at the square's edge; at a load by day the hour's number fades in over a few seconds (RDFadeBody24, PR 1's fade).
//   "consideration for performance": bands by distance and sight every 0.25 s (near under 15 m full rate and shadows for the nearest
//   rd.CrowdShadows24; middle to 30 m at 1/15 s, a middle LOD, no shadow; far to 45 m frozen at its lowest LOD; past 45 m its skinned body
//   hidden and drawn as an instance of its look's pre-posed static copy (963 squares24 crowd), none if a building stands between it and
//   the camera; past 150 m of her the whole crowd dormant); collision only on the nearest 8 within 6 m (a pool of capsules blocking
//   pawns, ignoring the camera). Every draw from a hash of the town's seed and the member's number (never the plan's streams).
#include "RD/RDCrowd24.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDList25b.h"
#include "RD/RDList25c.h"
#include "RD/RDList25d.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimationAsset.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/ScopeExit.h"
#include "RD/RDList25a.h"
#include "RD/RDList26d.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDCrowd24, Log, All);

namespace
{
	TAutoConsoleVariable<float> CVarRDCrowdStep24(TEXT("rd.CrowdStep24"), 1.5f, TEXT("Seconds between one crowd member fading in or out and the next (morning and dusk)"));
	TAutoConsoleVariable<int32> CVarRDCrowdShadows24(TEXT("rd.CrowdShadows24"), 10, TEXT("How many of the crowd nearest the camera (under 15 m) cast shadows"));
	TAutoConsoleVariable<int32> CVarRDCrowdBands24(TEXT("rd.CrowdBands24"), 1, TEXT("The crowd's bands by distance and sight (1), or every member at full rate, shadowed and drawn (0: the cost's comparison)"));
	TAutoConsoleVariable<int32> CVarRDCrowdInst24(TEXT("rd.CrowdInst24"), 1, TEXT("Past 45 m a crowd member drawn as an instance of its look's pre-posed copy (1), or its skinned body frozen (0)"));
	TAutoConsoleVariable<int32> CVarRDCrowdCull24(TEXT("rd.CrowdCull24"), 1, TEXT("Past 45 m a crowd member behind a town building is not drawn (1), or drawn (0)"));
	TAutoConsoleVariable<float> CVarRDCrowdMidRate24(TEXT("rd.CrowdMidRate24"), 1.f / 15.f, TEXT("The crowd's middle band's animation interval (s)"));
	constexpr float RDC24Near = 1500.f, RDC24Mid = 3000.f, RDC24Far = 4500.f, RDC24Dormant = 15000.f, RDC24Fade = 1.5f;
	constexpr int32 RDC24Caps = 8, RDC24ShopCaps = 4;          // (the crowd's nearest 8; PR 7's shoppers and passers their own 4)
	constexpr float RDC24CapReach = 600.f;
	const FName RDC24Tag(TEXT("RDCrowd24"));

	float RDC24Yaw(const FVector& D) { return FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); }
}

ARDCrowd24::ARDCrowd24()
{
	PrimaryActorTick.bCanEverTick = false;          // (stepped by the generator: ARDDungeonGenerator::TickCrowd24)
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Tags.Add(RDC24Tag);
}

uint32 ARDCrowd24::Hash(const FRDCrowdMember24& M, uint32 Salt) const
{
	return HashCombine(HashCombine(TownSeed, (uint32)M.Id * 2654435761u), Salt ^ (M.Draws * 40503u));
}

float ARDCrowd24::Rand01(FRDCrowdMember24& M, uint32 Salt)
{
	const uint32 H = Hash(M, Salt);
	++M.Draws;
	return (float)(H & 0xFFFFFF) / 16777216.f;
}

void ARDCrowd24::Init(ARDDungeonGenerator* InGen, ARDSection* InSection, const FString& InCity, const TArray<int32>& InLooks, const TArray<float>& InWeights, uint32 InSeed)
{
	Gen = InGen; Section = InSection; City = InCity; Looks = InLooks; Weights = InWeights; TownSeed = InSeed;
	BornAt = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (InSection) InSection->CrowdPoints24(PStalls, PStallYaw, PWells, PMouths, PFree);
	for (int32 K = 0; K < RDC24Caps + RDC24ShopCaps; ++K)
	{
		UCapsuleComponent* C = NewObject<UCapsuleComponent>(this);
		C->InitCapsuleSize(30.f, 85.f);
		C->SetupAttachment(RootComponent);
		C->SetCanEverAffectNavigation(false);
		C->SetCollisionObjectType(ECC_WorldDynamic);
		C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetHiddenInGame(true);
		C->RegisterComponent();
		C->SetWorldLocation(FVector(0, 0, -100000.f));
		Capsules.Add(C);
	}
	UE_LOG(LogRDCrowd24, Log, TEXT("RDCROWD24 made for %s: %d looks, waypoints: %d stands, %d round the well, %d road mouths, %d free tiles; seed %u"),
		*City, Looks.Num(), PStalls.Num(), PWells.Num(), PMouths.Num(), PFree.Num(), TownSeed);
	ShopInit24();
}

void ARDCrowd24::Clear()
{
	React24Clear();          // (PR 11: every turned head let go, the townsfolk's too)
	WanderReset25();          // (the list of 2026-12-07, PR 10: the wanderers given back, their streets forgotten (RDList25h.cpp))
	// (the list of 2026-12-07, PR 3: every body, part and thing given back to the pool, and the pool's idle ones of this crowd moved to the
	// pool's own actor: the crowd goes with its town, the pool stays for the next (RDList25c.cpp))
	for (FRDCrowdMember24& M : Members)
	{
		ShopGone24(M);
		for (USkeletalMeshComponent* P : M.Parts) RDPoolGive25(P);
		RDPoolGive25(M.Body);
	}
	Members.Reset();
	for (UInstancedStaticMeshComponent* I : Isms) if (I) I->ClearInstances();
	ShopClear24();
	RDPoolAdopt25(this);
}

// ------------------------------------------------------------------------------------------------ a member made and taken away
int32 ARDCrowd24::AddMember(float Now, bool bEdge, uint8 Kind, const FVector* At, int32 ForceLook)
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	if (!G || !S || Looks.Num() == 0) return -1;
	// (the square full: no shopper, passer or child made; the crowd's own want is held under the cap and the wanderers' by their share,
	// RDSquareNpcs.cpp; each one made counts at once, so several made in one pass cannot pass the cap)
	if (Kind != 0 && Kind != 7)          // (7: the wanderers, RDWanderKind25)
	{
		if (G->SquareAtCap()) return -1;
		++G->SquareTotalLast;
	}
	FRDCrowdMember24 M;
	M.Id = Made; M.Kind = Kind;
	// (its look by the cities' weights; PR 7: a passer's the one asked for)
	float Sum = 0.f; for (const float W : Weights) Sum += W;
	float Pick = Rand01(M, 0x10u) * Sum;
	int32 Li = 0;
	for (int32 K = 0; K < Looks.Num(); ++K) { Pick -= Weights[K]; if (Pick <= 0.f) { Li = K; break; } Li = K; }
	M.Look = G->CrowdLooks24.IsValidIndex(ForceLook) ? ForceLook : Looks[Li];
	// (the list of 2026-12-07: a look cut at its neck that found no head (RDList25i.cpp's FixHeads25) is passed for the next of the city's)
	// (asked for by a passer, a child or a test too: none of them is drawn without a head)
	if (G->IsHeadlessLook25(M.Look))
		for (int32 K = 1; K <= Looks.Num(); ++K) if (!G->IsHeadlessLook25(Looks[(Li + K) % Looks.Num()])) { M.Look = Looks[(Li + K) % Looks.Num()]; break; }
	if (G->IsHeadlessLook25(M.Look)) { ++Made; return -1; }
	const FRDCrowdLook24& L = G->CrowdLooks24[M.Look];
	if (!L.Mesh) { ++Made; return -1; }
	// (where: a road's mouth at the edge (the morning), a free tile (a load by day); never within 80 cm of another; PR 7: where asked)
	// (PR 7, v25: nobody made on a cart's way: members came in at the main road's mouths as a cart passed them, inside its box)
	if (At) { if (ShopOnCartWay24(*At)) { ++Made; return -1; } M.Pos = *At; }
	else
	{
		const TArray<FVector>& From = bEdge && PMouths.Num() > 0 ? PMouths : PFree.Num() > 0 ? PFree : PMouths;
		if (From.Num() == 0) { ++Made; return -1; }
		bool bFound = false;
		for (int32 Try = 0; Try < 8 && !bFound; ++Try)
		{
			const FVector P = From[FMath::Min((int32)(Rand01(M, 0x20u) * From.Num()), From.Num() - 1)];
			bool bNear = false;
			for (const FRDCrowdMember24& O : Members) if (FVector::Dist2D(O.Pos, P) < 80.f) { bNear = true; break; }
			if (bNear || ShopOnCartWay24(P)) continue;
			M.Pos = P; bFound = true;
		}
		if (!bFound) { ++Made; return -1; }
	}
	++Made;
	M.Pos.Z = S->CrowdGroundZ24(FVector2D(M.Pos));
	// (facing into the square)
	const FVector Mid = PFree.Num() > 0 ? PFree[PFree.Num() / 2] : M.Pos + FVector(100, 0, 0);
	M.Yaw = RDC24Yaw(Mid - M.Pos) + (Rand01(M, 0x21u) - 0.5f) * 60.f;
	M.FaceYaw = M.Yaw;
	// (the body: a skinned mesh on a single clip, no collision; its parts on its pose; its dyes. The list of 2026-12-07, PR 2: a budgeted body
	// (RDList25b.cpp), its parts on its bounds)
	// (the list of 2026-12-07, PR 3: taken from the pool, made only when it has none (RDList25c.cpp))
	USkeletalMeshComponent* B = RDPoolBody25(this, RootComponent, L.Mesh);
	if (!B) return -1;
	B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	B->SetCanEverAffectNavigation(false);
	B->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	B->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	B->bEnableUpdateRateOptimizations = true;
	B->SetCastShadow(false);
	B->SetRelativeScale3D(FVector(L.Scale));
	B->ComponentTags.AddUnique(RDC24Tag);
	M.Body = B;
	for (USkeletalMesh* P : L.Parts)
	{
		if (!P) { M.Parts.Add(nullptr); continue; }
		USkeletalMeshComponent* C = RDPoolPart25(this, B, P);
		if (!C) { M.Parts.Add(nullptr); continue; }
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false);
		C->SetLeaderPoseComponent(B);
		M.Parts.Add(C);
	}
	RDSetupNpc25(B, ERDNpc25::Crowd);
	RestoreLook(M);
	M.ClipSpeed = FMath::Max(L.WalkClipSpeed, 10.f) * FMath::Max(L.Scale, 0.3f);
	M.Speed = M.ClipSpeed * FMath::Lerp(0.85f, 1.1f, Rand01(M, 0x22u));
	SetClip(M, 0);
	if (L.Idle) B->SetPosition(Rand01(M, 0x23u) * 2.f, false);
	M.State = 3; M.Until = bEdge ? Now : Now + Rand01(M, 0x24u) * 3.f;
	// (faded in: its slots in the faded copies at 0, eased to 1; with no copies it is there at once (said once a crowd))
	M.Fade = 0.f; M.FadeDir = 1;
	TArray<USkeletalMeshComponent*> Ps; for (USkeletalMeshComponent* P : M.Parts) Ps.Add(P);
	const int32 Slots = RDFadeBody24(G->FadeMasters24, B, Ps, 0.f);
	M.bFadeMats = Slots > 0;
	FadedSlots += Slots;
	if (!M.bFadeMats)
	{
		M.Fade = 1.f; M.FadeDir = 0;
		static TWeakObjectPtr<ARDCrowd24> Said;
		if (Said.Get() != this) { Said = this; UE_LOG(LogRDCrowd24, Warning, TEXT("RDCROWD24 look %s has no faded copies (962 fade): it appears and goes at once"), *L.Name.ToString()); }
	}
	PlaceBody(M);
	const int32 Ix = Members.Add(M);
	ApplyBand(Members[Ix], 0);
	return Ix;
}

void ARDCrowd24::RemoveMember(int32 I)
{
	if (!Members.IsValidIndex(I)) return;
	FRDCrowdMember24& M = Members[I];
	ShopGone24(M);
	React24Gone(M);          // (PR 11: its head let go)
	if (M.Capsule >= 0 && Capsules.IsValidIndex(M.Capsule)) Capsules[M.Capsule]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// (the list of 2026-12-07, PR 3: its body and parts back to the pool, reset and hidden, for the next member (RDList25c.cpp))
	for (USkeletalMeshComponent* P : M.Parts) RDPoolGive25(P);
	RDPoolGive25(M.Body);
	Members.RemoveAt(I);
}

void ARDCrowd24::RestoreLook(FRDCrowdMember24& M)
{
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G || !G->CrowdLooks24.IsValidIndex(M.Look) || !M.Body) return;
	const FRDCrowdLook24& L = G->CrowdLooks24[M.Look];
	M.Body->EmptyOverrideMaterials();
	for (USkeletalMeshComponent* P : M.Parts) if (P) P->EmptyOverrideMaterials();
	for (const FRDMatSwap21& Sw : L.Swaps)
	{
		USkeletalMeshComponent* C = Sw.Part < 0 ? M.Body.Get() : M.Parts.IsValidIndex(Sw.Part) ? M.Parts[Sw.Part].Get() : nullptr;
		if (C && Sw.Material && Sw.Slot >= 0 && Sw.Slot < C->GetNumMaterials()) C->SetMaterial(Sw.Slot, Sw.Material);
	}
	M.bFadeMats = false;
}

void ARDCrowd24::SetClip(FRDCrowdMember24& M, int8 Clip)
{
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G || !M.Body || !G->CrowdLooks24.IsValidIndex(M.Look)) return;
	const FRDCrowdLook24& L = G->CrowdLooks24[M.Look];
	UAnimationAsset* A = Clip == 1 ? L.Walk.Get() : Clip == 2 ? L.Talk.Get() : Clip == 3 ? L.Clap.Get() : Clip == 4 ? L.SackCarry.Get() : Clip == 5 ? L.LeadWalk.Get() : L.Idle.Get();
	if (!A && (Clip == 4 || Clip == 5)) { A = L.Walk; Clip = 1; }          // (PR 7: no carry or lead clip on this look: its plain walk)
	if (!A) { A = L.Idle; Clip = 0; }
	if (!A || M.Clip == Clip) return;
	M.Clip = Clip;
	M.Body->PlayAnimation(A, true);
	// (the walks (PR 7's carry and lead are the walk's body) played at the speed against the walk's ground speed)
	M.Body->SetPlayRate(Clip == 1 || Clip == 4 || Clip == 5 ? M.Speed / FMath::Max(M.ClipSpeed, 1.f) : 1.f);
}

void ARDCrowd24::PlaceBody(FRDCrowdMember24& M)
{
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G || !M.Body || !G->CrowdLooks24.IsValidIndex(M.Look)) return;
	const FRDCrowdLook24& L = G->CrowdLooks24[M.Look];
	FQuat Q = FRotator(0.f, M.Yaw + L.MeshYaw, 0.f).Quaternion();
	// (PR 11: staggered, the body leans away from her about its feet)
	if (M.Lean24 > 0.1f)
	{
		const FVector Ax = FVector::CrossProduct(FVector::UpVector, M.BumpAway24.GetSafeNormal2D());
		if (!Ax.IsNearlyZero()) Q = FQuat(Ax.GetSafeNormal(), FMath::DegreesToRadians(M.Lean24)) * Q;
	}
	M.Body->SetWorldLocationAndRotation(M.Pos + FVector(0, 0, L.MeshZ), Q);
}

// ------------------------------------------------------------------------------------------------ lines
bool ARDCrowd24::MakeLine(FRDCrowdMember24& M, float Now)
{
	const ARDSection* S = Section.Get();
	if (!S) return false;
	for (int32 Try = 0; Try < 5; ++Try)
	{
		const float R = Rand01(M, 0x30u);
		uint8 Goal = R < 0.45f ? 0 : R < 0.6f ? 1 : R < 0.82f ? 3 : 2;
		const TArray<FVector>* From = Goal == 0 ? &PStalls : Goal == 1 ? &PWells : Goal == 2 ? &PMouths : &PFree;
		if (From->Num() == 0) { Goal = 3; From = &PFree; }
		if (From->Num() == 0) return false;
		const int32 K = FMath::Min((int32)(Rand01(M, 0x31u) * From->Num()), From->Num() - 1);
		FVector To = (*From)[K];
		// (not where it stands)
		if (FVector::Dist2D(To, M.Pos) < 250.f) continue;
		// (a stand's front: somewhere along it, not one spot for all)
		float Face = Rand01(M, 0x32u) * 360.f;
		if (Goal == 0 && PStallYaw.IsValidIndex(K))
		{
			Face = PStallYaw[K];
			const FVector Side = FRotator(0.f, Face + 90.f, 0.f).Vector();
			const FVector Alt = To + Side * ((Rand01(M, 0x33u) - 0.5f) * 140.f);
			if (S->CrowdFree24(Alt, 30.f)) To = Alt;
		}
		else if (Goal == 1 && PWells.Num() > 0)
		{
			// (facing the well: its middle is the points' middle)
			FVector C = FVector::ZeroVector; for (const FVector& W : PWells) C += W; C /= PWells.Num();
			Face = RDC24Yaw(C - To);
		}
		else if (Goal == 3) { const FVector Alt = To + FVector((Rand01(M, 0x34u) - 0.5f) * 160.f, (Rand01(M, 0x35u) - 0.5f) * 160.f, 0.f); if (S->CrowdFree24(Alt, 30.f)) To = Alt; }
		if (!SendTo24(M, To, Face, Goal)) continue;
		return true;
	}
	return false;
}

bool ARDCrowd24::SendTo24(FRDCrowdMember24& M, FVector To, float Face, uint8 Goal)
{
	const ARDSection* S = Section.Get();
	if (!S) return false;
	TArray<FVector> Way;
	if (S->CrowdSegFree24(M.Pos, To, 28.f)) Way = { M.Pos, To };
	else if (!S->CrowdTilePath24(M.Pos, To, Way) || Way.Num() < 2) { ++LinesRefused; return false; }
	for (FVector& P : Way) P.Z = S->CrowdGroundZ24(FVector2D(P));
	M.Line = MoveTemp(Way); M.Seg = 0; M.Goal = Goal; M.FaceYaw = Face; M.State = 0;
	SetClip(M, WalkClip24(M));
	++LinesMade;
	return true;
}

// ------------------------------------------------------------------------------------------------ PR 8: rings of onlookers
int32 ARDCrowd24::Gather24(int32 Tag, const FVector& At, float FaceYaw, float Radius, int32 WantN, FVector2D Secs, bool bClap)
{
	const ARDSection* S = Section.Get();
	UWorld* W = GetWorld();
	// (the list of 2026-12-07, PR 3: what the gathering met, by tag, for the tests (RingLines25))
	FRDRing25& Rd = Ring25.FindOrAdd(Tag);
	++Rd.Calls; Rd.At = At;
	if (W) Rd.LastAt = W->GetTimeSeconds();
	if (!S || !W || bDormant) { ++Rd.Dormant; return Watching24(Tag); }
	const float Now = W->GetTimeSeconds();
	RingStale25(Now);
	int32 Have = 0;
	TArray<FVector> Taken;
	for (const FRDCrowdMember24& M : Members) if (M.Ring == Tag && M.FadeDir >= 0) { ++Have; Taken.Add(M.RingAt); }
	if (Have >= WantN) ++Rd.Full;
	else
	{
		// (each member once a call, by the first reason it would be passed by)
		for (const FRDCrowdMember24& M : Members)
		{
			if (M.Kind != 0) ++Rd.Kind;
			else if (M.Ring >= 0) ++Rd.InRing;
			else if (M.FadeDir != 0) ++Rd.Fading;
			else if (M.Fade < 1.f) ++Rd.Faded;
			else if (M.State == 4) ++Rd.Watching;
			else if (FVector::Dist2D(M.Pos, At) >= 3000.f) ++Rd.Far;
		}
	}
	const int32 Have0 = Have;
	ON_SCOPE_EXIT { Rd.Sent += Have - Have0; };
	// (two more a call at most, eight tries: a member with no way to its place is passed over and another tried (v26: 123 ways refused
	// round the doomsayer, one try a call, and his ring stood empty most of the time))
	TSet<int32> Tried;
	// (a place no member found a way to is not offered again (v27: 342 ways refused round the doomsayer: the place was never marked, so
	// every try sent the next member to the same place, and his ring held 2 at most); forgotten after a minute, as the square changes)
	if (Now >= RingBadReset24) { RingBad24.Reset(); RingBadReset24 = Now + 60.f; }
	TArray<FVector>& Bad = RingBad24.FindOrAdd(Tag);
	auto Refused = [&](const FVector& Q) { for (const FVector& B : Bad) if (FVector::Dist2D(B, Q) < 60.f) return true; return false; };
	for (int32 Added = 0, Tries = 0; Have < WantN && Added < 2 && Tries < 8; ++Tries)
	{
		// (the nearest member at leisure within 30 m: whole, in no ring)
		int32 Best = -1; float Bd = 3000.f;
		for (int32 I = 0; I < Members.Num(); ++I)
		{
			const FRDCrowdMember24& M = Members[I];
			if (M.Kind != 0 || M.Ring >= 0 || M.FadeDir != 0 || M.Fade < 1.f || M.State == 4 || Tried.Contains(I)) continue;          // (PR 7's shoppers and passers have their own way)
			const float D = FVector::Dist2D(M.Pos, At);
			if (D < Bd) { Bd = D; Best = I; }
		}
		if (Best < 0) { if (Tries == 0) ++Rd.NoneNear; break; }
		// (its place: round the front of what it watches (0, +-20 ... +-120 degrees), at the radius or 60 cm further, free ground, apart)
		FVector P = FVector::ZeroVector; bool bFound = false;
		// (then all round it and further out, to 7 m beyond the radius: one standing off the square's free ground, the doomsayer by the
		// temple's steps (v24: his ring stayed empty), is watched from the nearest of it)
		// (v29: the front band, then all round; a place is the goal the crowd's tile path takes (CrowdTilePath24's steps now match its
		// pulling, so a free place a way reaches is found), the square's free tiles' middles last)
		for (int32 Pass = 0; Pass < 9 && !bFound; ++Pass)
			for (int32 K = 0; K < (Pass < 2 ? 13 : 18) && !bFound; ++K)
			{
				const float A = Pass < 2 ? FaceYaw + ((K % 2) ? 1.f : -1.f) * ((K + 1) / 2) * 20.f : FaceYaw + K * 20.f;
				const FVector Q = At + FRotator(0.f, A, 0.f).Vector() * (Radius + (Pass < 2 ? Pass * 60.f : (Pass - 1) * 100.f));
				if (!S->CrowdFree24(Q, 30.f) || Refused(Q)) continue;
				bool bNear = false;
				for (const FVector& T : Taken) if (FVector::Dist2D(T, Q) < 75.f) { bNear = true; break; }
				if (bNear) continue;
				P = FVector(Q.X, Q.Y, S->CrowdGroundZ24(FVector2D(Q))); bFound = true;
			}
		// (none round it: the square's free tiles nearest it, within 15 m (v25: the doomsayer's ring stayed empty with 7 m of search))
		if (!bFound)
		{
			// (the tile nearest the ring's radius, within 15 m)
			float Bp = 1e9f;
			for (const FVector& Q : PFree)
			{
				const float D = FVector::Dist2D(Q, At);
				if (D > 1500.f || D < Radius * 0.6f || FMath::Abs(D - Radius) >= Bp) continue;
				bool bNear = false;
				for (const FVector& T : Taken) if (FVector::Dist2D(T, Q) < 75.f) { bNear = true; break; }
				if (bNear || Refused(Q) || !S->CrowdFree24(Q, 30.f)) continue;
				Bp = FMath::Abs(D - Radius); P = FVector(Q.X, Q.Y, S->CrowdGroundZ24(FVector2D(Q))); bFound = true;
			}
		}
		if (!bFound) { ++RingNone24; break; }
		FRDCrowdMember24& M = Members[Best];
		Tried.Add(Best);
		if (!SendTo24(M, P, RDC24Yaw(At - P), 4)) { ++RingNoWay24; Bad.Add(P); continue; }
		M.Ring = Tag; M.RingAt = P; M.RingMid = At; M.bClap = bClap;
		M.RingUntil = Now + FVector::Dist2D(M.Pos, P) / FMath::Max(M.Speed, 30.f) + FMath::Lerp(Secs.X, Secs.Y, Rand01(M, 0x60u));
		Taken.Add(P); ++Have; ++Gathered24; ++Added;
	}
	return Have;
}

void ARDCrowd24::Release24(int32 Tag)
{
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	for (FRDCrowdMember24& M : Members)
	{
		if (M.Ring != Tag) continue;
		if (M.State == 4) M.Until = Now;          // (the next pass sends it off)
		else { M.Ring = -1; if (M.Goal == 4) M.Goal = 3; }
	}
}

int32 ARDCrowd24::Watching24(int32 Tag, TArray<FVector>* Where) const
{
	int32 N = 0;
	for (const FRDCrowdMember24& M : Members) if (M.Ring == Tag && M.State == 4) { ++N; if (Where) Where->Add(M.Pos); }
	return N;
}

void ARDCrowd24::Arrive(FRDCrowdMember24& M, float Now)
{
	M.Line.Reset(); M.Seg = 0;
	if (M.Kind == 6 || (M.Kind == 0 && M.Goal == 7)) { React24Arrive(M, Now); return; }          // (PR 11: a child at play, a pair meeting to talk)
	if (M.Kind != 0) { ShopArrive24(M, Now); return; }          // (PR 7)
	switch (M.Goal)
	{
	case 0: M.State = 1; M.Until = Now + FMath::Lerp(4.f, 12.f, Rand01(M, 0x40u)); SetClip(M, 0); break;          // (browsing a stand)
	case 1: M.State = 3; M.Until = Now + FMath::Lerp(3.f, 8.f, Rand01(M, 0x41u)); SetClip(M, 0); break;
	case 2: M.State = 3; M.Until = Now + FMath::Lerp(0.3f, 1.5f, Rand01(M, 0x42u)); SetClip(M, 0); break;           // (a road's mouth: on again)
	case 4:          // (PR 8: in its ring, facing what it watches, clapping now and then)
		M.State = 4; M.Until = FMath::Max(M.RingUntil, Now + 4.f); M.FaceYaw = RDC24Yaw(M.RingMid - M.Pos);
		SetClip(M, M.bClap ? 3 : 0); M.ClapAt = Now + FMath::Lerp(2.f, 5.f, Rand01(M, 0x61u));
		break;
	default:
		if (Rand01(M, 0x43u) < 0.5f) { M.State = 2; M.Until = Now + FMath::Lerp(5.f, 14.f, Rand01(M, 0x44u)); SetClip(M, 2); }
		else { M.State = 3; M.Until = Now + FMath::Lerp(2.f, 6.f, Rand01(M, 0x45u)); SetClip(M, 0); }
		break;
	}
}

// ------------------------------------------------------------------------------------------------ a frame
void ARDCrowd24::Step(float Dt)
{
	RD_SYS25(CrowdStep);          // (the list of 2026-12-07, PR 1: RDList25a.cpp)
	++Steps;
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	if (!G || !S || !GetWorld()) return;
	const double T0 = FPlatformTime::Seconds();
	const float Now = GetWorld()->GetTimeSeconds();
	FadingIn = FadingOut = 0;
	if (!bDormant) React24Tick(Dt, Now);          // (PR 11: stepping aside, bumps, heads, children at play: before the bodies are placed)
	for (int32 I = Members.Num() - 1; I >= 0; --I)
	{
		FRDCrowdMember24& M = Members[I];
		if (M.Kind == RDWanderKind25) continue;          // (the list of 2026-12-07, PR 10: the wanderers are stepped every frame by WanderStep25)
		if (M.FadeDir != 0)
		{
			M.Fade = FMath::Clamp(M.Fade + M.FadeDir * Dt / RDC24Fade, 0.f, 1.f);
			if (M.Kind == 0) { if (M.FadeDir > 0) ++FadingIn; else ++FadingOut; }          // (the crowd's own: PR 7's come and go all day)
			if (M.bFadeMats)
			{
				TArray<USkeletalMeshComponent*> Ps; for (USkeletalMeshComponent* P : M.Parts) Ps.Add(P);
				RDFadeBody24(G->FadeMasters24, M.Body, Ps, M.Fade);
			}
			if (M.FadeDir > 0 && M.Fade >= 1.f) { M.FadeDir = 0; RestoreLook(M); }          // (its own opaque materials back: no dither left on it, copies or not)
			else if (M.FadeDir < 0 && M.Fade <= 0.f) { RemoveMember(I); continue; }
		}
		if (bDormant) continue;
		// (PR 7: a passer or a leaving shopper walks on while it fades at its way's end; one stepped aside from a cart stands a moment)
		// (the list of 2026-12-09, PR 4: a walker on screen past 45 m beyond rd.FarWalkers26 holds still rather than slide (RDList26d.cpp))
		if (M.State == 0 && M.Line.Num() >= 2 && (M.FadeDir >= 0 || M.Kind != 0) && Now >= M.AsideUntil && !FarWalkHold26(M))
		{
			const FVector To = M.Line[FMath::Min(M.Seg + 1, M.Line.Num() - 1)];
			FVector D = To - M.Pos; D.Z = 0.f;
			const float Len = D.Size(), Step = M.Speed * Dt;
			if (Step >= Len || Len < 1.f)
			{
				M.Pos = FVector(To.X, To.Y, M.Pos.Z);
				if (++M.Seg >= M.Line.Num() - 1) Arrive(M, Now);
			}
			else
			{
				M.Pos += D / Len * Step;
				M.Yaw = FMath::FixedTurn(M.Yaw, RDC24Yaw(D), 300.f * Dt);
			}
			M.Pos.Z = S->CrowdGroundZ24(FVector2D(M.Pos));
		}
		else if (M.State != 0) M.Yaw = FMath::FixedTurn(M.Yaw, M.FaceYaw, 180.f * Dt);
		if (M.Band <= 2 || !M.bHidden) PlaceBody(M);
		if (M.Capsule >= 0 && Capsules.IsValidIndex(M.Capsule)) Capsules[M.Capsule]->SetWorldLocation(M.Pos + FVector(0, 0, 85.f));
		if (M.Kind != 0) ShopPlace24(M, Dt);          // (PR 7: the horse, the trolley, the rope, the line over its head; a fade at its way's end)
	}
	if (!bDormant) { FarInstFrame26(); TrackClip26(); }          // (the list of 2026-12-09, PR 4: a walking pre-posed copy placed every frame, not four times a second)
	if (!bDormant) ShopTick24(Dt, Now);          // (PR 7: the carts)
	RDL25dSolids(this);          // (the list of 2026-12-07, PR 4: the carts, their animals and the led horses solid to her where they now stand)
	PassClock -= Dt;
	if (PassClock <= 0.f) { PassClock = 0.2f; const double P0 = FPlatformTime::Seconds(); Pass(Now); PassMs = (FPlatformTime::Seconds() - P0) * 1000.0; }
	BandClock -= Dt;
	if (BandClock <= 0.f) { BandClock = 0.25f; const double B0 = FPlatformTime::Seconds(); BandPass(Now); BandMs = (FPlatformTime::Seconds() - B0) * 1000.0; }
	const double Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
	(void)Ms;
}

// ------------------------------------------------------------------------------------------------ the decisions (five times a second)
void ARDCrowd24::Pass(float Now)
{
	RD_SYS25(CrowdPass);
	ARDDungeonGenerator* G = Gen.Get();
	if (!G) return;
	++Passes;
	Want = G->SquareCrowdWant(G->CrowdWant24(G->CrowdHour24()), G->CrowdHour24());          // (the city's setting and the square's cap: RDSquareNpcs.cpp)
	int32 Live = 0; for (const FRDCrowdMember24& M : Members) if (M.FadeDir >= 0 && M.Kind == 0) ++Live;          // (PR 7's shoppers and passers are besides)
	// (a load by day: the hour's number in a few seconds, where they stand, until it is first reached (or 30 s); after that one at a time,
	// at the edges, each leaver fading where it stands)
	if (!bFilled && (Live >= Want || Now - BornAt > 30.f)) bFilled = true;
	const bool bCatchUp = !bFilled;
	const float Step = bCatchUp ? 0.12f : FMath::Max(CVarRDCrowdStep24.GetValueOnGameThread(), 0.05f);
	if ((Now >= ChangeAt || (Live > Want && G->SquareOverCap())) && !bDormant)          // (over the square's cap: at once, not at the step's time)
	{
		if (Live < Want)
		{
			const int32 N = bCatchUp ? 2 : 1;
			for (int32 K = 0; K < N && Live < Want; ++K) { if (AddMember(Now, !bCatchUp) >= 0) ++Live; else ++AddFails; }
			ChangeAt = Now + Step;
		}
		else if (Live > Want)
		{
			// (one goes where it stands: the one a hash of the moment picks; over the square's cap the whole excess at once: RDSquareNpcs.cpp)
			const int32 NGo = G->SquareOverCap() ? Live - Want : 1;
			for (int32 Go = 0; Go < NGo; ++Go)
			{
			TArray<int32> C; for (int32 I = 0; I < Members.Num(); ++I) if (Members[I].FadeDir >= 0 && Members[I].Kind == 0) C.Add(I);
			if (C.Num() > 0)
			{
				FRDCrowdMember24& M = Members[C[HashCombine(TownSeed, (uint32)(Now * 10.f) + (uint32)Go * 7919u) % C.Num()]];
				M.FadeDir = -1;
				if (M.State == 0) { M.State = 3; M.Line.Reset(); SetClip(M, 0); }
				if (M.bHidden || M.bInst || bCatchUp) M.Fade = 0.f;          // (unseen: gone at once)
				else
				{
					TArray<USkeletalMeshComponent*> Ps; for (USkeletalMeshComponent* P : M.Parts) Ps.Add(P);
					M.bFadeMats = RDFadeBody24(G->FadeMasters24, M.Body, Ps, M.Fade) > 0;
					if (!M.bFadeMats) M.Fade = 0.f;
				}
			}
			}
			ChangeAt = Now + Step;
		}
	}
	// (the lines of those whose time is up: eight a pass at most)
	int32 Lines = 0;
	for (FRDCrowdMember24& M : Members)
	{
		if (bDormant || Lines >= 8) break;
		if (M.Kind != 0) continue;          // (PR 7's: ShopPass24)
		// (PR 8: an onlooker claps a while and stops a while; its time up, it drifts off as any other)
		if (M.State == 4 && Now < M.Until)
		{
			if (M.bClap && Now >= M.ClapAt) { SetClip(M, M.Clip == 3 ? 0 : 3); M.ClapAt = Now + FMath::Lerp(M.Clip == 3 ? 2.5f : 1.5f, M.Clip == 3 ? 6.f : 4.f, Rand01(M, 0x62u)); }
			continue;
		}
		if (M.State == 0 || M.FadeDir < 0 || Now < M.Until) continue;
		if (M.State == 4) { M.Ring = -1; ++Drifted24; }
		++Lines;
		if (!MakeLine(M, Now)) { M.State = 3; M.Until = Now + FMath::Lerp(2.f, 4.f, Rand01(M, 0x50u)); SetClip(M, 0); }
	}
	if (!bDormant) ShopPass24(Now);          // (PR 7: the queues, the passers, the carts' coming)
	if (!bDormant) React24Pass(Now);          // (PR 11: pairs talking, the children)
}

// ------------------------------------------------------------------------------------------------ the bands (four times a second)
UInstancedStaticMeshComponent* ARDCrowd24::IsmFor(int32 Slot, int32 Pose)
{
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G || Slot < 0 || !Looks.IsValidIndex(Slot)) return nullptr;
	const FRDCrowdLook24& L = G->CrowdLooks24[Looks[Slot]];
	if (!L.Poses.IsValidIndex(Pose) || !L.Poses[Pose]) return nullptr;
	const int32 I = Slot * 3 + Pose;
	if (Isms.Num() <= I) Isms.SetNum(I + 1);
	if (!Isms[I])
	{
		UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this);
		C->SetStaticMesh(L.Poses[Pose]);
		C->SetupAttachment(RootComponent);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->SetCastShadow(false);
		C->SetMobility(EComponentMobility::Movable);
		C->RegisterComponent();
		C->SetWorldTransform(FTransform::Identity);
		C->ComponentTags.Add(RDC24Tag);
		// (the look's dyes: the copy's slots are the body's then each part's, in order (963 bakes them so))
		int32 Ix = 0;
		auto Slots = [&](USkeletalMesh* Sk, int32 Part)
		{
			if (!Sk) return;
			const TArray<FSkeletalMaterial>& Ms = Sk->GetMaterials();
			for (int32 K = 0; K < Ms.Num(); ++K, ++Ix)
			{
				UMaterialInterface* Mat = Ms[K].MaterialInterface;
				for (const FRDMatSwap21& Sw : L.Swaps) if (Sw.Part == Part && Sw.Slot == K && Sw.Material) Mat = Sw.Material;
				if (Mat && Ix < C->GetNumMaterials()) C->SetMaterial(Ix, Mat);
			}
		};
		int32 Want_ = 0;
		if (L.Mesh) Want_ += L.Mesh->GetMaterials().Num();
		for (USkeletalMesh* P : L.Parts) if (P) Want_ += P->GetMaterials().Num();
		if (Want_ == C->GetNumMaterials())
		{
			Slots(L.Mesh, -1);
			for (int32 P = 0; P < L.Parts.Num(); ++P) Slots(L.Parts[P], P);
		}
		else UE_LOG(LogRDCrowd24, Warning, TEXT("RDCROWD24 look %s pose %d: the copy has %d slots, the body and parts %d: its own materials kept"), *L.Name.ToString(), Pose, C->GetNumMaterials(), Want_);
		Isms[I] = C;
	}
	return Isms[I];
}

void ARDCrowd24::ApplyBand(FRDCrowdMember24& M, uint8 B)
{
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G || !M.Body || !G->CrowdLooks24.IsValidIndex(M.Look)) return;
	const FRDCrowdLook24& L = G->CrowdLooks24[M.Look];
	// (PR 7's members carry things, lead horses and push trolleys: never drawn as a bare pre-posed copy)
	const bool bPoses = M.Kind == 0 && CVarRDCrowdInst24.GetValueOnGameThread() != 0 && L.Poses.Num() >= 2 && L.Poses[0] && L.Poses[1];
	const bool bCull = CVarRDCrowdCull24.GetValueOnGameThread() != 0 && M.bBlocked;
	// (the list of 2026-12-09, PR 4: a walker the band pass animates (RDList26d.cpp, rd.FarWalk26) ticks in the far bands, and past 45 m is
	// its skinned body, not a pre-posed copy)
	const bool bWalkAnim = RDFarWalk26On() && M.FarRule26 == 1 && B >= 2 && B <= 3;
	// (the skinned body drawn: near to far; past 45 m only with no copies and nothing in the way; a fading one stays skinned)
	const bool bSkin = B <= 2 || (B == 3 && (!bPoses || M.FadeDir != 0 || bWalkAnim) && !bCull);
	M.bInst = B == 3 && bPoses && M.FadeDir == 0 && !bCull && !bWalkAnim;
	// (the list of 2026-12-09, PR 4, n26c: a body hidden past 45 m is not placed (Step), so shown again it stood a frame where it was last
	// placed and jumped 3 to 7.6 m to its member: placed before it is shown)
	if (M.bHidden == bSkin) { if (bSkin) PlaceBody(M); M.Body->SetVisibility(bSkin, true); M.bHidden = !bSkin; }
	if (B == M.Band && bWalkAnim == M.bFarAnimOn26) return;
	M.Band = B; M.bFarAnimOn26 = bWalkAnim;
	const int32 Lods = L.Mesh ? L.Mesh->GetLODNum() : 1;
	const int32 Forced = B == 0 ? 0 : B == 1 ? (Lods > 1 ? Lods / 2 + 1 : 0) : Lods;          // (1-based; 0 the engine's own choice)
	const bool bTick = B <= 1 || bWalkAnim;
	const float Rate = B == 0 ? 0.f : bWalkAnim ? FarWalkRate26() : CVarRDCrowdMidRate24.GetValueOnGameThread();
	auto Set = [&](USkeletalMeshComponent* C, bool bOwnAnim)
	{
		if (!C) return;
		C->SetForcedLOD(Forced);
		C->SetComponentTickEnabled(bTick);
		// (the list of 2026-12-07, PR 2: a body the budget drives keeps no tick interval of its own: the allocator slows it by its distance
		// (RDList25b.cpp), and an interval under it would lose the time of the frames it was queued for)
		if (bOwnAnim) { C->bPauseAnims = !bTick; C->SetComponentTickInterval(RDNpcBudgeted25(C) ? 0.f : Rate); }
	};
	Set(M.Body, true);
	for (USkeletalMeshComponent* P : M.Parts) Set(P, false);
}

void ARDCrowd24::BandPass(float Now)
{
	RD_SYS25(CrowdBand);
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!G || !S || !PC || !PC->PlayerCameraManager) return;
	BandAt25 = Now;          // (the list of 2026-12-07, PR 10: WanderStep25 runs a band pass of its own when the crowd's step is slowed)
	const FVector Cam = PC->PlayerCameraManager->GetCameraLocation();
	const FVector Fwd = PC->PlayerCameraManager->GetCameraRotation().Vector();
	const float CosHalf = FMath::Cos(FMath::DegreesToRadians(FMath::Min(PC->PlayerCameraManager->GetFOVAngle() * 0.5f + 12.f, 89.f)));
	const APawn* Her = PC->GetPawn();
	const FVector HerAt = Her ? Her->GetActorLocation() : Cam;
	const bool bBands = CVarRDCrowdBands24.GetValueOnGameThread() != 0;
	// ---- dormant: she far from the square (the wilds round a city, a closed building's level 20 km up)
	FVector Mid = FVector::ZeroVector; for (const FVector& P : PFree) Mid += P; if (PFree.Num() > 0) Mid /= PFree.Num();
	const bool bFar = FVector::Dist2D(HerAt, Mid) > RDC24Dormant || FMath::Abs(HerAt.Z - Mid.Z) > 5000.f;
	if (bFar != bDormant)
	{
		bDormant = bFar;
		UE_LOG(LogRDCrowd24, Log, TEXT("RDCROWD24 %s %s (%.0f m from the square)"), *City, bFar ? TEXT("dormant") : TEXT("awake"), FVector::Dist2D(HerAt, Mid) / 100.f);
	}
	for (int32& N : Bands) N = 0;
	Shadows = Instances = CapsOn = 0;
	// (the slots drawn in a faded copy now, read off the bodies: those of steady members (not fading) should be none)
	FadedNow = FadedNowSteady = 0;
	for (FRDCrowdMember24& M : Members)
	{
		int32 N_ = 0;
		TArray<USkeletalMeshComponent*> Cs; Cs.Add(M.Body); for (USkeletalMeshComponent* P : M.Parts) Cs.Add(P);
		for (USkeletalMeshComponent* C : Cs)
			if (C) for (int32 K = 0; K < C->GetNumMaterials(); ++K) if (const UMaterialInterface* Mi = C->GetMaterial(K); Mi && Mi->GetName().StartsWith(TEXT("RDFade24"))) ++N_;
		FadedNow += N_;
		if (M.FadeDir == 0) { FadedNowSteady += N_; if (N_ > 0) RestoreLook(M); }          // (a steady one in copies: its own put back, counted)
	}
	TArray<TPair<float, int32>> Near, ForCaps, ForShopCaps;
	for (int32 I = 0; I < Members.Num(); ++I)
	{
		FRDCrowdMember24& M = Members[I];
		const FVector Head = M.Pos + FVector(0, 0, 150.f);
		M.Dist = FVector::Dist(Cam, Head);
		M.bOnScreen = M.Dist < 300.f || FVector::DotProduct((Head - Cam).GetSafeNormal(), Fwd) >= CosHalf;
		// (the list of 2026-12-07, PR 10: a wanderer is dormant by the whole town's reach, not the square's)
		const bool bDormantM = M.Kind == RDWanderKind25 ? bWanderDormant25 : bDormant;
		uint8 B = bDormantM ? 4 : !bBands ? 0 : M.Dist < RDC24Near ? 0 : M.Dist < RDC24Mid ? 1 : M.Dist < RDC24Far ? 2 : 3;
		M.bBlocked = B == 3 && S->CrowdSightBlocked24(Cam, Head);
		if (B == 4)
		{
			if (!M.bHidden) { M.Body->SetVisibility(false, true); M.bHidden = true; }
			M.bInst = false;
			if (M.Band != 4) { M.Band = 4; M.Body->SetComponentTickEnabled(false); for (USkeletalMeshComponent* P : M.Parts) if (P) P->SetComponentTickEnabled(false); }
		}
		else ApplyBand(M, B);
		++Bands[FMath::Min<int32>(B, 4)];
		if (B == 0) Near.Add(TPair<float, int32>(M.Dist, I));
		const float Dh = FVector::Dist2D(M.Pos, HerAt);
		if (!bDormantM && Dh < RDC24CapReach && M.FadeDir >= 0) (M.Kind == 0 ? ForCaps : ForShopCaps).Add(TPair<float, int32>(Dh, I));
		if (M.Kind != 0) ShopBand24(M);          // (PR 7: the horse, trolley and rope shown and ticked as the body)
	}
	// ---- the list of 2026-12-09, PR 4: the walkers' rules (RDList26d.cpp): those that walk animated, past 45 m the nearest on screen, the rest held
	FarWalkPass26();
	// ---- shadows for the nearest few
	Near.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B_) { return A.Key < B_.Key; });
	const int32 MaxSh = bBands ? CVarRDCrowdShadows24.GetValueOnGameThread() : 1000000;
	for (int32 I = 0; I < Members.Num(); ++I)
	{
		FRDCrowdMember24& M = Members[I];
		int32 Rank = -1;
		for (int32 K = 0; K < Near.Num(); ++K) if (Near[K].Value == I) { Rank = K; break; }
		const bool bWant = !(M.Kind == RDWanderKind25 ? bWanderDormant25 : bDormant) && (bBands ? (Rank >= 0 && Rank < MaxSh) : !M.bHidden);
		if (bWant != M.bShadow)
		{
			M.bShadow = bWant;
			if (M.Body) M.Body->SetCastShadow(bWant);
			for (USkeletalMeshComponent* P : M.Parts) if (P) P->SetCastShadow(bWant);
		}
		if (M.bShadow) ++Shadows;
	}
	// ---- the capsules on the nearest within 6 m of her
	ForCaps.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B_) { return A.Key < B_.Key; });
	ForShopCaps.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B_) { return A.Key < B_.Key; });
	for (FRDCrowdMember24& M : Members) M.Capsule = -1;
	for (int32 K = 0; K < Capsules.Num(); ++K)
	{
		UCapsuleComponent* C = Capsules[K];
		if (!C) continue;
		// (the first RDC24Caps for the crowd's nearest, the rest for PR 7's shoppers and passers)
		const TArray<TPair<float, int32>>& Pool = K < RDC24Caps ? ForCaps : ForShopCaps;
		const int32 Kp = K < RDC24Caps ? K : K - RDC24Caps;
		if (Kp < Pool.Num())
		{
			FRDCrowdMember24& M = Members[Pool[Kp].Value];
			M.Capsule = K;
			C->SetWorldLocation(M.Pos + FVector(0, 0, 85.f));
			if (C->GetCollisionEnabled() != ECollisionEnabled::QueryOnly) C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			++CapsOn;
		}
		else if (C->GetCollisionEnabled() != ECollisionEnabled::NoCollision) { C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetWorldLocation(FVector(0, 0, -100000.f)); }
	}
	// ---- the very far drawn as instances of their looks' poses (made again each pass: they move)
	TMap<UInstancedStaticMeshComponent*, TArray<FTransform>> Xfs;
	for (UInstancedStaticMeshComponent* I : Isms) if (I) Xfs.Add(I);
	for (FRDCrowdMember24& M : Members)
	{
		M.InstIsm26 = M.InstIx26 = -1;
		if (!M.bInst) continue;
		const int32 Pose = M.State == 0 ? 1 : M.State == 2 ? 2 : 0;
		UInstancedStaticMeshComponent* I = IsmFor(LookSlot(M.Look), Pose);
		if (!I && Pose == 2) I = IsmFor(LookSlot(M.Look), 0);
		if (!I) continue;
		const FRDCrowdLook24& L = G->CrowdLooks24[M.Look];
		TArray<FTransform>& Xa = Xfs.FindOrAdd(I);
		Xa.Add(FTransform(FRotator(0.f, M.Yaw + L.MeshYaw, 0.f), M.Pos + FVector(0, 0, L.MeshZ), FVector(L.Scale)));
		M.InstIsm26 = Isms.IndexOfByKey(I); M.InstIx26 = Xa.Num() - 1;          // (the list of 2026-12-09, PR 4: FarInstFrame26 moves it every frame)
		++Instances;
	}
	for (TPair<UInstancedStaticMeshComponent*, TArray<FTransform>>& P : Xfs)
	{
		UInstancedStaticMeshComponent* I = P.Key;
		if (I->GetInstanceCount() == P.Value.Num() && P.Value.Num() > 0) I->BatchUpdateInstancesTransforms(0, P.Value, true, true, true);
		else { I->ClearInstances(); if (P.Value.Num() > 0) I->AddInstances(P.Value, false, true, false); }
	}
}

// ------------------------------------------------------------------------------------------------ the tests
FString ARDCrowd24::MemberLine(int32 I) const
{
	if (!Members.IsValidIndex(I)) return FString();
	const FRDCrowdMember24& M = Members[I];
	const ARDDungeonGenerator* G = Gen.Get();
	const FString Look = G && G->CrowdLooks24.IsValidIndex(M.Look) ? G->CrowdLooks24[M.Look].Name.ToString() : FString(TEXT("?"));
	const USkeletalMeshComponent* B = M.Body.Get();
	// (PR 8: its ring's tag (-1 none) and the clip its body plays, read from its single node)
	const UAnimSingleNodeInstance* Si = B ? B->GetSingleNodeInstance() : nullptr;
	const UAnimationAsset* Playing = Si ? Si->GetAnimationAsset() : nullptr;
	// (the list of 2026-12-09, PR 4: then its walk's rule, the far walker's animation on, its copy placed by FarInstFrame26, its animation not
	// paused (under the budget a throttled body's tick is off between its updates: "not paused" is the body not frozen), walking now)
	// (g26g: and the seconds since its own mesh was drawn on screen (its parts apart) and its pose's tick option: the budget ticks a body
	// whose own mesh was drawn)
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	// (n26d: then its fade's way (a fade-out begun reads 1.00 at two places) and whether its look has pre-posed copies (ApplyBand's bPoses))
	// (t26, w26: then how many of its last frames (up to 16) its clip moved on in, and how many were recorded)
	const int32 AdvN = FMath::Min<int32>(M.AdvN26, 16);
	const int32 Adv = FMath::CountBits(uint64(M.AdvBits26 & ((1u << AdvN) - 1u)));
	const bool bPoses = M.Kind == 0 && G && G->CrowdLooks24.IsValidIndex(M.Look) && G->CrowdLooks24[M.Look].Poses.Num() >= 2 && G->CrowdLooks24[M.Look].Poses[0] && G->CrowdLooks24[M.Look].Poses[1];
	// (y26d: then the allocator's tick rate for its body (1 every frame, 2 or more one frame in that many; 0 not driven by the budget))
	const USkinnedMeshComponent* Bs = B;
	const int32 ExtRate = Bs && Bs->IsUsingExternalTickRateControl() ? (int32)Bs->GetExternalTickRate() : 0;
	return FString::Printf(TEXT("%d|%s|%d|%d|%.0f|%d|%d|%d|%.0f|%.0f|%.0f|%.2f|%d|%.4f|%d|%d|%d|%d|%d|%s|%d|%d|%d|%d|%d|%.2f|%d|%d|%d|%d|%d|%d"), M.Id, *Look, M.State, M.Band, M.Dist, M.bShadow ? 1 : 0, M.bHidden ? 1 : 0, M.bInst ? 1 : 0,
		M.Pos.X, M.Pos.Y, M.Pos.Z, M.Fade, B && B->IsComponentTickEnabled() && !B->bPauseAnims ? 1 : 0, B ? B->PrimaryComponentTick.TickInterval : -1.f,
		B ? B->GetForcedLOD() : -1, M.bOnScreen ? 1 : 0, M.Capsule, M.Clip, M.Ring, Playing ? *Playing->GetName() : TEXT("-"),
		(int32)M.FarRule26, M.bFarAnimOn26 ? 1 : 0, M.InstIsm26 >= 0 ? 1 : 0, B && !B->bPauseAnims ? 1 : 0, RDL26dWalking(M) ? 1 : 0,
		B ? FMath::Min(Now - B->GetLastRenderTimeOnScreen(), 999.f) : -1.f, B ? (int32)B->VisibilityBasedAnimTickOption : -1, (int32)M.FadeDir, bPoses ? 1 : 0, Adv, AdvN, ExtRate);
}

bool ARDCrowd24::PoseForBake24(USkeletalMeshComponent* Body, const TArray<USkeletalMeshComponent*>& Parts, UAnimationAsset* Anim, float Time)
{
	if (!Body || !Anim || !Body->GetSkeletalMeshAsset()) return false;
#if WITH_EDITOR
	Body->SetUpdateAnimationInEditor(true);
#endif
	Body->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	Body->PlayAnimation(Anim, false);
	Body->SetPlayRate(0.f);
	Body->SetPosition(Time, false);
	Body->TickAnimation(0.f, false);
	Body->RefreshBoneTransforms();
	for (USkeletalMeshComponent* P : Parts) if (P && P != Body) P->SetLeaderPoseComponent(Body, true);
	Body->MarkRenderDynamicDataDirty();
	UAnimSingleNodeInstance* Si = Body->GetSingleNodeInstance();
	return Si && Si->GetCurrentAsset() == Anim;
}
