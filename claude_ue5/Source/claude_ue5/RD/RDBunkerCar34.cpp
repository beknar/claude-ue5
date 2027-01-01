// The user's list of 2026-12-28 (docs/improvements34.txt; the plan docs/improvements34_plan.md), PR 14: vehicles in the bunkers.
//   - THE HALL. One set of a bunker's second tier has a vehicle hall: a room kind of its own (ERDRoomKind::VehicleHall), 30 by 30 m, the largest the plan's blocks
//     hold, in a block chosen by the bunker's key (never on the set's border), its ceiling three metres higher, a doorway on every side. Its floor is flat and
//     bare: four pillars and four low walls round its middle, a low wall across each corner (a refuge she walks into and no vehicle does), a rolling gate, four
//     lamps, a chest behind one of the corner walls. No other monster, trap, pad, anvil or prop is laid in it. The rooms round it are what they were: the plan's
//     draws are all made.
//   - ITS VEHICLE: one, by the tier of the game (988 vehicles, SourceArt/list34/bunker_cars34.json): list 32's buggy and war rig, and a gun truck, an armoured car
//     and a tank from the packs, laid of their parts or as their own model over a rig of list 32's that is not drawn (its balls take her blows).
//   - HOW IT DRIVES. Its place is its footprint, a box in plan. No pose that stands in a wall, a pillar or a corner's refuge is ever taken (Over34), so it cannot
//     leave the hall or go through a pillar, whatever it wants. Three or four times a second it rolls ten ways ahead, each with six more after it, and takes the
//     best: a rammer a straight line at her, a gunner its distance with her in sight. A charge is told: it stands and revs first; it may miss, and one that
//     ends in a wall leaves it standing for a moment. Its gun holds on her before it fires.
//   - HER WAY OUT: the middle, the corners and the doors are closed to it; one that has her against a wall goes back off her (Ram).
//   - WEAK PLACES: a wheel lost (slower, drawn to that side), the engine (it stalls at each quarter of its hit points taken there), the driver (a moment's daze).
//   - Killed, it burns and stays a wreck, for good (the bunker's counter "hallcar").
//   rd.BunkerCars34 0: no hall is planned (read as a set is made); one built already keeps its hall and gets no vehicle.
#include "RD/RDBunkerCar34.h"
#include "RD/RDArmour35.h"
#include "RD/RDCombat.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDGameInstance.h"
#include "RD/RDHorseAnim.h"
#include "RD/RDMistward.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "Particles/ParticleSystemComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDBunkerCar34, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDBunkerCars34(TEXT("rd.BunkerCars34"), 1, TEXT("A bunker's second tier has a hall with a vehicle that fights her (1), or none (0; read as a set of rooms is made)"));

	constexpr float RDB34WallIn = 35.f, RDB34Gap = 15.f, RDB34Low = 110.f, RDB34CarStep = 0.12f;

	FVector2D RDB34Dir(float Yaw) { const float A = FMath::DegreesToRadians(Yaw); return FVector2D(FMath::Cos(A), FMath::Sin(A)); }

	/** how deep two boxes in plan stand in each other (0: apart): the least way out over their four sides' directions */
	float RDB34Deep(const FVector2D& Ca, const FVector2D& Ha, float Ya, const FVector2D& Cb, const FVector2D& Hb, float Yb)
	{
		const FVector2D Ax = RDB34Dir(Ya), Ay(-Ax.Y, Ax.X), Bx = RDB34Dir(Yb), By(-Bx.Y, Bx.X), D = Cb - Ca; float Least = MAX_flt;
		for (const FVector2D& N : { Ax, Ay, Bx, By })
		{
			const double Ra = FMath::Abs(FVector2D::DotProduct(Ax, N)) * Ha.X + FMath::Abs(FVector2D::DotProduct(Ay, N)) * Ha.Y;
			const double Rb = FMath::Abs(FVector2D::DotProduct(Bx, N)) * Hb.X + FMath::Abs(FVector2D::DotProduct(By, N)) * Hb.Y;
			const float In = (float)(Ra + Rb - FMath::Abs(FVector2D::DotProduct(D, N)));
			if (In <= 0.f) return 0.f;
			Least = FMath::Min(Least, In);
		}
		return Least;
	}

	/** a way from A to B meets a block */
	bool RDB34Meets(const FVector2D& A, const FVector2D& B, const ARDSection::FBlock34& K, float Grow)
	{
		const FVector2D X = RDB34Dir(K.Yaw), Y(-X.Y, X.X), P(FVector2D::DotProduct(A - K.C, X), FVector2D::DotProduct(A - K.C, Y)), D(FVector2D::DotProduct(B - A, X), FVector2D::DotProduct(B - A, Y));
		double T0 = 0.0, T1 = 1.0;
		for (int32 I = 0; I < 2; ++I)
		{
			const double H = (I ? K.H.Y : K.H.X) + Grow, Pi = I ? P.Y : P.X, Di = I ? D.Y : D.X;
			if (FMath::Abs(Di) < 1e-6) { if (FMath::Abs(Pi) > H) return false; continue; }
			double Ta = (-H - Pi) / Di, Tb = (H - Pi) / Di; if (Ta > Tb) Swap(Ta, Tb);
			T0 = FMath::Max(T0, Ta); T1 = FMath::Min(T1, Tb); if (T0 > T1) return false;
		}
		return true;
	}

	uint32 RDB34KeyHash(const FString& Key, uint32 Salt) { const uint32 H = HashCombine(FCrc::StrCrc32(*Key), Salt); return H ^ (H >> 15); }
}

bool ARDDungeonGenerator::BunkerCars34On() { return CVarRDBunkerCars34.GetValueOnAnyThread() != 0; }

// ================================================================================================ the hall: where, its shape, its things
FIntPoint ARDDungeonGenerator::HallSection34() const
{
	if (!bBunker34 || !BunkerCars34On() || BunkerCars34.Num() == 0 || MaxTier < 2) return FIntPoint(MIN_int32, MIN_int32);
	// (one of the four sets beside the first: all of the second tier)
	static const FIntPoint Sides[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };
	return Sides[RDB34KeyHash(DungeonKey, 0x4A11u) % 4u];
}

int32 ARDDungeonGenerator::HallCarOf34(int32 GameTier) const
{
	float Sum = 0.f; TArray<int32> Of;
	for (int32 I = 0; I < BunkerCars34.Num(); ++I)
	{
		const FRDBunkerCarDef34& C = BunkerCars34[I];
		if (GameTier < C.TierMin || GameTier > C.TierMax || C.Weight <= 0.f || !Monsters.ContainsByPredicate([&](const FRDMonsterDef& D) { return D.Name == C.Car.Def; })) continue;
		Of.Add(I); Sum += C.Weight;
	}
	if (Of.Num() == 0) return -1;
	float U = (RDB34KeyHash(DungeonKey, 0x7B03u) % 10000u) / 10000.f * Sum;
	for (const int32 I : Of) { U -= BunkerCars34[I].Weight; if (U <= 0.f) return I; }
	return Of.Last();
}

UClass* ARDDungeonGenerator::MonsterClass34(const FRDMonsterDef& Def) const
{
	return BunkerCars34.ContainsByPredicate([&](const FRDBunkerCarDef34& C) { return C.Car.Def == Def.Name; }) ? ARDBunkerCar34::StaticClass() : ARDMonster::StaticClass();
}

int32 ARDSection::HallBlock34() const
{
	if (!Generator || !Generator->bBunker34 || Generator->bCave16 || Generator->HallSection34() != Coord) return -1;
	const int32 NB = Generator->SectionTiles / FMath::Max(Generator->BlockTiles, 1), In_ = NB - 2; if (In_ < 1) return -1;
	const uint32 H = RDB34KeyHash(Generator->DungeonKey, 0x11C5u);
	return (1 + (int32)((H / 16u) % (uint32)In_)) * NB + 1 + (int32)(H % (uint32)In_);
}

void ARDSection::RaiseHall34(FRoom& Rm)
{
	Rm.Ceil = 1; Rm.CeilRise = 300.f;
	for (int32 X = Rm.Min.X; X < Rm.Max.X; ++X) for (int32 Y = Rm.Min.Y; Y < Rm.Max.Y; ++Y) if (In(FIntPoint(X, Y))) CeilH[Idx(FIntPoint(X, Y))] = Generator->RoomHeight + Rm.CeilRise;
}

void ARDSection::PlanHall34(int32 RI)
{
	Hall34 = FHall34(); Hall34.Room = RI; Hall34.Floor = RoomBox(Rooms[RI]); Hall34.Z = GetActorLocation().Z;
	const FVector2D A = Hall34.Floor.Min, B = Hall34.Floor.Max, C = (A + B) * 0.5;
	// ---- the middle: pillars at its corners, low walls between them beside the doors' lines (15 to 18 m from the least sides), and the whole of it closed to vehicles
	constexpr float Pil = 360.f, Half = 50.f;
	for (const float Sx : { -1.f, 1.f }) for (const float Sy : { -1.f, 1.f }) Hall34.Blocks.Add({ C + FVector2D(Sx, Sy) * Pil, FVector2D(Half, Half), 0.f, Generator->RoomHeight + 300.f });
	for (const float S : { -1.f, 1.f })
	{
		Hall34.Blocks.Add({ C + FVector2D(-160.f, S * Pil), FVector2D(150.f, 20.f), 0.f, RDB34Low });
		Hall34.Blocks.Add({ C + FVector2D(S * Pil, -160.f), FVector2D(150.f, 20.f), 90.f, RDB34Low });
	}
	Hall34.Blocks.Add({ C, FVector2D(410.f, 410.f), 0.f, 0.f });
	// ---- the corners: a low wall across each, a way of 1.4 m at both its ends, what is behind it closed to vehicles
	for (int32 I = 0; I < 4; ++I)
	{
		const FVector2D In_(I & 1 ? -1.f : 1.f, I & 2 ? -1.f : 1.f), K(I & 1 ? B.X : A.X, I & 2 ? B.Y : A.Y);
		Hall34.Blocks.Add({ K + In_ * 260.f, FVector2D(170.f, 20.f), In_.X * In_.Y > 0.f ? -45.f : 45.f, RDB34Low });
		Hall34.Blocks.Add({ K, FVector2D(398.f, 398.f), 45.f, 0.f });
	}
	// ---- the gate: on one of the walls, 8.5 m from one of its ends, clear of the doorway and the refuge
	const uint32 H = RDB34KeyHash(Generator->DungeonKey, 0x6A7Eu); const int32 Side = (int32)(H % 4u); const float Along = (H & 16u) ? 850.f : (float)(B.X - A.X) - 850.f;
	const FVector2D G = Side == 0 ? FVector2D(A.X, A.Y + Along) : Side == 1 ? FVector2D(B.X, A.Y + Along) : Side == 2 ? FVector2D(A.X + Along, A.Y) : FVector2D(A.X + Along, B.Y);
	Hall34.Gate = FVector(G, Hall34.Z); Hall34.GateYaw = InwardYaw(Side);
	// ---- the chest: the refuge farthest from the gate
	double Far = -1.0;
	for (int32 I = 0; I < 4; ++I)
	{
		const FVector2D K(I & 1 ? B.X : A.X, I & 2 ? B.Y : A.Y); const double D = FVector2D::DistSquared(K, G);
		if (D > Far) { Far = D; Hall34.Chest = FVector(K + FVector2D(I & 1 ? -1.f : 1.f, I & 2 ? -1.f : 1.f) * 112.f, Hall34.Z); }
	}
}

void ARDSection::FurnishHall34(int32 RI)
{
	PlanHall34(RI);
	const FBox2D& F = Hall34.Floor; const float Z = Hall34.Z, Ceil = CeilAt(Rooms[RI].Lane); const FVector2D C = F.GetCenter();
	FurnRoom = -1; Feet.Reset();          // (its own things stand where the plan put them: no other rule moves or refuses them)
	auto Put = [&](const TCHAR* Name, const FVector2D& At, float Up, float Yaw, const FVector& Scale, bool bNoCol) { AddPiece(FName(Name), FTransform(FRotator(0, Yaw, 0), FVector(At, Z + Up), Scale), bNoCol); };
	for (const FBlock34& B : Hall34.Blocks)
	{
		if (B.Tall <= 0.f) continue;
		if (B.Tall > RDB34Low + 1.f) Put(TEXT("Hall34.Pillar"), B.C, 0.f, B.Yaw, FVector(1.f, 1.f, Ceil / 900.f), false);
		else Put(TEXT("Hall34.Low"), B.C, 0.f, B.Yaw, FVector(B.H.X / 150.f, 1.f, 1.f), false);
		// (the paths' tiles: those it stands on, never a door's line)
		const FRoom& Rm = Rooms[RI];
		for (int32 X = Rm.Min.X; X < Rm.Max.X; ++X)
			for (int32 Y = Rm.Min.Y; Y < Rm.Max.Y; ++Y)
			{
				const FIntPoint T(X, Y); if (X == Rm.Lane.X || Y == Rm.Lane.Y) continue;
				const FVector P = TileWorld(T); if (RDB34Deep(FVector2D(P), FVector2D(110.f, 110.f), 0.f, B.C, B.H, B.Yaw) > 0.f) Blocked[Idx(T)] = 1;
			}
	}
	Put(TEXT("Hall34.Gate"), FVector2D(Hall34.Gate), 0.f, Hall34.GateYaw, FVector(1.f), false);
	// (the painted way round the middle)
	for (int32 I = 0; I < 4; ++I) Put(TEXT("Hall34.Line"), C + RDB34Dir(I * 90.f) * 450.f, 0.f, I * 90.f + 90.f, FVector(9.f, 1.f, 1.f), true);
	for (const float Sx : { -1.f, 1.f })
		for (const float Sy : { -1.f, 1.f })
		{
			const FVector2D L = C + FVector2D(Sx, Sy) * 760.f; Put(TEXT("Hall34.Lamp"), L, Ceil, 0.f, FVector(1.f), true);
			AddLight(FVector(L, Z + Ceil - 400.f), FLinearColor(1.f, 0.93f, 0.8f), 420.f, 1700.f, Sx * Sy > 0.f, 0.f);
		}
	FurnRoom = RI;
	const FVector2D In_ = C - FVector2D(Hall34.Chest);
	AddContainer(TEXT("Chest"), Hall34.Chest, FMath::RoundToFloat(FMath::RadiansToDegrees(FMath::Atan2(In_.Y, In_.X)) / 45.f) * 45.f, TEXT("chest"));
	FurnRoom = -1;
}

ARDBunkerCar34* ARDSection::GetHallCar34() const
{
	for (ARDMonster* M : SpawnedMonsters) if (IsValid(M)) if (ARDBunkerCar34* C = Cast<ARDBunkerCar34>(M)) return C;
	return nullptr;
}

ARDBunkerCar34* ARDSection::LayHallCar34(FName Def, int32 AtTier, bool bWrecked)
{
	const FRDBunkerCarDef34* K = Generator->BunkerCars34.FindByPredicate([&](const FRDBunkerCarDef34& C) { return C.Car.Def == Def; });
	const int32 Kind = Generator->Monsters.IndexOfByPredicate([&](const FRDMonsterDef& D) { return D.Name == Def; });
	if (!K || Kind < 0 || Hall34.Room < 0) return nullptr;
	// (its tail to the gate, facing the hall)
	const FVector Fw = FRotator(0, Hall34.GateYaw, 0).Vector(), At = Hall34.Gate + Fw * (K->Car.HalfLength - K->MidX + RDB34WallIn + 45.f);
	ARDBunkerCar34* M = Cast<ARDBunkerCar34>(Generator->SpawnMonsterKind(Kind, At, AtTier, 1.f, 1.f, 1.f, FString()));
	if (!M) return nullptr;
	M->SetActorLocationAndRotation(At + FVector(0, 0, Generator->Monsters[Kind].CapsuleHalfHeight), FRotator(0, Hall34.GateYaw, 0), false, nullptr, ETeleportType::TeleportPhysics);
	if (bWrecked) M->LayWrecked34();
	UE_LOG(LogRDBunkerCar34, Log, TEXT("RDHALL34 set (%d,%d): %s of tier %d at the gate%s"), Coord.X, Coord.Y, *Def.ToString(), AtTier, bWrecked ? TEXT(", burnt out before") : TEXT(""));
	return M;
}

void ARDSection::PlaceHallCar34()
{
	const UWorld* W = GetWorld();
	if (bCensus || !W || !W->IsGameWorld() || Hall34.Room < 0 || !ARDDungeonGenerator::BunkerCars34On() || GetHallCar34()) return;
	const int32 T = Generator->TierOf(Coord), K = Generator->HallCarOf34(Generator->GlobalTier(T)); if (K < 0) return;
	const URDGameInstance* GI = URDGameInstance::Of(this);
	LayHallCar34(Generator->BunkerCars34[K].Car.Def, T, GI && GI->GetCounter(URDGameInstance::DungeonCounter(Generator->DungeonKey, TEXT("hallcar"))) > 0);
}

TArray<FString> ARDSection::GetHall34() const
{
	TArray<FString> Out; if (!Rooms.IsValidIndex(Hall34.Room)) return Out;
	const FRoom& Rm = Rooms[Hall34.Room]; int32 Dn = 0; for (int32 S = 0; S < 4; ++S) Dn += Rm.bDoorSide[S] ? 1 : 0;
	Out.Add(FString::Printf(TEXT("%d|%.0f|%.0f|%.0f|%.0f|%.1f|%.0f|%.0f|%.0f|%.0f|%d"), Hall34.Room, Hall34.Floor.Min.X, Hall34.Floor.Min.Y, Hall34.Floor.Max.X, Hall34.Floor.Max.Y, Hall34.Z, CeilAt(Rm.Lane), Hall34.Gate.X, Hall34.Gate.Y, Hall34.GateYaw, Dn));
	for (const FBlock34& B : Hall34.Blocks) Out.Add(FString::Printf(TEXT("%.0f|%.0f|%.0f|%.0f|%.0f|%.0f"), B.C.X, B.C.Y, B.H.X, B.H.Y, B.Yaw, B.Tall));
	return Out;
}

FString ARDDungeonGenerator::GetHallWhere34() const
{
	const FIntPoint S = HallSection34(); if (S.X == MIN_int32) return TEXT("none");
	const ARDSection* Sec = GetSection(S); const int32 K = HallCarOf34(GlobalTier(TierOf(S))); const URDGameInstance* GI = URDGameInstance::Of(this);
	return FString::Printf(TEXT("%d|%d|%d|%s|%d"), S.X, S.Y, Sec && !Sec->IsBuilding() ? 1 : 0, K >= 0 ? *BunkerCars34[K].Car.Def.ToString() : TEXT("none"), GI && GI->GetCounter(URDGameInstance::DungeonCounter(DungeonKey, TEXT("hallcar"))) > 0 ? 1 : 0);
}

TArray<FString> ARDDungeonGenerator::GetBunkerCars34() const
{
	TArray<FString> Out; for (const FRDBunkerCarDef34& C : BunkerCars34) Out.Add(FString::Printf(TEXT("%s|%d|%d|%.2f"), *C.Car.Def.ToString(), C.TierMin, C.TierMax, C.Weight));
	return Out;
}

ARDMonster* ARDDungeonGenerator::DebugHallCar34(FName Def, int32 AtTier)
{
	ARDSection* S = GetSection(HallSection34()); if (!S || S->IsBuilding() || S->Hall34.Room < 0) return nullptr;
	if (ARDBunkerCar34* Old = S->GetHallCar34()) { S->SpawnedMonsters.Remove(Old); Old->Destroy(); }
	return S->LayHallCar34(Def, AtTier, false);
}

// ================================================================================================ the vehicle: its place
const FRDBunkerCarDef34* ARDBunkerCar34::Spec34() const
{
	const ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	return G && G->BunkerCars34.IsValidIndex(KindIx) ? &G->BunkerCars34[KindIx] : nullptr;
}

const FRDCarKind32* ARDBunkerCar34::Kind() const { const FRDBunkerCarDef34* S = Spec34(); return S ? &S->Car : nullptr; }

int32 ARDBunkerCar34::FindKind32() const { return Section->Generator->BunkerCars34.IndexOfByPredicate([this](const FRDBunkerCarDef34& C) { return C.Car.Def == MonsterName; }); }

float ARDBunkerCar34::Over34(const ARDSection::FHall34& Hall, const FVector2D& C, const FVector2D& Half, float AtYaw, float Grow)
{
	const FVector2D D = RDB34Dir(AtYaw).GetAbs(), Ex(D.X * Half.X + D.Y * Half.Y + RDB34WallIn, D.Y * Half.X + D.X * Half.Y + RDB34WallIn);
	double Ov = FMath::Max(0.0, FMath::Max(FMath::Max(Hall.Floor.Min.X - (C.X - Ex.X), C.X + Ex.X - Hall.Floor.Max.X), FMath::Max(Hall.Floor.Min.Y - (C.Y - Ex.Y), C.Y + Ex.Y - Hall.Floor.Max.Y)));
	for (const ARDSection::FBlock34& B : Hall.Blocks) Ov = FMath::Max(Ov, (double)RDB34Deep(C, Half + FVector2D(Grow, Grow), AtYaw, B.C, B.H, B.Yaw));
	return (float)Ov;
}

float ARDBunkerCar34::OverAt(const FVector2D& P, float AtYaw, float Grow) const
{
	const FRDBunkerCarDef34& S = *Spec34(); return Over34(Section->Hall34, P + RDB34Dir(AtYaw) * S.MidX, FVector2D(S.Car.HalfLength, S.Car.HalfWidth), AtYaw, Grow);
}

float ARDBunkerCar34::GetOver34() const { return Spec34() && Section->Hall34.Room >= 0 ? OverAt(FVector2D(GetActorLocation()), Yaw, 0.f) : -1.f; }

bool ARDBunkerCar34::InHall(const FVector& P, float Out) const
{
	const FBox2D& F = Section->Hall34.Floor; return Section->Hall34.Room >= 0 && P.X > F.Min.X - Out && P.X < F.Max.X + Out && P.Y > F.Min.Y - Out && P.Y < F.Max.Y + Out && FMath::Abs(P.Z - Section->Hall34.Z) < 400.f;
}

float ARDBunkerCar34::GroundZ32(const FVector& P) const
{
	// (the hall's floor as it lies there; what stands on it is no floor)
	const float Z = Section->Hall34.Z; FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(RDHallFloor), false, this); FCollisionObjectQueryParams O; O.AddObjectTypesToQuery(ECC_WorldStatic);
	return GetWorld()->LineTraceSingleByObjectType(Hit, FVector(P.X, P.Y, Z + 60.f), FVector(P.X, P.Y, Z - 60.f), O, Q) && FMath::Abs(Hit.ImpactPoint.Z - Z) < 15.f ? (float)Hit.ImpactPoint.Z : Z;
}

FVector ARDBunkerCar34::Near32(const FVector& P) const
{
	const FBox2D& F = Section->Hall34.Floor; FVector2D Q(FMath::Clamp(P.X, F.Min.X + 90.0, F.Max.X - 90.0), FMath::Clamp(P.Y, F.Min.Y + 90.0, F.Max.Y - 90.0)); const FVector2D C = F.GetCenter();
	// (in a pillar or a low wall: toward the hall's middle until clear of it)
	for (int32 I = 0; I < 12; ++I)
	{
		bool bIn = false; for (const ARDSection::FBlock34& B : Section->Hall34.Blocks) if (B.Tall > 0.f && RDB34Deep(Q, FVector2D(45.f, 45.f), 0.f, B.C, B.H, B.Yaw) > 0.f) { bIn = true; break; }
		if (!bIn) break;
		Q += (C - Q).GetSafeNormal() * 40.0;
	}
	return FVector(Q, P.Z);
}

ARDMonster* ARDBunkerCar34::SpawnCrew32(const FRDMonsterDef& Def, const FVector& P, float AtYaw, int32 CrewSeed)
{
	ARDDungeonGenerator* G = Section->Generator; const int32 K = G->Monsters.IndexOfByPredicate([&](const FRDMonsterDef& D) { return D.Name == Def.Name; });
	ARDMonster* M = G->SpawnMonsterKind(K, P, Tier, 1.f, 1.f, 1.f, FString()); if (M) M->bAggro = true;
	return M;
}

void ARDBunkerCar34::Init()
{
	Super::Init();
	const FRDBunkerCarDef34* S = Spec34(); if (!S) { UE_LOG(LogRDBunkerCar34, Warning, TEXT("RDHALL34 no vehicle of the name %s"), *MonsterName.ToString()); return; }
	HealthSeen = Health; WeakHurt.Init(0.f, S->Weak.Num()); WeakHits.Init(0, S->Weak.Num()); WeakGone.Init(false, S->Weak.Num()); WaitT = 1.f;
	if (!S->OwnLook()) return;
	// ---- the pack's vehicle over the rig, which is not drawn (it still moves: her blows meet its balls)
	USkeletalMeshComponent* M = GetMesh(); M->SetVisibility(false, false); M->SetCastShadow(false);
	for (const FRDCarPart34& P : S->Parts)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetStaticMesh(P.Mesh); C->SetupAttachment(M); C->SetRelativeTransform(P.At);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCanEverAffectNavigation(false); C->RegisterComponent(); PartComps.Add(C);
	}
	if (S->Model)
	{
		ModelComp = NewObject<USkeletalMeshComponent>(this); ModelComp->SetSkeletalMeshAsset(S->Model); ModelComp->SetupAttachment(M); ModelComp->SetRelativeTransform(S->ModelAt);
		ModelComp->SetCollisionEnabled(ECollisionEnabled::NoCollision); ModelComp->SetAnimInstanceClass(URDHorseAnimInstance::StaticClass()); ModelComp->RegisterComponent();
		// (a bone is turned in its parent's frame: the parents as they stand in the model's own pose)
		const FReferenceSkeleton& Rs = S->Model->GetRefSkeleton(); const TArray<FTransform>& Rp = Rs.GetRefBonePose();
		for (const FRDCarBone34& B : S->Bones)
		{
			FTransform Pt = FTransform::Identity; int32 I = Rs.FindBoneIndex(B.Bone); if (I == INDEX_NONE) UE_LOG(LogRDBunkerCar34, Warning, TEXT("RDHALL34 %s: no bone %s"), *MonsterName.ToString(), *B.Bone.ToString());
			for (I = I == INDEX_NONE ? INDEX_NONE : Rs.GetParentIndex(I); I != INDEX_NONE; I = Rs.GetParentIndex(I)) Pt = Pt * Rp[I];
			BoneParent.Add(Pt.GetRotation());
		}
	}
	DressLook();
}

void ARDBunkerCar34::Tick(float Dt)
{
	Super::Tick(Dt);
	HealthSeen = Health;
}

// ================================================================================================ how it drives
float ARDBunkerCar34::TopMul() const { return FMath::Max(0.45f, 1.f - 0.15f * WheelsGone); }

void ARDBunkerCar34::Turned(float St, float V, float Dt, FVector2D& P, float& Y) const
{
	const FRDBunkerCarDef34& S = *Spec34();
	Y += (S.bPivot ? St * S.PivotRate * TopMul() : FMath::RadiansToDegrees(V / FMath::Max(S.Car.TurnRadius, 100.f) * St)) * Dt;
	P += RDB34Dir(Y) * (V * Dt);
}

float ARDBunkerCar34::Roll34(FVector2D& P, float& Y, float St, float V, float T) const
{
	// (how long it drives this way before it would stand in something; P and Y where it is then)
	float Ov = OverAt(P, Y, RDB34Gap);
	for (float A = 0.f; A < T - 0.001f; A += RDB34CarStep)
	{
		FVector2D Q = P; float Yq = Y; Turned(St, V, RDB34CarStep, Q, Yq); const float On = OverAt(Q, Yq, RDB34Gap);
		if (On > 0.f && On > Ov - 0.05f) return A;
		P = Q; Y = Yq; Ov = On;
	}
	return T;
}

bool ARDBunkerCar34::LineClear(const FVector2D& A, const FVector2D& B) const
{
	for (const ARDSection::FBlock34& K : Section->Hall34.Blocks) if (K.Tall > RDB34Low + 1.f && RDB34Meets(A, B, K, 10.f)) return false;
	return true;
}

bool ARDBunkerCar34::DriveClear(const FVector2D& P, float AtYaw, float Far) const
{
	for (float X = 60.f; X <= Far; X += 60.f) if (OverAt(P + RDB34Dir(AtYaw) * X, AtYaw, 5.f) > 0.f) return false;
	return true;
}

void ARDBunkerCar34::PlanDrive(const FVector2D& To, bool bFoe)
{
	const FRDBunkerCarDef34& S = *Spec34(); const FRDCarKind32& K = S.Car; const FVector2D L(GetActorLocation()); const float Vf = K.CruiseSpeed * TopMul(), Vr = -S.ReverseSpeed;
	auto Worth = [&](const FVector2D& P, float Y) -> float
	{
		const FVector2D D = To - P; const float Dl = (float)D.Size(), An = FMath::Abs(FMath::FindDeltaAngleDegrees(Y, (float)FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X))));
		if (!bFoe) return -Dl * 0.12f;
		if (K.KeepOff > 0.f) return -FMath::Abs(Dl - K.KeepOff) * 0.08f + (LineClear(P, To) ? 80.f : 0.f);
		const bool bLine = LineClear(P, To), bFar = Dl >= S.ChargeMin && Dl <= S.ChargeMax;
		return -An * 1.2f - FMath::Max(0.f, S.ChargeMin * 1.15f - Dl) * 0.15f - FMath::Max(0.f, Dl - S.ChargeMax) * 0.05f + (bLine ? 50.f : 0.f) + (bLine && bFar && An < 12.f ? 130.f : 0.f);
	};
	float Best = -MAX_flt; bool bAny = false;
	for (const float V : { Vf, Vr, 0.f })
	{
		if (V == 0.f && !S.bPivot) continue;
		for (const float St : { 0.f, -1.f, 1.f, -0.5f, 0.5f })
		{
			if (V == 0.f && St == 0.f) continue;
			FVector2D P = L; float Y = Yaw; const float T = Roll34(P, Y, St, V, 1.2f); if (T < 0.3f) continue;
			const float Own = T * 30.f - (V < 0.f ? 14.f : 0.f) - FMath::Abs(St - PlanSteer) * 6.f - (V * PlanSpeed < 0.f ? 10.f : 0.f) + (K.KeepOff > 0.f && bFoe ? (float)FVector2D::Distance(P, L) * 0.04f : 0.f);
			float W = Worth(P, Y);
			for (const float V2 : { Vf, Vr }) for (const float S2 : { 0.f, -1.f, 1.f }) { FVector2D P2 = P; float Y2 = Y; if (Roll34(P2, Y2, S2, V2, 1.2f) >= 0.35f) W = FMath::Max(W, Worth(P2, Y2) - 10.f - (V2 * V < 0.f ? 8.f : 0.f)); }
			if (W + Own > Best) { Best = W + Own; PlanSteer = St; PlanSpeed = V; bAny = true; }
		}
	}
	if (bAny) { StuckT = 0.f; return; }
	PlanSpeed = 0.f; PlanSteer = 0.f; StuckT += 0.3f;
}

void ARDBunkerCar34::Drive(float Dt, float Want, float St)
{
	const FRDCarKind32& K = *Kind(); SteerNow = FMath::FInterpConstantTo(SteerNow, St, Dt, 3.2f);
	Speed = FMath::FInterpConstantTo(Speed, Want, Dt, FMath::Abs(Want) < FMath::Abs(Speed) || Want * Speed < 0.f ? K.Accel * 2.5f : K.Accel);
}

void ARDBunkerCar34::Think(float Dt)
{
	const FRDBunkerCarDef34& S = *Spec34(); const FRDCarKind32& K = S.Car; ARDDungeonGenerator* G = Section->Generator;
	const FVector L = GetActorLocation(); const FVector2D L2(L); TickAt = L2; TickYaw = Yaw;
	PlanT -= Dt; WaitT -= Dt; DriverWait -= Dt;
	if (Section->Hall34.Room < 0) { Speed = 0.f; CombatBranch = TEXT("no hall"); return; }
	if (bHold34) { Drive(Dt, 0.f, 0.f); CombatBranch = TEXT("held"); return; }
	if (Stun > 0.f) { Stun -= Dt; Drive(Dt, 0.f, 0.f); State = Go_Place; CombatBranch = TEXT("stun"); return; }
	if (CrashT > 0.f) { CrashT -= Dt; Speed = 0.f; CombatBranch = TEXT("crashed"); if (CrashT <= 0.f) { State = Go_Back; StateT = 0.f; } return; }
	if (StallT > 0.f) { StallT -= Dt; Drive(Dt, 0.f, SteerNow); State = Go_Place; CombatBranch = TEXT("stalled"); return; }
	// ---- whom it fights: one in its hall, or in sight a little way out of a door
	URDCombatComponent* Pc = G->GetPlayerCombat(); bool bHer = false; AActor* P = G->AggroDistance > 0.f || bAggro ? PickFoe(Pc, bHer) : nullptr;
	if (const ARDMonster* Mo = Cast<ARDMonster>(P); Mo && Mo->IsDead()) P = nullptr;
	const float Dist = P ? (float)FVector::Dist2D(P->GetActorLocation(), L) : 1e9f; const bool bIn = P && InHall(P->GetActorLocation(), 60.f);
	if (P && (LookT -= Dt) <= 0.f) { LookT = 0.25f; bSaw = Dist < K.SightCm && Sees(P); }
	if (!P) bSaw = false;
	SeenT = bSaw ? 0.f : SeenT + Dt;
	if (!bAggro && bIn && bSaw && Dist < K.SightCm * (bHer && Pc ? Pc->GetNoticeMul16() * RDArmourNotice35(G, Pc->GetWornArmour()) : 1.f)) { bAggro = true; WaitT = FMath::Max(WaitT, 1.2f); RangedWaitLeft = FMath::Max(RangedWaitLeft, 1.2f); G->PlaySoundAt(TEXT("Car.Horn"), L); }
	LostT = bAggro && !(bIn || (bSaw && InHall(P->GetActorLocation(), 1500.f))) ? LostT + Dt : 0.f;
	if (bAggro && (!P || LostT > 4.f)) { bAggro = false; State = Go_Place; LostT = 0.f; }
	CurrentFoe = bAggro ? P : nullptr;
	// ---- what it had begun
	const FVector2D Pl = P ? FVector2D(P->GetActorLocation()) : L2, D = Pl - L2; const float To = (float)FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)), An = P ? FMath::FindDeltaAngleDegrees(Yaw, To) : 0.f;
	if (State == Go_Charge)
	{
		CombatBranch = TEXT("charge");
		if (!bAggro || FMath::Abs(An) > 80.f || StateT > 4.f) { State = Go_Past; StateT = 0.f; }
		else { Drive(Dt, K.TopSpeed * TopMul(), FMath::Clamp(An / 25.f, -0.5f, 0.5f)); return; }
	}
	if (State == Go_Past)
	{
		CombatBranch = TEXT("past"); Drive(Dt, 0.f, 0.f); WaitT = FMath::Max(WaitT, S.ChargeWait);
		if (StateT > 0.4f && FMath::Abs(Speed) < 60.f) { State = Go_Place; PlanT = 0.f; }
		return;
	}
	if (State == Go_Back)
	{
		CombatBranch = TEXT("back"); Drive(Dt, -S.ReverseSpeed, 0.f); FVector2D Pb = L2; float Yb = Yaw;
		if (StateT > 1.1f || Roll34(Pb, Yb, 0.f, -S.ReverseSpeed, 0.24f) < 0.2f) { State = Go_Place; PlanT = 0.f; }
		return;
	}
	if (State == Go_Rev)
	{
		CombatBranch = TEXT("rev"); Drive(Dt, 0.f, S.bPivot ? FMath::Clamp(An / 20.f, -1.f, 1.f) : 0.f);
		if (!bAggro || !bIn || FMath::Abs(An) > 30.f) { State = Go_Place; PlanT = 0.f; WaitT = 0.6f; }
		else if (StateT >= S.RevSeconds) { State = Go_Charge; WarnedS = StateT; StateT = 0.f; ++Charges; }
		return;
	}
	if (!bAggro)
	{
		// (nobody to fight: back to its gate, nose or tail first)
		CombatBranch = TEXT("home"); const FVector2D Home = FVector2D(Section->Hall34.Gate) + RDB34Dir(Section->Hall34.GateYaw) * (K.HalfLength + 120.f);
		if (FVector2D::Distance(Home, L2) < 260.f) { Drive(Dt, 0.f, 0.f); return; }
		if (PlanT <= 0.f) { PlanT = 0.35f; PlanDrive(Home, false); }
	}
	else
	{
		// ---- a rammer with a straight way to her: it stands, revs, and comes
		if (K.KeepOff <= 0.f && WaitT <= 0.f && bIn && bSaw && Dist > S.ChargeMin && Dist < S.ChargeMax && FMath::Abs(An) < 12.f && DriveClear(L2, Yaw, FMath::Max(Dist - K.HalfLength, 200.f)))
		{
			State = Go_Rev; StateT = 0.f; CombatBranch = TEXT("rev"); G->PlaySoundAt(TEXT("Car.Horn"), L); Drive(Dt, 0.f, 0.f); return;
		}
		CombatBranch = K.KeepOff > 0.f ? TEXT("stand off") : TEXT("place");
		if (PlanT <= 0.f) { PlanT = 0.3f; PlanDrive(Pl, true); }
	}
	// ---- the way it chose, slowed before what stands there
	float Want = PlanSpeed * (1.f - 0.25f * FMath::Abs(SteerNow)); FVector2D Pa = L2; float Ya = Yaw;
	if (FMath::Abs(Speed) > 40.f && Roll34(Pa, Ya, SteerNow, Speed, 0.6f) < 0.55f) { Want = 0.f; PlanT = FMath::Min(PlanT, 0.05f); }
	Drive(Dt, Want, PlanSteer);
	// (wedged with no way at all, which its own rules should never bring about: it comes round slowly where it stands)
	if (StuckT > 2.f) { const float Y1 = FRotator::NormalizeAxis(Yaw + 18.f * Dt * Side), O0 = OverAt(L2, Yaw, 0.f), O1 = OverAt(L2, Y1, 0.f); if (O1 <= 0.f || O1 < O0) Yaw = Y1; else Side = -Side; CombatBranch = TEXT("wedged"); }
}

void ARDBunkerCar34::Move(float Dt)
{
	const FRDBunkerCarDef34& S = *Spec34(); const FRDCarKind32& K = S.Car; const bool bTurns = S.bPivot && !bDead && FMath::Abs(SteerNow) > 0.02f;
	if (Section->Hall34.Room < 0 || (FMath::Abs(Speed) < 1.f && !bTurns)) return;
	const FVector L = GetActorLocation(); FVector2D P(L); float Y = Yaw; const float O0 = OverAt(P, Y, 0.f);
	Turned(FMath::Clamp(SteerNow + WheelPull * FMath::Min(1.f, FMath::Abs(Speed) / 200.f), -1.f, 1.f), Speed, Dt, P, Y);
	const float O1 = OverAt(P, Y, 0.f);
	if (O1 > 0.f && O1 > O0 - 0.01f)
	{
		// ---- a wall, a pillar, a refuge: it does not go there
		const float V = FMath::Abs(Speed);
		if (V > 250.f)
		{
			++Crashes; const FVector At = L + FVector(RDB34Dir(Yaw) * (FMath::Sign(Speed) * K.HalfLength), 20.f);
			Section->Generator->PlaySoundAt(TEXT("Car.Crash"), At, FMath::Clamp(V / K.TopSpeed, 0.3f, 1.f)); Super::HitMachine32(At);
			if (State == Go_Charge) { CrashT = S.CrashStun; WaitT = S.ChargeWait; }
		}
		Speed = 0.f; StateT = 0.f; PlanT = 0.f; State = bDead ? 3 : Go_Place;          // (3: list 32's dead one stops rolling)
		return;
	}
	Worst = FMath::Max(Worst, O1); Yaw = FRotator::NormalizeAxis(Y); const float St = (float)FVector2D::Distance(P, FVector2D(L)); Driven += St * 0.01f; Rolled += St * FMath::Sign(Speed);
	SetActorLocation(FVector(P, L.Z), false, nullptr, ETeleportType::TeleportPhysics);
}

// ================================================================================================ her, before it; its gun
bool ARDBunkerCar34::HoldsHer(const ACharacter* Her) const
{
	const UCapsuleComponent* Cap = Her->GetCapsuleComponent(); const float R0 = Cap->GetScaledCapsuleRadius() - 4.f, Hh = Cap->GetScaledCapsuleHalfHeight(); const FVector Q = GetMesh()->GetComponentTransform().InverseTransformPosition(Her->GetActorLocation());
	for (const FBox& B : Kind()->Boxes) if (Q.Z - Hh < B.Max.Z - 8.f && Q.Z + Hh > B.Min.Z && Q.X > B.Min.X - R0 && Q.X < B.Max.X + R0 && Q.Y > B.Min.Y - R0 && Q.Y < B.Max.Y + R0) return true;
	return false;
}

void ARDBunkerCar34::Ram(float Dt)
{
	const int32 Before = State; Super::Ram(Dt);
	if (State == 2 && Before != 2) { State = Go_Past; StateT = 0.f; }
	// (she was shoved off its boxes; still in them, something stands behind her: it gives back its last step and goes off her)
	const URDCombatComponent* Pc = Section->Generator->GetPlayerCombat(); const ACharacter* Her = Pc && !Pc->IsDead() ? Cast<ACharacter>(Pc->GetOwner()) : nullptr;
	if (!Her || (FMath::Abs(Speed) < 1.f && TickYaw == Yaw) || FVector::Dist2D(Her->GetActorLocation(), GetActorLocation()) > Kind()->HalfLength + 200.f || !HoldsHer(Her)) return;
	++Pins; const FVector L = GetActorLocation(); SetActorLocation(FVector(TickAt, L.Z), false, nullptr, ETeleportType::TeleportPhysics); Yaw = TickYaw;
	const bool bAhead = FVector2D::DotProduct(FVector2D(Her->GetActorLocation() - GetActorLocation()), RDB34Dir(Yaw)) > 0.0;
	Speed = 0.f; State = bAhead ? Go_Back : Go_Past; StateT = 0.f; WaitT = FMath::Max(WaitT, Spec34()->ChargeWait);
}

FTransform ARDBunkerCar34::GunBase() const { return Spec34()->OwnLook() ? GetMesh()->GetComponentTransform() : GetMesh()->GetSocketTransform(TEXT("body")); }

FVector ARDBunkerCar34::Muzzle() const
{
	const FRDBunkerCarDef34& S = *Spec34(); if (!S.OwnLook()) return Super::Muzzle();
	return GunBase().TransformPosition(S.Car.GunAt + FRotator(GunPitch, GunYaw, 0.f).RotateVector(S.Car.Muzzle));
}

void ARDBunkerCar34::Gun(float Dt)
{
	const FRDBunkerCarDef34& S = *Spec34(); const FRDCarKind32& K = S.Car; if (!K.bGun) return;
	if (CrashT > 0.f || bHold34) { Burst = 0; LockT = 0.f; return; }
	AActor* P = CurrentFoe.Get(); float Ty = 0.f, Tp = 0.f, Dist = 0.f; bool bArc = false;
	if (P)
	{
		const FVector Q = GunBase().InverseTransformPositionNoScale(P->GetActorLocation() + FVector(0, 0, 20.f)) - K.GunAt; Dist = Q.Size();
		Ty = FMath::RadiansToDegrees(FMath::Atan2(Q.Y, Q.X)); Tp = FMath::RadiansToDegrees(FMath::Atan2(Q.Z, FVector2D(Q.X, Q.Y).Size()));
		bArc = (K.bGunRound || (Ty >= K.GunYawMin && Ty <= K.GunYawMax)) && Tp >= K.GunPitchMin - 3.f && Tp <= K.GunPitchMax + 3.f;
		if (!K.bGunRound) Ty = FMath::Clamp(Ty, K.GunYawMin, K.GunYawMax);
		Tp = FMath::Clamp(Tp, K.GunPitchMin, K.GunPitchMax);
	}
	const float Go = S.GunTurn * Dt, Dy = K.bGunRound ? FMath::FindDeltaAngleDegrees(GunYaw, Ty) : Ty - GunYaw;
	GunYaw = FRotator::NormalizeAxis(GunYaw + FMath::Clamp(Dy, -Go, Go)); GunPitch += FMath::Clamp(Tp - GunPitch, -Go, Go);
	const bool bOn = P && bArc && bSaw && bShoots && !IsSilenced() && Dist < RangedRange && FMath::Abs(Dy) < 6.f && FMath::Abs(Tp - GunPitch) < 6.f;
	if (Burst <= 0)
	{
		// ---- held on her first
		if (!bOn || RangedWaitLeft > 0.f) { LockT = 0.f; return; }
		if (LockT == 0.f) Section->Generator->PlaySoundAt(TEXT("Car.Lock34"), Muzzle());
		LockT += Dt; if (LockT < S.AimHold) return;
		HeldS = LockT; LockT = 0.f; Burst = FMath::Max(K.Burst, 1); BurstT = 0.f;
	}
	if (!P) { Burst = 0; return; }
	if ((BurstT -= Dt) > 0.f) return;
	BurstT = K.BurstGap; if (--Burst == 0) RangedWaitLeft = RangedWait;
	const FVector From = Muzzle(); FVector Aim = P->GetActorLocation() + FVector(0, 0, 20.f); Aim += SR.VRand() * FVector::Dist(From, Aim) * K.Spread;
	if (RangedMuzzleFx) RDMSpawnFx(this, RangedMuzzleFx, From, (Aim - From).Rotation(), RangedFxScale, nullptr, true, true);
	Section->Generator->FireMonsterShot(this, From, Aim, RangedSpeed, GetShotDamage() / FMath::Max(K.Burst, 1), RangedRange * 1.3f, RangedFx, RangedHitFx, RangedFxScale, RangedTheme);
	Section->Generator->PlaySoundAt(S.GunSound, From); ++Shots; ++ShotsFired;
}

// ================================================================================================ its look, its weak places, its end
void ARDBunkerCar34::Looks(float Dt) { Super::Looks(Dt); DressLook(); }

void ARDBunkerCar34::DressLook()
{
	const FRDBunkerCarDef34& S = *Spec34(); const FRDCarKind32& K = S.Car; if (!S.OwnLook()) return;
	const FQuat Qs(FVector::UpVector, FMath::DegreesToRadians(SteerNow * K.SteerDeg)), Qy(FVector::UpVector, FMath::DegreesToRadians(GunYaw)), Qp = FRotator(GunPitch, 0, 0).Quaternion();
	auto Turn = [&](FName Rl, float Radius) -> FQuat
	{
		if (Rl == TEXT("Yaw")) return Qy;
		if (Rl == TEXT("Pitch")) return Qy * Qp;
		const FQuat Qr(FVector::RightVector, FMath::Fmod(Rolled / FMath::Max(Radius, 5.f), 2.f * PI)); return Rl == TEXT("Steer") ? Qs * Qr : Rl == TEXT("Wheel") ? Qr : FQuat::Identity;
	};
	for (int32 I = 0; I < PartComps.Num() && I < S.Parts.Num(); ++I)
	{
		const FRDCarPart34& P = S.Parts[I]; if (P.Role == TEXT("Body") || !PartComps[I]) continue;
		const FVector C = P.Role == TEXT("Yaw") || P.Role == TEXT("Pitch") ? K.GunAt : P.Pivot;
		PartComps[I]->SetRelativeTransform(P.At * FTransform(-C) * FTransform(Turn(P.Role, P.Radius)) * FTransform(C));
	}
	if (URDHorseAnimInstance* A = ModelComp ? Cast<URDHorseAnimInstance>(ModelComp->GetAnimInstance()) : nullptr)
	{
		A->Turns32.Reset(); const FQuat M = S.ModelAt.GetRotation();
		for (int32 I = 0; I < S.Bones.Num() && I < BoneParent.Num(); ++I)
		{
			// (a barrel's bone hangs on its turret's, which has turned already: its own rise alone)
			const FQuat Q = S.Bones[I].Role == TEXT("Pitch") ? Qp : Turn(S.Bones[I].Role, S.Bones[I].Radius);
			A->Turns32.Add({ S.Bones[I].Bone, BoneParent[I].Inverse() * (M.Inverse() * Q * M) * BoneParent[I] });
		}
	}
}

void ARDBunkerCar34::HitMachine32(const FVector& At)
{
	Super::HitMachine32(At);
	const FRDBunkerCarDef34* S = Spec34(); if (!S || bDead || KindIx < 0) return;
	const float Took = HealthSeen - Health; HealthSeen = Health; if (Took <= 0.f || Health <= 0.f) return;
	// ---- where: struck from her arm's reach, what she looks at, then what stands before her; else, or if nothing does, the point of the hit
	// (a blow's point is the nearest of the balls of its body to her, and the attack has turned her to that one: a truck's wheel or bonnet, whatever
	// she struck at. Where she meant to strike is the camera's way)
	ARDDungeonGenerator* G = Section->Generator; FVector W = At; int32 B = -1; float Near = MAX_flt; const FTransform Tm = GetMesh()->GetComponentTransform();
	const URDCombatComponent* Pc = G->GetPlayerCombat(); const AActor* Her = Pc ? Pc->GetOwner() : nullptr;
	if (Her && (W.IsNearlyZero() || FVector::Dist2D(W, Her->GetActorLocation()) < 260.f))
	{
		const FVector H = Her->GetActorLocation() + FVector(0, 0, 20.f); const APawn* Pn = Cast<APawn>(Her);
		for (const FVector& Way : { Pn ? FRotator(0, Pn->GetControlRotation().Yaw, 0).Vector() : FVector::ZeroVector, Her->GetActorForwardVector().GetSafeNormal2D() })
		for (int32 I = 0; I < S->Weak.Num() && !Way.IsNearlyZero(); ++I)
		{
			if (I == 0 && B >= 0) break;          // (what she looks at was found)
			if (WeakGone[I]) continue;
			const FVector P = Tm.TransformPosition(S->Weak[I].At); const float D = (float)FVector::Dist2D(P, FMath::ClosestPointOnSegment(FVector(P.X, P.Y, H.Z), H, H + Way * 230.f));
			// (the one she faces most nearly: beside a wheel she looks at the cab over it)
			if (D < S->Weak[I].Radius && FMath::Abs(P.Z - H.Z) < 125.f && D < Near) { Near = D; B = I; W = P; }
		}
	}
	if (B < 0 && !At.IsNearlyZero())
	{
		const FVector Q = Tm.InverseTransformPosition(At); Near = MAX_flt;
		for (int32 I = 0; I < S->Weak.Num(); ++I) { const float D = (float)FVector::Dist(Q, S->Weak[I].At); if (!WeakGone[I] && D < S->Weak[I].Radius && D < Near) { Near = D; B = I; } }
	}
	if (B < 0) return;
	const FRDCarWeak34& Wk = S->Weak[B]; const float Extra = Took * FMath::Max(Wk.Mul - 1.f, 0.f), Was = WeakHurt[B];
	++WeakHits[B]; WeakHurt[B] += Took + Extra; Health = FMath::Max(0.f, Health - Extra); HealthSeen = Health; if (Extra >= 1.f) G->AddHitText(W + FVector(0, 0, 45.f), Extra, false);
	if (Wk.Kind == TEXT("Wheel") && WeakHurt[B] >= MaxHealth * S->WheelShare)
	{
		WeakGone[B] = true; ++WheelsGone; WheelPull = FMath::Clamp(WheelPull + (Wk.At.Y > 0.f ? 0.14f : -0.14f), -0.35f, 0.35f); G->PlaySoundAt(TEXT("Car.Crash"), W, 0.7f);
		for (int32 I = 0; I < S->Parts.Num() && I < PartComps.Num(); ++I) if (S->Parts[I].Name == Wk.Name && PartComps[I]) PartComps[I]->SetVisibility(false);
		for (USkeletalMeshComponent* M : { ModelComp.Get(), GetMesh() }) if (M && M->GetBoneIndex(Wk.Name) != INDEX_NONE) { M->HideBoneByName(Wk.Name, PBO_None); break; }
	}
	else if (Wk.Kind == TEXT("Engine"))
	{
		EngineHurt = WeakHurt[B]; const float Q0 = MaxHealth * 0.25f;
		if (FMath::FloorToInt(WeakHurt[B] / Q0) > FMath::FloorToInt(Was / Q0)) { ++Stalls; StallT = 2.f; Burst = 0; LockT = 0.f; G->PlaySoundAt(TEXT("Car.Hit"), W); }
	}
	else if (Wk.Kind == TEXT("Driver") && DriverWait <= 0.f) { DriverWait = 6.f; StallT = FMath::Max(StallT, 0.9f); }
}

void ARDBunkerCar34::BurnLook()
{
	const FRDBunkerCarDef34& S = *Spec34(); if (!S.OwnLook()) return;
	auto Paint = [&](UMeshComponent* C) { if (C && S.Burnt) for (int32 I = 0; I < C->GetNumMaterials(); ++I) C->SetMaterial(I, S.Burnt); };
	for (UStaticMeshComponent* C : PartComps) Paint(C);
	Paint(ModelComp);
	// (what it was made of is still there: solid to all)
	for (const FBox& B : S.Car.Boxes)
	{
		UBoxComponent* C = NewObject<UBoxComponent>(this); C->SetupAttachment(GetMesh()); C->SetRelativeLocation(B.GetCenter()); C->SetBoxExtent(B.GetExtent()); C->SetCollisionProfileName(TEXT("BlockAll"));
		C->SetCanEverAffectNavigation(false); C->RegisterComponent(); Boxes.Add(C);
	}
}

void ARDBunkerCar34::Boom() { Super::Boom(); BurnLook(); }

void ARDBunkerCar34::TickDead(float Dt)
{
	if (!bNoted34) { bNoted34 = true; SteerNow = 0.f; if (URDGameInstance* GI = URDGameInstance::Of(this)) GI->CountMax(URDGameInstance::DungeonCounter(Section->Generator->DungeonKey, TEXT("hallcar")), 1); }
	Super::TickDead(Dt);
}

void ARDBunkerCar34::LayWrecked34()
{
	if (KindIx == -2) Init();
	const FRDCarKind32* K = Kind(); if (!K) return;
	bNoted34 = bBoomed = bDead = true; bAggro = false; Health = 0.f; Speed = 0.f; DeadTime = K->BoomAfter + K->BurnSeconds + 1.f; GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (Engine) { Engine->Stop(); Engine = nullptr; }
	for (USkeletalMeshComponent* M : Crew) if (M) M->DestroyComponent();
	Crew.Reset(); for (UBoxComponent* B : Boxes) if (B) B->DestroyComponent();
	Boxes.Reset(); Ground(0.05f); GetMesh()->SetHiddenInGame(true); GetMesh()->SetComponentTickEnabled(false);
	if (K->Wreck) { Wreck = NewObject<UStaticMeshComponent>(this); Wreck->SetStaticMesh(K->Wreck); Wreck->SetupAttachment(GetCapsuleComponent()); Wreck->SetWorldTransform(GetMesh()->GetComponentTransform()); Wreck->SetCollisionProfileName(TEXT("BlockAll")); Wreck->RegisterComponent(); }
	BurnLook();
}

FString ARDBunkerCar34::GetCarLine34() const
{
	const FRDBunkerCarDef34* S = Spec34(); const FVector L = GetActorLocation(); const AActor* F = CurrentFoe.Get();
	return FString::Printf(TEXT("%.1f|%.1f|%.1f|%.0f|%d|%s|%d|%d|%d|%d|%d|%d|%d|%.2f|%.0f|%.0f|%.0f|%.1f|%d|%s|%.1f|%.0f|%.0f|%.2f|%.2f"), L.X, L.Y, Yaw, Speed, State, *CombatBranch.ToString(), Crashes, Rams, Shots, Charges, Pins, Stalls, WheelsGone, Worst,
		S ? S->Car.HalfLength : 0.f, S ? S->Car.HalfWidth : 0.f, S ? S->MidX : 0.f, GunYaw, bBoomed ? 1 : 0, F ? *F->GetName() : TEXT("none"), Driven, Health, MaxHealth, WarnedS, HeldS);
}

TArray<FString> ARDBunkerCar34::GetWeak34() const
{
	TArray<FString> Out; const FRDBunkerCarDef34* S = Spec34(); if (!S || WeakHits.Num() != S->Weak.Num()) return Out;
	for (int32 I = 0; I < S->Weak.Num(); ++I)
	{
		const FRDCarWeak34& W = S->Weak[I]; const FVector P = GetMesh()->GetComponentTransform().TransformPosition(W.At);
		Out.Add(FString::Printf(TEXT("%s|%s|%.0f|%.0f|%.0f|%.0f|%d|%.0f|%d"), *W.Kind.ToString(), *W.Name.ToString(), P.X, P.Y, P.Z, W.Radius, WeakHits[I], WeakHurt[I], WeakGone[I] ? 1 : 0));
	}
	return Out;
}