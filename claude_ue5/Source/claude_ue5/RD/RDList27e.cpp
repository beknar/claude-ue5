// The user's list of 2026-12-11 (docs/improvements27.txt; its plan docs/improvements27_plan.md), PR 5: Heaven's cars.
//   - rd.CarPaint27 (1): every moving and parked car of the three civilian kinds painted one of twelve weighted colours by its own hash (the
//     moving car's seed, the parked car's bay's hash: no draw of the town's streams), on the body's paint slots 976 cars found by the pack's
//     material names (CarPaintSlots27), through a child of the pack's body material with its colour mask on (CarPaintBase27) whose vector
//     parameter (CarPaintParam27) the paint sets. A parked car stands in an instanced component of its kind and colour. The taxi, the police
//     car and the bus keep their own colours. 0: every car in the pack's colour, as before.
//   - rd.Junk27 (1): the junked vehicles 976 junk made pieces of (JunkPieces27, "Heaven.Junk27_<n>") laid behind and beside the buildings and
//     past the streets' ends, a few a quarter of the town (JunkPerQuarter27) by the town's seed, colliding, their footprints on open ground
//     clear of the streets, the bays, a tile round them and every door's front. 0: none.
//   - rd.Drivers27 (1): the cars grown to their people (976 cars: up to x1.4, "Heaven.Car_<k>.D27"), their seat lowered and the driver leant
//     back before any shrinking of the body (never under 0.92), the lay-bys three tiles and a lot's bays along the street to take them
//     (decided with the streets' plan: a town planned before takes it when built again). 0: list 21's cars and bays.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Crc.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList27e, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDCarPaint27(TEXT("rd.CarPaint27"), 1,
		TEXT("Heaven's civilian cars, moving and parked, painted one of the palette's colours by their hash (1), or the pack's colour as before (0); parked cars take it when the town is built again"));
	TAutoConsoleVariable<int32> CVarRDJunk27(TEXT("rd.Junk27"), 1,
		TEXT("Junked vehicles in Heaven's back lots, yards and road ends (1), or none (0); taken when the town is built again"));
	TAutoConsoleVariable<int32> CVarRDDrivers27(TEXT("rd.Drivers27"), 1,
		TEXT("Heaven's cars grown to their people (976 cars) with three-tile bays (1), or list 21's cars and bays (0); taken when the town is planned again"));

	TAutoConsoleVariable<int32> CVarRDCarPaintParam27(TEXT("rd.CarPaintParam27"), 2,
		TEXT("Which of the car body's parameters the paint sets: 2 (default) Base Color Multiplier (CustomColor white), 0 the kind's own from 976 cars (CustomColor), 1 CustomColor, 3 both; taken by the next paint (RepaintCars27 or a rebuild). Round d27 measured the same car red against blue: CustomColor 0.8 apart (no paint seen), Base Color Multiplier 93.3"));

	TAutoConsoleVariable<int32> CVarRDTrafficHold27(TEXT("rd.TrafficHold27"), 0,
		TEXT("Heaven's moving cars held where they stand (1: for a test's pictures), or driving (0)"));

	const FIntPoint RDL27eDir4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };

	FString RDL27eBaseKind(FName Kind)
	{
		FString S = Kind.ToString();
		S.RemoveFromEnd(TEXT(".D27"));
		S.RemoveFromEnd(TEXT(".T34"));          // (the list of 2026-12-28, PR 6: its true size, the same paint)
		return S;
	}

	/** the slots of a "2,5" list */
	TArray<int32> RDL27eSlots(const FString& S)
	{
		TArray<FString> Parts; S.ParseIntoArray(Parts, TEXT(","));
		TArray<int32> Out;
		for (const FString& P : Parts) { const FString T = P.TrimStartAndEnd(); if (T.IsNumeric()) Out.Add(FCString::Atoi(*T)); }
		return Out;
	}
}

// ------------------------------------------------------------------------------------------------ the switches
bool ARDSection::Drivers27() const
{
	return CVarRDDrivers27.GetValueOnGameThread() != 0 && Generator && Generator->Piece(TEXT("Heaven.Car_1.D27")) != nullptr;
}

float ARDSection::BayCap27() const
{
	const float M = Generator ? Generator->TileSize : 300.f;
	return (bBays27 ? 3.f : 2.f) * M - 20.f;
}

FName ARDSection::CarKind27(int32 K) const
{
	const FName Base(*FString::Printf(TEXT("Heaven.Car_%d"), K));
	if (!bBays27 || !Generator) return Base;
	const FName Grown(*FString::Printf(TEXT("Heaven.Car_%d.D27"), K));
	const FRDPiece* P = Generator->Piece(Grown);
	return P && P->Mesh ? Grown : Base;
}

bool ARDSection::TrafficHeld27() const
{
	return CVarRDTrafficHold27.GetValueOnGameThread() != 0;
}

// ------------------------------------------------------------------------------------------------ the bays of the grown plan
void ARDSection::ParkBays27(TArray<FParkBay27>& Out) const
{
	Out.Reset();
	const float M = Generator->TileSize;
	for (const FPark19& Pk : Parks19)
	{
		if (!Runs19.IsValidIndex(Pk.Run)) continue;
		const FRun19& Ru = Runs19[Pk.Run];
		auto Tile = [&](int32 A, int32 C) { return Ru.bX ? FIntPoint(A, C) : FIntPoint(C, A); };
		const FVector Av = (TileWorld(Tile(Ru.S + 1, Ru.C0)) - TileWorld(Tile(Ru.S, Ru.C0))).GetSafeNormal2D();
		const FVector Cv = (TileWorld(Tile(Ru.S, Ru.C0 + 1)) - TileWorld(Tile(Ru.S, Ru.C0))).GetSafeNormal2D();
		const FVector Rp(-Av.Y, Av.X, 0.f);
		const FVector Ov = Cv * (float)Pk.Side;
		const int32 Dir = (Ov | Rp) > 0.f ? 1 : -1;
		const int32 Ck = Pk.Side > 0 ? Ru.C1 : Ru.C0 - 1, Cd = Pk.Side > 0 ? Ru.C1 + 1 : Ru.C0 - 2;
		auto Bay = [&](int32 A0, int32 Tiles, bool bLot, uint32 Hh, bool bTaken)
		{
			FParkBay27 B;
			FVector C = FVector::ZeroVector;
			for (int32 K = A0; K < A0 + Tiles; ++K) C += bLot ? (TileWorld(Tile(K, Ck)) + TileWorld(Tile(K, Cd))) * 0.5f : TileWorld(Tile(K, Ck));
			B.At = C / (float)FMath::Max(1, Tiles);
			B.Av = Av; B.Out = Ov; B.Yaw = (Av * (float)Dir).Rotation().Yaw;
			B.Len = Tiles * M; B.Cap = B.Len - 20.f; B.bLot = bLot; B.Hash = Hh; B.bTaken = bTaken; B.Run = Pk.Run; B.Dir = Dir;
			Out.Add(B);
		};
		if (!Pk.bLot)
		{
			// (a lay-by: its tiles together, along the street, heading as that side's lane; 19's hash and share)
			const uint32 Hh = HashCombine(GetTypeHash(Tile(Pk.A, Ck)), 0xCA75u);
			Bay(Pk.A, FMath::Max(1, Pk.B - Pk.A), false, Hh, Hh % 100u < 75u);
		}
		else
			// (a lot: a bay of three tiles along the street over both its rows, the car parallel in their middle; a shorter rest none)
			for (int32 A = Pk.A; A + 3 <= Pk.B; A += 3)
			{
				const uint32 Hh = HashCombine(GetTypeHash(Tile(A, Ck)), 0x7075u);
				Bay(A, 3, true, Hh, Hh % 100u < 67u);
			}
	}
}

// ------------------------------------------------------------------------------------------------ the paint
int32 ARDSection::PickColour27(uint32 Hash) const
{
	if (!Generator) return -1;
	const TArray<FLinearColor>& Pal = Generator->CarPalette27;
	if (Pal.Num() == 0) return -1;
	const TArray<float>& Wt = Generator->CarPaletteWeights27;
	float Sum = 0.f;
	for (int32 K = 0; K < Pal.Num(); ++K) Sum += Wt.IsValidIndex(K) ? FMath::Max(0.f, Wt[K]) : 1.f;
	if (Sum <= 0.f) return 0;
	// (a CRC of the hash: a hash times a constant keeps its own pattern (the facings' lesson, heaven.md))
	const uint32 H = FCrc::MemCrc32(&Hash, sizeof(Hash), 0x27E27u);
	float U = (float)(H % 100000u) / 100000.f * Sum;
	for (int32 K = 0; K < Pal.Num(); ++K)
	{
		U -= Wt.IsValidIndex(K) ? FMath::Max(0.f, Wt[K]) : 1.f;
		if (U < 0.f) return K;
	}
	return Pal.Num() - 1;
}

UMaterialInterface* ARDSection::Paint27(FName Kind, int32 Slot, int32 Colour)
{
	if (!Generator || !Generator->CarPalette27.IsValidIndex(Colour)) return nullptr;
	const int32 Mode = FMath::Clamp(CVarRDCarPaintParam27.GetValueOnGameThread(), 0, 3);
	const FString Key = FString::Printf(TEXT("%s#%d#%d#%d"), *Kind.ToString(), Slot, Colour, Mode);
	if (const TWeakObjectPtr<UMaterialInstanceDynamic>* W = Paints27.Find(Key)) if (W->IsValid()) return W->Get();
	const TObjectPtr<UMaterialInterface>* Base = Generator->CarPaintBase27.Find(FName(*FString::Printf(TEXT("%s#%d"), *Kind.ToString(), Slot)));
	if (!Base || !*Base) return nullptr;
	UMaterialInstanceDynamic* Mi = UMaterialInstanceDynamic::Create(*Base, this);
	if (!Mi) return nullptr;
	const FName* Prm = Generator->CarPaintParam27.Find(Kind);
	const FLinearColor C = Generator->CarPalette27[Colour];
	static const FName CustomP(TEXT("CustomColor")), MultP(TEXT("Base Color Multiplier"));
	// (the pack's car body: its colour mask tinted by CustomColor with "Use Color Mask" on and "Color From Array" off (976 cars); round c27
	// read no tint, in a box that was not on the car, so cars27 pictures each way the paint can be set: the kind's own parameter, the
	// Base Color Multiplier over the whole body texture (CustomColor white), and both)
	switch (Mode)
	{
	case 1: Mi->SetVectorParameterValue(CustomP, C); break;
	case 2: Mi->SetVectorParameterValue(CustomP, FLinearColor::White); Mi->SetVectorParameterValue(MultP, C); break;
	case 3: Mi->SetVectorParameterValue(CustomP, C); Mi->SetVectorParameterValue(MultP, C); break;
	default: Mi->SetVectorParameterValue(Prm ? *Prm : CustomP, C); break;
	}
	Paints27.Add(Key, Mi);
	return Mi;
}

int32 ARDSection::PaintCar27(UStaticMeshComponent* Body, FName Piece, uint32 Hash, int32 Force)
{
	if (!Body || !Generator || CVarRDCarPaint27.GetValueOnGameThread() == 0) return -1;
	const FName Kind(*RDL27eBaseKind(Piece));
	const FString* Sl = Generator->CarPaintSlots27.Find(Kind);
	if (!Sl) return -1;
	const int32 Col = Force >= 0 ? Force : PickColour27(Hash);
	if (Col < 0) return -1;
	int32 Done = 0;
	for (const int32 S : RDL27eSlots(*Sl))
		if (S >= 0 && S < Body->GetNumMaterials())
			if (UMaterialInterface* Mi = Paint27(Kind, S, Col)) { Body->SetMaterial(S, Mi); ++Done; }
	return Done > 0 ? Col : -1;
}

int32 ARDSection::ParkCar27(FName Piece, const FVector& At, float Yaw, uint32 Hash)
{
	const FRDPiece* P = Generator ? Generator->Piece(Piece) : nullptr;
	if (!P) return -1;
	const FName Kind(*RDL27eBaseKind(Piece));
	const FString* Sl = Generator->CarPaintSlots27.Find(Kind);
	const int32 Col = (CVarRDCarPaint27.GetValueOnGameThread() != 0 && Sl && P->Mesh) ? PickColour27(Hash) : -1;
	Parked27.Add(FString::Printf(TEXT("%s|%d|%.0f|%.0f"), *Piece.ToString(), Col, At.X, At.Y));
	if (Col < 0) { AddPieceAt(Piece, At, Yaw); return -1; }
	if (!bBuildStatic) return Col;
	// (its kind and colour in an instanced component of their own, as a piece in a material of its own (AddPiece's HismsMat))
	FTransform W = P->Adjust * FTransform(FRotator(0.f, Yaw, 0.f), At);
	if (bTownLiftOn && Generator->bTown)
	{
		const float Lz = TownLiftAt(FVector2D(At));
		if (Lz != 0.f) W.AddToTranslation(FVector(0, 0, Lz));
	}
	const FName Key(*FString::Printf(TEXT("%s#p27#%d"), *Piece.ToString(), Col));
	PendingMat.FindOrAdd(Key).Add(W);
	if (!HismsMat.Contains(Key))
	{
		UInstancedStaticMeshComponent* H = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, RF_Transactional);
		H->SetStaticMesh(P->Mesh);
		if (P->Material) for (int32 S = 0; S < P->Mesh->GetStaticMaterials().Num(); ++S) H->SetMaterial(S, P->Material);
		for (const int32 S : RDL27eSlots(*Sl))
			if (S >= 0 && S < P->Mesh->GetStaticMaterials().Num())
				if (UMaterialInterface* Mi = Paint27(Kind, S, Col)) H->SetMaterial(S, Mi);
		H->SetMobility(EComponentMobility::Static);
		H->SetupAttachment(RootComponent);
		H->SetCollisionProfileName(P->bCollision ? TEXT("BlockAll") : TEXT("NoCollision"));
		if (!P->bCollision) H->SetCanEverAffectNavigation(false);
		H->ComponentTags.Add(TEXT("HeavenParked27"));
		H->RegisterComponent();
		AddInstanceComponent(H);
		HismsMat.Add(Key, H);
	}
	++NumInstances;
	return Col;
}

// ------------------------------------------------------------------------------------------------ the drivers leant back
void ARDSection::Recline27(USkeletalMeshComponent* Sk, FName Piece) const
{
	if (!Sk || !Generator || !bBays27) return;
	const float* Th = Generator->CarRecline27.Find(Piece);
	if (!Th || *Th <= 0.f) return;
	// (about the hip, over the seat: the head goes back (-X, the cars' front +X) and down; the pitch after the body's own turn)
	const FTransform Rel = Sk->GetRelativeTransform();
	const float HipS = Generator->CarHip27 * (float)Rel.GetScale3D().Z;
	const FRotator Lean(*Th, 0.f, 0.f);
	const FVector Hip = Rel.GetLocation() + FVector(0, 0, HipS);
	const FVector Loc = Hip + Lean.RotateVector(FVector(0, 0, -HipS));
	const FQuat Q = FQuat(Lean) * Rel.GetRotation();
	Sk->SetRelativeTransform(FTransform(Q, Loc, Rel.GetScale3D()));
}

// ------------------------------------------------------------------------------------------------ the junked vehicles
void ARDSection::LayJunk27()
{
	Junk27Lines.Reset();
	if (!Generator || Generator->TownPlan != 5 || CVarRDJunk27.GetValueOnGameThread() == 0) return;
	TArray<FName> Pieces;
	for (const FName& Nm : Generator->JunkPieces27) if (const FRDPiece* P = Generator->Piece(Nm)) if (P->Mesh) Pieces.Add(Nm);
	if (Pieces.Num() == 0 || TownRoadMask.Num() != N * N) return;
	const float M = Generator->TileSize;
	auto Road = [&](const FIntPoint& T) { return !In(T) || TownRoadMask[Idx(T)] != 0 || ParkTiles19.Contains(Idx(T)); };
	auto Ground = [&](const FIntPoint& T) { return In(T) && Type[Idx(T)] == 2 && Owner[Idx(T)] == 1000 && !Blocked[Idx(T)] && !TownSquare.Contains(T) && !Road(T); };
	auto WorldDir = [&](const FIntPoint& T, const FIntPoint& D) { return (TileWorld(T + D) - TileWorld(T)).GetSafeNormal2D(); };
	// (every door's front, with the tiles round it)
	TArray<FIntPoint> Fronts;
	for (const FTownBld& B : TownBlds) Fronts.Add(B.DoorTile + RDL27eDir4[FMath::Clamp(B.DoorSide, 0, 3)]);
	// (the candidates: behind each building (the side away from its door), beside it, and past the ends of its streets; a heading along
	// the wall or the street)
	struct FCand { FVector At; FVector Along; FVector Away; float Off; uint32 H; };
	TArray<FCand> Cands;
	const uint32 TownH = HashCombine((uint32)Seed, 0x7A27u);
	for (int32 BI = 0; BI < TownBlds.Num(); ++BI)
	{
		const FTownBld& B = TownBlds[BI];
		if (BI == CastleBld) continue;
		const FVector C = (TileWorld(B.Min) + TileWorld(B.Max)) * 0.5f;
		const FIntPoint Dd = RDL27eDir4[FMath::Clamp(B.DoorSide, 0, 3)];
		const FVector Out = WorldDir(B.DoorTile, Dd);
		const FVector Across(-Out.Y, Out.X, 0.f);
		const FVector Ext = (TileWorld(B.Max) - TileWorld(B.Min)).GetAbs() * 0.5f + FVector(M * 0.5f, M * 0.5f, 0.f);
		const float EOut = (float)FMath::Abs(Ext.X * Out.X) + (float)FMath::Abs(Ext.Y * Out.Y), EAcross = (float)FMath::Abs(Ext.X * Across.X) + (float)FMath::Abs(Ext.Y * Across.Y);
		Cands.Add({ C - Out * EOut, Across, -Out, 0.f, HashCombine(TownH, (uint32)BI * 3u) });
		Cands.Add({ C + Across * EAcross, Out, Across, 0.f, HashCombine(TownH, (uint32)BI * 3u + 1u) });
		Cands.Add({ C - Across * EAcross, Out, -Across, 0.f, HashCombine(TownH, (uint32)BI * 3u + 2u) });
	}
	for (int32 Ri = 0; Ri < TownRoads.Num(); ++Ri)
	{
		const FIntRect& Rr = TownRoads[Ri];
		const bool bX = Rr.Width() >= Rr.Height();
		for (int32 E = 0; E < 2; ++E)
		{
			// (the tile past the end, in the street's middle)
			const FIntPoint T = bX ? FIntPoint(E == 0 ? Rr.Min.X - 1 : Rr.Max.X, (Rr.Min.Y + Rr.Max.Y - 1) / 2) : FIntPoint((Rr.Min.X + Rr.Max.X - 1) / 2, E == 0 ? Rr.Min.Y - 1 : Rr.Max.Y);
			if (!In(T)) continue;
			const FIntPoint D = bX ? FIntPoint(E == 0 ? -1 : 1, 0) : FIntPoint(0, E == 0 ? -1 : 1);
			const FVector Away = WorldDir(T, D);
			Cands.Add({ TileWorld(T) - Away * (M * 0.5f), FVector(-Away.Y, Away.X, 0.f), Away, 0.f, HashCombine(TownH, 0x10000u + (uint32)Ri * 2u + (uint32)E) });
		}
	}
	Cands.Sort([](const FCand& A, const FCand& B) { return A.H < B.H; });
	// (the quarters round the square's middle)
	const FVector Mid = TileWorld(FIntPoint((TownSquare.Min.X + TownSquare.Max.X) / 2, (TownSquare.Min.Y + TownSquare.Max.Y) / 2));
	int32 PerQ[4] = { 0, 0, 0, 0 };
	TArray<FVector> Laid;
	int32 Tried = 0;
	for (const FCand& Cd : Cands)
	{
		const int32 Q = (Cd.At.X >= Mid.X ? 1 : 0) + (Cd.At.Y >= Mid.Y ? 2 : 0);
		if (PerQ[Q] >= FMath::Max(0, Generator->JunkPerQuarter27)) continue;
		bool bNear = false;
		for (const FVector& L : Laid) if (FVector::Dist2D(L, Cd.At) < 1500.f) bNear = true;
		if (bNear) continue;
		++Tried;
		for (int32 K = 0; K < Pieces.Num(); ++K)
		{
			const FName Nm = Pieces[((Cd.H >> 4) + (uint32)K) % (uint32)Pieces.Num()];
			const FRDPiece* P = Generator->Piece(Nm);
			if (!P) continue;
			const float Len = (float)P->Size.X, Wid = (float)P->Size.Y;
			// (its middle out from the wall by half its width and 60 cm; turned off the wall's line a little by its hash)
			const FVector At = Cd.At + Cd.Away * (Wid * 0.5f + 60.f);
			const float Yaw = Cd.Along.Rotation().Yaw + (float)((int32)((Cd.H >> 20) % 31u) - 15) + ((Cd.H >> 9) & 1u ? 180.f : 0.f);
			const FRotator Ry(0.f, Yaw, 0.f);
			bool bOk = true;
			TSet<FIntPoint> Under;
			for (float X = -Len * 0.5f - 30.f; X <= Len * 0.5f + 30.f + 1.f && bOk; X += 50.f)
				for (float Y = -Wid * 0.5f - 30.f; Y <= Wid * 0.5f + 30.f + 1.f && bOk; Y += 50.f)
				{
					const FIntPoint T = WorldToLocal(At + Ry.RotateVector(FVector(FMath::Min(X, Len * 0.5f + 30.f), FMath::Min(Y, Wid * 0.5f + 30.f), 0.f)));
					if (!Ground(T)) bOk = false; else Under.Add(T);
				}
			// (a tile round its footprint clear of the streets and bays; two from every door's front)
			for (const FIntPoint& T : Under)
			{
				if (!bOk) break;
				for (int32 Dx = -1; Dx <= 1 && bOk; ++Dx) for (int32 Dy = -1; Dy <= 1 && bOk; ++Dy) if (In(T + FIntPoint(Dx, Dy)) && Road(T + FIntPoint(Dx, Dy))) bOk = false;
				for (const FIntPoint& F : Fronts) if (FMath::Max(FMath::Abs(F.X - T.X), FMath::Abs(F.Y - T.Y)) <= 2) { bOk = false; break; }
			}
			for (const FTownSpot& Sp : TownSpots) if (bOk && FVector::Dist2D(Sp.At, At) < FMath::Max(Len, Wid) * 0.5f + 150.f) bOk = false;
			if (!bOk) continue;
			AddPieceAt(Nm, At, Yaw);
			MarkBlocked(At, Yaw, FVector2D(Len + 20.f, Wid + 20.f), true);
			// (the nearest street or bay tile's edge)
			float Near = 1e9f;
			const FIntPoint C0 = WorldToLocal(At);
			for (int32 Dx = -8; Dx <= 8; ++Dx) for (int32 Dy = -8; Dy <= 8; ++Dy)
			{
				const FIntPoint T = C0 + FIntPoint(Dx, Dy);
				if (In(T) && Road(T)) Near = FMath::Min(Near, (float)FVector::Dist2D(TileWorld(T), At) - M * 0.5f);
			}
			Junk27Lines.Add(FString::Printf(TEXT("junk|%.0f|%.0f|%.0f|%.0f|%.0f|%s|%.0f|%d"), At.X, At.Y, Yaw, Len, Wid, *Nm.ToString(), Near, Q));
			Laid.Add(At); ++PerQ[Q];
			break;
		}
	}
	Junk27Lines.Add(FString::Printf(TEXT("junksum|%d|%d|%d"), Laid.Num(), Tried, Pieces.Num()));
	UE_LOG(LogRDList27e, Log, TEXT("RDLIST27E junk: %d laid of %d places tried, %d pieces"), Laid.Num(), Tried, Pieces.Num());
}

// ------------------------------------------------------------------------------------------------ for the tests
TArray<FString> ARDDungeonGenerator::GetCarPaints27() const
{
	TArray<FString> Out;
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S) return Out;
	int32 Cars = 0, Painted = 0;
	TSet<int32> Cols;
	for (int32 I = 0; I < S->Cars23.Num(); ++I)
	{
		const ARDSection::FCar23& Cr = S->Cars23[I];
		if (Cr.bBus) continue;
		const int32* Cp = S->CarColour27.Find(I); const int32 Col = Cp ? *Cp : -1;
		++Cars; if (Col >= 0) { ++Painted; Cols.Add(Col); }
		Out.Add(FString::Printf(TEXT("car|0|%s|%d|%.0f|%.0f"), *S->CarPiece27.FindRef(I).ToString(), Col, Cr.Pos.X, Cr.Pos.Y));
	}
	for (const FString& L : S->Parked27)
	{
		TArray<FString> F; L.ParseIntoArray(F, TEXT("|"), false);
		if (F.Num() < 4) continue;
		const int32 Col = FCString::Atoi(*F[1]);
		++Cars; if (Col >= 0) { ++Painted; Cols.Add(Col); }
		Out.Add(FString::Printf(TEXT("car|1|%s|%d|%s|%s"), *F[0], Col, *F[2], *F[3]));
	}
	Out.Insert(FString::Printf(TEXT("paint|%d|%d|%d"), Cars, Painted, Cols.Num()), 0);
	return Out;
}

int32 ARDDungeonGenerator::RepaintCars27(int32 Colour)
{
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S) return 0;
	int32 N_ = 0;
	for (int32 I = 0; I < S->Cars23.Num(); ++I)
	{
		ARDSection::FCar23& Cr = S->Cars23[I];
		UStaticMeshComponent* B = Cr.Body.Get();
		if (!B || Cr.bBus) continue;
		const int32 Col = S->PaintCar27(B, S->CarPiece27.FindRef(I), Cr.Seed, Colour);
		S->CarColour27.Add(I, Col);
		if (Col >= 0) ++N_;
	}
	return N_;
}

TArray<FString> ARDDungeonGenerator::GetJunk27() const
{
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	return S ? S->Junk27Lines : TArray<FString>();
}

TArray<FString> ARDDungeonGenerator::GetDrivers27() const
{
	TArray<FString> Out;
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S) return Out;
	// (the head bone: the first bone named for the head, not its end)
	auto HeadZ = [](const USkeletalMeshComponent* Sk) -> float
	{
		for (int32 B = 0; B < Sk->GetNumBones(); ++B)
		{
			const FString Nm = Sk->GetBoneName(B).ToString();
			if (Nm.Contains(TEXT("head"), ESearchCase::IgnoreCase) && !Nm.Contains(TEXT("end"), ESearchCase::IgnoreCase) && !Nm.Contains(TEXT("top"), ESearchCase::IgnoreCase))
				return (float)Sk->GetBoneLocation(Sk->GetBoneName(B)).Z;
		}
		return (float)Sk->Bounds.GetBox().Max.Z;
	};
	for (int32 I = 0; I < S->Cars23.Num(); ++I)
	{
		const ARDSection::FCar23& Cr = S->Cars23[I];
		const USkeletalMeshComponent* Sk = Cr.Driver.Get();
		const USceneComponent* Pv = Cr.C.Get();
		if (!Sk || !Pv) continue;
		const FName Kind = S->CarPiece27.FindRef(I);
		const float Road = (float)Pv->GetComponentLocation().Z - 2.f;
		const float DefS = Townsfolk.IsValidIndex(Cr.DriverDef) ? Townsfolk[Cr.DriverDef].Scale : 1.f;
		const float* Roof = CarRoof27.Find(Kind);
		const float* Rc = CarRecline27.Find(Kind);
		Out.Add(FString::Printf(TEXT("driver|%d|%s|%.3f|%.3f|%s|%.1f|%.1f|%.1f|%d"), I, *Kind.ToString(), (float)Sk->GetComponentScale().Z, DefS,
			Sk->GetSkeletalMeshAsset() ? *Sk->GetSkeletalMeshAsset()->GetPathName() : TEXT(""), HeadZ(Sk) - Road, Roof ? *Roof : -1.f, Rc && S->bBays27 ? *Rc : 0.f, Cr.bBus ? 1 : 0));
	}
	for (const TObjectPtr<ARDTownsfolk>& F : TownPeople)
	{
		if (!F) continue;
		const USkeletalMeshComponent* Sk = F->FindComponentByClass<USkeletalMeshComponent>();
		if (!Sk || !Sk->GetSkeletalMeshAsset()) continue;
		Out.Add(FString::Printf(TEXT("folk|%s|%.3f"), *Sk->GetSkeletalMeshAsset()->GetPathName(), (float)Sk->GetComponentScale().Z));
	}
	return Out;
}
