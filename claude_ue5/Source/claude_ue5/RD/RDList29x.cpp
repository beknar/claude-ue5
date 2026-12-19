// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 13b: the volcanic biomes' ash, embers,
// burned land and burning houses. Everything behind rd.Lava29 (PR 13a's switch, RDList29l.cpp; 0: list 28's volcanoes unchanged).
//
//   the ash       Ash29System (978 ash: the first of SourceArt/list29/ash29.json's candidates found) laid on cells round her (ash_cell_m,
//                 within ash_reach_m), a cell kept by a draw of its own against the volcanic biomes' share of the blend at its spot (the
//                 cones, calderas and lava fields; ash_share_lo to ash_share_hi eased to 0..1) times rd.Ash29: thick in the middle of a
//                 volcano, thinning at its edge, none outside. ash_z_m over the ground, so the flakes fall past her.
//   the embers    Embers29System at the nearest lava points (PR 13a's rivers and pools, a world made with them) within ember_reach_m of
//                 her, ember_apart_m apart, ember_max at most.
//   burned land   the plants are data: 978 burned appends the dead trees, dead bushes and burned grass to the volcanic biomes' foliage
//                 (FRDWildFoliage::Lava29 1: laid only with the switch on) and marks their green entries (Lava29 2: with the switch on kept
//                 at Lava29Keep of their plants by a draw of their own), read by each chunk's job as it is asked (FRDWChunkData::Lava29,
//                 RDWildLava29Lays / RDWildLava29Thinned beside the jungle's). Appended, never inserted: every other entry's draws stay.
//   the places    after a wild place is laid (SpawnWildPlaces' hook, BurnWildPlace29) where the volcanic share at its middle is 0.5 or
//                 more: the wooden slots of its new props (their materials' names against Burnt29Words) charred in Burnt29Material
//                 (978 ash: House Forge's MI_Wood_Burnt; none: WildSceneryMats' m13_burnt), charred beams (list 18's t18_beam#
//                 pieces) strewn round a village's, a house's, a ruin's or a camp's middle by a stream of its own (the place's other
//                 draws unchanged), on level ground or a terrace's pad (a village's square is its pad: refused on every terrace, run
//                 i29c's Grayholt laid none), never on a terrace's ramp or wall band, and rd.Lava29Burning of its houses burning: their
//                 fire spots (two of its windows, measured holes
//                 (WindowHoles18) or its walls' middles, and its roof) recorded with the place.
//   the fires     HouseFire29System (978 ash: VolcanoLand's NS_FireLoop, else a fire loop of the project's) at the nearest
//                 rd.Lava29Fires spots within rd.Lava29FireM of her, pooled; rd.Lava29FireLights point lights (no shadow) at the nearest
//                 burning houses.
// Every place is a pure function of the world's seed and the cell or the place's id; nothing is laid inside a town's walls.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDMistward.h"
#include "RD/RDSection.h"          // (RDLaySane23)
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstance.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList29x, Log, All);

namespace
{
	TAutoConsoleVariable<float> CVarRDAsh29(TEXT("rd.Ash29"), 1.f,
		TEXT("The volcanic biomes' ash falling round her and the embers over the lava: their density's scale (1; 0 none). Behind rd.Lava29"));
	TAutoConsoleVariable<float> CVarRDLava29Burning(TEXT("rd.Lava29Burning"), 0.35f,
		TEXT("The share of the burned land's houses that burn (0 to 1), drawn by each house's place; the places laid after a change take it (rd.Wild drop or a walk)"));
	TAutoConsoleVariable<int32> CVarRDLava29Fires(TEXT("rd.Lava29Fires"), 12, TEXT("How many of the burning houses' fires are laid round her at most (0: none)"));
	TAutoConsoleVariable<float> CVarRDLava29FireM(TEXT("rd.Lava29FireM"), 60.f, TEXT("The burning houses' fires are laid within this of her (m)"));
	TAutoConsoleVariable<int32> CVarRDLava29FireLights(TEXT("rd.Lava29FireLights"), 3, TEXT("How many point lights (no shadow) the nearest burning houses light the ground with (0: none)"));

	const FName RDL29xAshTag(TEXT("RDAsh29"));
	const FName RDL29xEmberTag(TEXT("RDEmbers29"));
	const FName RDL29xFireTag(TEXT("RDHouseFire29"));

	FORCEINLINE bool RDL29xVolcanic(int32 Shape) { return Shape == ERDWShape::Volcano || Shape == ERDWShape::Caldera || Shape == ERDWShape::LavaField; }

	/** the volcanic biomes' share of the blend at a point (m): the sample's two biomes by their weights */
	float RDL29xVolcShare(const FRDWildWorld& W, double X, double Y, FRDWSample& S)
	{
		W.Sample(X, Y, S, false);
		float Share = 0.f;
		if (W.Biomes.IsValidIndex(S.Biome) && RDL29xVolcanic((int32)W.Biomes[S.Biome].Shape)) Share += S.W1;
		if (S.Biome2 != S.Biome && W.Biomes.IsValidIndex(S.Biome2) && RDL29xVolcanic((int32)W.Biomes[S.Biome2].Shape)) Share += 1.f - S.W1;
		return FMath::Clamp(Share, 0.f, 1.f);
	}

	/** a number of the generator's Ash29Fx lines ("<name>=<value>"), its default when it has none */
	float RDL29xNum(const TArray<FString>& Lines, const TCHAR* Name, float Default)
	{
		for (const FString& L : Lines)
		{
			FString K, V;
			if (L.Split(TEXT("="), &K, &V) && K.TrimStartAndEnd().Equals(Name, ESearchCase::IgnoreCase)) return FCString::Atof(*V.TrimStartAndEnd());
		}
		return Default;
	}

	/** a cell's key (its kind in the top bits) */
	uint64 RDL29xKey(int32 Kind, int32 I, int32 J) { return (uint64(Kind + 1) << 60) ^ (uint64(uint32(I)) << 30) ^ uint64(uint32(J) & 0x3FFFFFFFu); }

	FORCEINLINE double RDL29xSegDist(const FVector2D& P, const FVector2D& A, const FVector2D& B, double& T)
	{
		const FVector2D Ab = B - A;
		const double L2 = Ab.SizeSquared();
		T = L2 > 1e-9 ? FMath::Clamp(FVector2D::DotProduct(P - A, Ab) / L2, 0.0, 1.0) : 0.0;
		return FVector2D::Distance(P, A + Ab * T);
	}

	/** whether a material is wood by its name, its parent's or its base material's (the words of Burnt29Words, lower case) */
	bool RDL29xWoody(const UMaterialInterface* Mi, const TArray<FString>& Words)
	{
		if (!Mi || Words.Num() == 0) return false;
		TArray<FString> Names;
		Names.Add(Mi->GetName().ToLower());
		if (const UMaterialInstance* Mn = Cast<UMaterialInstance>(Mi)) if (Mn->Parent) Names.Add(Mn->Parent->GetName().ToLower());
		if (const UMaterial* Base = Mi->GetMaterial()) Names.Add(Base->GetName().ToLower());
		for (const FString& N : Names)
			for (const FString& Wd : Words)
				if (!Wd.IsEmpty() && N.Contains(Wd.ToLower())) return true;
		return false;
	}

	/** a spot of an effect: its key, its place (cm, world), its distance from her (m squared), its scale and yaw */
	struct FRDL29xSpot { uint64 Key = 0; FVector P = FVector::ZeroVector; double D2 = 0.0; float Scale = 1.f; float Yaw = 0.f; };

	/** (run h29c's crash: the renderer's DoubleFloat origin ensure and InverseFast on a non-invertible matrix) a place and scale an effect, a
	 *  light or a fire spot may take: RDLaySane23's (finite, within 1e9 cm, the scale 1 % or more) and a finite yaw */
	FORCEINLINE bool RDL29xSane(const FVector& P, float Scale, float Yaw = 0.f)
	{
		return RDLaySane23(P, FVector(Scale)) && FMath::IsFinite(Yaw);
	}
}

/** PR 13b's state in play: the burned places laid (by their ids) and their fire spots, the pools' keys, the last tick's readings */
struct FRDAsh29Rt
{
	struct FSpot { FVector P = FVector::ZeroVector; bool bRoof = false; };
	struct FPlace
	{
		TWeakObjectPtr<ARDWildChunk> Chunk;
		TWeakObjectPtr<UStaticMeshComponent> First;          // (its first prop: gone, the place is gone)
		FIntPoint Coord = FIntPoint::ZeroValue;
		FVector2D At = FVector2D::ZeroVector;
		FString Kind;
		int32 Charred = 0, Slots = 0, Beams = 0, Houses = 0, Burning = 0, Holes = 0;
		int32 BeamPieces = 0, BeamTries = 0, BeamRamp = 0, BeamOther = 0;          // (the beams' pieces found, drawn, refused on a ramp, refused else)
		TArray<FSpot> Spots;
		TArray<FVector> Lights;          // (one a burning house)
	};
	TMap<int32, FPlace> Places;
	TArray<uint64> AshKey, EmberKey, FireKey;
	double Next = 0.0;
	FVector2D Last = FVector2D(1e12, 1e12);
	int32 LastSw = -1;
	uint32 LastCfg = 0;
	bool bWarmed = false, bWarnedAsh = false, bWarnedFire = false, bWarnedBad = false;
	int32 Refused = 0;          // (spots, lights and fire spots refused by RDL29xSane: logged once, counted)
	float Share = 0.f, LavaNearM = -1.f;
	int32 AshOn = 0, EmbersOn = 0, FiresOn = 0, LightsOn = 0, Laid = 0;
	bool AnyLaid() const
	{
		auto Any = [](const TArray<uint64>& K) { return K.ContainsByPredicate([](uint64 V) { return V != 0; }); };
		return Any(AshKey) || Any(EmberKey) || Any(FireKey) || LightsOn > 0;
	}
};

void ARDDungeonGenerator::ReleaseWildAsh29()
{
	if (!WildAsh29Rt.IsValid()) return;
	FRDAsh29Rt& Rt = *WildAsh29Rt;
	auto Off = [](TArray<TObjectPtr<UNiagaraComponent>>& Pool, TArray<uint64>& Keys)
	{
		for (int32 I = 0; I < Pool.Num(); ++I)
		{
			if (Keys.IsValidIndex(I)) Keys[I] = 0;
			if (UNiagaraComponent* C = Pool[I]) { C->Deactivate(); C->SetVisibility(false); }
		}
	};
	Off(Ash29Pool, Rt.AshKey); Off(Embers29Pool, Rt.EmberKey); Off(HouseFire29Pool, Rt.FireKey);
	for (UPointLightComponent* Lt : HouseFire29Lights) if (Lt && Lt->IsVisible()) Lt->SetVisibility(false);
	Rt.AshOn = Rt.EmbersOn = Rt.FiresOn = Rt.LightsOn = 0;
}

void ARDDungeonGenerator::ForgetWildAsh29Places()
{
	if (WildAsh29Rt.IsValid()) WildAsh29Rt->Places.Empty();
}

void ARDDungeonGenerator::BurnWildPlace29(ARDWildChunk* C, const FRDWildPlace& P, int32 Props0, int32 Houses0)
{
	if (!WildAsh29Rt.IsValid()) WildAsh29Rt = MakeShared<FRDAsh29Rt, ESPMode::ThreadSafe>();
	FRDAsh29Rt& Rt = *WildAsh29Rt;
	Rt.Places.Remove(P.Id);          // (a chunk made again lays its places again)
	if (!C || !Wild.IsValid() || !Wild->bReady || RDLava29Switch() == 0) return;
	const FRDWildWorld& W = *Wild;
	FRDWSample S0;
	const float Share = RDL29xVolcShare(W, P.At.X, P.At.Y, S0);
	if (Share < 0.5f) return;
	FRDAsh29Rt::FPlace Pl;
	Pl.Chunk = C; Pl.Coord = C->Coord; Pl.At = P.At; Pl.Kind = P.Kind;
	UMaterialInterface* Burnt = Burnt29Material.Get();
	if (!Burnt) if (const TObjectPtr<UMaterialInterface>* Mi = WildSceneryMats.Find(FName(TEXT("m13_burnt")))) Burnt = Mi->Get();
	// ---- its new props' wooden slots charred
	const int32 N1 = C->PlaceProps.Num();
	for (int32 K = FMath::Max(0, Props0); K < N1; ++K)
	{
		UStaticMeshComponent* Sm = C->PlaceProps[K];
		if (!Sm) continue;
		if (!Pl.First.IsValid()) Pl.First = Sm;
		if (!Burnt) continue;
		bool bAny = false;
		for (int32 Si = 0; Si < Sm->GetNumMaterials(); ++Si)
		{
			UMaterialInterface* Mi = Sm->GetMaterial(Si);
			if (!Mi || Mi == Burnt || !RDL29xWoody(Mi, Burnt29Words)) continue;
			Sm->SetMaterial(Si, Burnt); ++Pl.Slots; bAny = true;
		}
		if (bAny) ++Pl.Charred;
	}
	// ---- charred beams strewn round its middle (a stream of its own: the place's other draws are made already)
	const bool bStrewn = P.Kind == TEXT("village") || P.Kind == TEXT("house") || P.Kind == TEXT("ruins") || P.Kind == TEXT("camp");
	FRandomStream R((int32)FRDWildWorld::Hash(P.Id, 2913, W.Seed));
	auto InHouse = [&](const FVector2D& Pm)
	{
		for (int32 H = FMath::Max(0, Houses0); H < C->Houses.Num(); ++H)
		{
			const ARDWildChunk::FHouse& Hs = C->Houses[H];
			const FVector2D D = Pm * 100.0 - FVector2D(Hs.C.X, Hs.C.Y);
			const FVector2D Lc = D.GetRotated(-Hs.Yaw);
			if (FMath::Abs(Lc.X) < Hs.H.X + 150.f && FMath::Abs(Lc.Y) < Hs.H.Y + 150.f) return true;
		}
		return false;
	};
	TArray<UStaticMesh*> Beams; WildPiecesOf(TEXT("t18_beam#"), Beams);
	Pl.BeamPieces = Beams.Num();
	if (bStrewn && Beams.Num() > 0)
	{
		const int32 Nb = R.RandRange(FMath::RoundToInt(RDL29xNum(Ash29Fx, TEXT("beams_min"), 4.f)), FMath::Max(1, FMath::RoundToInt(RDL29xNum(Ash29Fx, TEXT("beams_max"), 8.f))));
		Pl.BeamTries = Nb;
		const float Rmin = RDL29xNum(Ash29Fx, TEXT("beams_r0_m"), 3.f), Rmax = RDL29xNum(Ash29Fx, TEXT("beams_r1_m"), 14.f);
		for (int32 I = 0; I < Nb; ++I)
		{
			UStaticMesh* M = Beams[R.RandRange(0, Beams.Num() - 1)];
			const float A = R.FRandRange(0.f, 2.f * PI), D = R.FRandRange(Rmin, Rmax);
			const float Yaw = R.FRandRange(0.f, 360.f), Pitch = R.FRandRange(-12.f, 12.f), Roll = R.FRandRange(-12.f, 12.f);
			const FVector2D At = P.At + FVector2D(FMath::Cos(A), FMath::Sin(A)) * D;
			FRDWSample Q; W.Sample(At.X, At.Y, Q, false);
			// (a terrace's pad (Terrace 1: a village's square, 24 m across round its middle, where most of a village's beams fall) is level
			// ground; its ramps and wall bands (between 0 and 1) are not. Refused on any terrace, a village laid none (run i29c))
			if (Q.Terrace > 0.f && Q.Terrace < 1.f) { ++Pl.BeamRamp; continue; }
			if (Q.WaterKind != 0 || Q.Road > 0.3f || InHouse(At) || (W.bLava29 && W.LavaAt29(At.X, At.Y, 1.5f))) { ++Pl.BeamOther; continue; }
			const float* Ks = WildPieceScale.Find(FName(*M->GetName()));
			if (UStaticMeshComponent* Bm = LayRuinPiece(C, M, FVector(At.X * 100.0, At.Y * 100.0, 15.0), FRotator(Pitch, Yaw, Roll), FVector(Ks ? *Ks : 1.f), 5.f, false))
			{
				if (Burnt) for (int32 Si = 0; Si < Bm->GetNumMaterials(); ++Si) Bm->SetMaterial(Si, Burnt);
				if (!Pl.First.IsValid()) Pl.First = Bm;
				++Pl.Beams;
			}
			else ++Pl.BeamOther;
		}
	}
	// ---- a share of its houses burning: their windows' and roof's fire spots
	const float Burning = FMath::Clamp(CVarRDLava29Burning.GetValueOnGameThread(), 0.f, 1.f);
	for (int32 H = FMath::Max(0, Houses0); H < C->Houses.Num(); ++H)
	{
		const ARDWildChunk::FHouse& Hs = C->Houses[H];
		++Pl.Houses;
		const int32 Hx = FMath::FloorToInt(Hs.C.X / 100.0), Hy = FMath::FloorToInt(Hs.C.Y / 100.0);
		if (FRDWildWorld::Rand01(Hx, Hy, W.Seed + 0x2915u) >= Burning) continue;
		++Pl.Burning;
		// (its mesh's component: the one of its mesh among the place's new props nearest its middle)
		UStaticMeshComponent* Body = nullptr; double Bd = 800.0 * 800.0;
		for (int32 K = FMath::Max(0, Props0); K < C->PlaceProps.Num(); ++K)
		{
			UStaticMeshComponent* Sm = C->PlaceProps[K];
			if (!Sm || Sm->IsA<UInstancedStaticMeshComponent>() || !Sm->GetStaticMesh() || Sm->GetStaticMesh()->GetName() != Hs.Of) continue;
			const double D2 = FVector::DistSquared2D(Sm->GetComponentLocation(), Hs.C);
			if (D2 < Bd) { Bd = D2; Body = Sm; }
		}
		TArray<FVector> Wins;
		if (Body)
		{
			// (a house mesh's openings (WindowHoles18) in its own frame on a side, as RDList18b.cpp boards them: the side turned so its way
			// out is X; the point 25 cm inside the reveal's inner face, at the hole's middle less 20 cm)
			TArray<FBox> Hb; TArray<int32> Sides;
			HolesOf18(FName(*Body->GetStaticMesh()->GetPathName()), Hb, &Sides);
			const FTransform Bx = Body->GetComponentTransform();
			for (int32 K = 0; K < Hb.Num() && Sides.IsValidIndex(K); ++K)
			{
				const float Yaw = Sides[K] == 1 ? 0.f : Sides[K] == 2 ? 180.f : Sides[K] == 3 ? 90.f : -90.f;
				const bool bNeg = Sides[K] == 2 || Sides[K] == 4, bFlip = Sides[K] == 2 || Sides[K] == 3;
				const float Xa = (float)Hb[K].Min.X * (bNeg ? -1.f : 1.f), Xb = (float)Hb[K].Max.X * (bNeg ? -1.f : 1.f);
				const float U0 = bFlip ? -(float)Hb[K].Max.Y : (float)Hb[K].Min.Y, U1 = bFlip ? -(float)Hb[K].Min.Y : (float)Hb[K].Max.Y;
				const FTransform Fr = FTransform(FRotator(0.f, Yaw, 0.f)) * Bx;
				Wins.Add(Fr.TransformPosition(FVector(FMath::Min(Xa, Xb) - 25.f, (U0 + U1) * 0.5f, (Hb[K].Min.Z + Hb[K].Max.Z) * 0.5f - 20.f)));
			}
			Pl.Holes += Wins.Num();
		}
		if (Wins.Num() == 0)
		{
			// (no measured holes: the middles of two of its walls, 40 cm inside, 1.5 m over its floor)
			const FVector Fw = FRotator(0.f, Hs.Yaw, 0.f).Vector(), Rt2 = FRotator(0.f, Hs.Yaw + 90.f, 0.f).Vector();
			const FVector Base(Hs.C.X, Hs.C.Y, Hs.C.Z + 150.f);
			Wins.Add(Base + Fw * FMath::Max(0.f, Hs.H.X - 40.f));
			Wins.Add(Base - Rt2 * FMath::Max(0.f, Hs.H.Y - 40.f));
		}
		// (two windows by a draw of the house's own)
		const int32 W0 = FMath::FloorToInt(FRDWildWorld::Rand01(Hx, Hy, W.Seed + 0x2916u) * Wins.Num()) % Wins.Num();
		Pl.Spots.Add({ Wins[W0], false });
		if (Wins.Num() > 1) Pl.Spots.Add({ Wins[(W0 + 1 + Wins.Num() / 2) % Wins.Num()], false });
		// (the roof: over its body's box, a little below its top)
		FVector Roof(Hs.C.X, Hs.C.Y, Hs.C.Z + 450.f);
		if (Body)
		{
			const FBoxSphereBounds& B = Body->Bounds;
			const float Ox = (FRDWildWorld::Rand01(Hx, Hy, W.Seed + 0x2917u) - 0.5f) * 0.6f * (float)B.BoxExtent.X;
			const float Oy = (FRDWildWorld::Rand01(Hx, Hy, W.Seed + 0x2918u) - 0.5f) * 0.6f * (float)B.BoxExtent.Y;
			Roof = FVector(B.Origin.X + Ox, B.Origin.Y + Oy, B.Origin.Z + B.BoxExtent.Z * 0.6f);
		}
		Pl.Spots.Add({ Roof, true });
		Pl.Lights.Add(Roof + FVector(0.f, 0.f, 80.f));
	}
	// (a spot or light from a box or hole that is not finite is never kept: it would lay an effect or a light there)
	const int32 Sp0 = Pl.Spots.Num(), Lt0 = Pl.Lights.Num();
	Pl.Spots.RemoveAll([](const FRDAsh29Rt::FSpot& Sq) { return !RDL29xSane(Sq.P, 1.f); });
	Pl.Lights.RemoveAll([](const FVector& Lq) { return !RDL29xSane(Lq, 1.f); });
	if (Pl.Spots.Num() != Sp0 || Pl.Lights.Num() != Lt0)
	{
		Rt.Refused += (Sp0 - Pl.Spots.Num()) + (Lt0 - Pl.Lights.Num());
		if (!Rt.bWarnedBad)
		{
			Rt.bWarnedBad = true;
			UE_LOG(LogRDList29x, Warning, TEXT("RDASH29 refused %d fire spots and %d lights of %s (%s) at (%.0f, %.0f) m: a place not finite or out of the world"),
				Sp0 - Pl.Spots.Num(), Lt0 - Pl.Lights.Num(), *P.Name, *P.Kind, P.At.X, P.At.Y);
		}
	}
	UE_LOG(LogRDList29x, Verbose, TEXT("RDBURN29 %s (%s) share %.2f: %d props charred (%d slots), %d beams (%d drawn of %d pieces, %d on a ramp, %d refused else), %d of %d houses burning, %d spots"),
		*P.Name, *P.Kind, Share, Pl.Charred, Pl.Slots, Pl.Beams, Pl.BeamTries, Pl.BeamPieces, Pl.BeamRamp, Pl.BeamOther, Pl.Burning, Pl.Houses, Pl.Spots.Num());
	Rt.Places.Add(P.Id, MoveTemp(Pl));
	Rt.Next = 0.0;          // (its fires laid at the next tick)
}

void ARDDungeonGenerator::TickWildAsh29(float Dt, const FVector2D& Her)
{
	if (!WildAsh29Rt.IsValid()) WildAsh29Rt = MakeShared<FRDAsh29Rt, ESPMode::ThreadSafe>();
	FRDAsh29Rt& Rt = *WildAsh29Rt;
	UWorld* World = GetWorld();
	if (!World || !Wild.IsValid() || !Wild->bReady) { if (Rt.AnyLaid()) ReleaseWildAsh29(); return; }
	UNiagaraSystem* FireSys = HouseFire29System ? HouseFire29System.Get() : WildFireFx.Get();
#if WITH_EDITORONLY_DATA
	// (in the editor a pack's effect shows nothing while it compiles, its first time in a session: asked for now)
	if (!Rt.bWarmed)
	{
		Rt.bWarmed = true;
		int32 N = 0;
		for (UNiagaraSystem* Sys : { Ash29System.Get(), Embers29System.Get(), FireSys }) if (Sys) { Sys->RequestCompile(false); ++N; }
		if (N) UE_LOG(LogRDList29x, Log, TEXT("RDASH29 %d effects asked to compile"), N);
	}
#endif
	const int32 Sw = RDLava29Switch();
	const float Scale = FMath::Clamp(CVarRDAsh29.GetValueOnGameThread(), 0.f, 4.f);
	const int32 MaxFires = FMath::Clamp(CVarRDLava29Fires.GetValueOnGameThread(), 0, 64);
	const float FireM = FMath::Clamp(CVarRDLava29FireM.GetValueOnGameThread(), 5.f, 300.f);
	const int32 MaxLights = FMath::Clamp(CVarRDLava29FireLights.GetValueOnGameThread(), 0, 16);
	const bool bOn = Sw != 0 && !bInTownWalls;
	if (!bOn)
	{
		if (Rt.AnyLaid()) ReleaseWildAsh29();
		Rt.LastSw = Sw; Rt.Share = 0.f; Rt.LavaNearM = -1.f;
		return;
	}
	// (twice a second, or at once when she has moved 6 m, a place was laid or a switch changed)
	const uint32 Cfg = HashCombineFast(HashCombineFast(GetTypeHash(Scale), GetTypeHash(MaxFires)), HashCombineFast(GetTypeHash(FireM), GetTypeHash(MaxLights)));
	const double Now = World->GetRealTimeSeconds();
	const bool bMoved = FVector2D::DistSquared(Her, Rt.Last) > 36.0;
	if (!bMoved && Now < Rt.Next && Sw == Rt.LastSw && Cfg == Rt.LastCfg) return;
	Rt.Next = Now + 0.5; Rt.Last = Her; Rt.LastSw = Sw; Rt.LastCfg = Cfg;
	const FRDWildWorld& W = *Wild;
	const uint32 Seed = W.Seed;
	USceneComponent* Root = GetRootComponent();
	{
		FRDWSample Here;
		Rt.Share = RDL29xVolcShare(W, Her.X, Her.Y, Here);
	}
	// (the places whose chunk is gone, made for another cell or whose props are gone)
	for (auto It = Rt.Places.CreateIterator(); It; ++It)
	{
		const ARDWildChunk* C = It->Value.Chunk.Get();
		if (!IsValid(C) || C->Coord != It->Value.Coord || (It->Value.First.IsExplicitlyNull() ? false : !It->Value.First.IsValid())) It.RemoveCurrent();
	}
	// a pool of effects laid at the wanted spots (one let go is hidden and laid again elsewhere)
	auto Lay = [this, Root, &Rt](TArray<TObjectPtr<UNiagaraComponent>>& Pool, TArray<uint64>& Keys, UNiagaraSystem* Sys, const TArray<FRDL29xSpot>& Want, FName Tag) -> int32
	{
		TSet<uint64> Keep; for (const FRDL29xSpot& S : Want) Keep.Add(S.Key);
		for (int32 I = 0; I < Keys.Num(); ++I)
			if (Keys[I] != 0 && !Keep.Contains(Keys[I]))
			{
				Keys[I] = 0;
				if (UNiagaraComponent* C = Pool.IsValidIndex(I) ? Pool[I].Get() : nullptr) { C->Deactivate(); C->SetVisibility(false); }
			}
		for (const FRDL29xSpot& S : Want)
		{
			if (!Sys || Keys.Contains(S.Key)) continue;
			if (!RDL29xSane(S.P, S.Scale, S.Yaw))
			{
				++Rt.Refused;
				if (!Rt.bWarnedBad)
				{
					Rt.bWarnedBad = true;
					UE_LOG(LogRDList29x, Warning, TEXT("RDASH29 refused a %s effect at (%f, %f, %f) cm, scale %f, yaw %f: not finite, out of the world or a scale under 1 %%"),
						*Tag.ToString(), S.P.X, S.P.Y, S.P.Z, S.Scale, S.Yaw);
				}
				continue;
			}
			int32 Free = Keys.IndexOfByKey(uint64(0));
			if (Free == INDEX_NONE)
			{
				UNiagaraComponent* C = NewObject<UNiagaraComponent>(this, NAME_None, RF_Transient);
				if (Root) C->SetupAttachment(Root);
				C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true);
				C->SetAutoActivate(false);
				C->SetAsset(Sys);
				C->ComponentTags.Add(Tag);
				C->RegisterComponent();
				Pool.Add(C); Free = Keys.Add(0);
			}
			UNiagaraComponent* C = Pool[Free];
			if (!C) continue;
			if (C->GetAsset() != Sys) C->SetAsset(Sys);
			C->SetWorldLocationAndRotation(S.P, FRotator(0.f, S.Yaw, 0.f));
			C->SetWorldScale3D(FVector(S.Scale));
			C->SetVisibility(true);
			C->Activate(true);
			Keys[Free] = S.Key;
		}
		int32 On = 0; for (const uint64 K : Keys) On += K != 0;
		return On;
	};

	// ---- the ash: cells round her, a spot each by its hash, kept by the volcanic share there
	{
		TArray<FRDL29xSpot> Want;
		if (Ash29System && Scale > 0.f)
		{
			const double Cell = FMath::Max(6.f, RDL29xNum(Ash29Fx, TEXT("ash_cell_m"), 18.f)), Reach = FMath::Clamp(RDL29xNum(Ash29Fx, TEXT("ash_reach_m"), 40.f), 10.f, 150.f);
			const float Lo = RDL29xNum(Ash29Fx, TEXT("ash_share_lo"), 0.3f), Hi = RDL29xNum(Ash29Fx, TEXT("ash_share_hi"), 0.8f);
			const float Zm = RDL29xNum(Ash29Fx, TEXT("ash_z_m"), 7.f), Sc = RDL29xNum(Ash29Fx, TEXT("ash_scale"), 1.f);
			const int32 I0 = FMath::FloorToInt((Her.X - Reach) / Cell), I1 = FMath::FloorToInt((Her.X + Reach) / Cell);
			const int32 J0 = FMath::FloorToInt((Her.Y - Reach) / Cell), J1 = FMath::FloorToInt((Her.Y + Reach) / Cell);
			for (int32 I = I0; I <= I1; ++I)
				for (int32 J = J0; J <= J1; ++J)
				{
					const double X = (I + 0.15 + 0.7 * FRDWildWorld::Rand01(I, J, Seed + 0x29A1u)) * Cell, Y = (J + 0.15 + 0.7 * FRDWildWorld::Rand01(I, J, Seed + 0x29A2u)) * Cell;
					const double D2 = FMath::Square(X - Her.X) + FMath::Square(Y - Her.Y);
					if (D2 > Reach * Reach) continue;
					FRDWSample S;
					const float Sh = RDL29xVolcShare(W, X, Y, S);
					const float Pk = FMath::Clamp((Sh - Lo) / FMath::Max(0.05f, Hi - Lo), 0.f, 1.f) * Scale;
					if (Pk <= 0.f || FRDWildWorld::Rand01(I, J, Seed + 0x29A3u) >= Pk) continue;
					const float Hm = S.WaterKind != 0 ? FMath::Max(S.H, S.Water) : S.H;
					FRDL29xSpot Sp; Sp.Key = RDL29xKey(0, I, J); Sp.P = FVector(X * 100.0, Y * 100.0, W.ToZ(Hm) + Zm * 100.f); Sp.D2 = D2; Sp.Scale = Sc;
					Sp.Yaw = FRDWildWorld::Rand01(I, J, Seed + 0x29A4u) * 360.f;
					Want.Add(Sp);
				}
			Want.Sort([](const FRDL29xSpot& A, const FRDL29xSpot& B) { return A.D2 < B.D2; });
			const int32 Max = FMath::Clamp(FMath::RoundToInt(RDL29xNum(Ash29Fx, TEXT("ash_max"), 8.f)), 0, 32);
			if (Want.Num() > Max) Want.SetNum(Max);
		}
		else if (!Ash29System && !Rt.bWarnedAsh) { Rt.bWarnedAsh = true; UE_LOG(LogRDList29x, Warning, TEXT("RDASH29 no Ash29System on the generator (978 ash): no ash falls")); }
		Rt.AshOn = Lay(Ash29Pool, Rt.AshKey, Ash29System.Get(), Want, RDL29xAshTag);
	}

	// ---- the embers: the nearest lava points within ember_reach_m, ember_apart_m apart
	{
		TArray<FRDL29xSpot> Want;
		Rt.LavaNearM = -1.f;
		if (W.bLava29 && (W.LavaRivers29.Num() > 0 || W.LavaPools29.Num() > 0))
		{
			const double Reach = FMath::Clamp(RDL29xNum(Ash29Fx, TEXT("ember_reach_m"), 30.f), 5.f, 120.f), Apart = FMath::Max(2.f, RDL29xNum(Ash29Fx, TEXT("ember_apart_m"), 8.f));
			struct FPt { double D; FVector2D P; float Z; };
			TArray<FPt> Pts;
			const int32 I0 = FMath::FloorToInt(Her.X / W.HashM), J0 = FMath::FloorToInt(Her.Y / W.HashM);
			TSet<int32> SeenP; TSet<uint32> SeenS;
			double Nearest = 1e12;
			for (int32 Di = -1; Di <= 1; ++Di)
				for (int32 Dj = -1; Dj <= 1; ++Dj)
				{
					const FIntPoint Hc(I0 + Di, J0 + Dj);
					for (auto It = W.LavaPoolHash29.CreateConstKeyIterator(Hc); It; ++It)
					{
						if (SeenP.Contains(It.Value())) continue;
						SeenP.Add(It.Value());
						const FRDWildWorld::FLavaPool29& Pl = W.LavaPools29[It.Value()];
						const double D = FMath::Max(0.0, FVector2D::Distance(Her, Pl.C) - Pl.R);
						Nearest = FMath::Min(Nearest, D);
						if (D >= Reach) continue;
						const FVector2D Dir = (Her - Pl.C).GetSafeNormal();
						Pts.Add({ D, Pl.C + Dir * FMath::Max(0.f, Pl.R - 1.5f), W.ToZ(Pl.Level) });
					}
					for (auto It = W.LavaSegHash29.CreateConstKeyIterator(Hc); It; ++It)
					{
						if (SeenS.Contains(It.Value())) continue;
						SeenS.Add(It.Value());
						const int32 Ri = (int32)(It.Value() >> 16), Sg = (int32)(It.Value() & 0xFFFFu);
						if (!W.LavaRivers29.IsValidIndex(Ri) || !W.LavaRivers29[Ri].P.IsValidIndex(Sg + 1)) continue;
						const FRDWildWorld::FLavaRiver29& Rv = W.LavaRivers29[Ri];
						double T; const double D = RDL29xSegDist(Her, Rv.P[Sg], Rv.P[Sg + 1], T);
						Nearest = FMath::Min(Nearest, D);
						if (D >= Reach) continue;
						const FVector2D Q = FMath::Lerp(Rv.P[Sg], Rv.P[Sg + 1], T);
						Pts.Add({ D, Q, W.ToZ(W.Height(Q.X, Q.Y)) });
					}
				}
			if (Nearest < 1e11) Rt.LavaNearM = (float)Nearest;
			Pts.Sort([](const FPt& A, const FPt& B) { return A.D < B.D; });
			const int32 Max = FMath::Clamp(FMath::RoundToInt(RDL29xNum(Ash29Fx, TEXT("ember_max"), 4.f)), 0, 16);
			const float Sc = RDL29xNum(Ash29Fx, TEXT("ember_scale"), 1.f), Zc = RDL29xNum(Ash29Fx, TEXT("ember_z_m"), 0.3f) * 100.f;
			for (const FPt& Pp : Pts)
			{
				if (Want.Num() >= Max || !Embers29System || Scale <= 0.f) break;
				bool bFar = true;
				for (const FRDL29xSpot& Q : Want) if (FVector2D::Distance(FVector2D(Q.P.X, Q.P.Y) / 100.0, Pp.P) < Apart) { bFar = false; break; }
				if (!bFar) continue;
				const int32 Ci = FMath::FloorToInt(Pp.P.X / Apart), Cj = FMath::FloorToInt(Pp.P.Y / Apart);          // (the key by its cell: kept as she moves a little)
				FRDL29xSpot Sp; Sp.Key = RDL29xKey(1, Ci, Cj); Sp.P = FVector(Pp.P.X * 100.0, Pp.P.Y * 100.0, Pp.Z + Zc); Sp.D2 = Pp.D * Pp.D; Sp.Scale = Sc;
				if (Want.ContainsByPredicate([&Sp](const FRDL29xSpot& O) { return O.Key == Sp.Key; })) continue;
				Want.Add(Sp);
			}
		}
		Rt.EmbersOn = Lay(Embers29Pool, Rt.EmberKey, Embers29System.Get(), Want, RDL29xEmberTag);
	}

	// ---- the burning houses' fires and lights near her
	{
		TArray<FRDL29xSpot> Want;
		TArray<TPair<double, FVector>> Lit;
		const double Reach2 = (double)FireM * FireM;
		const float WinSc = RDL29xNum(Ash29Fx, TEXT("fire_scale"), 1.f), RoofSc = RDL29xNum(Ash29Fx, TEXT("roof_scale"), 1.6f);
		for (const TPair<int32, FRDAsh29Rt::FPlace>& Kv : Rt.Places)
		{
			const FRDAsh29Rt::FPlace& Pl = Kv.Value;
			for (int32 K = 0; K < Pl.Spots.Num(); ++K)
			{
				const FVector& P = Pl.Spots[K].P;
				const double D2 = FMath::Square(P.X / 100.0 - Her.X) + FMath::Square(P.Y / 100.0 - Her.Y);
				if (D2 > Reach2) continue;
				// (PR #294's review: the spot's place in its key: which houses burn changes with rd.Lava29Burning and a lay again, and a key kept
				// by its index alone left its fire at the old house)
				FRDL29xSpot Sp; Sp.Key = (uint64(3) << 60) ^ (uint64(uint32(Kv.Key)) << 8) ^ uint64(K & 0xFF)
					^ (uint64(GetTypeHash(FIntVector(FMath::RoundToInt(P.X / 10.0), FMath::RoundToInt(P.Y / 10.0), FMath::RoundToInt(P.Z / 10.0)))) << 24); Sp.P = P; Sp.D2 = D2;
				Sp.Scale = Pl.Spots[K].bRoof ? RoofSc : WinSc;
				Want.Add(Sp);
			}
			for (const FVector& L : Pl.Lights)
			{
				const double D2 = FMath::Square(L.X / 100.0 - Her.X) + FMath::Square(L.Y / 100.0 - Her.Y);
				if (D2 <= Reach2 && RDL29xSane(L, 1.f)) Lit.Add(TPair<double, FVector>(D2, L));
			}
		}
		Want.Sort([](const FRDL29xSpot& A, const FRDL29xSpot& B) { return A.D2 < B.D2; });
		if (Want.Num() > MaxFires) Want.SetNum(MaxFires);
		if (!FireSys && Want.Num() > 0 && !Rt.bWarnedFire) { Rt.bWarnedFire = true; UE_LOG(LogRDList29x, Warning, TEXT("RDASH29 no HouseFire29System nor WildFireFx on the generator (978 ash): the burning houses show no fire")); }
		Rt.FiresOn = Lay(HouseFire29Pool, Rt.FireKey, FireSys, Want, RDL29xFireTag);
		Lit.Sort([](const TPair<double, FVector>& A, const TPair<double, FVector>& B) { return A.Key < B.Key; });
		if (Lit.Num() > MaxLights) Lit.SetNum(MaxLights);
		while (HouseFire29Lights.Num() < Lit.Num())
		{
			UPointLightComponent* Lt = NewObject<UPointLightComponent>(this, NAME_None, RF_Transient);
			Lt->SetMobility(EComponentMobility::Movable);
			Lt->SetUsingAbsoluteLocation(true); Lt->SetUsingAbsoluteRotation(true);
			Lt->SetCastShadows(false);
			Lt->SetIntensityUnits(ELightUnits::Candelas);
			Lt->RegisterComponent();
			HouseFire29Lights.Add(Lt);
		}
		const float Cd = RDL29xNum(Ash29Fx, TEXT("fire_light_cd"), 80.f), ReachCm = RDL29xNum(Ash29Fx, TEXT("fire_light_reach_cm"), 1100.f);
		Rt.LightsOn = 0;
		for (int32 I = 0; I < HouseFire29Lights.Num(); ++I)
		{
			UPointLightComponent* Lt = HouseFire29Lights[I];
			if (!Lt) continue;
			if (I < Lit.Num())
			{
				Lt->SetWorldLocation(Lit[I].Value);
				Lt->SetIntensity(Cd); Lt->SetLightColor(FLinearColor(1.f, 0.42f, 0.12f)); Lt->SetAttenuationRadius(ReachCm);
				if (!Lt->IsVisible()) Lt->SetVisibility(true);
				++Rt.LightsOn;
			}
			else if (Lt->IsVisible()) Lt->SetVisibility(false);
		}
	}
	++Rt.Laid;
}

// ================================================================================================ the tests' hooks
FString ARDDungeonGenerator::GetAsh29Info() const
{
	const FRDAsh29Rt* Rt = WildAsh29Rt.Get();
	auto Count = [](const TArray<TObjectPtr<UNiagaraComponent>>& Pool, int32& Shown, int32& Active, int32& Parts)
	{
		Shown = Active = Parts = 0;
		for (const UNiagaraComponent* C : Pool)
		{
			if (!C || !C->IsVisible()) continue;
			++Shown; Active += C->IsActive() ? 1 : 0; Parts += RDNiagaraParticles(C);
		}
	};
	int32 As, Aa, Ap, Es, Ea, Ep, Fs, Fa, Fp;
	Count(Ash29Pool, As, Aa, Ap); Count(Embers29Pool, Es, Ea, Ep); Count(HouseFire29Pool, Fs, Fa, Fp);
	int32 Lights = 0; for (const UPointLightComponent* Lt : HouseFire29Lights) Lights += (Lt && Lt->IsVisible()) ? 1 : 0;
	const UNiagaraSystem* FireSys = HouseFire29System ? HouseFire29System.Get() : WildFireFx.Get();
	auto Nm = [](const UObject* O) { return O ? O->GetPathName() : FString(TEXT("none")); };
	return FString::Printf(TEXT("%d|%.2f|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%.3f|%.1f|%s|%s|%s|%s|%d"),
		RDLava29Switch(), CVarRDAsh29.GetValueOnGameThread(), As, Aa, Ap, Es, Ea, Ep, Fs, Fa, Fp, Lights,
		Rt ? Rt->Share : 0.f, Rt ? Rt->LavaNearM : -1.f, *Nm(Ash29System.Get()), *Nm(Embers29System.Get()), *Nm(FireSys), *Nm(Burnt29Material.Get()),
		Rt ? Rt->Places.Num() : 0);
}

FString ARDDungeonGenerator::GetBurned29Info(float Xm, float Ym, float Rm) const
{
	if (!Wild.IsValid() || !Wild->bReady) return TEXT("none|the wilds not ready");
	const FRDWildWorld& W = *Wild;
	// (the meshes of the volcanic biomes' burned (1) and green (2) entries; a mesh in both counted neither)
	TSet<const UStaticMesh*> Burned, Green;
	int32 Eb = 0, Eg = 0;
	for (const FRDWildBiome& B : W.Biomes)
	{
		if (!RDL29xVolcanic((int32)B.Shape)) continue;
		for (const FRDWildFoliage& F : B.Foliage)
		{
			if (!F.Mesh) continue;
			if (F.Lava29 == 1) { ++Eb; Burned.Add(F.Mesh.Get()); }
			else if (F.Lava29 == 2) { ++Eg; Green.Add(F.Mesh.Get()); }
		}
	}
	// (PR #294's review: a burned mesh that any entry with no mark lays, in any biome (a fallback such as SM_DeadWeed01 is also a
	// dry list's), is laid with the switch off too: counted neither)
	TSet<const UStaticMesh*> Plain;
	for (const FRDWildBiome& B : W.Biomes) for (const FRDWildFoliage& F : B.Foliage) if (F.Mesh && F.Lava29 == 0) Plain.Add(F.Mesh.Get());
	for (const UStaticMesh* M : Plain) Burned.Remove(M);
	const FVector2D Her(Xm, Ym);
	int64 Ib = 0, Ig = 0, Iv = 0;
	int32 Chunks = 0;
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value.Get();
		if (!IsValid(C) || C->bMaking) continue;
		++Chunks;
		for (const TArray<TObjectPtr<UHierarchicalInstancedStaticMeshComponent>>* List : { &C->Foliage, &C->NearFoliage })
			for (const UHierarchicalInstancedStaticMeshComponent* H : *List)
			{
				if (!H || !H->GetStaticMesh()) continue;
				const UStaticMesh* M = H->GetStaticMesh();
				const bool bB = Burned.Contains(M), bG = Green.Contains(M);
				if (bB == bG) continue;
				for (int32 I = 0, N = H->GetInstanceCount(); I < N; ++I)
				{
					FTransform T; if (!H->GetInstanceTransform(I, T, true)) continue;
					const FVector2D P(T.GetLocation().X / 100.0, T.GetLocation().Y / 100.0);
					if (FVector2D::DistSquared(P, Her) > (double)Rm * Rm) continue;
					FRDWSample S;
					if (RDL29xVolcShare(W, P.X, P.Y, S) < 0.5f) continue;
					++Iv;
					if (bB) ++Ib; else ++Ig;
				}
			}
	}
	int32 Places = 0, Charred = 0, Slots = 0, Beams = 0, Houses = 0, Burning = 0, Spots = 0, Holes = 0;
	int32 BeamPieces = 0, BeamTries = 0, BeamRamp = 0, BeamOther = 0;
	if (const FRDAsh29Rt* Rt = WildAsh29Rt.Get())
		for (const TPair<int32, FRDAsh29Rt::FPlace>& Kv : Rt->Places)
		{
			if (FVector2D::DistSquared(Kv.Value.At, Her) > (double)Rm * Rm) continue;
			++Places; Charred += Kv.Value.Charred; Slots += Kv.Value.Slots; Beams += Kv.Value.Beams; Houses += Kv.Value.Houses;
			Burning += Kv.Value.Burning; Spots += Kv.Value.Spots.Num(); Holes += Kv.Value.Holes;
			BeamPieces = FMath::Max(BeamPieces, Kv.Value.BeamPieces); BeamTries += Kv.Value.BeamTries; BeamRamp += Kv.Value.BeamRamp; BeamOther += Kv.Value.BeamOther;
		}
	return FString::Printf(TEXT("ok|%d|%d|%d|%lld|%lld|%lld|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d"), RDLava29Switch(), Eb, Eg, Ib, Ig, Iv, Chunks,
		Places, Charred, Slots, Beams, Houses, Burning, Spots, Holes, BeamPieces, BeamTries, BeamRamp, BeamOther);
}

FString ARDDungeonGenerator::FindBurned29(float Xm, float Ym, float MaxKm, const FString& Kinds) const
{
	if (!Wild.IsValid() || !Wild->bReady) return TEXT("none|the wilds not ready");
	const FRDWildWorld& W = *Wild;
	TArray<FString> Ks; Kinds.ParseIntoArray(Ks, TEXT(","), true);
	const double Cell = FRDWildWorld::PlaceCellM;
	const FIntPoint C0(FMath::FloorToInt(Xm / Cell), FMath::FloorToInt(Ym / Cell));
	const int32 Rings = FMath::Clamp(FMath::CeilToInt(MaxKm * 1000.0 / Cell), 0, 80);
	double Best = 1e30; FRDWildPlace Out; float OutShare = 0.f; bool bGot = false;
	for (int32 Ring = 0; Ring <= Rings; ++Ring)
	{
		if (bGot && (Ring - 1) * Cell > FMath::Sqrt(Best)) break;
		for (int32 I = -Ring; I <= Ring; ++I)
			for (int32 J = -Ring; J <= Ring; ++J)
			{
				if (FMath::Max(FMath::Abs(I), FMath::Abs(J)) != Ring) continue;
				TArray<FRDWildPlace> Ps; W.PlacesIn(C0 + FIntPoint(I, J), Ps);
				for (const FRDWildPlace& P : Ps)
				{
					if (P.Poi >= 0 || P.Site >= 0 || P.Scenery >= 0 || P.Town >= 0 || (Ks.Num() > 0 && !Ks.Contains(P.Kind))) continue;
					const double D = FVector2D::DistSquared(P.At, FVector2D(Xm, Ym));
					if (D > FMath::Square(MaxKm * 1000.0) || D >= Best) continue;
					FRDWSample S;
					const float Sh = RDL29xVolcShare(W, P.At.X, P.At.Y, S);
					if (Sh < 0.5f) continue;
					Best = D; Out = P; OutShare = Sh; bGot = true;
				}
			}
	}
	if (!bGot) return FString::Printf(TEXT("none|no %s in a volcanic biome within %.0f km"), Kinds.IsEmpty() ? TEXT("place") : *Kinds, MaxKm);
	return FString::Printf(TEXT("ok|%s|%d|%.1f|%.1f|%s|%.2f"), *Out.Kind, Out.Id, Out.At.X, Out.At.Y, *Out.Name, OutShare);
}
