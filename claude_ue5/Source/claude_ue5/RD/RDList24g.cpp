// The user's list of 2026-12-05 (docs/improvements24.txt, "Shoppers at the stalls" and "People passing through"; the plan
// docs/improvements24_plan.md), PR 7: shoppers queued at every city's square's stands and people passing through it, as members of the square's
// crowd (ARDCrowd24, RDCrowd24.h) of other kinds: each a line laid ahead of time and a timer, decided five times a second; no FSM, no goal tree.
//   - shoppers (rd.Shoppers24): at each of the square's twelve stands 1 to 3 (a hash of the stand; by the crowd's share of the day's number)
//     queue in a line out from the counter's front (80 cm apart, beside the stand's middle on the other side from its buyer's place, so F before
//     the counter still reaches the stand), the first haggling (the Talk clip, facing the keeper; a raised call now and then: a line over its head
//     shown within 12 m of her, the sound Town.Haggle24 when there is one), after 8 to 20 s leaving with a sack or a basket in hand (Heaven: a
//     shopping bag; TownProps Shop24.*, 963 shop) along a line out of the square, fading out past its edge (PR 1's fade); new ones come in from
//     the roads' mouths;
//   - passers (rd.Passers24): porters with a sack on the shoulder (the SackCarry clip, TownProps Shop24.Shoulder) along the main road from
//     beyond one edge of the square to beyond the other, or from a cross road to a trade's door (fading in, and out at the end); a rider leading
//     the Tripo horse across the square by its rope (the LeadWalk clip, the horse's bit kept over the leading fist, a cord between); Heaven: a
//     delivery trolley pushed (a hand truck and a crate, Heaven.Shop24.*) instead, no porters or horses;
//   - carts (rd.Carts24): one or two at a time drawn slowly along the main road through the square (the town's Town.Cart on a mover, the horse
//     or an ox (ShopAnimals24) walking before it on its walk clip); crowd members, shoppers and porters on its way step aside (moved off its
//     way, held there while it passes), it waits for her, a led horse or a trolley, and a townsperson (8 s at most). Not in Heaven.
// Every draw from hashes of the town's seed and the crowd's counts (never the plan's streams); nothing laid in the town: the containers are
// unchanged. GetShopLines24 lists the state for the tests (884 shoppers24, shoppers24h).
#include "RD/RDCrowd24.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "RD/RDList25c.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimationAsset.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/IConsoleManager.h"
#include "Algo/Reverse.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList24g, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDShoppers24(TEXT("rd.Shoppers24"), 1, TEXT("Shoppers queued at the square's stands, haggling and leaving with a thing in hand (1), or none (0)"));
	TAutoConsoleVariable<int32> CVarRDPassers24(TEXT("rd.Passers24"), 1, TEXT("Porters, a rider leading a horse (Heaven: a delivery trolley) passing through the square (1), or none (0)"));
	TAutoConsoleVariable<int32> CVarRDCarts24(TEXT("rd.Carts24"), 1, TEXT("Carts drawn slowly along the main road through the square, the crowd stepping aside (1), or none (0)"));
	/** the queue's places: 80 cm apart, the first 205 cm out from the stand's middle, beside it (the buyer's place is 190 cm the other side) */
	constexpr float RDS24Gap = 80.f, RDS24Front = 205.f, RDS24CallReach = 1200.f;
	/** nobody within this of a cart's box (cm; the test's bar is 60) */
	constexpr float RDS24Clear = 75.f;
	const float RDS24Sides[4] = { -95.f, -70.f, -120.f, -45.f };
	const FName RDS24Tag(TEXT("RDShop24"));
	const FIntPoint RDS24Dir4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };

	float RDS24Yaw(const FVector& D) { return FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); }
	FVector RDS24Dir(float Yaw) { return FRotator(0.f, Yaw, 0.f).Vector(); }
	/** her right of a way along D */
	FVector RDS24Right(const FVector& D) { return FVector(-D.Y, D.X, 0.f); }
	bool RDS24Trade(uint8 K)
	{
		return K == TK_Smithy || K == TK_Store || K == TK_Healer || K == TK_Storehouse || K == TK_Tavern || K == TK_Foundry || K == TK_Workshop || K == TK_Warehouse || K == TK_Shop;
	}
	/** a piece's mesh as a movable component of the crowd (no collision unless asked: then pawns only, never the camera) */
	UStaticMeshComponent* RDS24Mesh(AActor* Owner, const FRDPiece* P, bool bCollide)
	{
		if (!Owner || !P || !P->Mesh) return nullptr;
		UStaticMeshComponent* C = RDPoolStatic25(Owner, Owner->GetRootComponent(), NAME_None, P->Mesh);          // (the list of 2026-12-07, PR 3: the pool's, registered)
		if (!C) return nullptr;
		if (P->Material) C->SetMaterial(0, P->Material);
		C->SetMobility(EComponentMobility::Movable);
		C->SetCanEverAffectNavigation(false);
		if (bCollide && P->bCollision)
		{
			C->SetCollisionObjectType(ECC_WorldDynamic);
			C->SetCollisionResponseToAllChannels(ECR_Ignore);
			C->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
			C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		}
		else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->ComponentTags.Add(RDS24Tag);
		return C;
	}
	USkeletalMeshComponent* RDS24Animal(AActor* Owner, const FRDTownAnimalDef& D)
	{
		if (!Owner || !D.Mesh) return nullptr;
		USkeletalMeshComponent* B = RDPoolSkel25(Owner, Owner->GetRootComponent(), D.Mesh);          // (the list of 2026-12-07, PR 3: the pool's, registered)
		if (!B) return nullptr;
		B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		B->SetCanEverAffectNavigation(false);
		B->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		B->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
		B->bEnableUpdateRateOptimizations = true;
		B->SetRelativeScale3D(FVector(FMath::Max(D.Scale, 0.05f)));
		B->ComponentTags.Add(RDS24Tag);
		if (D.Walk) B->PlayAnimation(D.Walk, true);
		return B;
	}
	/** an animal's clip set (walking at a rate, or its idle) only when it changes */
	void RDS24AnimalClip(USkeletalMeshComponent* B, const FRDTownAnimalDef& D, bool bWalk, float Rate)
	{
		if (!B) return;
		UAnimationAsset* A = bWalk ? D.Walk.Get() : D.Idle.Get();
		if (!A) A = D.Walk ? D.Walk.Get() : D.Idle.Get();
		if (!A) return;
		const UAnimSingleNodeInstance* Si = B->GetSingleNodeInstance();
		if (!Si || Si->GetAnimationAsset() != A) B->PlayAnimation(A, true);
		B->SetPlayRate(bWalk ? FMath::Clamp(Rate, 0.3f, 2.5f) : 1.f);
	}
	/** a line broken into rows of about Width characters at spaces */
	FString RDS24Wrap(const FString& S, int32 Width)
	{
		TArray<FString> Words; S.ParseIntoArray(Words, TEXT(" "));
		FString Out, Row;
		for (const FString& W : Words)
		{
			if (!Row.IsEmpty() && Row.Len() + 1 + W.Len() > Width) { Out += Row + TEXT("\n"); Row.Reset(); }
			Row += Row.IsEmpty() ? W : TEXT(" ") + W;
		}
		return Out + Row;
	}
}

// ================================================================================================ the generator's side
TArray<FString> ARDDungeonGenerator::GetShopLines24() const
{
	if (const ARDCrowd24* C = Crowd24.Get()) return C->ShopLines24();
	return { FString::Printf(TEXT("shop|none|%d|%d|%d"), CVarRDShoppers24.GetValueOnGameThread(), CVarRDPassers24.GetValueOnGameThread(), CVarRDCarts24.GetValueOnGameThread()) };
}

bool ARDDungeonGenerator::ForceShopCart24() { return Crowd24 && Crowd24->ForceCart24(); }
bool ARDDungeonGenerator::ForceShopPasser24(int32 Kind) { return Crowd24 && Kind >= 2 && Kind <= 4 && Crowd24->ForcePasser24((uint8)Kind); }

// ================================================================================================ the crowd's side: made and taken away
uint32 ARDCrowd24::ShopHash24(uint32 A, uint32 B) const
{
	return HashCombine(HashCombine(TownSeed ^ 0x5B24u, A * 2654435761u + 0x7B24u), B * 40503u ^ 0x7F4A7C15u);
}

int32 ARDCrowd24::CrowdNum24() const
{
	int32 N = 0;
	for (const FRDCrowdMember24& M : Members) if (M.Kind == 0) ++N;
	return N;
}

int32 ARDCrowd24::FindMember24(int32 Id) const
{
	for (int32 I = 0; I < Members.Num(); ++I) if (Members[I].Id == Id) return I;
	return -1;
}

void ARDCrowd24::ShopInit24()
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	if (!G || !S) return;
	ShopCity24 = G->TownPlan == 5 ? 1 : 0;
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	auto Ground = [&](FVector P) { P.Z = S->CrowdGroundZ24(FVector2D(P)); return P; };
	// ---- the main road through the square: from the gate toward the castle, along the gate's way in
	FVector Mid = FVector::ZeroVector; for (const FVector& P : PFree) Mid += P; if (PFree.Num() > 0) Mid /= PFree.Num();
	if (!S->TownGateOut.IsNearlyZero() && S->TownSquare.Area() > 0)
	{
		MainDir24 = -S->TownGateOut.GetSafeNormal2D();
		MainA24 = FVector(S->TownGate.X, S->TownGate.Y, Mid.Z);
		const float T = G->TileSize * 0.5f;
		const FVector Lo = S->LocalToWorld(S->TownSquare.Min) - FVector(T, T, 0.f), Hi = S->LocalToWorld(S->TownSquare.Max - FIntPoint(1, 1)) + FVector(T, T, 0.f);
		float T0 = -1e9f, T1 = 1e9f; bool bMiss = false;
		for (int32 Ax = 0; Ax < 2 && !bMiss; ++Ax)
		{
			const float D = Ax == 0 ? MainDir24.X : MainDir24.Y, A = Ax == 0 ? MainA24.X : MainA24.Y;
			const float L = Ax == 0 ? FMath::Min(Lo.X, Hi.X) : FMath::Min(Lo.Y, Hi.Y), H = Ax == 0 ? FMath::Max(Lo.X, Hi.X) : FMath::Max(Lo.Y, Hi.Y);
			if (FMath::Abs(D) < 1e-4f) { if (A < L || A > H) bMiss = true; continue; }
			float Ta = (L - A) / D, Tb = (H - A) / D; if (Ta > Tb) Swap(Ta, Tb);
			T0 = FMath::Max(T0, Ta); T1 = FMath::Min(T1, Tb);
		}
		bMain24 = !bMiss && T1 - T0 > 600.f;
		MainIn24 = T0; MainOut24 = T1;
	}
	// ---- the stands: their queues' places (beside the middle, out from the counter, free crowd ground), their keepers behind
	for (const ARDSection::FTownSpot& Sp : S->TownSpots)
	{
		if (Sp.Kind != TS_Stall || Sp.Bld < 0 || !S->TownSquare.Contains(S->WorldToLocal(Sp.At))) continue;
		FRDShopStall24 St;
		St.At = Sp.At; St.Yaw = Sp.Yaw; St.Trade = Sp.Bld & 15;
		const FVector F = RDS24Dir(Sp.Yaw), Side(-F.Y, F.X, 0.f);
		St.Keeper = Ground(Sp.At - F * 200.f);
		(void)Side;
		ShopSlots24(St);
		St.WantMax = 1 + (int32)(ShopHash24(0x100u, (uint32)ShopStalls24.Num()) % 3u);
		St.Want = FMath::Min(St.WantMax, St.Slots.Num());
		ShopStalls24.Add(St);
	}
	// ---- the roads' mouths and their ways out; the cross roads' (across the main road)
	const int32 N = S->GetTownTiles();
	for (const FVector& Mo : PMouths)
	{
		const FIntPoint T = S->WorldToLocal(Mo);
		for (const FIntPoint& D : RDS24Dir4)
		{
			const FIntPoint O = T + D;
			if (S->TownSquare.Contains(O) || O.X < 0 || O.Y < 0 || O.X >= N || O.Y >= N || !S->IsWalkable(O)) continue;
			const int32 I = O.Y * N + O.X;
			if (!S->TownRoadMask.IsValidIndex(I) || S->TownRoadMask[I] == 0) continue;
			MouthAt24.Add(Mo); MouthOut24.Add(FVector((float)D.X, (float)D.Y, 0.f));
			if (!bMain24 || FMath::Abs(FVector::DotProduct(MouthOut24.Last(), MainDir24)) < 0.3f) CrossMouths24.Add(MouthAt24.Num() - 1);
			break;
		}
	}
	// ---- the trades' doors near the square (the porters' ends)
	for (const ARDSection::FTownBld& B : S->TownBlds)
	{
		if (!RDS24Trade(B.Kind) || B.State != 0 || B.bBoarded || B.DoorSide < 0 || B.DoorSide > 3) continue;
		const FIntPoint O = B.DoorTile + RDS24Dir4[B.DoorSide];
		if (!S->IsWalkable(O)) continue;
		const FVector P = Ground(S->LocalToWorld(O));
		if (FVector::Dist2D(P, Mid) < 4500.f) TradeDoors24.Add(P);
	}
	NextPasser24 = Now + FMath::Lerp(4.f, 12.f, ShopU24(0x110u));
	NextCart24 = Now + FMath::Lerp(10.f, 30.f, ShopU24(0x111u));
	int32 Places = 0; for (const FRDShopStall24& St : ShopStalls24) Places += St.Slots.Num();
	UE_LOG(LogRDList24g, Log, TEXT("RDSHOP24 %s: %d stands (%d queue places), main road %s (%.0f m in the square), %d road mouths (%d across), %d trades' doors"),
		*City, ShopStalls24.Num(), Places, bMain24 ? TEXT("through") : TEXT("none"), bMain24 ? (MainOut24 - MainIn24) / 100.f : 0.f, MouthAt24.Num(), CrossMouths24.Num(), TradeDoors24.Num());
}

void ARDCrowd24::ShopClear24()
{
	for (FRDShopCart24& C : Carts24) { RDPoolGive25(C.Cart); RDPoolGive25(C.Animal); Wagon25Free(C); }          // (the list of 2026-12-07, PR 3: back to the pool; PR 6: the wagon's rig)
	Carts24.Reset();
	for (FRDShopStall24& St : ShopStalls24) St.Queue.Reset();
}

void ARDCrowd24::ShopGone24(FRDCrowdMember24& M)
{
	for (UPrimitiveComponent* C : { (UPrimitiveComponent*)M.Held.Get(), (UPrimitiveComponent*)M.Horse.Get(), (UPrimitiveComponent*)M.Rope.Get(),
		(UPrimitiveComponent*)M.Trolley.Get(), (UPrimitiveComponent*)M.Crate.Get(), (UPrimitiveComponent*)M.Text.Get() })
		RDPoolGive25(C);          // (the list of 2026-12-07, PR 3: back to the pool, reset and hidden)
	M.Held = nullptr; M.Horse = nullptr; M.Rope = nullptr; M.Trolley = nullptr; M.Crate = nullptr; M.Text = nullptr;
}

// ================================================================================================ helpers
bool ARDCrowd24::ShopOnMainWay24(const FVector& P) const
{
	// (within 3 m of the main road's middle line inside the square: the carts' way and its margin (their box 87 cm wide each side, the
	// members moved off it to 197 cm))
	if (!bMain24 || ShopCity24 == 1) return false;
	const FVector D = P - MainA24;
	const float Al = FVector::DotProduct(D, MainDir24);
	return Al > MainIn24 - 100.f && Al < MainOut24 + 100.f && FMath::Abs(FVector::DotProduct(D, RDS24Right(MainDir24))) < 300.f;
}

bool ARDCrowd24::ShopOnCartWay24(const FVector& P) const
{
	for (const FRDShopCart24& C : Carts24)
	{
		if (C.bDone) continue;
		const FVector D = P - C.Pos;
		const float Al = FVector::DotProduct(D, C.Dir), Ac = FVector::DotProduct(D, RDS24Right(C.Dir));
		if (Al > -C.HalfL - 150.f && Al < C.Front + 500.f && FMath::Abs(Ac) < C.HalfW + 150.f) return true;
	}
	return false;
}

void ARDCrowd24::ShopSlots24(FRDShopStall24& St) const
{
	// (the queue's line: out from the counter beside the stand's middle (the buyer's place is the other side), straight out or bent away
	// from the buyer's side; the line with the most free places (3 at most). v24: six of Brokenspire's twelve stands had none on the four
	// straight lines tried; why the plain line's first place was refused is kept for the tests)
	const ARDSection* S = Section.Get();
	if (!S) return;
	const FVector F = RDS24Dir(St.Yaw), Side(-F.Y, F.X, 0.f);
	// (v25: the six stands with no place had "a blocked tile" 205 cm out: their fronts' tile is blocked (the stand's own laid parts, or its
	// tile reaching that far). The first place is tried further out, 205 to 360 cm, the nearest line with three places taken; each front's
	// refusal of the plain line kept, with its tile against the stand's)
	const FIntPoint T0 = S->WorldToLocal(St.At);
	St.Why.Reset();
	TArray<FVector> Best;
	auto Line = [&](float Front, float Off, float Bend)
	{
		const FVector Out = FRotator(0.f, Bend, 0.f).RotateVector(F);
		TArray<FVector> Sl;
		const FVector P0 = St.At + F * Front + Side * Off;
		for (int32 K = 0; K < 3; ++K)
		{
			FVector P = P0 + Out * (RDS24Gap * K);
			if (!S->CrowdFree24(P, 26.f) || ShopOnMainWay24(P)) break;
			P.Z = S->CrowdGroundZ24(FVector2D(P));
			Sl.Add(P);
		}
		if (Sl.Num() > Best.Num()) Best = Sl;
		return Best.Num() == 3;
	};
	bool bDone = false;
	for (const float Front : { RDS24Front, 255.f, 305.f, 360.f })
	{
		{
			const FVector Pw = St.At + F * Front + Side * RDS24Sides[0];
			const FString W = S->CrowdWhy24(Pw, 26.f);
			const FIntPoint T = S->WorldToLocal(Pw);
			// (and the nearest other stand to that point: v26's refused fronts were all blocked tiles, a tile or two out)
			float Nd = 1e9f;
			for (const ARDSection::FTownSpot& Sp : S->TownSpots) if (Sp.Kind == TS_Stall && FVector::Dist2D(Sp.At, St.At) > 10.f) Nd = FMath::Min(Nd, FVector::Dist2D(Sp.At, Pw));
			if (!W.IsEmpty()) St.Why += FString::Printf(TEXT("%s%.0f: %s (tile %+d,%+d; another stand %.0f cm off)"), St.Why.IsEmpty() ? TEXT("") : TEXT("; "), Front, *W, T.X - T0.X, T.Y - T0.Y, Nd);
		}
		for (const float Bend : { 0.f, -25.f, -45.f, -65.f })
		{
			for (const float Off : { -95.f, -70.f, -120.f, -45.f, -150.f, -180.f }) if ((bDone = Line(Front, Off, Bend))) break;
			if (bDone) break;
		}
		if (bDone) break;
	}
	// (v26: six of Brokenspire's stands still had none: the tiles before their counters are blocked a tile or two out (the outer row of the
	// square's stands faces the backs of the inner row, and the plan's first stands stand by others). The line then starts beside the stand,
	// past its counter's end (its counter spans 170 cm each side of its middle), and runs out sideways or slanting, on either side)
	for (const float Front : { 120.f, 60.f, 180.f, 0.f })
	{
		if (bDone) break;
		for (const float Off : { -240.f, -290.f, 270.f, 320.f })
		{
			const float Sg = Off < 0.f ? -1.f : 1.f;
			for (const float Bend : { 0.f, 45.f, 90.f }) if ((bDone = Line(Front, Off, Sg * Bend))) break;
			if (bDone) break;
		}
	}
	St.Slots = Best;
}
float ARDCrowd24::ShopReach24(const FVector& P, const FVector& D, float Max) const
{
	const ARDSection* S = Section.Get();
	if (!S) return 0.f;
	for (float X = 0.f; X <= Max; X += 50.f)
		if (!S->IsWalkable(S->WorldToLocal(P + D * X))) return FMath::Max(0.f, X - 60.f);
	return Max;
}

FVector ARDCrowd24::ShopRoadOut24(int32 Mouth, float Max) const
{
	const ARDSection* S = Section.Get();
	if (!S || !MouthAt24.IsValidIndex(Mouth)) return FVector::ZeroVector;
	const FVector P = MouthAt24[Mouth], D = MouthOut24[Mouth];
	const float R = ShopReach24(P + D * 150.f, D, Max - 150.f);
	FVector Q = P + D * (150.f + R);
	Q.Z = S->CrowdGroundZ24(FVector2D(Q));
	return Q;
}

int32 ARDCrowd24::ShopLook24(uint8 Kind, uint32 Salt) const
{
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G) return -1;
	// (the city's looks by their weights: a shopper with a Talk clip, a porter with SackCarry, a leader with LeadWalk (any when none has))
	for (int32 Pass_ = 0; Pass_ < 2; ++Pass_)
	{
		float Sum = 0.f;
		TArray<int32> Ix; TArray<float> W;
		for (int32 K = 0; K < Looks.Num(); ++K)
		{
			if (!G->CrowdLooks24.IsValidIndex(Looks[K])) continue;
			const FRDCrowdLook24& L = G->CrowdLooks24[Looks[K]];
			if (!L.Mesh || !L.Walk) continue;
			if (Pass_ == 0 && ((Kind == 1 && !L.Talk) || (Kind == 2 && !L.SackCarry) || (Kind == 3 && !L.LeadWalk))) continue;
			Ix.Add(Looks[K]); W.Add(Weights[K]); Sum += Weights[K];
		}
		if (Ix.Num() == 0 || Sum <= 0.f) { if (Kind == 2) return -1; continue; }
		float Pick = ShopU24(0x120u + Kind, Salt) * Sum;
		for (int32 K = 0; K < Ix.Num(); ++K) { Pick -= W[K]; if (Pick <= 0.f) return Ix[K]; }
		return Ix.Last();
	}
	return -1;
}

void ARDCrowd24::ShopHold24(FRDCrowdMember24& M, FName Prop)
{
	ARDDungeonGenerator* G = Gen.Get();
	if (M.Held) { RDPoolGive25(M.Held); M.Held = nullptr; M.HeldName = NAME_None; }          // (the list of 2026-12-07, PR 3: to the pool)
	if (!G || !M.Body || Prop.IsNone()) return;
	const FRDTownProp* P = G->TownProps.Find(Prop);
	if (!P || !P->Mesh) { ShopMissing24.AddUnique(FString::Printf(TEXT("no prop %s (963 shop)"), *Prop.ToString())); return; }
	UStaticMeshComponent* C = RDPoolStatic25(this, M.Body, P->Bone, P->Mesh);          // (the list of 2026-12-07, PR 3: the pool's, registered)
	if (!C) return;
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCanEverAffectNavigation(false);
	C->SetCastShadow(false);
	C->SetRelativeTransform(P->Grip);
	C->ComponentTags.Add(RDS24Tag);
	M.Held = C; M.HeldName = Prop;
}

void ARDCrowd24::ShopSay24(FRDCrowdMember24& M, const FString& Line, float Secs)
{
	if (Line.IsEmpty()) return;
	if (!M.Text)
	{
		UTextRenderComponent* T = RDPoolText25(this, RootComponent);          // (the list of 2026-12-07, PR 3: the pool's, registered)
		if (!T) return;
		T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextBottom);
		T->SetWorldSize(16.f); T->SetTextRenderColor(FColor(255, 236, 200)); T->SetCastShadow(false);
		T->ComponentTags.Add(RDS24Tag);
		M.Text = T;
	}
	M.Text->SetText(FText::FromString(RDS24Wrap(Line, 32)));
	M.Text->SetVisibility(true);
	M.SaidUntil = (GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f) + Secs;
}

void ARDCrowd24::ShopFadeOut24(FRDCrowdMember24& M)
{
	ARDDungeonGenerator* G = Gen.Get();
	if (M.FadeDir < 0 || !G) return;
	M.FadeDir = -1;
	if (M.bHidden || M.bInst) { M.Fade = 0.f; return; }
	TArray<USkeletalMeshComponent*> Ps; for (USkeletalMeshComponent* P : M.Parts) Ps.Add(P);
	M.bFadeMats = RDFadeBody24(G->FadeMasters24, M.Body, Ps, M.Fade) > 0;
	if (!M.bFadeMats) M.Fade = 0.f;
}

// ================================================================================================ shoppers
bool ARDCrowd24::ShopJoin24(int32 StallIx, float Now, bool bAtSlot)
{
	ARDSection* S = Section.Get();
	if (!S || !ShopStalls24.IsValidIndex(StallIx)) return false;
	FRDShopStall24& St = ShopStalls24[StallIx];
	const int32 Q = St.Queue.Num();
	if (!St.Slots.IsValidIndex(Q)) return false;
	const FVector P = St.Slots[Q];
	if (!S->CrowdFree24(P, 24.f)) return false;          // (a place of work or a performer laid there since)
	const uint32 Salt = (uint32)Made;
	const int32 Look = ShopLook24(1, Salt);
	const float Face = RDS24Yaw(St.Keeper - P);
	int32 I = -1;
	if (bAtSlot) I = AddMember(Now, false, 1, &P, Look);
	else
	{
		// (in from a road's mouth: the one a hash picks)
		if (MouthAt24.Num() == 0) return false;
		const FVector From = MouthAt24[(int32)(ShopHash24(0x130u, Salt) % (uint32)MouthAt24.Num())];
		I = AddMember(Now, true, 1, &From, Look);
	}
	if (I < 0) return false;
	FRDCrowdMember24& M = Members[I];
	M.Stall = StallIx; M.Slot = Q; M.Kind = 1;
	if (bAtSlot) { M.Shop = 2; M.State = 3; M.FaceYaw = Face; M.Yaw = Face; SetClip(M, 0); }
	else
	{
		M.Shop = 1;
		if (!SendTo24(M, P, Face, 5)) { M.Fade = 0.f; RemoveMember(I); return false; }
	}
	St.Queue.Add(M.Id);
	++Joined24;
	return true;
}

bool ARDCrowd24::ShopLeave24(FRDCrowdMember24& M, float Now)
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	if (!G || !S) return false;
	if (ShopStalls24.IsValidIndex(M.Stall)) { ShopStalls24[M.Stall].Queue.Remove(M.Id); if (M.Shop == 3) ++ShopStalls24[M.Stall].Served; }
	const bool bBought = M.Shop == 3;
	M.Shop = 4; M.Slot = -1;
	// (what it bought: a sack or a basket (a hash), Heaven a bag)
	if (bBought)
	{
		const FName Prop = ShopCity24 == 1 ? FName(TEXT("Shop24.Bag")) : (ShopHash24(0x140u, (uint32)M.Id) & 1u) ? FName(TEXT("Shop24.Sack")) : FName(TEXT("Shop24.Basket"));
		ShopHold24(M, Prop);
		++Left24;
		if (M.Held) ++LeftHolding24;
	}
	// (its way out: to a road's mouth (a hash), then on past the square's edge along that road; faded out at its end)
	bool bWay = false;
	for (int32 Try = 0; Try < 3 && MouthAt24.Num() > 0 && !bWay; ++Try)
	{
		const int32 K = (int32)(ShopHash24(0x141u + Try, (uint32)M.Id) % (uint32)MouthAt24.Num());
		if (!SendTo24(M, MouthAt24[K], M.Yaw, 5)) continue;
		M.Line.Add(ShopRoadOut24(K, 350.f));
		bWay = true;
	}
	if (!bWay) { ShopFadeOut24(M); return true; }
	M.bFadeAtEnd = true;
	return true;
}

// ================================================================================================ passers
bool ARDCrowd24::ShopPasser24(uint8 Kind, float Now)
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	PasserWhy24 = FString::Printf(TEXT("kind %d: "), (int32)Kind);
	if (!G || !S) { PasserWhy24 += TEXT("no town"); return false; }
	const uint32 Salt = (uint32)Made * 7u + (uint32)ShopCounter24++;
	if ((Kind == 2 || Kind == 3) && ShopCity24 == 1) { PasserWhy24 += TEXT("not in Heaven"); return false; }
	if (Kind == 4 && ShopCity24 != 1) { PasserWhy24 += TEXT("only in Heaven"); return false; }
	const int32 Look = ShopLook24(Kind, Salt);
	if (Look < 0) { PasserWhy24 += TEXT("no look"); ShopMissing24.AddUnique(Kind == 2 ? TEXT("no look with SackCarry (963 clips_shop): no porters") : TEXT("no look for a passer")); return false; }
	auto Ground = [&](FVector P) { P.Z = S->CrowdGroundZ24(FVector2D(P)); return P; };
	TArray<FVector> Way;
	// ---- the way
	auto MainWay = [&](float Lat) -> bool
	{
		if (!bMain24) return false;
		const float Sg0 = (ShopHash24(0x150u, Salt) & 1u) ? 1.f : -1.f;
		for (const float Sg : { Sg0, -Sg0 })
		for (const float L : { Lat, -Lat, Lat + 60.f, -Lat - 60.f, Lat - 60.f, -Lat + 60.f })
		{
			const FVector Dir = MainDir24 * Sg, Rt = RDS24Right(Dir);
			const FVector E0 = MainA24 + MainDir24 * (Sg > 0.f ? MainIn24 : MainOut24), E1 = MainA24 + MainDir24 * (Sg > 0.f ? MainOut24 : MainIn24);
			const FVector Pin = E0 + Dir * 60.f + Rt * L, Pout = E1 - Dir * 60.f + Rt * L;
			TArray<FVector> In;
			if (S->CrowdSegFree24(Pin, Pout, 28.f)) In = { Pin, Pout };
			else if (!S->CrowdFree24(Pin, 28.f) || !S->CrowdFree24(Pout, 28.f) || !S->CrowdTilePath24(Pin, Pout, In) || In.Num() < 2) continue;
			const float Rb = ShopReach24(E0 + Rt * L, -Dir, 1200.f), Rf = ShopReach24(E1 + Rt * L, Dir, 1200.f);
			Way.Reset();
			Way.Add(Ground(E0 - Dir * Rb + Rt * L));
			for (const FVector& P : In) Way.Add(Ground(P));
			Way.Add(Ground(E1 + Dir * Rf + Rt * L));
			return true;
		}
		return false;
	};
	auto CrossWay = [&]() -> bool
	{
		// (from one cross mouth to another on the far side, through the square's free tiles)
		if (CrossMouths24.Num() < 2) return false;
		const int32 A = CrossMouths24[(int32)(ShopHash24(0x151u, Salt) % (uint32)CrossMouths24.Num())];
		int32 B = -1; float Best = -1.f;
		for (const int32 K : CrossMouths24)
		{
			if (K == A || FVector::DotProduct(MouthOut24[K], MouthOut24[A]) > -0.5f) continue;
			const float D = FVector::Dist2D(MouthAt24[K], MouthAt24[A]);
			if (D > Best) { Best = D; B = K; }
		}
		if (B < 0) return false;
		TArray<FVector> In;
		if (S->CrowdSegFree24(MouthAt24[A], MouthAt24[B], 28.f)) In = { MouthAt24[A], MouthAt24[B] };
		else if (!S->CrowdTilePath24(MouthAt24[A], MouthAt24[B], In) || In.Num() < 2) return false;
		Way.Reset();
		Way.Add(ShopRoadOut24(A, 900.f));
		for (const FVector& P : In) Way.Add(Ground(P));
		Way.Add(ShopRoadOut24(B, 900.f));
		return true;
	};
	auto DoorWay = [&]() -> bool
	{
		// (a porter between a cross road and a trade's door, either way: over the town's tiles)
		if (CrossMouths24.Num() == 0 || TradeDoors24.Num() == 0) return false;
		const int32 A = CrossMouths24[(int32)(ShopHash24(0x152u, Salt) % (uint32)CrossMouths24.Num())];
		const FVector Door = TradeDoors24[(int32)(ShopHash24(0x153u, Salt) % (uint32)TradeDoors24.Num())];
		const FVector From = ShopRoadOut24(A, 900.f);
		TArray<FVector> P = S->FindPathWorld(From, Door);
		if (P.Num() < 2) return false;
		float Len = 0.f; for (int32 K = 1; K < P.Num(); ++K) Len += FVector::Dist2D(P[K - 1], P[K]);
		if (Len > 9000.f) return false;
		P[0] = From; P.Last() = Door;
		if (ShopHash24(0x154u, Salt) & 1u) Algo::Reverse(P);
		Way.Reset();
		for (const FVector& Q : P) Way.Add(Ground(Q));
		return true;
	};
	bool bOk = false;
	if (Kind == 2) bOk = (ShopU24(0x155u, Salt) < 0.6f && MainWay(200.f)) || DoorWay() || MainWay(200.f) || CrossWay();
	else if (Kind == 3) bOk = CrossWay() || MainWay(260.f);
	else bOk = CrossWay() || (MouthAt24.Num() >= 2 && [&]()
	{
		// (Heaven: any two mouths far apart)
		const int32 A0 = (int32)(ShopHash24(0x156u, Salt) % (uint32)MouthAt24.Num());
		for (int32 Ka = 0; Ka < MouthAt24.Num(); ++Ka)
		{
			const int32 A = (A0 + Ka) % MouthAt24.Num();
			int32 B = -1; float Best = 1500.f;
			for (int32 K = 0; K < MouthAt24.Num(); ++K) { const float D = FVector::Dist2D(MouthAt24[K], MouthAt24[A]); if (D > Best) { Best = D; B = K; } }
			TArray<FVector> In;
			if (B < 0) continue;
			if (S->CrowdSegFree24(MouthAt24[A], MouthAt24[B], 28.f)) In = { MouthAt24[A], MouthAt24[B] };
			else if (!S->CrowdTilePath24(MouthAt24[A], MouthAt24[B], In) || In.Num() < 2) continue;
			Way.Reset(); Way.Add(ShopRoadOut24(A, 400.f));
			for (const FVector& P : In) Way.Add(Ground(P));
			Way.Add(ShopRoadOut24(B, 400.f));
			return true;
		}
		return false;
	}()) || MainWay(200.f);
	if (!bOk || Way.Num() < 2)
	{
		PasserWhy24 += FString::Printf(TEXT("no way (main road %d, %d road mouths, %d across, %d trades' doors)"), bMain24 ? 1 : 0, MouthAt24.Num(), CrossMouths24.Num(), TradeDoors24.Num());
		ShopMissing24.AddUnique(FString::Printf(TEXT("no way for a passer of kind %d"), (int32)Kind)); return false;
	}
	// ---- the member, faded in at its way's start
	const FVector Start = Way[0];
	const int32 I = AddMember(Now, true, Kind, &Start, Look);
	if (I < 0) { PasserWhy24 += FString::Printf(TEXT("not made at (%.0f, %.0f)%s"), Start.X, Start.Y, ShopOnCartWay24(Start) ? TEXT(": on a cart's way") : TEXT("")); return false; }
	FRDCrowdMember24& M = Members[I];
	M.Kind = Kind;
	M.Line = MoveTemp(Way); M.Seg = 0; M.State = 0; M.bFadeAtEnd = true;
	M.Yaw = RDS24Yaw(M.Line[1] - M.Line[0]); M.FaceYaw = M.Yaw;
	if (Kind == 2) { ShopHold24(M, TEXT("Shop24.Shoulder")); ++Porters24; }
	if (Kind == 3)
	{
		// (the horse led beside her at its walk's pace; its bit kept over her fist (ShopPlace24), a cord between)
		if (G->ShopAnimals24.Num() == 0 || !G->ShopAnimals24[0].Mesh) { PasserWhy24 += TEXT("no horse"); ShopMissing24.AddUnique(TEXT("no horse (963 shop's ShopAnimals24)")); M.Fade = 0.f; RemoveMember(I); return false; }
		const FRDTownAnimalDef& D = G->ShopAnimals24[0];
		M.Speed = FMath::Min(M.Speed, FMath::Max(D.WalkSpeed, 60.f) * 0.9f);
		M.Horse = RDS24Animal(this, D);
		M.HorseYaw = M.Yaw;
		M.HorseOff = FVector2D(G->ShopLeadFist24.X - (D.HalfSize.X > 10.f ? D.HalfSize.X * 0.95f : 140.f), FMath::Max(G->ShopLeadFist24.Y + G->ShopHorseBit24.Y, 44.f));
		if (G->ReinsMesh)
		{
			UStaticMeshComponent* R = RDPoolStatic25(this, RootComponent, NAME_None, G->ReinsMesh);          // (the list of 2026-12-07, PR 3: the pool's)
			if (R)
			{
			R->SetMobility(EComponentMobility::Movable);
			R->SetCollisionEnabled(ECollisionEnabled::NoCollision); R->SetCastShadow(false);
			if (G->ReinsMaterial) R->SetMaterial(0, G->ReinsMaterial);
			if (UMaterialInstanceDynamic* Md = R->CreateDynamicMaterialInstance(0)) Md->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.12f, 0.06f, 0.03f));
			R->ComponentTags.Add(RDS24Tag);
			M.Rope = R;
			}
		}
		++Riders24;
	}
	if (Kind == 4)
	{
		M.Trolley = RDS24Mesh(this, G->Piece(TEXT("Heaven.Shop24.HandTruck")), false);
		M.Crate = RDS24Mesh(this, G->Piece(TEXT("Heaven.Shop24.Crate")), false);
		if (!M.Trolley) ShopMissing24.AddUnique(TEXT("no piece Heaven.Shop24.HandTruck (963 shop)"));
		++Trolleys24;
	}
	SetClip(M, WalkClip24(M));
	PasserWhy24 += TEXT("made");
	UE_LOG(LogRDList24g, Log, TEXT("RDSHOP24 a passer of kind %d (%s) on a way of %d points from (%.0f, %.0f) to (%.0f, %.0f)"), (int32)Kind,
		G->CrowdLooks24.IsValidIndex(M.Look) ? *G->CrowdLooks24[M.Look].Name.ToString() : TEXT("?"), M.Line.Num(), M.Line[0].X, M.Line[0].Y, M.Line.Last().X, M.Line.Last().Y);
	return true;
}

// ================================================================================================ carts
bool ARDCrowd24::ShopCart24(float Now)
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	if (!G || !S || !bMain24 || ShopCity24 == 1) return false;
	if (Wagon25Want()) return ShopWagon25(Now);          // (the list of 2026-12-07, PR 6: the covered wagon in its place; rd.Wagon25 0 the cart)
	const FRDPiece* P = G->Piece(TEXT("Town.Cart"));
	if (!P || !P->Mesh) { ShopMissing24.AddUnique(TEXT("no piece Town.Cart")); return false; }
	TArray<int32> Defs; for (int32 K = 0; K < G->ShopAnimals24.Num(); ++K) if (G->ShopAnimals24[K].Mesh && G->ShopAnimals24[K].Walk) Defs.Add(K);
	if (Defs.Num() == 0) { ShopMissing24.AddUnique(TEXT("no draught animal (963 shop's ShopAnimals24)")); return false; }
	const uint32 Salt = (uint32)CartsMade24 * 31u + (uint32)ShopCounter24++;
	const FVector Her = ShopHer24;
	CartWhy24.Reset();
	for (int32 Try = 0; Try < 2; ++Try)
	{
		const float Sg = ((ShopHash24(0x160u, Salt) + Try) & 1u) ? 1.f : -1.f;
		const FVector Dir = MainDir24 * Sg;
		const FVector E0 = MainA24 + MainDir24 * (Sg > 0.f ? MainIn24 : MainOut24), E1 = MainA24 + MainDir24 * (Sg > 0.f ? MainOut24 : MainIn24);
		const float Rb = ShopReach24(E0, -Dir, 1800.f), Rf = ShopReach24(E1, Dir, 1800.f);
		const FVector A = E0 - Dir * Rb, B = E1 + Dir * Rf;
		// (the list of 2026-12-07, PR 10: why each way was refused, said in the shop line (tests))
		const TCHAR* Way = Sg > 0.f ? TEXT("+") : TEXT("-");
		// (not made under her eyes, nor on another cart)
		if (FVector::Dist2D(A, Her) < 1200.f) { CartWhy24 += FString::Printf(TEXT("%s: her within 12 m; "), Way); continue; }
		int32 NCarts = 0, NMembers = 0, NWanderers = 0;
		for (const FRDShopCart24& O : Carts24) if (!O.bDone && FVector::Dist2D(O.Pos, A) < 1500.f) ++NCarts;
		// (nor on anyone: its rig's length from where it starts, 1.5 m about. The list of 2026-12-07, PR 10: the wanderers walk the main road
		// all day and kept that box taken; one only where the cart itself stands refuses it (they wait at a cart's way's edge, and the cart's
		// push steps the rest off its way, as it does every member it meets))
		for (const FRDCrowdMember24& M : Members)
		{
			const FVector D = M.Pos - A; const float Al = FVector::DotProduct(D, Dir), Ac = FVector::DotProduct(D, RDS24Right(Dir));
			if (M.Kind == RDWanderKind25) { if (Al > -220.f && Al < 220.f && FMath::Abs(Ac) < 160.f) ++NWanderers; }
			else if (Al > -300.f && Al < 900.f && FMath::Abs(Ac) < 250.f) ++NMembers;
		}
		if (NCarts + NMembers + NWanderers > 0)
		{
			CartWhy24 += FString::Printf(TEXT("%s: %d carts within 15 m, %d members, %d wanderers on its start; "), Way, NCarts, NMembers, NWanderers);
			continue;
		}
		FRDShopCart24 C;
		C.Id = CartsMade24; C.A = FVector(A.X, A.Y, 0.f); C.Dir = Dir; C.Len = FVector::Dist2D(A, B); C.S = 0.f;
		C.Speed = G->ShopCartSpeed24 * FMath::Lerp(0.85f, 1.1f, ShopU24(0x161u, Salt));
		C.AnimalDef = Defs[(int32)(ShopHash24(0x162u, Salt) % (uint32)Defs.Num())];
		const FRDTownAnimalDef& D = G->ShopAnimals24[C.AnimalDef];
		C.ClipSpeed = FMath::Max(D.WalkSpeed, 10.f);
		const bool bTurned = FMath::Abs(FMath::Sin(FMath::DegreesToRadians(G->ShopCartYaw24))) > 0.7f;
		C.HalfL = FMath::Max((bTurned ? P->Size.Y : P->Size.X) * 0.5f, 40.f);
		C.HalfW = FMath::Max((bTurned ? P->Size.X : P->Size.Y) * 0.5f, 30.f);
		C.AnimalHalf = D.HalfSize.X > 10.f ? D.HalfSize.X : 120.f;
		C.Front = C.HalfL + C.AnimalHalf * 1.6f;
		C.Cart = RDS24Mesh(this, P, true);
		C.Animal = RDS24Animal(this, D);
		C.Pos = C.A;
		Carts24.Add(C);
		++CartsMade24;
		CartWhy24 += TEXT("made");
		ShopTickCart24(Carts24.Last(), 0.f, Now);
		UE_LOG(LogRDList24g, Log, TEXT("RDSHOP24 a cart (%s before it) along the main road, %.0f m at %.0f cm/s"), *D.Name.ToString(), C.Len / 100.f, C.Speed);
		return true;
	}
	return false;
}

void ARDCrowd24::ShopTickCart24(FRDShopCart24& C, float Dt, float Now)
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	if (!G || !S || C.bDone) return;
	const FVector Dir = C.Dir, Rt = RDS24Right(Dir);
	C.Pos = C.A + Dir * C.S; C.Pos.Z = S->CrowdGroundZ24(FVector2D(C.Pos));
	const float HalfW = FMath::Max(C.HalfW, G->ShopAnimals24.IsValidIndex(C.AnimalDef) ? G->ShopAnimals24[C.AnimalDef].HalfSize.Y : 0.f);
	auto Local = [&](const FVector& P) { const FVector D = P - C.Pos; return FVector2D(FVector::DotProduct(D, Dir), FVector::DotProduct(D, Rt)); };
	FString Why;
	// ---- her: it waits
	{
		const FVector2D L = Local(ShopHer24);
		if (L.X > -C.HalfL && L.X < C.Front + 300.f && FMath::Abs(L.Y) < HalfW + 60.f) Why = TEXT("her");
	}
	// ---- the crowd: off its way (moved aside and held there while it passes), but a led horse or a trolley it waits for
	// (the list of 2026-12-07, PR 3 after G25b: a cart held still for rd.CartStall25 s holds nobody at its way's edge: the doomsayer's ring
	// across a held cart's way stood empty for 70 s, its six sent members re-held 0.6 s every frame while the cart never came. The push
	// below still moves anyone off its way once it goes on)
	const float Stall25 = RDCartStallS25();
	const bool bStalled25 = Stall25 >= 0.f && C.HeldSince >= 0.f && Now - C.HeldSince > Stall25;
	for (FRDCrowdMember24& M : Members)
	{
		if (M.Fade < 0.05f) continue;
		const FVector2D L = Local(M.Pos);
		if (L.X < -C.HalfL - 120.f || L.X > C.Front + 380.f) continue;
		const float Ay = FMath::Abs(L.Y);
		// (near its way and walking onto it: it stands until the cart is by; one walking beside the way or away from it goes on)
		if (Ay < HalfW + 150.f && !bStalled25)
		{
			bool bInto = Ay < HalfW + 90.f;
			if (!bInto && M.State == 0 && M.Line.IsValidIndex(M.Seg + 1)) bInto = FMath::Abs(Local(M.Line[M.Seg + 1]).Y) < Ay - 5.f;
			if (bInto) M.AsideUntil = FMath::Max(M.AsideUntil, Now + 0.6f);
		}
		if (Ay >= HalfW + 90.f) continue;
		if (M.Kind == 3 || M.Kind == 4) { if (Why.IsEmpty()) Why = M.Kind == 3 ? TEXT("a led horse") : TEXT("a trolley"); continue; }
		// (aside, the nearer side; the far side only while it is well ahead of the cart (v25: one whose near side was refused was moved across
		// the cart's way, through its box); else ahead along its way; else the cart waits)
		float Side = L.Y > 1.f ? 1.f : L.Y < -1.f ? -1.f : ((ShopHash24(0x170u, (uint32)M.Id) & 1u) ? 1.f : -1.f);
		auto Ok = [&](const FVector& To)
		{
			const FString W = S->CrowdWhy24(To, 20.f);
			return W.IsEmpty() || (W == TEXT("off the square") && S->IsWalkable(S->WorldToLocal(To)));
		};
		const float Step = FMath::Max(Dt, 1.f / 60.f) * 240.f;
		bool bMoved = false;
		for (int32 Flip = 0; Flip < 2 && !bMoved; ++Flip, Side = -Side)
		{
			if (Flip == 1 && L.X < C.Front + 150.f) break;
			const float WantY = Side * (HalfW + 110.f);
			const float St_ = FMath::Min(Step, FMath::Abs(WantY - L.Y) + 1.f);
			const FVector To = M.Pos + Rt * (WantY > L.Y ? St_ : -St_);
			if (!Ok(To)) continue;
			M.Pos = FVector(To.X, To.Y, S->CrowdGroundZ24(FVector2D(To)));
			bMoved = true;
		}
		if (!bMoved && L.X > C.HalfL)
		{
			const FVector To = M.Pos + Dir * Step;
			if (Ok(To)) { M.Pos = FVector(To.X, To.Y, S->CrowdGroundZ24(FVector2D(To))); bMoved = true; }
		}
		if (!bMoved) { if (Why.IsEmpty()) Why = TEXT("a member it cannot move"); continue; }
		if (!C.PushedIds.Contains(M.Id)) { C.PushedIds.Add(M.Id); ++C.Pushed; ++Pushed24; }
		if (M.State == 0 && M.Kind == 0) { M.Line.Reset(); M.State = 3; M.Until = Now + 1.5f; SetClip(M, 0); }
		FarWalkMoved26(M, Now);          // (the list of 2026-12-09, PR 4: pushed, it steps: g26g's held walkers slid with the cart's push)
	}
	// ---- the townsfolk: waited for 8 s at most
	if (Why.IsEmpty())
		for (const ARDTownsfolk* T : G->TownPeople)
		{
			if (!IsValid(T) || T->IsHidden()) continue;
			const FVector2D L = Local(T->GetActorLocation());
			if (L.X > -C.HalfL && L.X < C.Front + 250.f && FMath::Abs(L.Y) < HalfW + 50.f) { Why = TEXT("a townsperson"); break; }
		}
	if (Why == TEXT("a townsperson") && C.HeldSince >= 0.f && Now - C.HeldSince > 8.f) Why.Reset();
	if (C.bWagon25 && bWagon25Hold) Why = TEXT("held (test)");
	// ---- on, or held
	const FVector P0 = C.Pos;
	if (Why.IsEmpty()) { C.S = FMath::Min(C.S + C.Speed * Dt, C.Len); C.HeldSince = -1.f; }
	else if (C.HeldSince < 0.f) C.HeldSince = Now;
	C.Why = Why;
	C.Pos = C.A + Dir * C.S; C.Pos.Z = S->CrowdGroundZ24(FVector2D(C.Pos));
	const float Moved = FVector::Dist2D(P0, C.Pos);
	C.Moved += Moved;
	if (Dt > 1e-4f) C.SpeedNow = FMath::Lerp(C.SpeedNow, Moved / Dt, FMath::Min(1.f, Dt * 4.f));
	// ---- the nearest any member came to its box (tests: "no member within 60 cm of the cart's box"), once it is on its way
	// (the last word, after everything has moved this frame (PR 11's steps aside, bumps and children's runs come before it in the crowd's
	// frame): nobody within RDS24Clear of its box. v29 found PR 11's children and a leaving shopper inside it; v30 one 46 cm off its side,
	// moved there by a rule of another's after the cart's own push. Beside the box: out to the nearer side; before it (under the animal):
	// aside, else on ahead of the animal; behind it: back. The first one moved recorded with what it was doing)
	for (FRDCrowdMember24& M : Members)
	{
		if (M.Fade < 0.05f) continue;
		const FVector2D L = Local(M.Pos);
		const float Dx = FMath::Max(FMath::Abs(L.X) - C.HalfL, 0.f), Dy = FMath::Max(FMath::Abs(L.Y) - C.HalfW, 0.f);
		const bool bAhead = L.X > C.HalfL && L.X < C.Front + 40.f && FMath::Abs(L.Y) < HalfW + RDS24Clear;          // (by the animal)
		if (!bAhead && Dx * Dx + Dy * Dy >= RDS24Clear * RDS24Clear) continue;
		const bool bInside = Dx <= 0.f && Dy <= 0.f;
		if (bInside) ++C.Intruders; else ++C.Cleared;
		if (C.Intruder.IsEmpty())
		{
			C.Intruder = FString::Printf(TEXT("%s: id %d kind %d shop %d state %d ring %d at %.0f along %.0f across, fade %.2f, held %.1f s more"), bInside ? TEXT("inside") : TEXT("near"),
				M.Id, (int32)M.Kind, (int32)M.Shop, (int32)M.State, M.Ring, L.X, L.Y, M.Fade, FMath::Max(0.f, M.AsideUntil - Now));
			UE_LOG(LogRDList24g, Warning, TEXT("RDSHOP24 a member at a cart's box: %s"), *C.Intruder);
		}
		auto Ok = [&](const FVector& To)
		{
			const FString W = S->CrowdWhy24(To, 20.f);
			return W.IsEmpty() || (W == TEXT("off the square") && S->IsWalkable(S->WorldToLocal(To)));
		};
		TArray<FVector> Tries;
		const float Sd = L.Y >= 0.f ? 1.f : -1.f;
		const float Wd = (L.X > C.HalfL ? HalfW : C.HalfW) + RDS24Clear + 15.f;
		if (L.X < -C.HalfL) Tries.Add(C.Pos + Dir * (-C.HalfL - RDS24Clear - 15.f) + Rt * L.Y);          // (behind: back, the cart going away)
		Tries.Add(C.Pos + Dir * L.X + Rt * (Sd * Wd));
		if (L.X > C.HalfL) Tries.Add(C.Pos + Dir * (C.Front + RDS24Clear + 15.f) + Rt * L.Y);
		Tries.Add(C.Pos + Dir * L.X + Rt * (-Sd * Wd));
		bool bOut = false;
		for (const FVector& To : Tries) if (Ok(To)) { M.Pos = FVector(To.X, To.Y, S->CrowdGroundZ24(FVector2D(To))); bOut = true; break; }
		if (!bOut) { const FVector To = Tries[0]; M.Pos = FVector(To.X, To.Y, S->CrowdGroundZ24(FVector2D(To))); }
		M.AsideUntil = FMath::Max(M.AsideUntil, Now + 0.6f);
		if (M.State == 0 && M.Kind == 0) { M.Line.Reset(); M.State = 3; M.Until = Now + 1.5f; SetClip(M, 0); }
		FarWalkMoved26(M, Now);
	}
	for (const FRDCrowdMember24& M : Members)
	{
		if (C.Moved < 100.f) break;
		if (M.Fade < 0.5f || M.bHidden) continue;
		const FVector2D L = Local(M.Pos);
		const float Dx = FMath::Max(FMath::Abs(L.X) - C.HalfL, 0.f), Dy = FMath::Max(FMath::Abs(L.Y) - C.HalfW, 0.f);
		C.MinGap = FMath::Min(C.MinGap, FMath::Sqrt(Dx * Dx + Dy * Dy));
	}
	// ---- placed: the cart turned so its shafts lead (ShopCartYaw24), the animal before it
	const float Yaw = RDS24Yaw(Dir);
	C.Yaw = Yaw;
	if (C.bWagon25) Wagon25Place(C, Dt, Why.IsEmpty());
	if (const FRDPiece* P = G->Piece(TEXT("Town.Cart"))) if (C.Cart) C.Cart->SetWorldTransform(P->Adjust * FTransform(FRotator(0.f, Yaw + G->ShopCartYaw24, 0.f), C.Pos));
	if (C.Animal && G->ShopAnimals24.IsValidIndex(C.AnimalDef))
	{
		const FRDTownAnimalDef& D = G->ShopAnimals24[C.AnimalDef];
		FVector Ap = C.Pos + Dir * (C.HalfL + C.AnimalHalf * 0.6f); Ap.Z = S->CrowdGroundZ24(FVector2D(Ap));
		C.Animal->SetWorldLocationAndRotation(Ap, FRotator(0.f, Yaw + D.MeshYaw, 0.f));
		RDS24AnimalClip(C.Animal, D, Why.IsEmpty(), C.Speed / C.ClipSpeed);
	}
	if (C.S >= C.Len - 1.f) C.bDone = true;
}

// ================================================================================================ five times a second: the queues, the passers, the carts' coming
void ARDCrowd24::ShopPass24(float Now)
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	if (!G || !S) return;
	const int32 DayN = FMath::Max(G->CrowdWant24(12.f), 1);
	const float Frac = FMath::Clamp((float)G->CrowdWant24(G->CrowdHour24()) / DayN, 0.f, 1.f) * G->GetSquareOthersShare();          // (the square's setting and cap: RDSquareNpcs.cpp)
	const bool bShop = CVarRDShoppers24.GetValueOnGameThread() != 0;
	const bool bCatch = Now - BornAt < 20.f;
	// ---- the places again every 5 s for empty queues (a place of work or a performer laid since)
	if (Now >= SlotsAt24)
	{
		SlotsAt24 = Now + 5.f;
		for (FRDShopStall24& St : ShopStalls24)
			if (St.Queue.Num() == 0)
				{ ShopSlots24(St); St.Want = FMath::Min(St.WantMax, St.Slots.Num()); }          // (laid out again while nobody queues: a place lost, or one found since)
	}
	// ---- the queues
	for (int32 Si = 0; Si < ShopStalls24.Num(); ++Si)
	{
		FRDShopStall24& St = ShopStalls24[Si];
		St.Queue.RemoveAll([&](int32 Id) { const int32 I = FindMember24(Id); return I < 0 || Members[I].Shop >= 4 || Members[I].FadeDir < 0; });
		const int32 WantNow = bShop ? FMath::Min(FMath::RoundToInt(St.Want * Frac), St.Slots.Num()) : 0;
		// (one too many: the last in line (not the one haggling) goes, empty-handed)
		if (St.Queue.Num() > WantNow && St.Queue.Num() > 0)
		{
			const int32 I = FindMember24(St.Queue.Last());
			if (I >= 0 && (Members[I].Shop != 3 || WantNow == 0)) ShopLeave24(Members[I], Now);
		}
		for (int32 Q = 0; Q < St.Queue.Num(); ++Q)
		{
			const int32 I = FindMember24(St.Queue[Q]);
			if (I < 0) continue;
			FRDCrowdMember24& M = Members[I];
			if (!St.Slots.IsValidIndex(Q)) { ShopLeave24(M, Now); break; }
			const FVector P = St.Slots[Q];
			const float Face = RDS24Yaw(St.Keeper - P);
			// (moved up the line, or put off its place by a cart: back to its place)
			const bool bOff = M.Shop >= 2 && FVector::Dist2D(M.Pos, P) > 40.f && Now >= M.AsideUntil;
			if ((M.Slot != Q || bOff) && M.Shop != 1 && M.FadeDir >= 0)
			{
				M.Slot = Q;
				if (SendTo24(M, P, Face, 5)) { M.Shop = 1; }
				continue;
			}
			M.Slot = Q;
			if (M.Shop == 1) continue;          // (on its way)
			if (Q == 0 && M.Shop == 2 && M.FadeDir == 0)
			{
				// (its turn: haggling with the keeper)
				M.Shop = 3; M.FaceYaw = Face;
				M.ShopUntil = Now + FMath::Lerp(G->ShopHaggleSecs24.X, G->ShopHaggleSecs24.Y, ShopU24(0x180u, (uint32)M.Id));
				M.CallAt = Now + FMath::Lerp(1.f, 3.5f, ShopU24(0x181u, (uint32)M.Id));
				SetClip(M, 2);
			}
			if (M.Shop == 3)
			{
				M.FaceYaw = Face;
				if (Now >= M.CallAt)
				{
					// (a raised call: over its head within 12 m of her; the sound when there is one)
					M.CallAt = Now + FMath::Lerp(4.f, 9.f, ShopU24(0x182u, (uint32)(M.Id * 16 + Calls24)));
					const FString Here = G->bTownHome ? FString(TEXT("Brokenspire")) : G->TownName;
					TArray<FString> Own, All;
					for (const FString& L : G->ShopLines24)
					{
						TArray<FString> Pp; L.ParseIntoArray(Pp, TEXT("|"), false);
						if (Pp.Num() < 3 || Pp[0] != TEXT("haggle")) continue;
						const FString Text = FString::Join(TArray<FString>(Pp.GetData() + 2, Pp.Num() - 2), TEXT("|"));
						if (Pp[1].IsEmpty()) { if (ShopCity24 != 1) All.Add(Text); }
						else if (Pp[1] == Here || (ShopCity24 == 1 && Pp[1] == TEXT("Heaven"))) Own.Add(Text);
					}
					const TArray<FString>& Pool = Own.Num() > 0 ? Own : All;
					static const TCHAR* RDS24Old[] = { TEXT("Three coppers? For that? Two, and not a penny more!"), TEXT("Robbery! Your neighbour sells it for half!"),
						TEXT("Fresh? It was fresh last week!"), TEXT("Fine, fine, wrap it up then.") };
					static const TCHAR* RDS24New[] = { TEXT("That's more than it was last week!"), TEXT("Any discount if I take two?"), TEXT("Do you take cards?"), TEXT("Fine, I'll take it.") };
					const uint32 Hk = ShopHash24(0x183u, (uint32)Calls24);
					const FString Line = Pool.Num() > 0 ? Pool[(int32)(Hk % (uint32)Pool.Num())] : FString(ShopCity24 == 1 ? RDS24New[Hk % 4u] : RDS24Old[Hk % 4u]);
					++Calls24;
					const FVector Head = M.Pos + FVector(0.f, 0.f, 175.f);
					if (FVector::Dist(ShopHer24, M.Pos) < RDS24CallReach) { ShopSay24(M, Line, 3.f); ++CallsShown24; }
					if (G->HasSound(TEXT("Town.Haggle24"))) G->PlaySoundAt(TEXT("Town.Haggle24"), Head);
					else
					{
						if (CallsSilent24 == 0) UE_LOG(LogRDList24g, Log, TEXT("RDSHOP24 no sound Town.Haggle24 (PR 10's voices): the calls are shown, not heard"));
						++CallsSilent24;
					}
				}
				if (Now >= M.ShopUntil) { ShopLeave24(M, Now); break; }          // (the queue moves up on the next pass)
			}
		}
		// (a new one in at the line's end; on a load by day the hour's number at their places at once)
		if (bShop && St.Queue.Num() < WantNow && (bCatch || Now >= NextJoin24))
			if (ShopJoin24(Si, Now, bCatch)) NextJoin24 = Now + FMath::Lerp(0.6f, 2.f, ShopU24(0x190u, (uint32)Joined24));
	}
	// ---- passers: a porter (most), a rider leading a horse (one at a time); Heaven a trolley (two at a time)
	if (CVarRDPassers24.GetValueOnGameThread() != 0 && Frac > 0.3f && Now >= NextPasser24)
	{
		int32 Live[5] = { 0, 0, 0, 0, 0 };
		for (const FRDCrowdMember24& M : Members) if (M.Kind >= 2 && M.Kind <= 4) ++Live[M.Kind];
		uint8 Kind = 0;
		if (ShopCity24 == 1) Kind = Live[4] < 2 ? 4 : 0;
		else
		{
			const bool bRider = ShopU24(0x1A0u, (uint32)ShopCounter24) < 0.3f && Live[3] == 0;
			Kind = bRider ? 3 : Live[2] < 3 ? 2 : 0;
		}
		const bool bMade = Kind != 0 && ShopPasser24(Kind, Now);
		NextPasser24 = Now + (bMade ? FMath::Lerp(G->ShopPasserGap24.X, G->ShopPasserGap24.Y, ShopU24(0x1A1u, (uint32)ShopCounter24)) : 6.f);
	}
	// ---- carts: one or two at a time along the main road (not in Heaven)
	if (CVarRDCarts24.GetValueOnGameThread() != 0 && ShopCity24 != 1 && bMain24 && Frac > 0.3f && Now >= NextCart24)
	{
		int32 Live = 0; for (const FRDShopCart24& C : Carts24) if (!C.bDone) ++Live;
		const bool bMade = Live < 2 && ShopCart24(Now);
		NextCart24 = Now + (bMade ? FMath::Lerp(G->ShopCartGap24.X, G->ShopCartGap24.Y, ShopU24(0x1B0u, (uint32)CartsMade24)) : 5.f);
	}
}

// ================================================================================================ arrivals and every frame
void ARDCrowd24::ShopArrive24(FRDCrowdMember24& M, float Now)
{
	if (M.Kind == 1 && M.Shop == 1)
	{
		// (at its place in the queue: it stands facing the keeper behind the counter (v26: every one of the line, as a line beside the stand stands too))
		M.Shop = 2; M.State = 3; M.Until = Now + 1e6f;
		SetClip(M, 0);
		return;
	}
	// (a passer's or a leaving shopper's way's end: gone (it fades out on its last steps: ShopPlace24); else faded out where it stands)
	M.State = 3; M.Until = Now + 1e6f;
	SetClip(M, 0);
	ShopFadeOut24(M);
}

void ARDCrowd24::ShopPlace24(FRDCrowdMember24& M, float Dt)
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	if (!G || !S) return;
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	// ---- faded out over its way's last steps
	if (M.bFadeAtEnd && M.FadeDir == 0 && M.State == 0 && M.Line.Num() >= 2)
	{
		float Left = FVector::Dist2D(M.Pos, M.Line[FMath::Min(M.Seg + 1, M.Line.Num() - 1)]);
		for (int32 K = M.Seg + 1; K < M.Line.Num() - 1; ++K) Left += FVector::Dist2D(M.Line[K], M.Line[K + 1]);
		if (Left < M.Speed * 1.5f) ShopFadeOut24(M);
	}
	if (M.Held) { const bool bShow = M.Fade > 0.35f; if (M.Held->IsVisible() != bShow) M.Held->SetVisibility(bShow); }
	const FRotator Ry(0.f, M.Yaw, 0.f);
	const bool bWalking = M.State == 0 && Now >= M.AsideUntil;
	// ---- the horse beside her: its bit over her fist, its way hers
	if (M.Horse && G->ShopAnimals24.Num() > 0)
	{
		const FRDTownAnimalDef& D = G->ShopAnimals24[0];
		M.HorseYaw = FMath::FixedTurn(M.HorseYaw, M.Yaw, 150.f * FMath::Max(Dt, 0.f));
		FVector Hp = M.Pos + Ry.RotateVector(FVector(M.HorseOff.X, M.HorseOff.Y, 0.f));
		Hp.Z = S->CrowdGroundZ24(FVector2D(Hp));
		M.Horse->SetWorldLocationAndRotation(Hp, FRotator(0.f, M.HorseYaw + D.MeshYaw, 0.f));
		RDS24AnimalClip(M.Horse, D, bWalking, M.Speed / FMath::Max(D.WalkSpeed, 10.f));
		if (M.Body && M.Band <= 1 && !M.bHidden)
		{
			M.FistAt = M.Body->GetSocketLocation(TEXT("hand_r"));
			M.BitAt = M.Horse->GetSocketLocation(G->ShopHorseHead24) + FRotator(0.f, M.HorseYaw, 0.f).RotateVector(FVector(G->ShopHorseBit24.X, -G->ShopHorseBit24.Y, G->ShopHorseBit24.Z));
			// (eased toward the bit over the fist, in her frame: the horse on her right, its middle behind her)
			const FVector Dw = M.FistAt - M.BitAt;
			const FVector Dl = Ry.UnrotateVector(FVector(Dw.X, Dw.Y, 0.f));
			M.HorseOff.X = FMath::Clamp(M.HorseOff.X + Dl.X * FMath::Min(1.f, Dt * 2.f), -260.f, -20.f);
			M.HorseOff.Y = FMath::Clamp(M.HorseOff.Y + Dl.Y * FMath::Min(1.f, Dt * 2.f), 44.f, 140.f);
			if (M.Rope)
			{
				const FVector Dd = M.BitAt - M.FistAt; const float Len = Dd.Size();
				if (Len > 1.f) M.Rope->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(Dd / Len).ToQuat(), (M.FistAt + M.BitAt) * 0.5f, FVector(0.014f, 0.014f, Len / 100.f)));
			}
		}
	}
	// ---- the trolley before her (its nose plate ahead, the crate on it)
	if (M.Trolley)
	{
		const FRDPiece* Pt = G->Piece(TEXT("Heaven.Shop24.HandTruck"));
		const FRDPiece* Pc = G->Piece(TEXT("Heaven.Shop24.Crate"));
		const float Tx = Pt ? Pt->Size.X * 0.5f : 30.f;
		FVector Tp = M.Pos + Ry.Vector() * (45.f + Tx); Tp.Z = S->CrowdGroundZ24(FVector2D(Tp));
		if (Pt) M.Trolley->SetWorldTransform(Pt->Adjust * FTransform(Ry, Tp));
		if (M.Crate && Pc)
		{
			const FVector Cp = Tp + Ry.Vector() * (-Tx + Pc->Size.X * 0.5f + 4.f) + FVector(0.f, 0.f, 6.f);
			M.Crate->SetWorldTransform(Pc->Adjust * FTransform(Ry, Cp));
		}
	}
	// ---- the line over its head
	if (M.Text)
	{
		if (Now >= M.SaidUntil || M.Fade < 0.5f) { if (M.Text->IsVisible()) M.Text->SetVisibility(false); }
		else
		{
			const float Sc = G->CrowdLooks24.IsValidIndex(M.Look) ? G->CrowdLooks24[M.Look].Scale : 1.f;
			M.Text->SetWorldLocation(M.Pos + FVector(0.f, 0.f, 200.f * Sc));
			M.Text->SetWorldRotation(FRotator(0.f, RDS24Yaw(ShopCam24 - M.Pos), 0.f));
		}
	}
}

void ARDCrowd24::ShopBand24(FRDCrowdMember24& M)
{
	const bool bShow = !M.bHidden && M.Band <= 3 && !bDormant;
	if (M.Horse)
	{
		const bool bH = bShow && M.Fade > 0.5f;
		if (M.Horse->IsVisible() != bH) M.Horse->SetVisibility(bH);
		M.Horse->SetComponentTickEnabled(bH && (M.Band <= 1 || M.bFarAnimOn26));          // (the list of 2026-12-09, PR 4: walking with its leader in a far band)
		M.Horse->SetCastShadow(bH && M.Band == 0);
	}
	if (M.Rope) { const bool bR = bShow && M.Band <= 1 && M.Fade > 0.5f; if (M.Rope->IsVisible() != bR) M.Rope->SetVisibility(bR); }
	for (UStaticMeshComponent* C : { M.Trolley.Get(), M.Crate.Get() }) if (C && C->IsVisible() != bShow) C->SetVisibility(bShow);
}

void ARDCrowd24::ShopTick24(float Dt, float Now)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (PC && PC->PlayerCameraManager) ShopCam24 = PC->PlayerCameraManager->GetCameraLocation();
	if (const APawn* Her = PC ? PC->GetPawn() : nullptr) ShopHer24 = Her->GetActorLocation();
	for (FRDShopCart24& C : Carts24) ShopTickCart24(C, Dt, Now);
	for (int32 I = Carts24.Num() - 1; I >= 0; --I)
		if (Carts24[I].bDone)
		{
			UE_LOG(LogRDList24g, Log, TEXT("RDSHOP24 a cart through: %.0f m, %d moved aside, the nearest member %.0f cm from it"), Carts24[I].Moved / 100.f, Carts24[I].Pushed, Carts24[I].MinGap);
			RDPoolGive25(Carts24[I].Cart); RDPoolGive25(Carts24[I].Animal);          // (the list of 2026-12-07, PR 3: back to the pool)
			Wagon25Free(Carts24[I]);
			Carts24.RemoveAt(I);
		}
}

// ================================================================================================ tests
bool ARDCrowd24::ForceCart24()
{
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	ShopHer24 = FVector(1e9f, 1e9f, 0.f);          // (a test asks for it now: not refused for being under her eyes)
	if (APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0)) { const bool bOk = ShopCart24(Now); ShopHer24 = Her->GetActorLocation(); return bOk; }
	return ShopCart24(Now);
}

bool ARDCrowd24::ForcePasser24(uint8 Kind)
{
	return ShopPasser24(Kind, GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f);
}

TArray<FString> ARDCrowd24::ShopLines24() const
{
	TArray<FString> Out;
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G) return Out;
	for (int32 I = 0; I < ShopStalls24.Num(); ++I)
	{
		const FRDShopStall24& St = ShopStalls24[I];
		Out.Add(FString::Printf(TEXT("stall|%d|%d|%.0f|%.0f|%.0f|%.1f|%d|%d|%d|%.0f|%.0f|%d|%s"), I, St.Trade, St.At.X, St.At.Y, St.At.Z, St.Yaw, St.Want, St.Queue.Num(), St.Slots.Num(),
			St.Keeper.X, St.Keeper.Y, St.Served, St.Why.IsEmpty() ? TEXT("-") : *St.Why));
	}
	for (const FRDCrowdMember24& M : Members)
	{
		if (M.Kind == 0 || M.Kind == RDWanderKind25) continue;          // (the list of 2026-12-07, PR 10: the wanderers are listed by WanderLines25)
		const FVector Hp = M.Held ? M.Held->Bounds.Origin : FVector::ZeroVector;          // (the thing's middle as drawn)
		const FVector Fp = M.Body ? M.Body->GetSocketLocation(TEXT("hand_r")) : FVector::ZeroVector;
		const FVector Hz = M.Horse ? M.Horse->GetComponentLocation() : FVector::ZeroVector;
		const UAnimSingleNodeInstance* Si = M.Body ? M.Body->GetSingleNodeInstance() : nullptr;
		const UAnimationAsset* A = Si ? Si->GetAnimationAsset() : nullptr;
		Out.Add(FString::Printf(TEXT("member|%d|%d|%d|%d|%d|%d|%d|%.0f|%.0f|%.0f|%.1f|%.2f|%s|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%d|%d|%s"),
			M.Id, (int32)M.Kind, (int32)M.Shop, M.Stall, M.Slot, (int32)M.State, (int32)M.Clip, M.Pos.X, M.Pos.Y, M.Pos.Z, M.Yaw, M.Fade,
			M.Held ? *M.HeldName.ToString() : TEXT("-"), Hp.X, Hp.Y, Hp.Z, Fp.X, Fp.Y, Fp.Z, M.BitAt.X, M.BitAt.Y, M.BitAt.Z, Hz.X, Hz.Y,
			(int32)M.Band, M.bHidden ? 1 : 0, A ? *A->GetName() : TEXT("-")));
	}
	for (const FRDShopCart24& C : Carts24)
	{
		FVector Ap = C.Animal ? C.Animal->GetComponentLocation() : FVector::ZeroVector;
		FString An = G->ShopAnimals24.IsValidIndex(C.AnimalDef) ? G->ShopAnimals24[C.AnimalDef].Name.ToString() : FString(TEXT("-"));
		// (the list of 2026-12-07, PR 6: a wagon's animal before it is its team, at the pair's middle where the horses stand now)
		if (C.bWagon25)
		{
			FVector Sum = FVector::ZeroVector; int32 N = 0;
			for (const USkeletalMeshComponent* H : C.Rig25.Horses) if (H) { Sum += H->GetComponentLocation(); ++N; }
			if (N > 0) { Ap = Sum / N; An = N == 2 ? TEXT("HorsePair") : TEXT("Horse"); }
		}
		Out.Add(FString::Printf(TEXT("cart|%d|%.0f|%.0f|%.0f|%.1f|%.1f|%.0f|%.0f|%d|%s|%d|%.0f|%.0f|%s|%.0f|%.0f|%d|%s|%d"), C.Id, C.Pos.X, C.Pos.Y, C.Pos.Z, C.Yaw, C.SpeedNow, C.HalfL, C.HalfW,
			C.Why.IsEmpty() ? 1 : 0, C.Why.IsEmpty() ? TEXT("-") : *C.Why, C.Pushed, C.MinGap > 1e8f ? -1.f : C.MinGap, C.Moved, *An, Ap.X, Ap.Y, C.Intruders, C.Intruder.IsEmpty() ? TEXT("-") : *C.Intruder, C.Cleared));
	}
	// (the list of 2026-12-07, PR 10: the last cart asked for, why it was refused, last)
	Out.Add(FString::Printf(TEXT("shop|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%s|%s|%s"), ShopCity24, Joined24, Left24, LeftHolding24, Calls24, CallsShown24, CallsSilent24,
		Porters24, Riders24, Trolleys24, CartsMade24, Pushed24, bMain24 ? 1 : 0, CrossMouths24.Num(), TradeDoors24.Num(), *FString::Join(ShopMissing24, TEXT("; ")), PasserWhy24.IsEmpty() ? TEXT("-") : *PasserWhy24,
		CartWhy24.IsEmpty() ? TEXT("-") : *CartWhy24));
	return Out;
}
