// The user's list of 2026-12-05 (docs/improvements24.txt, "3. Work you can see"; the plan docs/improvements24_plan.md), PR 9: work in sight in
// every city's square (rd.Work24, 1 by default).
//   - places of work laid in play after the town's people (never from the plan's streams: hashes of the section's seed and the town's name,
//     so the saved build and its containers are the same with the switch off and on): a laundry trough by the well, the well's rope, a
//     butcher's block, a fishmonger's table, the bread table the baker's boy carries loaves to, the smithy's door and the stands the
//     apprentices run between, the temple's steps (beggars on a low seat), a scribe's desk; Heaven a street sweeper's rounds, a street cook's
//     grill, a courier's boxes, the fishmonger and a beggar (no well, trough, butcher, smithy or scribe in a modern square);
//   - each piece "Town.Work24.<name>" ("Heaven.Work24.<name>" in Heaven, else the town's) a component of the section's own, its footprint in
//     the town's (the crowd keeps off it, RDList24f.cpp's CrowdWhy24) and its tile blocked for the paths; each place a TownWorks entry
//     (TW_Work24) with its clip, the thing in the hand there and on the way (a bucket, the board of loaves, a box), a run (the apprentices);
//   - the workers: extra townsfolk (F talks to them; their role's lines) on the city's own bodies that have the clips, each a round of its
//     places (three kinds of work where the city has them: a chat at the well among them); a home (the nearest lived-in home) where one is,
//     else (the beggars) off the square at dusk to its nearest road out, faded out, and back faded in at the morning.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimationAsset.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList24i, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDWork24(TEXT("rd.Work24"), 1, TEXT("The squares' workers and their places of work (1), or none (0); taken on the next laying of the town's people"));
	const FIntPoint RDW24Dir4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };
	const FName RDW24Tag(TEXT("RDWork24"));

	uint32 RDW24Hash(uint32 A, uint32 B) { return HashCombine(A * 2654435761u + 0x2424u, B * 40503u ^ 0x9E3779B9u); }
	float RDW24Unit(uint32 H) { return (float)(H % 100000u) / 100000.f; }
	FVector RDW24Dir(float Yaw) { return FRotator(0.f, Yaw, 0.f).Vector(); }
}

bool RDWork24On() { return CVarRDWork24.GetValueOnGameThread() != 0; }

// ================================================================================================ the section's side: the ground
FString ARDSection::Work24Why(const FVector& P, float R, bool bSquare, bool bRoads) const
{
	const FIntPoint T = WorldToLocal(P);
	if (!In(T) || Type.Num() != N * N) return TEXT("off the town");
	// (the square and the streets' sides within 25 m of it (p24a: the square alone, its roads and mouths refused, left no ground))
	const int32 Ext = FMath::CeilToInt(2500.f / FMath::Max(Generator ? Generator->TileSize : 300.f, 1.f));
	if (bSquare && !FIntRect(TownSquare.Min - FIntPoint(Ext, Ext), TownSquare.Max + FIntPoint(Ext, Ext)).Contains(T)) return TEXT("off the square");
	if (!IsWalkable(T)) return Blocked.IsValidIndex(Idx(T)) && Blocked[Idx(T)] ? TEXT("a blocked tile") : TEXT("no ground");
	// (the town's open ground is the one hallway, owner 1000, Type 2: p24a read Type 1 (a room's) as the ground and refused every point)
	if (!Owner.IsValidIndex(Idx(T)) || Owner[Idx(T)] != 1000) return TEXT("a building");
	if (!InsideTownBorder(FVector2D(P.X, P.Y))) return TEXT("outside the wall");
	// (the straight roads: none of their tiles, or with bRoads only their middle line)
	for (const FIntRect& Rr : TownRoads)
	{
		if (!Rr.Contains(T)) continue;
		const int32 W = Rr.Width(), H = Rr.Height();
		if (FMath::Min(W, H) > 5 || (Rr.Min == TownSquare.Min && Rr.Max == TownSquare.Max)) continue;          // (the square's own rectangle, a forecourt)
		const bool bAlongY = W <= H;
		if ((bAlongY && T.X == Rr.Min.X + W / 2) || (!bAlongY && T.Y == Rr.Min.Y + H / 2)) return TEXT("a road's middle");
		if (!bRoads) return TEXT("a road");
	}
	// (the mouths of the square's roads, where the crowd comes in: an edge tile with a road beyond it, and the tiles beside it; the relaxed
	// pass lets them be: the crowd is laid again off the places)
	if (!bRoads && TownSquare.Contains(T))
		for (int32 Dx = -1; Dx <= 1; ++Dx)
			for (int32 Dy = -1; Dy <= 1; ++Dy)
			{
				const FIntPoint E = T + FIntPoint(Dx, Dy);
				if (!TownSquare.Contains(E)) continue;
				if (E.X != TownSquare.Min.X && E.Y != TownSquare.Min.Y && E.X != TownSquare.Max.X - 1 && E.Y != TownSquare.Max.Y - 1) continue;
				for (const FIntPoint& D : RDW24Dir4)
				{
					const FIntPoint O = E + D;
					if (TownSquare.Contains(O) || !In(O)) continue;
					if (IsWalkable(O) && TownRoadMask.IsValidIndex(Idx(O)) && TownRoadMask[Idx(O)] != 0) return TEXT("a mouth of the square's roads");
				}
			}
	const FVector2D Q(P.X, P.Y);
	for (const FFoot& F : TownFeet)
	{
		const FVector2D D = (Q - F.C).GetRotated(-F.Yaw);
		if (FMath::Abs(D.X) <= F.H.X + R && FMath::Abs(D.Y) <= F.H.Y + R) return FString::Printf(TEXT("a footprint (%s)"), *F.Name.ToString());
	}
	for (const FTownSpot& Sp : TownSpots)
	{
		const float D = FVector::Dist2D(Sp.At, P);
		if (D > 900.f) continue;
		if (Sp.Kind == TS_Stall)
		{
			// (the stand and its keeper's room behind it, as the crowd's rule; and its buyers' ground before it)
			const FVector2D Dd = (Q - FVector2D(Sp.At.X, Sp.At.Y)).GetRotated(-Sp.Yaw);
			if (Dd.X <= 330.f + R && Dd.X >= -310.f - R && FMath::Abs(Dd.Y) <= 170.f + R) return TEXT("a stand");
			continue;
		}
		const float Need = Sp.Kind == TS_Fountain ? 420.f : Sp.Kind == TS_Well ? 150.f : Sp.Kind == TS_Circle || Sp.Kind == TS_Rune ? 220.f : 80.f;
		if (D < Need + R) return FString::Printf(TEXT("a spot (%s)"), *RDTownSpotName(Sp.Kind));
	}
	for (const FTownPost& Po : TownPosts) if (FVector::Dist2D(Po.At, P) < 90.f + R) return TEXT("a post");
	for (const FTownWork& W : TownWorks) if (FVector::Dist2D(W.At, P) < 90.f + R) return FString::Printf(TEXT("a place of work (%s)"), *W.Kind.ToString());
	for (const FTownBld& B : TownBlds)
		if (B.DoorSide >= 0 && B.DoorSide <= 3 && T == B.DoorTile + RDW24Dir4[B.DoorSide]) return TEXT("before a door");
	return FString();
}

UStaticMeshComponent* ARDSection::AddWork24Piece(FName Piece, const FVector& At, float Yaw)
{
	if (!Generator) return nullptr;
	// (Heaven's own where the stage made one, else the town's)
	const FRDPiece* P = nullptr;
	if (Generator->TownPlan == 5) P = Generator->Piece(FName(*FString::Printf(TEXT("Heaven.Work24.%s"), *Piece.ToString())));
	if (!P) P = Generator->Piece(FName(*FString::Printf(TEXT("Town.Work24.%s"), *Piece.ToString())));
	if (!P || !P->Mesh) return nullptr;
	// (on the ground under it; a thing laid on a table keeps its height over the section's floor)
	const FVector G(At.X, At.Y, CrowdGroundZ24(FVector2D(At)) + FMath::Clamp(At.Z - GetActorLocation().Z, 0.f, 300.f));
	const FTransform World = P->Adjust * FTransform(FRotator(0.f, Yaw, 0.f), G);
	UStaticMeshComponent* M = AddMesh(RootComponent, P->Mesh, World.GetRelativeTransform(GetActorTransform()), P->bCollision);
	if (!M) return nullptr;
	if (P->Material) M->SetMaterial(0, P->Material);
	M->ComponentTags.Add(RDW24Tag);
	M->SetCanEverAffectNavigation(false);
	Work24Meshes.Add(M);
	// (its footprint into the town's: the crowd and the next place keep off it; a piece as big as a stool blocks its tile for the paths)
	FFoot F; F.C = FVector2D(G.X, G.Y); F.H = FVector2D(FMath::Max(P->Size.X * 0.5f, 10.f), FMath::Max(P->Size.Y * 0.5f, 10.f)); F.Yaw = Yaw;
	F.Name = FName(*FString::Printf(TEXT("Work24.%s"), *Piece.ToString()));
	TownFeet.Add(F);
	if (P->bCollision && FMath::Max(P->Size.X, P->Size.Y) >= 60.f)
	{
		const FIntPoint T = WorldToLocal(G);
		if (In(T) && Blocked.IsValidIndex(Idx(T)) && !Blocked[Idx(T)]) { Blocked[Idx(T)] = 1; Work24Blocked.Add(Idx(T)); }
	}
	return M;
}

void ARDSection::ClearWork24()
{
	for (const TWeakObjectPtr<UStaticMeshComponent>& M : Work24Meshes) if (M.IsValid()) M->DestroyComponent();
	Work24Meshes.Reset();
	for (const int32 I : Work24Blocked) if (Blocked.IsValidIndex(I)) Blocked[I] = 0;
	Work24Blocked.Reset();
	TownFeet.RemoveAll([](const FFoot& F) { return F.Name.ToString().StartsWith(TEXT("Work24.")); });
	TownWorks.RemoveAll([](const FTownWork& W) { return W.Group == TW_Work24; });
	Work24Places.Reset(); Work24Exits.Reset();
	CrowdFeetN24 = 0;          // (the crowd's ground gathered again)
}

// ================================================================================================ a worker's day with no home
FString ARDTownsfolk::GetMeshClip24() const
{
	if (!Body) return FString();
	if (UAnimSingleNodeInstance* Si = Body->GetSingleNodeInstance()) if (UAnimationAsset* A = Si->GetAnimationAsset()) return A->GetName();
	return Body->AnimationData.AnimToPlay ? Body->AnimationData.AnimToPlay->GetName() : FString();
}

bool ARDTownsfolk::TickWork24Day(float Now, float Dt)
{
	if (!Gen || !Section || !Gen->bDayNight) return false;
	const float H = Gen->GetTownHour();
	const bool bOff = H < Gen->Work24DayHours.X || H >= Gen->Work24DayHours.Y;
	// (its slots in their faded copies, the slots' own materials kept the first time to be put back once it is whole again)
	auto Fade = [&](float F)
	{
		Work24Fade = F;
		TInlineComponentArray<USkeletalMeshComponent*> Cs(this);
		if (Work24Mats.Num() == 0)
			for (USkeletalMeshComponent* C : Cs) for (int32 I = 0; I < C->GetNumMaterials(); ++I)
				Work24Mats.Emplace(TWeakObjectPtr<UMeshComponent>(C), TPair<int32, TWeakObjectPtr<UMaterialInterface>>(I, C->GetMaterial(I)));
		TArray<USkeletalMeshComponent*> Parts;
		for (USkeletalMeshComponent* C : Cs) if (C != Body) Parts.Add(C);
		RDFadeBody24(Gen->FadeMasters24, Body, Parts, F);
	};
	auto Whole = [&]()
	{
		for (const auto& Kv : Work24Mats) if (UMeshComponent* C = Kv.Key.Get()) C->SetMaterial(Kv.Value.Key, Kv.Value.Value.Get());
		Work24Mats.Reset(); Work24Fade = 1.f;
	};
	const FVector L = GetActorLocation();
	switch (Work24Away)
	{
	case 0:
	{
		if (!bOff) return false;
		// (dusk: its work left, the nearest way out of the square walked to)
		if (Act != 0) EndWork();
		Path.Reset();
		float Bd = MAX_flt; FVector Edge = L;
		for (const FVector& E : Section->Work24Exits) { const float D = FVector::Dist2D(E, L); if (D < Bd) { Bd = D; Edge = E; } }
		Work24Edge = FVector(Edge.X, Edge.Y, L.Z);
		TArray<FVector> P = Section->FindPathWorld(L, Work24Edge);
		if (P.Num() >= 2) { P.RemoveAt(0); for (FVector& Q : P) Q.Z = L.Z; Path = P; }
		else Path = { Work24Edge };
		Work24Away = 1; ++Work24Lefts;
		return true;
	}
	case 1:
	{
		if (!bOff) { Work24Away = 0; Path.Reset(); Act = 0; NextTrip = Now; return false; }
		if (Path.Num() == 0) { Work24Away = 2; SetClip(false); return true; }
		FVector D = Path[0] - L; D.Z = 0.f;
		if (D.Size() < 40.f) { Path.RemoveAt(0); return true; }
		SetActorLocation(L + D.GetSafeNormal() * FMath::Min(Speed * Dt, D.Size()), false);
		SetActorRotation(FRotator(0.f, FMath::RInterpConstantTo(GetActorRotation(), D.Rotation(), Dt, 300.f).Yaw, 0.f));
		SetClip(true);
		return true;
	}
	case 2:
		// (faded out where it stands at the road, then gone: not drawn, nothing to bump, no F)
		Fade(FMath::Max(0.f, Work24Fade - Dt / 1.5f));
		if (Work24Fade <= 0.f) { SetActorHiddenInGame(true); SetActorEnableCollision(false); Work24Away = 3; }
		return true;
	case 3:
		if (bOff) return true;
		// (morning: back where it went, faded in, then to its round)
		SetActorLocation(FVector(Work24Edge.X, Work24Edge.Y, L.Z), false);
		SetActorHiddenInGame(false); SetActorEnableCollision(true);
		Fade(0.f); Work24Away = 4; ++Work24Backs;
		return true;
	case 4:
		Fade(FMath::Min(1.f, Work24Fade + Dt / 1.5f));
		SetClip(false);
		if (Work24Fade >= 1.f) { Whole(); Work24Away = 0; Act = 0; NextTrip = Now; }
		return true;
	default:
		return false;
	}
}

// ================================================================================================ the places and the workers
namespace
{
	/** a worker to post: its role, title, the clips its body must have, prefers a woman's body */
	struct FRDW24Worker { ERDTownRole TownRole24; const TCHAR* Title; TArray<FName> Clips; bool bWoman = false; bool bHomeless = false; TArray<int32> Jobs; FVector At; float Yaw = 0.f; };
}

void ARDDungeonGenerator::SpawnWork24()
{
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	// (the list of 2026-12-07, PR 3: each worker's prop and idle pooled things to the pool first (RDList25c.cpp))
	for (ARDTownsfolk* P : Work24People) if (IsValid(P)) { PoolFolk25(P); TownPeople.Remove(P); P->Destroy(); }
	Work24People.Reset();
	if (!S || !bTown || !GetWorld()) return;
	S->ClearWork24();
	if (!RDWork24On() || S->TownSquare.Area() <= 0) { TownWorkBy.SetNum(S->TownWorks.Num()); return; }
	const bool bModern24 = TownPlan == 5;
	const FString City = bTownHome ? FString(TEXT("Brokenspire")) : TownName;
	const bool bBigCity = bTownHome || TownPlan != 0;
	const uint32 Seed0 = RDW24Hash((uint32)S->Seed, GetTypeHash(TownName));
	uint32 Draw = 0;
	auto Next = [&]() { return RDW24Hash(Seed0, ++Draw); };
	auto Reach = [&](const TCHAR* K, float D0) { const float* Rv = TownWorkReach.Find(FName(K)); return Rv ? *Rv : D0; };
	const FVector Sq = (S->LocalToWorld(S->TownSquare.Min) + S->LocalToWorld(S->TownSquare.Max - FIntPoint(1, 1))) * 0.5f;
	TArray<FString> Said;

	// ---- the square's ways out (a road's walkable tile just past its edge)
	for (int32 X = S->TownSquare.Min.X; X < S->TownSquare.Max.X; ++X)
		for (int32 Y = S->TownSquare.Min.Y; Y < S->TownSquare.Max.Y; ++Y)
		{
			const FIntPoint T(X, Y);
			if (X != S->TownSquare.Min.X && Y != S->TownSquare.Min.Y && X != S->TownSquare.Max.X - 1 && Y != S->TownSquare.Max.Y - 1) continue;
			for (const FIntPoint& D : RDW24Dir4)
			{
				const FIntPoint O = T + D;
				if (S->TownSquare.Contains(O) || !S->IsWalkable(O) || !S->TownRoadMask.IsValidIndex(O.Y * S->GetTownTiles() + O.X) || S->TownRoadMask[O.Y * S->GetTownTiles() + O.X] == 0) continue;
				const FVector W = S->LocalToWorld(O + D);
				if (!S->IsWalkable(S->WorldToLocal(W))) continue;
				if (!S->Work24Exits.ContainsByPredicate([&](const FVector& E) { return FVector::Dist2D(E, W) < 600.f; })) S->Work24Exits.Add(W);
			}
		}

	// ---- helpers: a free point near a centre (rings out from it, the angle drawn from the town's hash), a place of work added
	// (the reasons the last search refused its candidates, counted, for the log)
	FString LastWhy;
	const int32 Ext = FMath::CeilToInt(2500.f / FMath::Max(TileSize, 1.f));
	const FIntRect Area(S->TownSquare.Min - FIntPoint(Ext, Ext), S->TownSquare.Max + FIntPoint(Ext, Ext));
	auto FindNear = [&](const FVector& C, float R0, float R1, float Radius, bool bSquare, FVector& Out, TFunctionRef<bool(const FVector&)> Also) -> bool
	{
		// (candidates: every tile of the square and the streets round it (25 m), its middle and four points 80 cm off it; those R0 to R1 from C
		// first in an order drawn from the town's hash, then the rest nearest first; up to 400 tried a pass, strict then relaxed)
		struct FCand { FVector P; float Key; };
		TArray<FCand> Cands;
		const uint32 Hs = Next();
		for (int32 X = Area.Min.X; X < Area.Max.X; ++X)
			for (int32 Y = Area.Min.Y; Y < Area.Max.Y; ++Y)
			{
				const FIntPoint T(X, Y);
				if (!S->IsWalkable(T)) continue;
				const FVector M0 = S->LocalToWorld(T);
				for (int32 K = 0; K < 5; ++K)
				{
					const FVector P = M0 + (K == 0 ? FVector::ZeroVector : RDW24Dir(90.f * K + 45.f * (Hs & 1u)) * 80.f);
					const float D = FVector::Dist2D(P, C);
					const bool bIn = D >= R0 && D <= R1;
					Cands.Add({ P, bIn ? RDW24Unit(RDW24Hash(Hs, (uint32)(X * 7919 + Y * 104729 + K))) : 10.f + D / 100000.f });
				}
			}
		Cands.Sort([](const FCand& A, const FCand& B) { return A.Key < B.Key; });
		TMap<FString, int32> Why;
		for (int32 Pass = 0; Pass < 2; ++Pass)
			for (int32 I = 0; I < Cands.Num() && I < 400; ++I)
			{
				const FVector& P = Cands[I].P;
				FString W = S->Work24Why(P, Radius, bSquare, Pass == 1);
				if (W.IsEmpty() && !Also(P)) W = TEXT("its other places refused");
				if (!W.IsEmpty()) { int32 Cut = INDEX_NONE; if (W.FindChar(TEXT('('), Cut)) W.LeftInline(Cut); ++Why.FindOrAdd(W.TrimEnd()); continue; }
				Out = FVector(P.X, P.Y, S->GetActorLocation().Z);
				return true;
			}
		Why.ValueSort([](int32 A, int32 B) { return A > B; });
		LastWhy = FString::Printf(TEXT(" (%d candidates; refused: %s)"), Cands.Num(), *FString::JoinBy(Why, TEXT(", "), [](const TPair<FString, int32>& Kv) { return FString::Printf(TEXT("%s %d"), *Kv.Key, Kv.Value); }));
		return false;
	};
	auto NoAlso = [](const FVector&) { return true; };
	auto AddWork = [&](FName Kind, const FVector& At, float Yaw, FName Prop, int32 Bld, const FString& Where, FName WalkClip = NAME_None, FName WalkProp = NAME_None, bool bRun = false) -> int32
	{
		ARDSection::FTownWork W; W.Kind = Kind; W.At = FVector(At.X, At.Y, S->GetActorLocation().Z); W.Yaw = Yaw; W.Group = TW_Work24; W.Bld = Bld; W.Prop = Prop;
		W.WalkClip = WalkClip; W.WalkProp = WalkProp; W.bRun24 = bRun;
		const int32 I = S->TownWorks.Add(W);
		ARDSection::FWork24Place Pl; Pl.Kind = Kind; Pl.At = W.At; Pl.Yaw = Yaw; Pl.Work = I; Pl.Where = Where;
		S->Work24Places.Add(Pl);
		return I;
	};
	auto LayPiece = [&](FName Name, const FVector& At, float Yaw) -> bool
	{
		const bool bOk = S->AddWork24Piece(Name, At, Yaw) != nullptr;
		// (the piece's whole name as it was looked up: Heaven's own where there is one)
		const FName Hv(*FString::Printf(TEXT("Heaven.Work24.%s"), *Name.ToString()));
		const FName Full = bModern24 && this->Piece(Hv) ? Hv : FName(*FString::Printf(TEXT("Town.Work24.%s"), *Name.ToString()));
		ARDSection::FWork24Place Pl; Pl.Kind = FName(*FString::Printf(TEXT("piece:%s"), *Name.ToString())); Pl.At = At; Pl.Yaw = Yaw; Pl.Pieces.Add(Full);
		Pl.Where = bOk ? TEXT("laid") : TEXT("missing");
		S->Work24Places.Add(Pl);
		if (!bOk) Said.AddUnique(FString::Printf(TEXT("no piece %s"), *Name.ToString()));
		return bOk;
	};
	auto PieceSize = [&](FName Name) -> FVector
	{
		const FRDPiece* P = bModern24 ? this->Piece(FName(*FString::Printf(TEXT("Heaven.Work24.%s"), *Name.ToString()))) : nullptr;
		if (!P) P = this->Piece(FName(*FString::Printf(TEXT("Town.Work24.%s"), *Name.ToString())));
		return P ? P->Size : FVector(80.f, 80.f, 80.f);
	};
	// (the chat at the well or a stand's front nearest a point: a worker's third kind of work)
	auto Chat = [&](const FVector& From) -> int32
	{
		int32 Best = -1; float Bd = 6000.f;
		for (int32 I = 0; I < S->TownWorks.Num(); ++I)
			if (S->TownWorks[I].Group == TW_Chat) { const float D = FVector::Dist2D(S->TownWorks[I].At, From); if (D < Bd) { Bd = D; Best = I; } }
		return Best;
	};
	// (a building's door from outside: a tile beside its doorway's way out (never on it), or one further out)
	auto BesideDoor = [&](int32 Bi, float Radius, FVector& Out, float& OutYaw) -> bool
	{
		if (!S->TownBlds.IsValidIndex(Bi)) return false;
		const ARDSection::FTownBld& B = S->TownBlds[Bi];
		if (B.DoorSide < 0 || B.DoorSide > 3) return false;
		const FIntPoint O = RDW24Dir4[B.DoorSide], Pp(-O.Y, O.X);
		const FIntPoint Ot = B.DoorTile + O;
		const int32 Flip = (Next() & 1u) ? 1 : -1;
		TMap<FString, int32> Why;
		for (const FIntPoint& Q : { Ot + Pp * Flip, Ot - Pp * Flip, Ot + Pp * (2 * Flip), Ot - Pp * (2 * Flip), Ot + O + Pp * Flip, Ot + O - Pp * Flip, Ot + O * 2,
			Ot + O * 2 + Pp, Ot + O * 2 - Pp })
		{
			const FVector W = S->LocalToWorld(Q);
			FString Wy = S->Work24Why(W, Radius, false, true);
			if (!Wy.IsEmpty()) { int32 Cut = INDEX_NONE; if (Wy.FindChar(TEXT('('), Cut)) Wy.LeftInline(Cut); ++Why.FindOrAdd(Wy.TrimEnd()); continue; }
			Out = W; OutYaw = FVector(-O.X, -O.Y, 0.f).Rotation().Yaw;
			return true;
		}
		LastWhy = FString::Printf(TEXT(" (the %s's door: %s)"), *RDTownKindName(B.Kind), *FString::JoinBy(Why, TEXT(", "), [](const TPair<FString, int32>& Kv) { return FString::Printf(TEXT("%s %d"), *Kv.Key, Kv.Value); }));
		return false;
	};
	// (the building of one of these kinds nearest the square: lived in, not boarded)
	auto NearestBld = [&](std::initializer_list<uint8> Kinds) -> int32
	{
		int32 Best = -1; float Bd = MAX_flt;
		for (int32 Pass = 0; Pass < 2 && Best < 0; ++Pass)
			for (int32 I = 0; I < S->TownBlds.Num(); ++I)
			{
				const ARDSection::FTownBld& B = S->TownBlds[I];
				bool bKind = false; for (const uint8 K : Kinds) if (B.Kind == K) bKind = true;
				// (none of these kinds in this city: the nearest lived-in building that is not a home or the castle)
				if (Pass == 1) bKind = B.Kind != TK_Home && B.Kind != TK_Castle;
				if (!bKind || B.State != 0 || B.bBoarded) continue;
				const float D = FVector::Dist2D(S->LocalToWorld(B.DoorTile), Sq);
				if (D < Bd) { Bd = D; Best = I; }
			}
		TArray<FString> Ks; for (const uint8 K : Kinds) Ks.Add(RDTownKindName(K));
		Said.AddUnique(Best >= 0 ? FString::Printf(TEXT("%s -> the %s #%d %.0f m from the square"), *FString::Join(Ks, TEXT("/")), *RDTownKindName(S->TownBlds[Best].Kind), Best, Bd / 100.f)
			: FString::Printf(TEXT("%s -> none"), *FString::Join(Ks, TEXT("/"))));
		return Best;
	};
	TArray<FRDW24Worker> Workers;
	auto Worker = [&](ERDTownRole TownRole24, const TCHAR* Title, std::initializer_list<const TCHAR*> Clips, const TArray<int32>& Jobs, bool bWoman = false, bool bHomeless = false)
	{
		TArray<int32> J; for (const int32 I : Jobs) if (I >= 0 || I == -1) J.Add(I);
		if (!J.ContainsByPredicate([](int32 I) { return I >= 0; })) return;
		FRDW24Worker W; W.TownRole24 = TownRole24; W.Title = Title; W.bWoman = bWoman; W.bHomeless = bHomeless; W.Jobs = J;
		for (const TCHAR* C : Clips) W.Clips.Add(FName(C));
		const int32 F = J[J.IndexOfByPredicate([](int32 I) { return I >= 0; })];
		W.At = S->TownWorks[F].At; W.Yaw = S->TownWorks[F].Yaw;
		Workers.Add(W);
	};
	// (how many of each by the city: the cities' own trades more)
	const bool bPort24 = City == TEXT("Graymourne"), bForge24 = City == TEXT("Ashenreach"), bHoly24 = City == TEXT("Vel Morrath"), bMage24 = City == TEXT("Kethrys Spire");
	auto Count = [&](int32 Base) { return bBigCity ? Base : FMath::Min(Base, 1); };

	// ---- the well (or the fountain): the rope's places round it, between the three chats (40, 160, 280 degrees: 100, 220, 340)
	const ARDSection::FTownSpot* Well = nullptr;
	for (const ARDSection::FTownSpot& Sp : S->TownSpots) if ((Sp.Kind == TS_Well || Sp.Kind == TS_Fountain) && S->TownSquare.Contains(S->WorldToLocal(Sp.At))) { Well = &Sp; break; }
	TArray<int32> WellWorks;
	if (Well && !bModern24)
	{
		const FRDPiece* Wp = this->Piece(Well->Kind == TS_Fountain ? FName(TEXT("Town.Fountain")) : FName(TEXT("Town.Well")));
		const float Rim = Wp ? FMath::Max(Wp->Size.X, Wp->Size.Y) * 0.5f : (Well->Kind == TS_Fountain ? 380.f : 110.f);
		const float Dist = FMath::Max(Rim - 12.f + Reach(TEXT("DrawWater"), 35.f), Rim + 20.f);
		for (const float A : { 100.f, 220.f, 340.f })
		{
			const FVector D = RDW24Dir(A), At = Well->At + D * Dist;
			bool bClear = true;          // (on the well's own blocked tile, a place a path cannot end at: the last steps straight)
			for (const ARDSection::FTownWork& W : S->TownWorks) if (FVector::Dist2D(W.At, At) < 120.f) bClear = false;
			for (const ARDSection::FTownPost& Po : S->TownPosts) if (FVector::Dist2D(Po.At, At) < 120.f) bClear = false;
			if (!bClear) continue;
			const int32 Wi = AddWork(TEXT("DrawWater"), At, (-D).Rotation().Yaw, NAME_None, -1, TEXT("well"));
			WellWorks.Add(Wi);
			LayPiece(TEXT("WellBucket"), At + FVector(-D.Y, D.X, 0.f) * 55.f + D * 25.f, A);
		}
	}

	if (!bModern24)
	{
		// ---- the laundry trough, near the well: a washerwoman each side, the bucket carried to it from the well
		const int32 Nw = Count(2);
		if (Well && WellWorks.Num() > 0)
		{
			const FVector Ts = PieceSize(TEXT("Trough"));
			const float Rs = Reach(TEXT("Scrub"), 45.f);
			FVector At;
			const float Yaw = RDW24Unit(Next()) * 4.f > 2.f ? 0.f : 90.f;
			const FVector F_ = RDW24Dir(Yaw);
			auto Sides = [&](const FVector& P) { return S->Work24Why(P + F_ * Rs, 35.f, true, true).IsEmpty() && S->Work24Why(P - F_ * Rs, 35.f, true, true).IsEmpty(); };
			if (FindNear(Well->At, 500.f, 1100.f, FMath::Max(Ts.X, Ts.Y) * 0.5f + 20.f, true, At, Sides))
			{
				TArray<int32> Scrubs;
				for (int32 K = 0; K < Nw; ++K)
				{
					const FVector D = K == 0 ? -F_ : F_;
					Scrubs.Add(AddWork(TEXT("Scrub"), At + D * Rs, (-D).Rotation().Yaw, NAME_None, -1, TEXT("trough"), NAME_None, TEXT("Bucket")));
				}
				LayPiece(TEXT("Trough"), At, Yaw);
				for (int32 K = 0; K < Scrubs.Num(); ++K)
					Worker(ERDTownRole::Washerwoman, TEXT("a washerwoman"), { TEXT("Scrub"), TEXT("DrawWater"), TEXT("Talk") },
						{ Scrubs[K], WellWorks[K % WellWorks.Num()], Chat(At), Scrubs[K] }, true);
			}
			else Said.Add(FString(TEXT("no ground for the trough")) + LastWhy);
		}
		// ---- the water carrier: the well, the tavern's door (the bucket carried there), a chat
		if (WellWorks.Num() > 0)
		{
			const int32 Tb = NearestBld({ TK_Tavern, TK_Smithy, TK_Workshop, TK_Store });
			FVector At; float Yaw = 0.f;
			if (BesideDoor(Tb, 40.f, At, Yaw))
			{
				const int32 Dw = AddWork(TEXT("Talk"), At, Yaw, NAME_None, Tb, TEXT("delivery"), NAME_None, TEXT("Bucket"));
				Worker(ERDTownRole::WaterCarrier, TEXT("a water carrier"), { TEXT("DrawWater"), TEXT("Talk") }, { WellWorks.Last(), Dw, Chat(At) });
			}
		}
		// ---- the butcher's block: chopping, selling beside it, a chat
		{
			const FVector Bs = PieceSize(TEXT("Block"));
			const float Rc = Reach(TEXT("Chop"), 45.f);
			FVector At;
			const float Yaw = RDW24Unit(Next()) * 360.f;
			const FVector F_ = RDW24Dir(Yaw), Sd(-F_.Y, F_.X, 0.f);
			auto Room = [&](const FVector& P) { return S->Work24Why(P - F_ * FMath::Max(Rc, Bs.X * 0.5f + 22.f), 35.f, true, true).IsEmpty() && S->Work24Why(P + Sd * (Bs.Y * 0.5f + 100.f), 35.f, true, true).IsEmpty(); };
			if (FindNear(Sq, 600.f, 2000.f, FMath::Max(Bs.X, Bs.Y) * 0.5f + 20.f, true, At, Room))
			{
				const int32 Ch = AddWork(TEXT("Chop"), At - F_ * FMath::Max(Rc, Bs.X * 0.5f + 22.f), Yaw, TEXT("Cleaver"), -1, TEXT("block"));
				const FVector Sell = At + Sd * (Bs.Y * 0.5f + 100.f);
				const int32 Tk = AddWork(TEXT("Talk"), Sell, (Sq - Sell).Rotation().Yaw, NAME_None, -1, TEXT("block"));
				LayPiece(TEXT("Block"), At, Yaw);
				LayPiece(TEXT("Meat"), At + Sd * 70.f - F_ * 10.f, Yaw);
				Worker(ERDTownRole::Butcher, TEXT("the butcher"), { TEXT("Chop"), TEXT("Talk") }, { Ch, Tk, Ch, Chat(At) });
			}
			else Said.Add(FString(TEXT("no ground for the butcher's block")) + LastWhy);
		}
		// ---- the baker's boy: the bakery's (the tavern's) door, the bread table on the square (the board of loaves carried to it)
		{
			const int32 Bb = NearestBld({ TK_Tavern, TK_Store, TK_Monastery });
			FVector Door; float DoorYaw = 0.f;
			const FVector Ts = PieceSize(TEXT("BreadTable"));
			FVector At;
			const float Yaw = RDW24Unit(Next()) * 360.f;
			const FVector F_ = RDW24Dir(Yaw);
			auto Behind = [&](const FVector& P) { return S->Work24Why(P - F_ * (Ts.X * 0.5f + 55.f), 35.f, true, true).IsEmpty(); };
			if (BesideDoor(Bb, 40.f, Door, DoorYaw) && FindNear(Sq, 500.f, 2000.f, FMath::Max(Ts.X, Ts.Y) * 0.5f + 20.f, true, At, Behind))
			{
				const int32 Pick = AddWork(TEXT("Talk"), Door, DoorYaw, NAME_None, Bb, TEXT("bakery"));
				const int32 Drop = AddWork(TEXT("Talk"), At - F_ * (Ts.X * 0.5f + 55.f), Yaw, NAME_None, -1, TEXT("bread table"), TEXT("CarryBoard"), TEXT("Board"));
				LayPiece(TEXT("BreadTable"), At, Yaw);
				LayPiece(TEXT("Loaves"), At + FVector(0.f, 0.f, PieceSize(TEXT("BreadTable")).Z), Yaw);
				Worker(ERDTownRole::BakerBoy, TEXT("the baker's boy"), { TEXT("CarryBoard"), TEXT("Talk") }, { Pick, Drop, Pick, Drop, Chat(At) });
			}
			else Said.Add(FString(TEXT("no bakery's door or bread table")) + LastWhy);
		}
		// ---- the smithy's apprentices: its door, two stands' fronts, run between
		{
			const int32 Sm = NearestBld({ TK_Smithy, TK_Workshop, TK_Foundry });
			FVector Door; float DoorYaw = 0.f;
			TArray<const ARDSection::FTownSpot*> Stalls;
			for (const ARDSection::FTownSpot& Sp : S->TownSpots) if (Sp.Kind == TS_Stall && Sp.Bld >= 0) Stalls.Add(&Sp);
			for (int32 I = Stalls.Num() - 1; I > 0; --I) Stalls.Swap(I, (int32)(Next() % (uint32)(I + 1)));
			const int32 Na = Count(bForge24 ? 3 : 2);
			if (BesideDoor(Sm, 40.f, Door, DoorYaw) && Stalls.Num() >= 2)
			{
				const int32 Home = AddWork(TEXT("Talk"), Door, DoorYaw, NAME_None, Sm, TEXT("smithy"), NAME_None, NAME_None, true);
				TArray<int32> Fronts;
				for (const ARDSection::FTownSpot* Sp : Stalls)
				{
					if (Fronts.Num() >= Na + 1) break;
					// (beside the stand's front, the other side from its buyer's place)
					const FVector F_ = RDW24Dir(Sp->Yaw), Sd(-F_.Y, F_.X, 0.f);
					for (const float Off : { -190.f, -260.f })
					{
						const FVector P = Sp->At + F_ * 400.f + Sd * Off;          // (past the stand's ground (330 cm before it) and its buyer's place
						if (!S->Work24Why(P, 35.f, false, true).IsEmpty()) continue;
						Fronts.Add(AddWork(TEXT("Talk"), P, (-F_).Rotation().Yaw, NAME_None, -1, TEXT("stand"), NAME_None, TEXT("Hammer"), true));
						break;
					}
				}
				// (a place at the smithy's door for each apprentice: one shared place is held by whoever stands at it, and the other passes it over
				// (NextJob skips a place another holds): in v25a two apprentices kept in step, and one never stood at the smithy in 270 s watched)
				TArray<int32> Homes24 = { Home };
				for (int32 K = 1; K < Na; ++K)
				{
					FVector D2; float Y2 = 0.f;
					if (BesideDoor(Sm, 40.f, D2, Y2)) Homes24.Add(AddWork(TEXT("Talk"), D2, Y2, NAME_None, Sm, TEXT("smithy"), NAME_None, NAME_None, true));
					else Said.Add(FString(TEXT("an apprentice shares the smithy's door")) + LastWhy);
				}
				for (int32 K = 0; K < Na && Fronts.Num() >= 2; ++K)
				{
					const int32 Hk = Homes24[K % Homes24.Num()];
					Worker(ERDTownRole::Apprentice, TEXT("a smith's apprentice"), { TEXT("Run"), TEXT("Talk") },
						{ Hk, Fronts[K % Fronts.Num()], Hk, Fronts[(K + 1) % Fronts.Num()] });
				}
			}
			else Said.Add(FString(TEXT("no smithy's door or stands for the apprentices")) + LastWhy);
		}
		// ---- the scribe's desk (Kethrys Spire two): writing, reading a letter aloud beside it, a chat
		for (int32 K = 0; K < Count(bMage24 ? 2 : 1); ++K)
		{
			const FVector Ds = PieceSize(TEXT("Desk"));
			const float Rp = Reach(TEXT("Write"), 40.f), Rs = Reach(TEXT("WriteSeat"), -3.f);
			FVector At;
			const float Yaw = RDW24Unit(Next()) * 360.f;
			const FVector F_ = RDW24Dir(Yaw), Sd(-F_.Y, F_.X, 0.f);
			// (At: where she sits; the page Rp before her, 20 cm in from the desk's near edge)
			const FVector ToDesk = F_ * (Rp - 20.f + Ds.X * 0.5f);
			auto Room = [&](const FVector& P) { return S->Work24Why(P + ToDesk, Ds.Y * 0.5f + 10.f, true, true).IsEmpty() && S->Work24Why(P + ToDesk + Sd * (Ds.Y * 0.5f + 70.f), 35.f, true, true).IsEmpty(); };
			if (FindNear(Sq, 600.f, 2000.f, 45.f, true, At, Room))
			{
				const FVector Desk = At + ToDesk, Talk = Desk + Sd * (Ds.Y * 0.5f + 70.f);
				const int32 Wr = AddWork(TEXT("Write"), At, Yaw, TEXT("Quill"), -1, TEXT("desk"));
				const int32 Tk = AddWork(TEXT("Talk"), Talk, (-Sd).Rotation().Yaw, NAME_None, -1, TEXT("desk"));
				LayPiece(TEXT("Desk"), Desk, Yaw);
				LayPiece(TEXT("Stool"), At + F_ * Rs, Yaw);
				LayPiece(TEXT("Parchment"), At + F_ * Rp + FVector(0.f, 0.f, Ds.Z), Yaw);
				LayPiece(TEXT("Ink"), At + F_ * Rp + Sd * 22.f + FVector(0.f, 0.f, Ds.Z), Yaw);
				Worker(ERDTownRole::Scribe, TEXT("the scribe"), { TEXT("Write"), TEXT("Talk") }, { Wr, Tk, Wr, Chat(At) });
			}
			else Said.Add(FString(TEXT("no ground for the scribe's desk")) + LastWhy);
		}
	}

	// ---- every city: the fishmonger's table (Graymourne two): crying the catch behind it, gutting at its other end, a chat
	for (int32 K = 0; K < Count(bPort24 ? 2 : 1); ++K)
	{
		const FVector Ts = PieceSize(TEXT("FishTable"));
		const float Rc = Reach(TEXT("Chop"), 45.f);
		FVector At;
		const float Yaw = RDW24Unit(Next()) * 360.f;
		const FVector F_ = RDW24Dir(Yaw), Sd(-F_.Y, F_.X, 0.f);
		const FVector Cry = -F_ * (Ts.X * 0.5f + 50.f) + Sd * (Ts.Y * 0.35f), Gut = -F_ * (Ts.X * 0.5f - 20.f + Rc) - Sd * (Ts.Y * 0.35f);
		auto Room = [&](const FVector& P) { return S->Work24Why(P + Cry, 35.f, true, true).IsEmpty() && S->Work24Why(P + Gut, 35.f, true, true).IsEmpty(); };
		if (FindNear(Sq, 500.f, 2000.f, FMath::Max(Ts.X, Ts.Y) * 0.5f + 20.f, true, At, Room))
		{
			const int32 Cr = AddWork(TEXT("Talk"), At + Cry, Yaw, NAME_None, -1, TEXT("fish table"));
			const int32 Ch = AddWork(TEXT("Chop"), At + Gut, Yaw, TEXT("Cleaver"), -1, TEXT("fish table"));
			LayPiece(TEXT("FishTable"), At, Yaw);
			LayPiece(TEXT("FishCrate"), At + Sd * (Ts.Y * 0.5f + PieceSize(TEXT("FishCrate")).Y * 0.5f + 15.f), Yaw);
			const int32 Ct = Chat(At);
			Worker(ERDTownRole::Fishmonger, TEXT("the fishmonger"), { TEXT("Chop"), TEXT("Talk") }, { Cr, Ch, Cr, Ct >= 0 ? Ct : -1 });
		}
		else Said.Add(FString(TEXT("no ground for the fish table")) + LastWhy);
	}

	// ---- every city: beggars on a low seat by the temple's steps (the chapel's, the cathedral's; Heaven a shop's door)
	{
		const int32 Tb = bModern24 ? NearestBld({ TK_Shop, TK_Store, TK_Office }) : NearestBld({ TK_Temple, TK_Chapel, TK_Cathedral, TK_Monastery, TK_Spire });
		const int32 Nb = Count(bHoly24 ? 3 : 2) - (bModern24 ? 1 : 0);
		const float Rs = Reach(TEXT("BegSeat"), -3.f);
		TArray<int32> Begs;
		for (int32 K = 0; K < Nb; ++K)
		{
			FVector At; float Yaw = 0.f;
			if (!BesideDoor(Tb, 45.f, At, Yaw)) break;
			const float Out = Yaw + 180.f;          // (facing away from the door: the street)
			Begs.Add(AddWork(TEXT("Beg"), At, Out, bModern24 ? TEXT("Cup") : TEXT("BegBowl"), Tb, TEXT("steps")));
			LayPiece(TEXT("BegSeat"), At + RDW24Dir(Out) * Rs, Out);
		}
		for (int32 K = 0; K < Begs.Num(); ++K)
			Worker(ERDTownRole::Beggar, TEXT("a beggar"), { TEXT("Beg") }, { Begs[K], -1, Begs[K] }, false, true);
		if (Begs.Num() == 0) Said.Add(FString(TEXT("no steps for the beggars")) + LastWhy);
	}

	// ---- Heaven: the street sweeper's rounds, the street cook's grill, the courier's boxes
	if (bModern24)
	{
		for (int32 K = 0; K < 2; ++K)
		{
			TArray<int32> Sw;
			for (int32 J = 0; J < 3; ++J)
			{
				FVector At;
				if (FindNear(Sq, 300.f + 600.f * J, 900.f + 600.f * J, 45.f, true, At, NoAlso)) Sw.Add(AddWork(TEXT("Sweep"), At, RDW24Unit(Next()) * 360.f, TEXT("Broom"), -1, TEXT("pavement")));
			}
			if (Sw.Num() >= 2) Worker(ERDTownRole::Sweeper, TEXT("a street sweeper"), { TEXT("Sweep") }, { Sw[0], Sw[1], Sw.Last(), -1 });
		}
		{
			const FVector Gs = PieceSize(TEXT("Grill"));
			const float Rc = Reach(TEXT("Chop"), 45.f);
			FVector At;
			const float Yaw = RDW24Unit(Next()) * 360.f;
			const FVector F_ = RDW24Dir(Yaw), Sd(-F_.Y, F_.X, 0.f);
			const FVector Cook = -F_ * (Gs.X * 0.5f - 20.f + Rc), Sell = Sd * (Gs.Y * 0.5f + 70.f);
			auto Room = [&](const FVector& P) { return S->Work24Why(P + Cook, 35.f, true, true).IsEmpty() && S->Work24Why(P + Sell, 35.f, true, true).IsEmpty(); };
			if (FindNear(Sq, 500.f, 2000.f, FMath::Max(Gs.X, Gs.Y) * 0.5f + 20.f, true, At, Room))
			{
				const int32 Ck = AddWork(TEXT("Chop"), At + Cook, Yaw, TEXT("Cleaver"), -1, TEXT("grill"));
				const int32 Sl = AddWork(TEXT("Talk"), At + Sell, (-Sd).Rotation().Yaw, NAME_None, -1, TEXT("grill"));
				LayPiece(TEXT("Grill"), At, Yaw);
				Worker(ERDTownRole::StreetCook, TEXT("a street cook"), { TEXT("Chop"), TEXT("Talk") }, { Ck, Sl, Ck, -1 });
			}
			else Said.Add(FString(TEXT("no ground for the street cook's grill")) + LastWhy);
		}
		{
			const int32 Sb = NearestBld({ TK_Shop, TK_Store, TK_Office });
			FVector Door; float DoorYaw = 0.f, At_Yaw = RDW24Unit(Next()) * 360.f;
			FVector At;
			const FVector Bs = PieceSize(TEXT("Boxes"));
			const FVector F_ = RDW24Dir(At_Yaw);
			auto Room = [&](const FVector& P) { return S->Work24Why(P - F_ * (Bs.X * 0.5f + 55.f), 35.f, true, true).IsEmpty(); };
			if (BesideDoor(Sb, 40.f, Door, DoorYaw) && FindNear(Sq, 500.f, 2000.f, FMath::Max(Bs.X, Bs.Y) * 0.5f + 20.f, true, At, Room))
			{
				const int32 Pick = AddWork(TEXT("Talk"), Door, DoorYaw, NAME_None, Sb, TEXT("shop"));
				const int32 Drop = AddWork(TEXT("Talk"), At - F_ * (Bs.X * 0.5f + 55.f), At_Yaw, NAME_None, -1, TEXT("boxes"), TEXT("CarryBoard"), TEXT("Box"));
				LayPiece(TEXT("Boxes"), At, At_Yaw);
				Worker(ERDTownRole::Courier, TEXT("a courier"), { TEXT("CarryBoard"), TEXT("Talk") }, { Pick, Drop, Pick, Drop, -1 });
			}
			else Said.Add(FString(TEXT("no shop's door or ground for the courier's boxes")) + LastWhy);
		}
	}
	TownWorkBy.SetNum(S->TownWorks.Num());

	// ---- the workers: the city's own bodies with the clips, a home each but the beggars'
	const FString Here = bTownHome ? FString() : TownName;
	TSet<ERDTownRole> OwnRoles;
	if (!Here.IsEmpty()) for (const FRDTownsfolkDef& Df : Townsfolk) if (Df.Town == Here && Df.Mesh) OwnRoles.Add(Df.Role);
	auto Usable = [&](int32 I, const FRDW24Worker& W) -> bool
	{
		const FRDTownsfolkDef& D = Townsfolk[I];
		if (!D.Mesh || D.Scale < 0.95f || D.Town.Contains(TEXT("."))) return false;
		if (!D.Town.IsEmpty() && D.Town != Here) return false;
		if (D.Town.IsEmpty() && OwnRoles.Contains(D.Role)) return false;
		for (const FName& C : W.Clips) if (!D.WorkClips.Contains(C)) return false;
		return true;
	};
	TArray<int32> Homes;
	for (int32 I = 0; I < S->TownBlds.Num(); ++I) if (S->TownBlds[I].Kind == TK_Home && S->TownBlds[I].State == 0 && !S->TownBlds[I].bBoarded) Homes.Add(I);
	TMap<int32, int32> InHome;
	FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	int32 Made = 0, NoBody = 0;
	for (int32 K = 0; K < Workers.Num(); ++K)
	{
		const FRDW24Worker& W = Workers[K];
		// (the bodies of its kind first: a beggar's the beggars' and refugees', the others the town's people; a woman's where it is a woman's work)
		TArray<int32> Pool;
		for (int32 Pass = 0; Pass < 3 && Pool.Num() == 0; ++Pass)
			for (int32 I = 0; I < Townsfolk.Num(); ++I)
			{
				if (!Usable(I, W)) continue;
				const ERDTownRole R_ = Townsfolk[I].Role;
				const bool bKind = W.TownRole24 == ERDTownRole::Beggar ? (R_ == ERDTownRole::Beggar || R_ == ERDTownRole::Refugee) : R_ == ERDTownRole::Townsfolk;
				const bool bWomanOk = !W.bWoman || Townsfolk[I].Title.Contains(TEXT("woman"));
				if ((Pass == 0 && bKind && bWomanOk) || (Pass == 1 && (bKind || R_ == ERDTownRole::Townsfolk || R_ == ERDTownRole::Refugee || R_ == ERDTownRole::Pilgrim
					|| R_ == ERDTownRole::Worker || R_ == ERDTownRole::Dockhand || R_ == ERDTownRole::Fisher || R_ == ERDTownRole::Sailor || R_ == ERDTownRole::Monk)) || Pass == 2) Pool.Add(I);
			}
		if (Pool.Num() == 0) { ++NoBody; Said.AddUnique(FString::Printf(TEXT("no body with %s's clips (967 clips)"), *StaticEnum<ERDTownRole>()->GetNameStringByValue((int64)W.TownRole24))); continue; }
		const int32 DefI = Pool[(int32)(Next() % (uint32)Pool.Num())];
		const FVector Post = W.At + FVector(0.f, 0.f, 92.f);
		ARDTownsfolk* T = GetWorld()->SpawnActor<ARDTownsfolk>(ARDTownsfolk::StaticClass(), FTransform(FRotator(0.f, W.Yaw, 0.f), Post), Sp);
		if (!T) continue;
		T->Init(this, S, DefI, Post, W.Yaw, 250.f, Next());
		T->TownRole = W.TownRole24; T->Title = W.Title; T->Calling = FString::Printf(TEXT("of %s's square"), *City);
		T->bWork24 = true;
		TArray<FString> Lines; TownLinePool(-1, W.TownRole24, Lines);
		if (Lines.Num() > 0) T->OwnLines = Lines;
		// (a home: the lived-in home nearest its first place; inside its door, side by side with the household)
		int32 Hb = -1; float Hd = MAX_flt;
		if (!W.bHomeless) for (const int32 I : Homes) { const float D = FVector::Dist2D(S->LocalToWorld(S->TownBlds[I].DoorTile), W.At); if (D < Hd) { Hd = D; Hb = I; } }
		if (Hb >= 0)
		{
			const ARDSection::FTownBld& B = S->TownBlds[Hb];
			const FVector Out = FVector(RDW24Dir4[B.DoorSide].X, RDW24Dir4[B.DoorSide].Y, 0.f);
			const float Side = (InHome.FindOrAdd(Hb)++ % 3 - 1) * 95.f;
			T->SetHome(Hb, S->LocalToWorld(B.DoorTile) - Out * 230.f + FVector(Out.Y, -Out.X, 0.f) * Side + FVector(0.f, 0.f, 92.f), true);
		}
		else T->bWork24Homeless = true;
		// (the errand runners (the apprentices, the baker's boy, the courier) stay a short while at each end of their run: at the round's full
		// times an apprentice of v24a reached the smithy and set off to its stand only as the 600 s of game time watched ran out)
		const bool bErrand = W.TownRole24 == ERDTownRole::Apprentice || W.TownRole24 == ERDTownRole::BakerBoy || W.TownRole24 == ERDTownRole::Courier;
		const float Mn = FMath::Lerp(FMath::Max(TownWorkSeconds.X, 15.f), FMath::Max(TownWorkSeconds.Y, 30.f), RDW24Unit(Next()) * 0.5f) * (bErrand ? 0.4f : 1.f);
		T->SetJobs(W.Jobs, Mn, Mn * (1.5f + RDW24Unit(Next())));
		TownPeople.Add(T); Work24People.Add(T); ++Made;
	}
	if (Crowd24) RebuildCrowd24();          // (the crowd's lines laid again off the new places)
	UE_LOG(LogRDList24i, Log, TEXT("RDWORK24 %s's square: %d places of work, %d pieces, %d workers of %d asked (%d without a body), %d ways out%s%s"), *City,
		S->Work24Places.FilterByPredicate([](const ARDSection::FWork24Place& P) { return P.Work >= 0; }).Num(), S->Work24Meshes.Num(), Made, Workers.Num(), NoBody, S->Work24Exits.Num(),
		Said.Num() ? TEXT(": ") : TEXT(""), *FString::Join(Said, TEXT("; ")));
}

// ================================================================================================ tests
TArray<FString> ARDDungeonGenerator::GetWork24Lines() const
{
	TArray<FString> Out;
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S) return Out;
	for (int32 I = 0; I < S->Work24Places.Num(); ++I)
	{
		const ARDSection::FWork24Place& P = S->Work24Places[I];
		Out.Add(FString::Printf(TEXT("place|%d|%s|%s|%.0f|%.0f|%.0f|%.0f|%d|%s"), I, *P.Kind.ToString(), *P.Where, P.At.X, P.At.Y, P.At.Z, P.Yaw, P.Work,
			*FString::JoinBy(P.Pieces, TEXT(","), [](const FName& N) { return N.ToString(); })));
	}
	for (int32 I = 0; I < Work24People.Num(); ++I)
	{
		const ARDTownsfolk* T = Work24People[I];
		if (!IsValid(T)) continue;
		const FVector L = T->GetActorLocation();
		const UStaticMeshComponent* Pc = T->GetProp24();
		Out.Add(FString::Printf(TEXT("worker|%d|%s|%s|%s|%d|%d|%d|%.2f|%.0f|%.0f|%.0f|%s|%s|%s"), I, *T->GetRoleName(), *T->Title,
			Townsfolk.IsValidIndex(T->Def) ? *Townsfolk[T->Def].Name.ToString() : TEXT("?"), T->GetHomeBuilding(), T->bWork24Homeless ? 1 : 0, T->Work24Away, T->Work24Fade,
			L.X, L.Y, L.Z, *T->GetMeshClip24(), Pc && Pc->GetStaticMesh() ? *Pc->GetStaticMesh()->GetName() : TEXT("-"), *T->GetWorkState()));
	}
	for (const FVector& E : S->Work24Exits) Out.Add(FString::Printf(TEXT("exit|%.0f|%.0f|%.0f"), E.X, E.Y, E.Z));
	return Out;
}

TArray<ARDTownsfolk*> ARDDungeonGenerator::GetWork24People() const
{
	TArray<ARDTownsfolk*> Out;
	for (ARDTownsfolk* T : Work24People) if (IsValid(T)) Out.Add(T);
	return Out;
}

int32 ARDDungeonGenerator::RebuildWork24()
{
	SpawnWork24();
	extern bool RDBedrolls21On();
	if (bTownBeds && RDBedrolls21On()) if (ARDSection* S = GetSection(FIntPoint::ZeroValue)) AssignTownBeds(S);
	return Work24People.Num();
}

FString ARDDungeonGenerator::Work24PointWhy(FVector At, float R, bool bSquare) const
{
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	return S ? S->Work24Why(At, R, bSquare, true) : FString(TEXT("no town"));
}
