// The user's list of 2026-12-11 (docs/improvements27_plan.md), PR 8: people solid, and shoved out of her way.
//  - the tower's people a capsule each (blocking pawns, not the camera), moved with them; their walks swept, stepping round what blocks them,
//    and now and then through a room's door into the room and out again (rd.TowerFolk27)
//  - she walking into a person (a tower person, a townsperson, a crowd member, a wanderer) for rd.ShoveDelay27 s: the person moved to the
//    nearest free spot off her way (out of a doorway into the room or the street), eased, staggering (a townsperson's Hit clip, a crowd
//    member's lean) or stepping (its walk); no free spot: she passes through it a while (rd.Shove27)
//  - the tower's doors no longer open as she comes near: they open for one of its people going through, or for her F, and hers shuts by
//    itself 3 s after she has gone from it; the leaf solid while shut (rd.TowerDoors27)
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "RD/RDCrowd24.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimationAsset.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList27h, Log, All);

static TAutoConsoleVariable<int32> CVarRDShove27(TEXT("rd.Shove27"), 1,
	TEXT("The list of 2026-12-11, PR 8: 1 = she walking into a person for rd.ShoveDelay27 s moves it to the nearest free spot off her way (or, with none, lets her pass through it); 0 = as before"));
static TAutoConsoleVariable<float> CVarRDShoveDelay27(TEXT("rd.ShoveDelay27"), 0.3f,
	TEXT("PR 8: how long (s) she walks into a person before it is shoved"));
static TAutoConsoleVariable<int32> CVarRDTowerFolk27(TEXT("rd.TowerFolk27"), 1,
	TEXT("PR 8: 1 = the tower's people solid (a capsule each), their walks swept round what blocks them and through the rooms' doors now and then; 0 = as before (laid again)"));
static TAutoConsoleVariable<int32> CVarRDTowerDoors27(TEXT("rd.TowerDoors27"), 1,
	TEXT("PR 8: 1 = the tower's doors open for its people going through and for her F (hers shut 3 s after she has gone), solid while shut; 0 = open as she comes near (list 25)"));

bool RDShove27On() { return CVarRDShove27.GetValueOnGameThread() != 0; }
bool RDTowerFolk27On() { return CVarRDTowerFolk27.GetValueOnGameThread() != 0; }
bool RDTowerDoors27On() { return CVarRDTowerDoors27.GetValueOnGameThread() != 0; }

namespace RDL27h
{
	using FTowerFolk25 = ARDDungeonGenerator::FTowerFolk25;
	constexpr uint8 KLobby27h = 1, KReception27h = 11;
	const FIntPoint Dir4_27h[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };
	/** a tower person's capsule (its own) and the sweeps' (smaller, from 40 cm over the feet: over a sill, a carpet's edge) */
	constexpr float CapR27h = 34.f, CapHH27h = 90.f, SweepR27h = 28.f, SweepHH27h = 60.f, SweepUp27h = 100.f;
	/** the open floor a walker keeps to (list 25's rule, RDList25f.cpp's Walkable) */
	bool Walkable27h(const TArray<int32>& G, const TArray<ARDDungeonGenerator::FRoom24>& Rooms, int32 N, int32 I, int32 J)
	{
		if (I < 0 || J < 0 || I >= N || J >= N || !G.IsValidIndex(J * N + I)) return false;
		const int32 V = G[J * N + I];
		if (V == -1) return true;
		if (V <= 0 || !Rooms.IsValidIndex(V - 1)) return false;
		const uint8 K = Rooms[V - 1].Kind;
		const int32 C1 = N / 2 + 1, B1 = C1 + 2;
		if (K == KReception27h) return I < B1 || J < C1 - 1;
		return K == KLobby27h;
	}
	/** breadth first over the open floor from From: each cell's previous (-1 the start, -2 not reached) */
	TArray<int32> Reach27h(const TArray<int32>& G, const TArray<ARDDungeonGenerator::FRoom24>& Rooms, int32 N, FIntPoint From)
	{
		TArray<int32> Prev; Prev.Init(-2, N * N);
		if (!Walkable27h(G, Rooms, N, From.X, From.Y)) return Prev;
		TArray<FIntPoint> Q; Q.Add(From); Prev[From.Y * N + From.X] = -1;
		for (int32 H = 0; H < Q.Num(); ++H)
			for (int32 D = 0; D < 4; ++D)
			{
				const FIntPoint Nb = Q[H] + Dir4_27h[D];
				if (!Walkable27h(G, Rooms, N, Nb.X, Nb.Y) || Prev[Nb.Y * N + Nb.X] != -2) continue;
				Prev[Nb.Y * N + Nb.X] = Q[H].Y * N + Q[H].X; Q.Add(Nb);
			}
		return Prev;
	}
	/** the cells from the start (left out) to T, along Prev */
	TArray<FIntPoint> Back27h(const TArray<int32>& Prev, int32 N, FIntPoint T)
	{
		TArray<FIntPoint> Out;
		if (!Prev.IsValidIndex(T.Y * N + T.X) || Prev[T.Y * N + T.X] == -2) return Out;
		for (int32 I = T.Y * N + T.X, Guard = 0; I >= 0 && Guard < N * N; I = Prev[I], ++Guard) Out.Insert(FIntPoint(I % N, I / N), 0);
		if (Out.Num() > 0) Out.RemoveAt(0);
		return Out;
	}
	float Smooth27h(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
	/** a point along A -> B -> C at share T of its length */
	FVector Along27h(const FVector& A, const FVector& B, const FVector& C, float T)
	{
		const float L1 = FVector::Dist(A, B), L2 = FVector::Dist(B, C), L = L1 + L2;
		if (L < 0.1f) return C;
		const float S = T * L;
		return S <= L1 ? FMath::Lerp(A, B, L1 > 0.f ? S / L1 : 1.f) : FMath::Lerp(B, C, L2 > 0.f ? (S - L1) / L2 : 1.f);
	}
	uint64 Key27h(uint8 Who, int32 Id) { return ((uint64)Who << 32) | (uint32)Id; }
}

// ================================================================================================ the crowd's side
void ARDCrowd24::Shoved27(FRDCrowdMember24& M, float Now, float Secs, const FVector& Dir)
{
	M.AsideUntil = FMath::Max(M.AsideUntil, Now + Secs + 0.6f);
	// (a stagger's lean, away from her: its push along the way is ours, so the bump's own drift is next to none)
	M.BumpUntil24 = Now + FMath::Min(Secs, 0.6f); M.BumpCool24 = Now + 1.5f; M.BumpAway24 = Dir.GetSafeNormal2D() * 0.01f; M.AsideV24 = 0.f;
	FarWalkMoved26(M, Now);
	M.FarMovedUntil26 = FMath::Max(M.FarMovedUntil26, Now + Secs + 0.3f);
}

// ================================================================================================ the tower's people
void ARDDungeonGenerator::MakeTowerFolkCap27(FTowerFolk25& F)
{
	using namespace RDL27h;
	UCapsuleComponent* Cp = NewObject<UCapsuleComponent>(this);
	Cp->InitCapsuleSize(CapR27h, CapHH27h);
	Cp->SetMobility(EComponentMobility::Movable);
	Cp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Cp->SetCollisionObjectType(ECC_Pawn);
	Cp->SetCollisionResponseToAllChannels(ECR_Block);
	Cp->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Cp->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);          // (F's and the tests' traces see past people, as before)
	Cp->CanCharacterStepUpOn = ECB_No;
	Cp->SetCanEverAffectNavigation(false);
	Cp->SetGenerateOverlapEvents(false);
	Cp->SetHiddenInGame(true);
	Cp->ComponentTags.Add(TEXT("TowerFolk27"));
	Cp->RegisterComponent();
	Cp->SetWorldLocation(F.At + FVector(0.f, 0.f, CapHH27h + 2.f));
	F.Cap27 = Cp;
}

namespace RDL27h
{
	void Place27h(const ARDDungeonGenerator& G, FTowerFolk25& F)
	{
		if (!G.TowerFolk25.IsValidIndex(F.Def)) return;
		const FRDTownsfolkDef& Df = G.TowerFolk25[F.Def];
		if (USkeletalMeshComponent* Bd = F.Body.Get())
			Bd->SetWorldLocationAndRotation(F.At + FVector(0.f, 0.f, Df.MeshZ + (F.Kind == 1 ? G.TowerSitZ25 : 0.f)), FRotator(0.f, F.Yaw + Df.MeshYaw, 0.f));
		if (UPrimitiveComponent* Cp = F.Cap27.Get()) Cp->SetWorldLocation(F.At + FVector(0.f, 0.f, CapHH27h + 2.f));
	}
	UAnimationAsset* ClipOf27h(const FRDTownsfolkDef& Df, FName Name)
	{
		if (Name == FName(TEXT("Walk"))) return Df.Walk;
		if (Name == FName(TEXT("Idle"))) return Df.Idle;
		if (const TObjectPtr<UAnimationAsset>* A = Df.WorkClips.Find(Name); A && *A) return A->Get();
		return Df.Idle;
	}
	void Play27h(const ARDDungeonGenerator& G, FTowerFolk25& F, bool bWalk)
	{
		USkeletalMeshComponent* Bd = F.Body.Get();
		if (!Bd || !G.TowerFolk25.IsValidIndex(F.Def)) return;
		const FRDTownsfolkDef& Df = G.TowerFolk25[F.Def];
		if (bWalk && Df.Walk) { Bd->PlayAnimation(Df.Walk, true); Bd->SetPlayRate(F.Speed / FMath::Max(F.ClipSpeed, 1.f)); F.Clip = TEXT("Walk"); }
		else if (!bWalk && Df.Idle) { Bd->PlayAnimation(Df.Idle, true); Bd->SetPlayRate(1.f); F.Clip = TEXT("Idle"); }
	}
	FIntPoint CellOf27h(const ARDDungeonGenerator& G, const FVector& P)
	{
		const int32 N = G.TowerCells24;
		const float C = G.TowerCellSize24, Hw = N * C * 0.5f;
		return FIntPoint(FMath::Clamp(FMath::FloorToInt((P.X + Hw) / C), 0, N - 1), FMath::Clamp(FMath::FloorToInt((P.Y + Hw) / C), 0, N - 1));
	}
	/** a door's outer cell (the open floor's side) and inner cell (the room's) */
	void DoorCells27h(const ARDDungeonGenerator& G, const ARDDungeonGenerator::FTowerDoor25& D, FIntPoint& Outer, FIntPoint& Inner)
	{
		const float C = G.TowerCellSize24;
		Outer = CellOf27h(G, D.Mid - D.In * (C * 0.5f));
		Inner = CellOf27h(G, D.Mid + D.In * (C * 0.5f));
	}
	/** a walker's way to door Di and into its room from cell From (empty: none); the index of the door's middle in it */
	TArray<FVector> DoorWay27h(const ARDDungeonGenerator& G, int32 Floor, FIntPoint From, int32 Di, int32& MidI)
	{
		TArray<FVector> Out; MidI = -1;
		if (!G.TowerDoorList25.IsValidIndex(Di) || !G.TowerPlan24.IsValidIndex(Floor)) return Out;
		const ARDDungeonGenerator::FTowerDoor25& D = G.TowerDoorList25[Di];
		if (D.Floor != Floor || !D.Pivot.IsValid()) return Out;
		FIntPoint Ou, In; DoorCells27h(G, D, Ou, In);
		const int32 N = G.TowerCells24;
		if (!Walkable27h(G.TowerPlan24[Floor], G.TowerRooms24, N, Ou.X, Ou.Y)) return Out;
		const TArray<int32> Prev = Reach27h(G.TowerPlan24[Floor], G.TowerRooms24, N, From);
		if (!Prev.IsValidIndex(Ou.Y * N + Ou.X) || Prev[Ou.Y * N + Ou.X] == -2) return Out;
		const float Z = Floor * G.TowerStoreyH24;
		for (const FIntPoint& Cc : Back27h(Prev, N, Ou)) Out.Add(G.TowerCell24(Cc.X, Cc.Y, Z));
		if (Out.Num() == 0) Out.Add(G.TowerCell24(Ou.X, Ou.Y, Z));
		MidI = Out.Add(FVector(D.Mid.X, D.Mid.Y, Z));
		Out.Add(FVector(D.Mid.X, D.Mid.Y, Z) + D.In * 130.f);
		return Out;
	}
	/** a step of a walker along Dir (or turned off it round what blocks it): the move made, or false */
	bool Step27h(UWorld* W, FTowerFolk25& F, const FVector& Dir, float Step, FVector& Moved)
	{
		if (!W) return false;
		FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDTowerWalk27), false);
		if (UPrimitiveComponent* Cp = F.Cap27.Get()) Qp.AddIgnoredComponent(Cp);
		const FCollisionShape Sh = FCollisionShape::MakeCapsule(SweepR27h, SweepHH27h);
		const FVector C0 = F.At + FVector(0.f, 0.f, SweepUp27h);
		auto Free = [&](const FVector& Dv) -> bool
		{
			FHitResult H;
			if (!W->SweepSingleByChannel(H, C0, C0 + Dv * (Step + 6.f), FQuat::Identity, ECC_Pawn, Sh, Qp)) return true;
			if (H.bStartPenetrating) return FVector::DotProduct(Dv, H.Normal) >= 0.f;          // (already touching: a way out of it is free)
			return false;
		};
		const float Sd = F.Side27 != 0.f ? F.Side27 : 1.f;
		const float Turns[5] = { 0.f, 50.f * Sd, -50.f * Sd, 90.f * Sd, -90.f * Sd };
		for (int32 K = 0; K < 5; ++K)
		{
			const FVector Dv = Turns[K] == 0.f ? Dir : Dir.RotateAngleAxis(Turns[K], FVector::UpVector);
			if (!Free(Dv)) continue;
			if (K > 0) F.Side27 = FMath::Sign(Turns[K]);
			Moved = Dv * Step * (K >= 3 ? 0.7f : 1.f);
			return true;
		}
		return false;
	}
}

bool ARDDungeonGenerator::TickTowerWalker27(FTowerFolk25& F, float Dt)
{
	using namespace RDL27h;
	if (!RDTowerFolk27On() || !bTowerFolkLaid27) return false;
	if (F.bShoved27) return true;          // (its shove moves it: TickShove27)
	const int32 N = TowerCells24;
	const float Z = F.Floor * TowerStoreyH24;
	if (!TowerPlan24.IsValidIndex(F.Floor)) return true;
	const TArray<int32>& Gp = TowerPlan24[F.Floor];
	if (!F.bWalking)
	{
		F.Pause -= Dt;
		if (F.Pause > 0.f) return true;
		const FIntPoint Cell = CellOf27h(*this, F.At);
		TArray<FVector> Path;
		int32 MidI = -1;
		if (F.bInRoom27 && TowerDoorList25.IsValidIndex(F.DoorGo27))
		{
			// (in the room it went into: out by the same door, to the open floor's cell before it)
			const FTowerDoor25& D = TowerDoorList25[F.DoorGo27];
			FIntPoint Ou, In; DoorCells27h(*this, D, Ou, In);
			MidI = Path.Add(FVector(D.Mid.X, D.Mid.Y, Z));
			Path.Add(TowerCell24(Ou.X, Ou.Y, Z));
			F.bDoorOut27 = true;
		}
		else
		{
			F.DoorGo27 = -1; F.bInRoom27 = false; F.bDoorOut27 = false;
			if (!Walkable27h(Gp, TowerRooms24, N, Cell.X, Cell.Y))
			{
				// (off the open floor (shoved there, given up in a doorway): to the nearest open cell)
				float Best = 1e9f; FIntPoint Bc(-1, -1);
				for (int32 I = 0; I < N; ++I) for (int32 J = 0; J < N; ++J)
					if (Walkable27h(Gp, TowerRooms24, N, I, J)) { const float Dd = FMath::Abs(I - Cell.X) + FMath::Abs(J - Cell.Y); if (Dd < Best) { Best = Dd; Bc = FIntPoint(I, J); } }
				if (Bc.X >= 0) Path.Add(TowerCell24(Bc.X, Bc.Y, Z));
			}
			else
			{
				// (one walk in three through a room's door it can reach, its room visited)
				if (TowerFolkR25.FRand() < 0.35f)
				{
					TArray<int32> Ds;
					for (int32 Di = 0; Di < TowerDoorList25.Num(); ++Di) if (TowerDoorList25[Di].Floor == F.Floor) Ds.Add(Di);
					for (int32 Tr = 0; Tr < 4 && Ds.Num() > 0 && Path.Num() == 0; ++Tr)
					{
						const int32 Pick = TowerFolkR25.RandRange(0, Ds.Num() - 1);
						const int32 Di = Ds[Pick]; Ds.RemoveAtSwap(Pick);
						Path = DoorWay27h(*this, F.Floor, Cell, Di, MidI);
						if (Path.Num() > 0) F.DoorGo27 = Di;
					}
				}
				if (Path.Num() == 0)
				{
					const TArray<int32> Prev = Reach27h(Gp, TowerRooms24, N, Cell);
					TArray<FIntPoint> Far;
					for (int32 I = 0; I < N * N; ++I)
						if (Prev[I] != -2 && FMath::Abs(I % N - Cell.X) + FMath::Abs(I / N - Cell.Y) >= 3) Far.Add(FIntPoint(I % N, I / N));
					if (Far.Num() > 0)
						for (const FIntPoint& Cc : Back27h(Prev, N, Far[TowerFolkR25.RandRange(0, Far.Num() - 1)])) Path.Add(TowerCell24(Cc.X, Cc.Y, Z));
				}
			}
		}
		if (Path.Num() == 0) { F.Pause = 3.f; return true; }
		F.Path = MoveTemp(Path); F.PathI = 0; F.DoorMid27 = MidI; F.bWalking = true; F.Held27 = 0.f;
		Play27h(*this, F, true);
	}
	auto Arrive = [&]()
	{
		F.bWalking = false; F.Held27 = 0.f;
		if (F.DoorGo27 >= 0 && !F.bDoorOut27 && !F.bInRoom27) { F.bInRoom27 = true; ++F.Visits27; F.Pause = TowerFolkR25.FRandRange(3.f, 6.f); }
		else if (F.bDoorOut27) { F.DoorGo27 = -1; F.bDoorOut27 = false; F.bInRoom27 = false; F.Pause = TowerFolkR25.FRandRange(1.5f, 4.f); }
		else F.Pause = TowerFolkR25.FRandRange(1.5f, 5.f);
		Play27h(*this, F, false);
	};
	if (!F.Path.IsValidIndex(F.PathI)) { Arrive(); return true; }
	const FVector To = F.Path[F.PathI];
	FVector D = To - F.At; D.Z = 0.f;
	const float Step = F.Speed * Dt, Left = D.Size();
	if (Left <= FMath::Max(Step, 4.f))
	{
		F.At = FVector(To.X, To.Y, F.At.Z); ++F.PathI; F.Held27 = FMath::Max(0.f, F.Held27 - Dt);
		Place27h(*this, F);
		return true;
	}
	FVector Moved = FVector::ZeroVector;
	if (Step27h(GetWorld(), F, D / Left, Step, Moved))
	{
		F.At += Moved; F.Held27 = FMath::Max(0.f, F.Held27 - Dt * 0.5f);
		if (Moved.SizeSquared() > 0.01f) F.Yaw = FMath::RInterpTo(FRotator(0.f, F.Yaw, 0.f), Moved.Rotation(), Dt, 8.f).Yaw;
		if (USkeletalMeshComponent* Bd = F.Body.Get(); Bd && F.Clip != FName(TEXT("Walk"))) Play27h(*this, F, true);
	}
	else
	{
		// (held: the point counted reached when it is near; a way given up after 2.5 s, a new one planned from where it stands)
		F.Held27 += Dt;
		if (USkeletalMeshComponent* Bd = F.Body.Get(); Bd && F.Clip != FName(TEXT("Idle")) && F.Held27 > 0.4f) Play27h(*this, F, false);
		if (Left < 60.f && F.PathI != F.DoorMid27) { ++F.PathI; F.Held27 = 0.f; }
		else if (F.Held27 > 2.5f)
		{
			F.bWalking = false; F.Path.Reset(); F.Held27 = 0.f; F.Pause = TowerFolkR25.FRandRange(0.5f, 1.5f);
			if (F.DoorGo27 >= 0)
			{
				const FIntPoint Cell = CellOf27h(*this, F.At);
				const int32 V = Gp.IsValidIndex(Cell.Y * N + Cell.X) ? Gp[Cell.Y * N + Cell.X] : 0;
				const bool bInRoom = TowerDoorList25.IsValidIndex(F.DoorGo27) && V == TowerDoorList25[F.DoorGo27].Room + 1;
				if (bInRoom) { F.bInRoom27 = true; F.bDoorOut27 = false; }
				else if (Walkable27h(Gp, TowerRooms24, N, Cell.X, Cell.Y)) { F.DoorGo27 = -1; F.bInRoom27 = false; F.bDoorOut27 = false; }
			}
			Play27h(*this, F, false);
		}
	}
	Place27h(*this, F);
	return true;
}

// ================================================================================================ the tower's doors
float ARDDungeonGenerator::TowerDoorWant27(int32 Di, const FVector& Her, float Dt)
{
	FTowerDoor25& D = TowerDoorList25[Di];
	const bool bHerFloor = FMath::Abs(Her.Z - D.Mid.Z - 92.f) < 200.f;
	const float HerD = bHerFloor ? FVector::Dist2D(Her, D.Mid) : 1e9f;
	// (hers: open while she is near it, shut by itself 3 s after she has gone from it)
	if (D.bHer27)
	{
		if (HerD < 200.f) D.HerLeft27 = 0.f;
		else if ((D.HerLeft27 += Dt) >= 3.f) { D.bHer27 = false; D.HerLeft27 = 0.f; }
	}
	// (one of its people going through: from 2.6 m before its middle to 1.2 m past it, the way it goes)
	bool bWalker = false, bInWay = D.Alpha > 0.f && HerD < 75.f;
	for (const FTowerFolk25& F : TowerFolkNow25)
	{
		if (F.Floor != D.Floor) continue;
		if (D.Alpha > 0.f && FVector::Dist2D(F.At, D.Mid) < 70.f) bInWay = true;          // (never shut on someone in its doorway)
		if (F.Kind != 3 || F.DoorGo27 != Di || !F.bWalking) continue;
		const FVector Tr = F.bDoorOut27 ? -D.In : D.In;
		const float S = (F.At.X - D.Mid.X) * Tr.X + (F.At.Y - D.Mid.Y) * Tr.Y;
		if (S > -260.f && S < 120.f) bWalker = true;
	}
	if (bWalker) { if (D.Hold <= 0.f) ++D.Walkers27; D.Hold = 0.5f; }
	else D.Hold = FMath::Max(0.f, D.Hold - Dt);
	return (D.bHer27 || D.Hold > 0.f || bInWay) ? 1.f : 0.f;
}

void ARDDungeonGenerator::TowerDoorCollide27(FTowerDoor25& D)
{
	UPrimitiveComponent* Lf = D.Parts.Num() > 0 ? D.Parts[0].Get() : nullptr;
	if (!Lf) return;
	const bool bSolid = RDTowerDoors27On() && D.Alpha <= 0.001f;
	if (bSolid == D.bSolid27 && D.bResp27) return;
	if (!D.bResp27)
	{
		D.bResp27 = true;
		Lf->SetCollisionObjectType(ECC_WorldDynamic);
		Lf->SetCollisionResponseToAllChannels(ECR_Ignore);
		Lf->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	}
	D.bSolid27 = bSolid;
	Lf->SetCollisionEnabled(bSolid ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

FString ARDDungeonGenerator::TowerDoorUse27(const FVector& From)
{
	if (!RDTowerDoors27On()) return FString();
	int32 Best = -1; float BestD = 190.f;
	for (int32 I = 0; I < TowerDoorList25.Num(); ++I)
	{
		const FTowerDoor25& D = TowerDoorList25[I];
		if (!D.Pivot.IsValid() || FMath::Abs(From.Z - D.Mid.Z - 92.f) >= 200.f) continue;
		const float Dd = FVector::Dist2D(From, D.Mid);
		if (Dd < BestD) { BestD = Dd; Best = I; }
	}
	if (Best < 0) return FString();
	FTowerDoor25& D = TowerDoorList25[Best];
	if (D.bHer27 && D.Alpha > 0.5f) { D.bHer27 = false; D.HerLeft27 = 0.f; UE_LOG(LogRDList27h, Log, TEXT("RDTOWER27 door %d shut by her"), Best); return TEXT("door shut"); }
	D.bHer27 = true; D.HerLeft27 = 0.f; ++D.Opens27;
	UE_LOG(LogRDList27h, Log, TEXT("RDTOWER27 door %d opened by her"), Best);
	return TEXT("door opened");
}

// ================================================================================================ the shove
void ARDDungeonGenerator::EndPass27()
{
	if (ACharacter* Ch = Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
		if (UCapsuleComponent* Hc = Ch->GetCapsuleComponent())
		{
			if (AActor* A = PassActor27.Get()) Hc->IgnoreActorWhenMoving(A, false);
			if (UPrimitiveComponent* C = PassComp27.Get()) Hc->IgnoreComponentWhenMoving(C, false);
		}
	PassActor27.Reset(); PassComp27.Reset(); PassWho27 = 0; PassId27 = 0; PassSince27 = -1.f;
}

void ARDDungeonGenerator::TickShove27(float Dt)
{
	using namespace RDL27h;
	UWorld* W = GetWorld();
	if (!W) return;
	const float Now = W->GetTimeSeconds();
	ACharacter* Her = Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	UCapsuleComponent* Hc = Her ? Her->GetCapsuleComponent() : nullptr;
	ARDCrowd24* Cw = Crowd24.Get();
	auto FindMember = [&](int32 Id) -> FRDCrowdMember24*
	{
		if (!Cw) return nullptr;
		for (FRDCrowdMember24& M : Cw->Members) if (M.Id == Id) return &M;
		return nullptr;
	};
	// ---- the shoves under way, eased along their two legs
	for (int32 K = Shoves27.Num() - 1; K >= 0; --K)
	{
		FShove27& S = Shoves27[K];
		const float T = FMath::Clamp((Now - S.T0) / FMath::Max(S.Secs, 0.05f), 0.f, 1.f);
		const FVector P = Along27h(S.A, S.B, S.C, Smooth27h(T));
		bool bGone = false;
		if (S.Who == 1)
		{
			if (!TowerFolkNow25.IsValidIndex(S.Idx)) bGone = true;
			else
			{
				FTowerFolk25& F = TowerFolkNow25[S.Idx];
				F.At = FVector(P.X, P.Y, F.At.Z);
				Place27h(*this, F);
				if (T >= 1.f)
				{
					F.bShoved27 = false;
					// (back to what it was doing: a walker its walk on from here, the others their own clip)
					if (F.Kind == 3) Play27h(*this, F, F.bWalking);
					else if (USkeletalMeshComponent* Bd = F.Body.Get(); Bd && TowerFolk25.IsValidIndex(F.Def))
						if (UAnimationAsset* A = ClipOf27h(TowerFolk25[F.Def], F.Clip)) { Bd->PlayAnimation(A, true); Bd->SetPlayRate(1.f); }
				}
			}
		}
		else if (S.Who == 2)
		{
			if (AActor* A = S.Actor.Get())
			{
				FVector Np(P.X, P.Y, FMath::Lerp(S.A.Z, S.C.Z, T));
				// (Closed Structures, rd.Far30: up in a far inside and past its walls' line, it stands in the street under it, as it would by its own step)
				if (const ARDTownsfolk* Tp = Cast<ARDTownsfolk>(A))
					if (const ARDSection* Ss = Tp->Section.Get(); Ss && Ss->IsUp30(Np) && Ss->Far30BldAt(Np - FVector(0.0, 0.0, ARDSection::Far30Up), 20.f) < 0)
						Np.Z -= ARDSection::Far30Up;
				A->SetActorLocation(Np, false, nullptr, ETeleportType::TeleportPhysics);
			}
			else bGone = true;
		}
		else if (S.Who == 3)
		{
			if (FRDCrowdMember24* M = FindMember(S.Id)) M->Pos = FVector(P.X, P.Y, FMath::Lerp(S.A.Z, S.C.Z, T));
			else bGone = true;
		}
		if (bGone || T >= 1.f) Shoves27.RemoveAt(K);
	}
	// ---- passing through: let go once she is clear of it (1.5 s at the least, 6 s at the most)
	if (PassSince27 >= 0.f)
	{
		FVector At = FVector::ZeroVector; bool bHave = false;
		if (AActor* A = PassActor27.Get()) { At = A->GetActorLocation(); bHave = true; }
		else if (UPrimitiveComponent* C = PassComp27.Get()) { At = C->GetComponentLocation(); bHave = true; }
		const float Clear = (Hc ? Hc->GetScaledCapsuleRadius() : 34.f) + 34.f + 10.f;
		if (!bHave || Now - PassSince27 > 6.f || (Now - PassSince27 > 1.5f && Her && FVector::Dist2D(Her->GetActorLocation(), At) > Clear)) EndPass27();
	}
	if (!RDShove27On() || !Her || !Hc || !Her->GetCharacterMovement()) { ContactWho27 = 0; ContactT27 = 0.f; return; }
	// ---- who she walks into: within reach of her capsule and ahead of the way she pushes
	FVector Push = Her->GetCharacterMovement()->GetCurrentAcceleration(); Push.Z = 0.f;
	if (Push.SizeSquared() < 1.f) { ContactWho27 = 0; ContactT27 = 0.f; return; }
	Push.Normalize();
	const FVector P = Her->GetActorLocation();
	const float HerR = Hc->GetScaledCapsuleRadius(), HerFeet = P.Z - Hc->GetScaledCapsuleHalfHeight();
	uint8 BestWho = 0; int32 BestId = 0; float BestD = 1e9f; FVector BestFeet = FVector::ZeroVector; float BestR = 34.f;
	auto Consider = [&](uint8 Who, int32 Id, const FVector& Feet, float R)
	{
		if (FMath::Abs(Feet.Z - HerFeet) > 90.f) return;
		const FVector Rel(Feet.X - P.X, Feet.Y - P.Y, 0.f);
		const float D = Rel.Size();
		if (D < 1.f || D > HerR + R + 14.f || D >= BestD) return;
		if (FVector::DotProduct(Rel / D, Push) < 0.55f) return;
		if (PassSince27 >= 0.f && PassWho27 == Who && PassId27 == Id) return;          // (passing through it already)
		for (const FShove27& S : Shoves27) if (S.Who == Who && (Who == 3 ? S.Id == Id : S.Idx == Id)) return;
		BestWho = Who; BestId = Id; BestD = D; BestFeet = Feet; BestR = R;
	};
	if (bTower24)
		for (int32 I = 0; I < TowerFolkNow25.Num(); ++I) if (TowerFolkNow25[I].Body.IsValid()) Consider(1, I, TowerFolkNow25[I].At, CapR27h);
	for (int32 I = 0; I < TownPeople.Num(); ++I)
	{
		ARDTownsfolk* T = TownPeople[I].Get();
		// (one hidden by a rule of distance or of a building's inside still blocks her while its collision is on: it is shoved all the same)
		if (!T || (T->IsHidden() && !T->GetActorEnableCollision()) || T->bInBed || T->bSleeping || T->IsFighting() || T->bWildDead14) continue;
		const FVector L = T->GetActorLocation();
		if (FMath::Abs(L.X - P.X) > 300.f || FMath::Abs(L.Y - P.Y) > 300.f) continue;
		Consider(2, I, L - FVector(0.f, 0.f, T->HalfHeight), 34.f);
	}
	if (Cw)
		for (const FRDCrowdMember24& M : Cw->Members)
		{
			if (M.Kind == 6 || M.Fade < 0.99f || M.FadeDir != 0 || !M.Body) continue;
			if (FMath::Abs(M.Pos.X - P.X) > 300.f || FMath::Abs(M.Pos.Y - P.Y) > 300.f) continue;
			Consider(3, M.Id, M.Pos, 30.f);
		}
	if (BestWho == 0) { ContactWho27 = 0; ContactT27 = 0.f; return; }
	if (BestWho == ContactWho27 && BestId == ContactId27) ContactT27 += Dt;
	else { ContactWho27 = BestWho; ContactId27 = BestId; ContactT27 = Dt; }
	const uint64 Key = Key27h(BestWho, BestId);
	if (const float* Cool = ShoveCool27.Find(Key); Cool && Now < *Cool) return;
	if (ContactT27 < FMath::Max(CVarRDShoveDelay27.GetValueOnGameThread(), 0.f)) return;
	ContactWho27 = 0; ContactT27 = 0.f;
	ShoveCool27.Add(Key, Now + 1.5f);
	for (auto It = ShoveCool27.CreateIterator(); It; ++It) if (It.Value() < Now - 5.f) It.RemoveCurrent();
	// ---- the person and what it may not walk through
	ARDTownsfolk* Tf = BestWho == 2 && TownPeople.IsValidIndex(BestId) ? TownPeople[BestId].Get() : nullptr;
	FTowerFolk25* Fk = BestWho == 1 && TowerFolkNow25.IsValidIndex(BestId) ? &TowerFolkNow25[BestId] : nullptr;
	FRDCrowdMember24* Mb = BestWho == 3 ? FindMember(BestId) : nullptr;
	UPrimitiveComponent* OwnCap = Fk ? Fk->Cap27.Get() : Mb && Cw && Cw->Capsules.IsValidIndex(Mb->Capsule) ? Cw->Capsules[Mb->Capsule].Get() : Tf ? Cast<UPrimitiveComponent>(Tf->GetRootComponent()) : nullptr;
	ARDSection* Sec = Tf ? Tf->Section.Get() : Mb && Cw ? Cw->Section.Get() : nullptr;
	const bool bSeated = Fk && Fk->Kind == 1;
	// (Closed Structures with rd.Far30: a building's inside is laid 20 km up over nothing; a spot up there outside its walls (out through its
	// doorway) is the town's street under it, where the person stands once outside the walls (ARDTownsfolk's own rule))
	const bool bFar = Sec && Sec->BldFar30 && Sec->IsUp30(BestFeet);
	const FVector FarV(0.0, 0.0, ARDSection::Far30Up);
	auto Outside = [&](const FVector& Q) -> bool { return bFar && Sec->Far30BldAt(Q - FarV, 20.f) < 0; };
	auto Low = [&](const FVector& Q) -> FVector { return Outside(Q) ? Q - FarV : Q; };
	FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDShove27), false);
	Qp.AddIgnoredActor(Her);
	if (Tf) Qp.AddIgnoredActor(Tf);
	if (OwnCap) Qp.AddIgnoredComponent(OwnCap);
	const FCollisionShape Sh = FCollisionShape::MakeCapsule(BestR - 6.f, SweepHH27h);
	const FVector Up(0.f, 0.f, SweepUp27h);
	// (why the spots were refused, for the tests: no ground, a crowd member, a tower person, the tower's cell, the town's tile, a leg swept into
	// something (the first thing met named))
	int32 WhyN[6] = { 0, 0, 0, 0, 0, 0 };
	FString FirstHit;
	auto Leg = [&](const FVector& A, const FVector& B) -> bool
	{
		if (FVector::DistSquared2D(A, B) < 1.f) return true;
		FHitResult H;
		if (!W->SweepSingleByChannel(H, A + Up, B + Up, FQuat::Identity, ECC_Pawn, Sh, Qp)) return true;
		if (FirstHit.IsEmpty())
		{
			const UPrimitiveComponent* Hc2 = H.GetComponent();
			FirstHit = FString::Printf(TEXT("%s.%s"), H.GetActor() ? *H.GetActor()->GetName() : TEXT("-"), Hc2 ? *Hc2->GetName() : TEXT("-"));
			if (Hc2 && Hc2->ComponentHasTag(TEXT("TowerFolk27")))
				for (int32 I = 0; I < TowerFolkNow25.Num(); ++I) if (TowerFolkNow25[I].Cap27.Get() == Hc2) { FirstHit += FString::Printf(TEXT("#%d"), I); break; }
		}
		return false;
	};
	// (a leg that crosses a far inside's walls: swept up there to where it crosses, and in the town from there)
	auto LegAny = [&](const FVector& A, const FVector& B) -> bool
	{
		const bool bOa = Outside(A), bOb = Outside(B);
		if (bOa == bOb) return Leg(Low(A), Low(B));
		float Tc = 1.f;
		for (int32 K = 1; K <= 20; ++K) { Tc = K / 20.f; if (Outside(FMath::Lerp(A, B, Tc)) != bOa) break; }
		const FVector X = FMath::Lerp(A, B, Tc);
		return bOa ? (Leg(A - FarV, X - FarV) && Leg(X, B)) : (Leg(A, X) && Leg(X - FarV, B - FarV));
	};
	auto Ground = [&](const FVector& Q, float& OutZ) -> bool
	{
		FHitResult H;
		if (!W->LineTraceSingleByChannel(H, Q + FVector(0.f, 0.f, 90.f), Q - FVector(0.f, 0.f, 120.f), ECC_Visibility, Qp)) return false;
		if (FMath::Abs(H.ImpactPoint.Z - Q.Z) > 50.f) return false;
		OutZ = H.ImpactPoint.Z; return true;
	};
	auto SpotOk = [&](const FVector& Q) -> bool
	{
		// (no one else standing there; on the town's walked tiles, or on a cell of the tower's floor (the corridor's or a room's: the sweeps keep
		// her walls between; e27b: a walker kept to the open floor's cells found none beside a corridor 1.5 m wide, and she passed through it))
		if (Cw) for (const FRDCrowdMember24& M : Cw->Members) if (M.Id != BestId && M.Fade > 0.f && FVector::DistSquared2D(M.Pos, Q) < 55.f * 55.f) { ++WhyN[1]; return false; }
		if (bTower24)
		{
			for (int32 I = 0; I < TowerFolkNow25.Num(); ++I) if (I != BestId && FVector::DistSquared2D(TowerFolkNow25[I].At, Q) < 62.f * 62.f) { ++WhyN[2]; return false; }
			if (Fk && TowerPlan24.IsValidIndex(Fk->Floor))
			{
				const FIntPoint Cc = CellOf27h(*this, Q);
				const TArray<int32>& Gp = TowerPlan24[Fk->Floor];
				const int32 V = Gp.IsValidIndex(Cc.Y * TowerCells24 + Cc.X) ? Gp[Cc.Y * TowerCells24 + Cc.X] : 0;
				if (V != -1 && V <= 0) { ++WhyN[3]; return false; }
			}
		}
		if (Sec && !Sec->IsWalkableAt27(Q)) { ++WhyN[4]; return false; }
		return true;
	};
	// ---- the nearest free spot off her way: sideways (its own side first), ahead of her and sideways (out of a doorway)
	FVector A = BestFeet, Bm = BestFeet, C = BestFeet; bool bFound = false; int32 Tried = 0;
	if (!bSeated)
	{
		const FVector Rt(-Push.Y, Push.X, 0.f);
		const float Lat = FVector::DotProduct(BestFeet - P, Rt);
		const float Pref = FMath::Abs(Lat) > 5.f ? FMath::Sign(Lat) : ((BestId & 1) ? 1.f : -1.f);
		const float L0 = HerR + BestR + 14.f;
		struct FCand { float F, Dl, Sd, Score; };
		TArray<FCand> Cands;
		for (const float Fw : { 0.f, 50.f, 100.f, 160.f, 230.f })
			for (const float Dl : { L0, L0 + 45.f, L0 + 100.f })
				for (const float Sd : { Pref, -Pref })
					Cands.Add({ Fw, Dl, Sd, FMath::Sqrt(Fw * Fw + Dl * Dl) + (Sd != Pref ? 25.f : 0.f) });
		Cands.Sort([](const FCand& X, const FCand& Y) { return X.Score < Y.Score; });
		for (const FCand& Cd : Cands)
		{
			++Tried;
			const FVector Q = BestFeet + Push * Cd.F + Rt * (Cd.Sd * Cd.Dl);
			const FVector Ql = Low(Q);
			float Gz = Ql.Z;
			if (!Ground(Ql, Gz)) { ++WhyN[0]; continue; }
			if (!SpotOk(Ql)) continue;
			// (out through a far inside's doorway: eased at the inside's height, put down in the street as it crosses the walls' line (the shove's tick))
			const FVector Qg(Q.X, Q.Y, Gz + (Outside(Q) ? FarV.Z : 0.0));
			// (sideways first, then on; or on first, then sideways: a doorway's walls let only the second)
			const FVector S1 = BestFeet + Rt * (Cd.Sd * Cd.Dl), S2 = BestFeet + Push * Cd.F;
			if (LegAny(BestFeet, S1) && LegAny(S1, Q)) { Bm = FVector(S1.X, S1.Y, BestFeet.Z); C = Qg; bFound = true; break; }
			if (Cd.F > 0.f && LegAny(BestFeet, S2) && LegAny(S2, Q)) { Bm = FVector(S2.X, S2.Y, BestFeet.Z); C = Qg; bFound = true; break; }
			++WhyN[5];
		}
	}
	const FVector Pp = P;
	ShoveLog27.Add(FString::Printf(TEXT("why27|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%s"), (int32)BestWho, BestId, bFound ? 1 : 0, Tried, WhyN[0], WhyN[1], WhyN[2], WhyN[3], WhyN[4], WhyN[5],
		bSeated ? 1 : 0, FirstHit.IsEmpty() ? TEXT("-") : *FirstHit));
	if (!bFound)
	{
		// ---- no free spot: she passes through it a while
		EndPass27();
		if (Tf) { Hc->IgnoreActorWhenMoving(Tf, true); PassActor27 = Tf; }
		else if (OwnCap) { Hc->IgnoreComponentWhenMoving(OwnCap, true); PassComp27 = OwnCap; }
		PassWho27 = BestWho; PassId27 = BestId; PassSince27 = Now;
		++PassesN27; ++RefusedN27;
		UE_LOG(LogRDList27h, Log, TEXT("RDSHOVE27 pass through %d/%d (%d spots tried%s)"), BestWho, BestId, Tried, bSeated ? TEXT(", seated") : TEXT(""));
		ShoveLog27.Add(FString::Printf(TEXT("pass27|%d|%d|%.2f|1"), BestWho, BestId, Now));
		if (ShoveLog27.Num() > 16) ShoveLog27.RemoveAt(0);
		return;
	}
	// ---- the shove: eased over its length at a quick step, a stagger or a step
	const float Len = FVector::Dist2D(A, Bm) + FVector::Dist2D(Bm, C);
	const float Secs = FMath::Clamp(Len / 240.f, 0.35f, 1.1f);
	FShove27 S; S.Who = BestWho; S.Idx = BestWho == 3 ? -1 : BestId; S.Id = BestId; S.A = A; S.B = Bm; S.C = C; S.T0 = Now; S.Secs = Secs;
	const FVector Away = (C - A).GetSafeNormal2D();
	if (Tf)
	{
		const float Hh = Tf->HalfHeight;
		S.A.Z += Hh; S.B.Z += Hh; S.C.Z += Hh; S.Actor = Tf;
		ARDTownsfolk::FRDReact24& Rx = Tf->React24;
		Rx.BumpLen = Secs; Rx.BumpUntil = Now + Secs; Rx.BumpCool = Now + 1.5f; Rx.BumpAway = Away * 0.01f; Rx.bActive = true; Rx.bBumping = false;
		Rx.StepUntil = 0.f; Rx.bStepping = false;
		++Rx.Bumps;
	}
	else if (Fk)
	{
		Fk->bShoved27 = true; Fk->Held27 = 0.f;
		if (USkeletalMeshComponent* Bd = Fk->Body.Get(); Bd && TowerFolk25.IsValidIndex(Fk->Def) && TowerFolk25[Fk->Def].Walk)
		{
			Bd->PlayAnimation(TowerFolk25[Fk->Def].Walk, true);
			Bd->SetPlayRate(FMath::Clamp(Len / Secs / FMath::Max(Fk->ClipSpeed, 1.f), 0.6f, 1.8f));
		}
	}
	else if (Mb && Cw) Cw->Shoved27(*Mb, Now, Secs, Away);
	Shoves27.Add(S);
	++ShovesN27;
	UE_LOG(LogRDList27h, Log, TEXT("RDSHOVE27 shove %d/%d %.0f cm in %.2f s (%d spots tried)"), BestWho, BestId, Len, Secs, Tried);
	ShoveLog27.Add(FString::Printf(TEXT("last27|%d|%d|%d|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.2f|%.0f|%.0f|%.3f|%.3f|%.2f|%d"), ShovesN27, BestWho, BestId, A.X, A.Y, A.Z, C.X, C.Y, C.Z, Secs, Pp.X, Pp.Y, Push.X, Push.Y, Now, Tried));
	if (ShoveLog27.Num() > 16) ShoveLog27.RemoveAt(0);
}

// ================================================================================================ for the tests
TArray<FString> ARDDungeonGenerator::GetShove27() const
{
	TArray<FString> Out;
	const UWorld* W = GetWorld();
	const float Now = W ? W->GetTimeSeconds() : 0.f;
	Out.Add(FString::Printf(TEXT("shove27|%d|%.2f|%d|%d|%.2f|%d|%d|%d|%d"), RDShove27On() ? 1 : 0, CVarRDShoveDelay27.GetValueOnGameThread(), (int32)ContactWho27, ContactId27, ContactT27, ShovesN27, PassesN27,
		Shoves27.Num(), RefusedN27));
	Out.Append(ShoveLog27);
	if (PassSince27 >= 0.f) Out.Add(FString::Printf(TEXT("pass27|%d|%d|%.2f|1"), (int32)PassWho27, PassId27, Now - PassSince27));
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetTower27() const
{
	TArray<FString> Out;
	for (int32 I = 0; I < TowerDoorList25.Num(); ++I)
	{
		const FTowerDoor25& D = TowerDoorList25[I];
		const UPrimitiveComponent* Lf = D.Parts.Num() > 0 ? D.Parts[0].Get() : nullptr;
		Out.Add(FString::Printf(TEXT("door27|%d|%d|%d|%d|%d|%.2f|%d"), I, D.bHer27 ? 1 : 0, D.bSolid27 ? 1 : 0, D.Walkers27, D.Opens27, D.Alpha,
			Lf && Lf->GetCollisionEnabled() != ECollisionEnabled::NoCollision ? 1 : 0));
	}
	for (int32 I = 0; I < TowerFolkNow25.Num(); ++I)
	{
		const FTowerFolk25& F = TowerFolkNow25[I];
		const UPrimitiveComponent* Cp = F.Cap27.Get();
		const FVector Cl = Cp ? Cp->GetComponentLocation() : FVector::ZeroVector;
		Out.Add(FString::Printf(TEXT("folk27|%d|%d|%d|%d|%d|%d|%d|%.0f|%.0f|%.0f|%d|%.2f|%d"), I, (int32)F.Kind, F.DoorGo27, F.bInRoom27 ? 1 : 0, F.bDoorOut27 ? 1 : 0, F.Visits27,
			Cp && Cp->GetCollisionEnabled() != ECollisionEnabled::NoCollision ? 1 : 0, Cl.X, Cl.Y, Cl.Z, F.bShoved27 ? 1 : 0, F.Held27, F.bWalking ? 1 : 0));
	}
	return Out;
}

bool ARDDungeonGenerator::HoldTowerFolk27(int32 I, FVector At, float Yaw)
{
	using namespace RDL27h;
	if (!TowerFolkNow25.IsValidIndex(I)) return false;
	FTowerFolk25& F = TowerFolkNow25[I];
	F.At = FVector(At.X, At.Y, F.Floor * TowerStoreyH24); F.Yaw = Yaw;
	F.bWalking = false; F.Path.Reset(); F.PathI = 0; F.Pause = 1e5f; F.Held27 = 0.f; F.bShoved27 = false;
	F.DoorGo27 = -1; F.DoorMid27 = -1; F.bInRoom27 = false; F.bDoorOut27 = false;
	Shoves27.RemoveAll([I](const FShove27& S) { return S.Who == 1 && S.Idx == I; });
	if (F.Kind == 3) Play27h(*this, F, false);
	Place27h(*this, F);
	return true;
}

int32 ARDDungeonGenerator::SendTowerFolkThroughDoor27(int32 Door, bool bNear)
{
	using namespace RDL27h;
	auto Fail = [&](const FString& Why) -> int32
	{
		SendWhy27 = TEXT("none|") + Why;
		UE_LOG(LogRDList27h, Log, TEXT("RDTOWER27 no walker sent through door %d: %s"), Door, *Why);
		return -1;
	};
	if (!TowerDoorList25.IsValidIndex(Door)) return Fail(FString::Printf(TEXT("no door %d of %d"), Door, TowerDoorList25.Num()));
	const FTowerDoor25& D = TowerDoorList25[Door];
	if (!TowerPlan24.IsValidIndex(D.Floor)) return Fail(FString::Printf(TEXT("door's floor %d has no plan"), D.Floor));
	if (!D.Pivot.IsValid()) return Fail(TEXT("door not laid"));
	const int32 N = TowerCells24;
	const TArray<int32>& Gp = TowerPlan24[D.Floor];
	const float Z = D.Floor * TowerStoreyH24;
	FIntPoint Ou, In; DoorCells27h(*this, D, Ou, In);
	if (!Walkable27h(Gp, TowerRooms24, N, Ou.X, Ou.Y))
		return Fail(FString::Printf(TEXT("its outer cell %d,%d is not the open floor (plan %d)"), Ou.X, Ou.Y, Gp.IsValidIndex(Ou.Y * N + Ou.X) ? Gp[Ou.Y * N + Ou.X] : -99));
	// (the walkers of its floor, nearest first; one in a room, held or shoved too when it is put before the door)
	TArray<TPair<float, int32>> Cands;
	int32 NFloor = 0, NWalk = 0, NRoom = 0;
	for (int32 I = 0; I < TowerFolkNow25.Num(); ++I)
	{
		const FTowerFolk25& F = TowerFolkNow25[I];
		if (F.Floor != D.Floor) continue;
		++NFloor;
		if (F.Kind != 3 || !F.Body.IsValid()) continue;
		++NWalk;
		if (F.bInRoom27) { ++NRoom; if (!bNear) continue; }
		Cands.Add(TPair<float, int32>(FVector::DistSquared2D(F.At, D.Mid), I));
	}
	if (Cands.Num() == 0)
		return Fail(FString::Printf(TEXT("no walker free on floor %d (%d people here of %d laid on floor %d, %d walkers, %d in a room)"), D.Floor, NFloor, TowerFolkNow25.Num(),
			TowerFolkFloor25, NWalk, NRoom));
	Cands.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
	// (where a walker is put: two cells out from its outer cell, away from the room, or else an open cell two steps from it, or the outer cell)
	FIntPoint St(-1, -1);
	if (bNear)
	{
		const FIntPoint Dd(FMath::RoundToInt(-D.In.X), FMath::RoundToInt(-D.In.Y));
		St = Ou + Dd * 2;
		const TArray<int32> PrevO = Reach27h(Gp, TowerRooms24, N, Ou);
		if (!Walkable27h(Gp, TowerRooms24, N, St.X, St.Y) || !PrevO.IsValidIndex(St.Y * N + St.X) || PrevO[St.Y * N + St.X] == -2)
		{
			St = Ou;
			for (int32 I = 0; I < N * N; ++I)
			{
				const FIntPoint Cc(I % N, I / N);
				if (PrevO[I] != -2 && FMath::Abs(Cc.X - Ou.X) + FMath::Abs(Cc.Y - Ou.Y) == 2) { St = Cc; break; }
			}
		}
	}
	int32 Tried = 0;
	for (const TPair<float, int32>& Cd : Cands)
	{
		++Tried;
		const int32 Best = Cd.Value;
		FTowerFolk25& F = TowerFolkNow25[Best];
		const FVector At0 = F.At;
		if (bNear) F.At = TowerCell24(St.X, St.Y, Z);
		int32 MidI = -1;
		TArray<FVector> Path = DoorWay27h(*this, D.Floor, CellOf27h(*this, F.At), Door, MidI);
		if (Path.Num() == 0 && bNear)
		{
			// (no way found over the open floor from where it stands: straight to the outer cell, the door's middle and in)
			Path.Add(TowerCell24(Ou.X, Ou.Y, Z));
			MidI = Path.Add(FVector(D.Mid.X, D.Mid.Y, Z));
			Path.Add(FVector(D.Mid.X, D.Mid.Y, Z) + D.In * 130.f);
		}
		if (Path.Num() == 0) { F.At = At0; continue; }
		Shoves27.RemoveAll([Best](const FShove27& S) { return S.Who == 1 && S.Idx == Best; });
		F.bShoved27 = false; F.bInRoom27 = false; F.bDoorOut27 = false;
		F.Path = MoveTemp(Path); F.PathI = 0; F.DoorMid27 = MidI; F.DoorGo27 = Door; F.bWalking = true; F.Held27 = 0.f; F.Pause = 0.f;
		Place27h(*this, F);
		Play27h(*this, F, true);
		SendWhy27 = FString::Printf(TEXT("ok|%d|%d|%d|%d|%d|%d"), Best, F.Path.Num(), Tried, St.X, St.Y, NWalk);
		UE_LOG(LogRDList27h, Log, TEXT("RDTOWER27 walker %d sent through door %d (%d points, %d tried)"), Best, Door, F.Path.Num(), Tried);
		return Best;
	}
	return Fail(FString::Printf(TEXT("no way to it from any of %d walkers (outer cell %d,%d)"), Tried, Ou.X, Ou.Y));
}

FString ARDDungeonGenerator::PlaceFolkInDoor27(FVector Near, bool bFar)
{
	UWorld* W = GetWorld();
	ARDSection* S = nullptr; int32 Bi = -1; float BestD = 1e18f;
	// (the nearest lived-in building's door, of any town section standing)
	TArray<AActor*> Secs;
	UGameplayStatics::GetAllActorsOfClass(this, ARDSection::StaticClass(), Secs);
	for (AActor* A : Secs)
	{
		ARDSection* Sc = Cast<ARDSection>(A);
		if (!Sc) continue;
		for (int32 I = 0; I < Sc->TownBlds.Num(); ++I)
		{
			const ARDSection::FTownBld& B = Sc->TownBlds[I];
			if (B.State != 0 || B.bBoarded || B.Door < 0) continue;
			if (bFar && !Sc->Empties30(I)) continue;
			const float Dd = FVector::DistSquared2D(Sc->LocalToWorld(B.DoorTile), Near);
			if (Dd < BestD) { BestD = Dd; S = Sc; Bi = I; }
		}
	}
	if (!S || Bi < 0) return TEXT("none|no building");
	const ARDSection::FTownBld& B = S->TownBlds[Bi];
	static const FIntPoint Sides[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };
	const FIntPoint OutT = B.DoorTile + Sides[FMath::Clamp(B.DoorSide, 0, 3)];
	const FVector Ri = S->LocalToWorld(B.DoorTile), Ow = S->LocalToWorld(OutT);
	FVector Mid = (Ri + Ow) * 0.5f;
	const FVector InDir = (Ri - Ow).GetSafeNormal2D();
	// (Closed Structures, rd.Far30: the far inside's way out, 60 cm in from the door's line (within its walls, so it stands up there), 20 km up)
	if (bFar) Mid += InDir * 60.f + FVector(0.f, 0.f, ARDSection::Far30Up);
	// (the doorway's floor by a trace down)
	if (W)
	{
		FHitResult H; FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDDoorFolk27), false);
		if (APawn* Pw = UGameplayStatics::GetPlayerPawn(this, 0)) Qp.AddIgnoredActor(Pw);
		if (W->LineTraceSingleByChannel(H, FVector(Mid.X, Mid.Y, Mid.Z + 400.f), FVector(Mid.X, Mid.Y, Mid.Z - 600.f), ECC_Visibility, Qp)) Mid.Z = H.ImpactPoint.Z;
	}
	if (!S->IsDoorOpenIndex(B.Door)) S->ToggleDoor(B.Door, Ow);
	// (a plain townsperson nearest it, awake, not a keeper, a guard or a militiaman)
	ARDTownsfolk* Pick = nullptr; int32 PickI = -1; float PickD = 1e18f;
	for (int32 I = 0; I < TownPeople.Num(); ++I)
	{
		ARDTownsfolk* T = TownPeople[I].Get();
		// (up in a far inside the town's people are hidden from her by its isolation: any of them is taken)
		if (!T || (T->IsHidden() && !bFar) || (bFar && T->Section.Get() != S) || T->bInBed || T->bSleeping || T->IsFighting() || T->bWildDead14 || T->bMilitia22 || T->Stall17 >= 0 || T->bWork24) continue;
		const ERDTownRole Ro = T->TownRole;
		if (Ro == ERDTownRole::Guard || Ro == ERDTownRole::Militia || Ro == ERDTownRole::Soldier || Ro == ERDTownRole::Child) continue;
		const float Dd = FVector::DistSquared2D(T->GetActorLocation(), Mid) + (Ro == ERDTownRole::Townsfolk ? 0.f : 1e12f);
		if (Dd < PickD) { PickD = Dd; Pick = T; PickI = I; }
	}
	if (!Pick) return TEXT("none|no townsperson");
	if (Pick->Act == 3) Pick->EndWork();
	Pick->Act = 0; Pick->Path.Reset(); Pick->Jobs.Reset(); Pick->Wander = 0.f; Pick->Post = Mid + FVector(0.f, 0.f, Pick->HalfHeight);
	Pick->NextTrip = (W ? W->GetTimeSeconds() : 0.f) + 600.f;
	Pick->React24.StepUntil = 0.f; Pick->React24.BumpUntil = 0.f;
	Shoves27.RemoveAll([PickI](const FShove27& Sv) { return Sv.Who == 2 && Sv.Idx == PickI; });
	Pick->SetActorLocation(Mid + FVector(0.f, 0.f, Pick->HalfHeight), false, nullptr, ETeleportType::TeleportPhysics);
	Pick->SetActorRotation(FRotator(0.f, (-InDir).Rotation().Yaw, 0.f));
	Pick->SetClip(false);
	UE_LOG(LogRDList27h, Log, TEXT("RDSHOVE27 townsperson %d placed in building %d's doorway"), PickI, Bi);
	if (bFar) Pick->SetActorHiddenInGame(false);
	return FString::Printf(TEXT("ok|%d|%.0f|%.0f|%.0f|%.3f|%.3f|%d|%d"), PickI, Mid.X, Mid.Y, Mid.Z, InDir.X, InDir.Y, Bi, B.Door);
}
