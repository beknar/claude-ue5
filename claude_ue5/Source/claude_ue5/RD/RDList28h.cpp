// The user's list of 2026-12-14 (docs/improvements28.txt; the plan docs/improvements28_plan.md), PR 10: the grasslands, the plains and
// the meadows. Two switches, rd.Grass28 (the grasslands and plains) and rd.Meadows28 (the meadows), each the whole of its part:
//  - the rules: an entry of biomes.json may answer to a switch (FRDWildFoliage::Gate28, written by wild_layers28.py from layers28.json's
//    "gated28"): with it on, the jobs' table takes the entry's gated rule (its own rule with the switch's merged in) instead of its own;
//    977 meadows appends entries for a switch (bGateOnly28: the short and lush grasses, the flowers in patches and hollows, the detail by
//    water and by the landmarks, the rocks on the steeper slopes, the members of the groups), laid only with their switch and
//    rd.WildLayers28 on. The table is made again when a switch changes (StampWildJob28), so a chunk is made by one table;
//  - two rules of the table's own: near the landmarks (bUseLandmark: the open lands' broken towers and the regions' landmarks, whose sites
//    are the world's own functions here, TowerSite28 and RegionLandmark28, so the workers read them; the generator's WildTowerSite13 and
//    RegionLandmarkOf15 ask them, one rule in one place), and the lean of the grass on the rises (CurveLeanDeg: down the world's
//    prevailing wind by the curve rule's share of a full rise);
//  - the groups laid whole (WildGroups28, from meadows28.json by 977 meadows, their designs made offline by the stage): a grassland's
//    outcrops of three to seven rocks, lone trees and small clusters, a meadow's rock-and-bush groups; one at most a cell of the kind's own
//    grid, decided by the world's functions at the site (its biome's weight, a noise, a band of slope, off water, roads, fields, terraces,
//    channels, towns, places and the paths' beds, more likely near water and the landmarks), the chunk holding the site laying every
//    member, wherever it reaches (any order of chunks lays the same).
// With both switches 0 nothing of this is laid and every rule is the entry's own: the wilds as before the PR (and with rd.WildLayers28 0,
// as before the list).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDWildChunkData.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/Crc.h"
#include "Misc/ScopeLock.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList28h, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDGrass28(TEXT("rd.Grass28"), 1, TEXT("The grasslands' and plains' rules, entries and groups of the list of 2026-12-14's PR 10 (1), or the wilds as before it (0); chunks asked after the change"));
	TAutoConsoleVariable<int32> CVarRDMeadows28(TEXT("rd.Meadows28"), 1, TEXT("The meadows' rules, entries and groups of the list of 2026-12-14's PR 10 (1), or the wilds as before it (0); chunks asked after the change"));

	float RDL28hSmooth(float A, float B, float X)
	{
		if (B <= A) return X >= B ? 1.f : 0.f;
		const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	bool RDL28hMeshIs(const UStaticMesh* M, const FString& Want)
	{
		if (!M) return false;
		if (Want.IsEmpty()) return true;
		if (Want.Contains(TEXT("/"))) { FString P = Want, Obj; Want.Split(TEXT("."), &P, &Obj); return M->GetPackage()->GetName().Equals(P, ESearchCase::IgnoreCase); }
		return M->GetName().Equals(Want, ESearchCase::IgnoreCase);
	}

	/** the drawn ground's z (cm) at a point, on its triangle of the 2 m grid as RDWildComputeChunk draws it (each corner the world's detailed
	 *  sample, split from (i+1, j) to (i, j+1)), and its normal */
	float RDL28hGroundZ(const FRDWildWorld& W, double X, double Y, FVector* OutN = nullptr)
	{
		constexpr double St = 2.0;
		const int32 I = FMath::FloorToInt(X / St), J = FMath::FloorToInt(Y / St);
		FRDWSample Q;
		auto Zc = [&](int32 A, int32 B) { W.Sample(A * St, B * St, Q, true); return W.ToZ(Q.H); };
		const float Z00 = Zc(I, J), Z10 = Zc(I + 1, J), Z01 = Zc(I, J + 1), Z11 = Zc(I + 1, J + 1);
		const float Fx = (float)(X / St - I), Fy = (float)(Y / St - J);
		const float Z = Fx + Fy <= 1.f ? Z00 + (Z10 - Z00) * Fx + (Z01 - Z00) * Fy : Z11 + (Z01 - Z11) * (1.f - Fx) + (Z10 - Z11) * (1.f - Fy);
		if (OutN)
		{
			const float Dx = 0.5f * ((Z10 - Z00) + (Z11 - Z01)) / (float)(St * 100.0), Dy = 0.5f * ((Z01 - Z00) + (Z11 - Z10)) / (float)(St * 100.0);
			*OutN = FVector(-Dx, -Dy, 1.f).GetSafeNormal();
		}
		return Z;
	}

	/** the slope (degrees) from the world's height 2 m each way */
	float RDL28hSlope(const FRDWildWorld& W, double X, double Y)
	{
		const float Gx = (W.Height(X + 2.0, Y) - W.Height(X - 2.0, Y)) / 4.f, Gy = (W.Height(X, Y + 2.0) - W.Height(X, Y - 2.0)) / 4.f;
		return FMath::RadiansToDegrees(FMath::Atan(FMath::Sqrt(Gx * Gx + Gy * Gy)));
	}

	/** the nearest water within MaxM, on rings StepM apart (8 + 4 per ring ways round), MaxM + 1 when none */
	float RDL28hWaterDist(const FRDWildWorld& W, double X, double Y, float MaxM, float StepM)
	{
		FRDWSample Q;
		W.Sample(X, Y, Q, false);
		if (Q.WaterKind) return 0.f;
		for (float R = StepM; R <= MaxM + 1e-3f; R += StepM)
		{
			const int32 N = 8 + 4 * FMath::RoundToInt(R / StepM);
			for (int32 K = 0; K < N; ++K)
			{
				const double A = 2.0 * PI * K / N;
				W.Sample(X + R * FMath::Cos(A), Y + R * FMath::Sin(A), Q, false);
				if (Q.WaterKind) return R;
			}
		}
		return MaxM + 1.f;
	}

	/** the landmarks' nearest site within MaxM (MaxM + 1 when none) */
	float RDL28hLandmarkDist(const FRDWildWorld& W, double X, double Y, float MaxM)
	{
		TArray<FVector2D> Ls;
		W.LandmarksIn28(FBox2D(FVector2D(X - MaxM, Y - MaxM), FVector2D(X + MaxM, Y + MaxM)), Ls);
		double Best = MaxM + 1.0;
		for (const FVector2D& L : Ls) Best = FMath::Min(Best, FVector2D::Distance(L, FVector2D(X, Y)));
		return (float)Best;
	}

	/** the scenery's clearings (L=clear) reaching a box, as RDWildComputeChunk reads them (x, y, half size, yaw) */
	void RDL28hClears(const FRDWildWorld& W, const FBox2D& B, TArray<FVector4>& Out)
	{
		TArray<FRDWildPlace> Sc;
		const FIntPoint N0 = W.SceneryCellOf(B.Min.X, B.Min.Y) - FIntPoint(1, 1), N1 = W.SceneryCellOf(B.Max.X, B.Max.Y) + FIntPoint(1, 1);
		for (int32 Ci = N0.X; Ci <= N1.X; ++Ci) for (int32 Cj = N0.Y; Cj <= N1.Y; ++Cj) W.SceneryIn(FIntPoint(Ci, Cj), Sc);
		for (const FRDWildPlace& P : Sc)
		{
			if (!W.SceneryKinds.IsValidIndex(P.Scenery)) continue;
			for (const FString& Ln : W.SceneryKinds[P.Scenery].Parts)
			{
				if (!Ln.StartsWith(TEXT("L=clear"))) continue;
				float Rr = 15.f, Ox = 0.f, Oy = 0.f;
				TArray<FString> Parts; Ln.ParseIntoArray(Parts, TEXT(";"), true);
				for (const FString& Pt : Parts)
				{
					FString K, V; if (!Pt.Split(TEXT("="), &K, &V)) continue;
					if (K == TEXT("r")) Rr = FCString::Atof(*V); else if (K == TEXT("x")) Ox = FCString::Atof(*V); else if (K == TEXT("y")) Oy = FCString::Atof(*V);
				}
				const float Yr = FMath::DegreesToRadians(P.Yaw);
				Out.Add(FVector4(P.At.X + Ox * FMath::Cos(Yr) - Oy * FMath::Sin(Yr), P.At.Y + Ox * FMath::Sin(Yr) + Oy * FMath::Cos(Yr), Rr, Yr));
			}
		}
	}

	bool RDL28hInClear(const TArray<FVector4>& Clears, double Wx, double Wy)
	{
		for (const FVector4& Cl : Clears)
		{
			const double Cdx = Wx - Cl.X, Cdy = Wy - Cl.Y;
			if (FMath::Abs(Cdx) > Cl.Z * 1.5 || FMath::Abs(Cdy) > Cl.Z * 1.5) continue;
			const double Cu = Cdx * FMath::Cos(Cl.W) + Cdy * FMath::Sin(Cl.W), Cv = -Cdx * FMath::Sin(Cl.W) + Cdy * FMath::Cos(Cl.W);
			if (FMath::Abs(Cu) < Cl.Z && FMath::Abs(Cv) < Cl.Z) return true;
		}
		return false;
	}

	/** a group's site in a cell of its grid (world m) and the cell's own salt */
	FVector2D RDL28hSitePos(const FRDWildWorld& W, const FRDWLayers28::FGroup& G, int32 Ci, int32 Cj, uint32& S0)
	{
		S0 = HashCombine(G.Salt, W.Seed);
		return FVector2D((Ci + 0.15 + 0.7 * FRDWildWorld::Rand01(Ci, Cj, S0 + 1u)) * G.CellM, (Cj + 0.15 + 0.7 * FRDWildWorld::Rand01(Ci, Cj, S0 + 2u)) * G.CellM);
	}
}

// ================================================================================================ the switches
uint32 RDWildGates28()
{
	return (CVarRDGrass28.GetValueOnGameThread() != 0 ? 1u : 0u) | (CVarRDMeadows28.GetValueOnGameThread() != 0 ? 2u : 0u);
}

uint32 RDWildGateBit28(const FString& Gate)
{
	if (Gate.Equals(TEXT("Grass28"), ESearchCase::IgnoreCase)) return 1u;
	if (Gate.Equals(TEXT("Meadows28"), ESearchCase::IgnoreCase)) return 2u;
	return 0u;
}

// ================================================================================================ the landmarks, the world's own
struct FRDWLandmarkCache28
{
	FCriticalSection Lock;
	TMap<FIntPoint, FVector> Towers;          // (x, y, 1 a site / 0 none)
	TMap<FIntVector, FVector4> Regions;       // (x, y, yaw, its kind's index or -1)
};

TSharedPtr<FRDWLandmarkCache28> FRDWildWorld::NewLandmarkCache28() { return MakeShared<FRDWLandmarkCache28>(); }

static_assert(FRDWildWorld::LandmarkCellM28 == ARDDungeonGenerator::WildLandmarkCellM, "the towers' squares are one size");

void RDWildLandmarks28Set(FRDWildWorld& W, const TArray<FString>& TowerBiomes, const TArray<FString>& RegionLines)
{
	W.LandmarkBiomes28 = TowerBiomes;
	W.RegionLmBiomes28.Reset();
	// (each line's biomes as ParseRegionLandmarks15 reads them, in the lines' order: a kind's index is the generator's)
	for (const FString& Ln : RegionLines)
	{
		TArray<FString> F; Ln.ParseIntoArray(F, TEXT("|"), false);
		TArray<FString> Bs; if (F.IsValidIndex(1)) F[1].ParseIntoArray(Bs, TEXT(";"));
		W.RegionLmBiomes28.Add(MoveTemp(Bs));
	}
	W.LandmarkCache28 = FRDWildWorld::NewLandmarkCache28();
}

bool FRDWildWorld::TowerSite28(int32 I, int32 J, FVector2D& S) const
{
	// (a 6 km square's tower: its spot from the square's hash; none on water, a road or lava, outside the open lands, or within 1.5 km of a
	// town: WildTowerSite13's rule, moved here whole (the list of 2026-11-20's tenth phase))
	FRDWLandmarkCache28* C = LandmarkCache28.Get();
	if (C)
	{
		FScopeLock Lk(&C->Lock);
		if (const FVector* Got = C->Towers.Find(FIntPoint(I, J))) { S = FVector2D(Got->X, Got->Y); return Got->Z > 0.5; }
	}
	const uint32 Hh = Hash(I, J, Seed + 913u);
	S = FVector2D((I + 0.2 + 0.6 * ((Hh & 1023u) / 1023.0)) * LandmarkCellM28, (J + 0.2 + 0.6 * (((Hh >> 10) & 1023u) / 1023.0)) * LandmarkCellM28);
	FRDWSample Sq; Sample(S.X, S.Y, Sq, false);
	bool bOk = !(Sq.WaterKind != 0 || Sq.Road > 0.1f || Sq.Lava > 0.05f || !LandmarkBiomes28.Contains(BiomeName(Sq.Biome)));
	if (bOk) { double Dt2 = 1e12; NearestTown(S.X, S.Y, Dt2); bOk = Dt2 >= 1500.0; }
	if (C) { FScopeLock Lk(&C->Lock); C->Towers.Add(FIntPoint(I, J), FVector(S.X, S.Y, bOk ? 1.0 : 0.0)); }
	return bOk;
}

int32 FRDWildWorld::RegionLandmark28(FIntPoint Cell, int32 Slot, FVector2D& S, float& Yaw) const
{
	// (RegionLandmarkOf15's rule, moved here whole: one in each half of each region's cell, at a spot of its own stream, of the kind its
	// region asks (a kind's biomes), on dry ground off the roads and fields with its foot's ring clear, 2.5 km from a town and 160 m from
	// every place, structure, point of interest, scenery, farmstead, quest's place and lookout)
	const FIntVector Key(Cell.X, Cell.Y, Slot);
	FRDWLandmarkCache28* C = LandmarkCache28.Get();
	if (C)
	{
		FScopeLock Lk(&C->Lock);
		if (const FVector4* Got = C->Regions.Find(Key)) { S = FVector2D(Got->X, Got->Y); Yaw = (float)Got->Z; return (int32)Got->W; }
	}
	int32 Line = -1; S = FVector2D::ZeroVector; Yaw = 0.f;
	const double X0 = Xs + Cell.X * CellM, Y0 = Yw + Cell.Y * CellM;
	if (X0 >= Xs && Y0 >= Yw && X0 + CellM <= Xn && Y0 + CellM <= Ye)
		for (int32 Try = 0; Try < 6 && Line < 0; ++Try)
		{
			const FVector2D P(X0 + (0.5 * Slot + 0.08 + 0.34 * Rand01(Cell.X * 13 + Try, Cell.Y, Seed + 1601u + 7u * Slot)) * CellM, Y0 + (0.12 + 0.76 * Rand01(Cell.X, Cell.Y * 13 + Try, Seed + 1602u + 7u * Slot)) * CellM);
			FRDWSample Q; Sample(P.X, P.Y, Q, false);
			const FString Bn = BiomeName(Q.Biome);
			const int32 Kind = RegionLmBiomes28.IndexOfByPredicate([&](const TArray<FString>& Bs) { return Bs.Contains(Bn); });
			if (Kind < 0) break;          // (a region with no kind of its own: the open lands)
			if (Q.WaterKind != 0 || Q.Lava > 0.05f || Q.Road > 0.02f || Q.Field > 0.05f) continue;
			bool bRing = true;
			for (int32 K = 0; K < 8 && bRing; ++K)
			{
				FRDWSample Qr; Sample(P.X + 70.0 * FMath::Cos(K * PI / 4.0), P.Y + 70.0 * FMath::Sin(K * PI / 4.0), Qr, false);
				bRing = Qr.WaterKind == 0 && Qr.Road <= 0.02f && Qr.Field <= 0.05f;
			}
			if (!bRing) continue;
			double Dt = 1e12; NearestTown(P.X, P.Y, Dt);
			if (Dt < 2500.0 || !ClearOfPlaces15(P, 160.0, true)) continue;
			Line = Kind; S = P;
			Yaw = (float)(Hash(Cell.X, Cell.Y, Seed + 1603u + 7u * Slot) % 360u);
		}
	if (C) { FScopeLock Lk(&C->Lock); C->Regions.Add(Key, FVector4(S.X, S.Y, Yaw, Line)); }
	return Line;
}

void FRDWildWorld::LandmarksIn28(const FBox2D& B, TArray<FVector2D>& Out) const
{
	if (LandmarkBiomes28.Num() > 0)
	{
		const int32 I0 = FMath::FloorToInt(B.Min.X / LandmarkCellM28), I1 = FMath::FloorToInt(B.Max.X / LandmarkCellM28);
		const int32 J0 = FMath::FloorToInt(B.Min.Y / LandmarkCellM28), J1 = FMath::FloorToInt(B.Max.Y / LandmarkCellM28);
		for (int32 I = I0; I <= I1; ++I) for (int32 J = J0; J <= J1; ++J)
		{
			FVector2D S;
			if (TowerSite28(I, J, S) && B.IsInside(S)) Out.Add(S);
		}
	}
	if (RegionLmBiomes28.Num() > 0)
	{
		const int32 I0 = FMath::FloorToInt((B.Min.X - Xs) / CellM), I1 = FMath::FloorToInt((B.Max.X - Xs) / CellM);
		const int32 J0 = FMath::FloorToInt((B.Min.Y - Yw) / CellM), J1 = FMath::FloorToInt((B.Max.Y - Yw) / CellM);
		for (int32 I = I0; I <= I1; ++I) for (int32 J = J0; J <= J1; ++J)
			for (int32 Slot = 0; Slot < 2; ++Slot)
			{
				FVector2D S; float Yaw;
				if (RegionLandmark28(FIntPoint(I, J), Slot, S, Yaw) >= 0 && B.IsInside(S)) Out.Add(S);
			}
	}
}

// ================================================================================================ the table's own rules
float RDWildLandmark28Factor(const FRDWildLayer28& L, const TArray<FVector2D>& Sites, double X, double Y)
{
	const float Dm = FMath::Max(0.f, L.LandmarkDistM), Sm = FMath::Max(0.f, L.LandmarkSoftM);
	double Best = 1e9;
	for (const FVector2D& S : Sites) Best = FMath::Min(Best, FVector2D::Distance(S, FVector2D(X, Y)));
	const float Near = 1.f - RDL28hSmooth(Dm, Dm + Sm, (float)FMath::Min(Best, 1e6));
	return FMath::Lerp(FMath::Clamp(L.LandmarkFar, 0.f, 1.f), FMath::Clamp(L.LandmarkNear, 0.f, 1.f), Near);
}

FVector2D RDWildPrevailing28(const FRDWildWorld& W)
{
	const double A = 2.0 * PI * FRDWildWorld::Rand01(28, 2810, W.Seed + 0x2810u);
	return FVector2D(FMath::Cos(A), FMath::Sin(A));
}

FQuat RDWildLean28(const FRDWildWorld& W, float Deg)
{
	// (the up axis turned toward the downwind way: about up x downwind)
	const FVector2D D = RDWildPrevailing28(W);
	return FQuat(FVector(-D.Y, D.X, 0.0), FMath::DegreesToRadians(FMath::Clamp(Deg, 0.f, 30.f)));
}

// ================================================================================================ the groups
void RDWildGroups28Fill(FRDWLayers28& T, const TArray<FRDWildBiome>& Biomes, const TArray<FRDWildGroup28>& Groups, uint32 Gates)
{
	for (const FRDWildGroup28& G : Groups)
	{
		if ((Gates & RDWildGateBit28(G.Gate)) == 0 || G.Meshes.Num() == 0) continue;
		FRDWLayers28::FGroup K;
		K.Name = G.Name; K.Salt = HashCombine(FCrc::StrCrc32(*G.Name.ToLower()), 0x28A10u);
		K.CellM = FMath::Max(10.f, G.CellM); K.Chance = FMath::Clamp(G.Chance, 0.f, 1.f); K.MinWeight = G.MinWeight;
		K.NoiseScaleM = G.NoiseScaleM; K.NoiseThreshold = G.NoiseThreshold; K.NoiseContrast = G.NoiseContrast;
		K.SlopeMinDeg = G.SlopeMinDeg; K.SlopeMaxDeg = G.SlopeMaxDeg; K.WaterM = FMath::Clamp(G.WaterM, 0.f, 60.f); K.WaterMul = FMath::Max(0.f, G.WaterMul);
		K.LandmarkM = FMath::Clamp(G.LandmarkM, 0.f, 400.f); K.LandmarkMul = FMath::Max(0.f, G.LandmarkMul); K.PathM = FMath::Max(0.f, G.PathM);
		for (const FString& Bn : G.Biomes)
		{
			const int32 Bi = Biomes.IndexOfByPredicate([&](const FRDWildBiome& B) { return B.Name.Equals(Bn, ESearchCase::IgnoreCase); });
			if (Bi < 0) continue;
			// (each slot's mesh among the biome's entries: one appended for a switch first, else any)
			TArray<int32> E; bool bAny = false;
			for (const TObjectPtr<UStaticMesh>& M : G.Meshes)
			{
				int32 Found = -1;
				for (int32 Pass = 0; Pass < 2 && Found < 0; ++Pass)
					for (int32 Fi = 0; Fi < Biomes[Bi].Foliage.Num() && Found < 0; ++Fi)
						if (M && Biomes[Bi].Foliage[Fi].Mesh == M && (Pass == 1 || Biomes[Bi].Foliage[Fi].bGateOnly28)) Found = Fi;
				E.Add(Found); bAny |= Found >= 0;
			}
			if (bAny) { K.Biomes.Add(Bi); K.Entry.Add(MoveTemp(E)); }
		}
		for (const FString& Ds : G.Designs)
		{
			TArray<FRDWLayers28::FGroup::FMember> Ms;
			TArray<FString> Parts; Ds.ParseIntoArray(Parts, TEXT(";"), true);
			for (const FString& P : Parts)
			{
				TArray<FString> V; P.ParseIntoArray(V, TEXT(","), true);
				if (V.Num() < 5) continue;
				FRDWLayers28::FGroup::FMember M;
				M.Slot = FCString::Atoi(*V[0]); M.Dx = FCString::Atof(*V[1]); M.Dy = FCString::Atof(*V[2]); M.S = FCString::Atof(*V[3]); M.Yaw = FCString::Atof(*V[4]);
				if (!G.Meshes.IsValidIndex(M.Slot) || M.S <= 0.f) continue;
				K.ReachM = FMath::Max(K.ReachM, FMath::Sqrt(M.Dx * M.Dx + M.Dy * M.Dy));
				Ms.Add(M);
			}
			if (Ms.Num() > 0) K.Designs.Add(MoveTemp(Ms));
		}
		if (K.Biomes.Num() > 0 && K.Designs.Num() > 0) T.Groups.Add(MoveTemp(K));
		else UE_LOG(LogRDList28h, Warning, TEXT("RDL28H group %s laid nowhere: %d of its biomes hold its meshes, %d designs"), *G.Name, K.Biomes.Num(), K.Designs.Num());
	}
}

bool RDWildGroupSite28(const FRDWildWorld& W, const FRDWLayers28& T, int32 Kind, int32 Ci, int32 Cj, bool bTrails, TArray<FRDWGroupMember28>& Out, FVector2D& Site, FString& Why)
{
	Out.Reset();
	if (!T.Groups.IsValidIndex(Kind)) { Why = TEXT("kind"); return false; }
	const FRDWLayers28::FGroup& G = T.Groups[Kind];
	uint32 S0 = 0;
	Site = RDL28hSitePos(W, G, Ci, Cj, S0);
	// (the cheap refusals first: the draw against the best chance it could have, the continent, the site's own sample)
	const float Dr = FRDWildWorld::Rand01(Ci, Cj, S0 + 3u);
	const float ChMax = FMath::Min(1.f, G.Chance * FMath::Max(1.f, G.WaterMul) * FMath::Max(1.f, G.LandmarkMul));
	if (Dr >= ChMax) { Why = TEXT("draw"); return false; }
	if (Site.X < W.Xs || Site.X > W.Xn || Site.Y < W.Yw || Site.Y > W.Ye) { Why = TEXT("continent"); return false; }
	FRDWSample Q; W.Sample(Site.X, Site.Y, Q, true);
	int32 Bk = -1; float Wb = 0.f;
	for (int32 K = 0; K < G.Biomes.Num(); ++K)
	{
		const int32 Bi = G.Biomes[K];
		const float Wk = Q.Biome == Bi ? Q.W1 : (Q.Biome2 == Bi ? 1.f - Q.W1 : 0.f);
		if (Wk > Wb) { Wb = Wk; Bk = K; }
	}
	if (Bk < 0 || Wb < G.MinWeight) { Why = TEXT("biome"); return false; }
	if (Q.WaterKind) { Why = TEXT("water"); return false; }
	if (Q.Road > 0.05f) { Why = TEXT("road"); return false; }
	if (Q.Terrace > 0.f) { Why = TEXT("terrace"); return false; }
	if (Q.Field > 0.05f || Q.FarmKind != 0) { Why = TEXT("field"); return false; }
	if (Q.Lava > 0.02f || Q.Snow > 0.85f || Q.Chan > 0.f) { Why = TEXT("ground"); return false; }
	float Ch = G.Chance;
	if (G.NoiseScaleM > 0.f) Ch *= FMath::Clamp(0.5f + (FRDWildWorld::Perlin(Site.X / G.NoiseScaleM, Site.Y / G.NoiseScaleM, S0 + 4u) - G.NoiseThreshold) * G.NoiseContrast, 0.f, 1.f);
	if (G.WaterM > 0.f && G.WaterMul != 1.f && Dr < FMath::Min(1.f, Ch * FMath::Max(1.f, G.WaterMul) * FMath::Max(1.f, G.LandmarkMul)))
		if (RDL28hWaterDist(W, Site.X, Site.Y, G.WaterM, 4.f) <= G.WaterM) Ch *= G.WaterMul;
	if (G.LandmarkM > 0.f && G.LandmarkMul != 1.f && Dr < FMath::Min(1.f, Ch * FMath::Max(1.f, G.LandmarkMul)))
		if (RDL28hLandmarkDist(W, Site.X, Site.Y, G.LandmarkM) <= G.LandmarkM) Ch *= G.LandmarkMul;
	if (Dr >= FMath::Min(1.f, Ch)) { Why = TEXT("draw"); return false; }
	const float Sl = RDL28hSlope(W, Site.X, Site.Y);
	if (Sl < G.SlopeMinDeg || Sl > G.SlopeMaxDeg) { Why = TEXT("slope"); return false; }
	double Dt = 1e12; W.NearestTown(Site.X, Site.Y, Dt);
	if (Dt < 400.0) { Why = TEXT("town"); return false; }
	if (G.PathM > 0.f && RDWildPathDist28(W, Site.X, Site.Y, G.PathM + G.ReachM + 1.f, bTrails) < G.PathM + G.ReachM) { Why = TEXT("path"); return false; }
	if (!W.ClearOfPlaces15(Site, G.ReachM + 12.0, false)) { Why = TEXT("place"); return false; }
	// (the design, its turn, each member on its own ground)
	const TArray<FRDWLayers28::FGroup::FMember>& Ds = G.Designs[FRDWildWorld::Hash(Ci, Cj, S0 + 5u) % (uint32)G.Designs.Num()];
	const float Turn = FRDWildWorld::Rand01(Ci, Cj, S0 + 6u) * 360.f;
	const float Cs = FMath::Cos(FMath::DegreesToRadians(Turn)), Sn = FMath::Sin(FMath::DegreesToRadians(Turn));
	TArray<FVector4> Clears;
	RDL28hClears(W, FBox2D(Site - FVector2D(G.ReachM + 2.0), Site + FVector2D(G.ReachM + 2.0)), Clears);
	const int32 Bi = G.Biomes[Bk];
	for (int32 Mi = 0; Mi < Ds.Num(); ++Mi)
	{
		const FRDWLayers28::FGroup::FMember& M = Ds[Mi];
		const int32 Fi = G.Entry[Bk].IsValidIndex(M.Slot) ? G.Entry[Bk][M.Slot] : -1;
		if (Fi < 0 || !W.Biomes.IsValidIndex(Bi) || !W.Biomes[Bi].Foliage.IsValidIndex(Fi)) continue;
		const FRDWildFoliage& F = W.Biomes[Bi].Foliage[Fi];
		FRDWGroupMember28 O;
		O.Biome = Bi; O.Foliage = Fi;
		O.X = Site.X + M.Dx * Cs - M.Dy * Sn; O.Y = Site.Y + M.Dx * Sn + M.Dy * Cs;
		FRDWSample Qm; W.Sample(O.X, O.Y, Qm, false);
		if (Qm.WaterKind || Qm.Road > 0.1f || Qm.Terrace > 0.f || RDL28hInClear(Clears, O.X, O.Y)) continue;
		O.Z = RDL28hGroundZ(W, O.X, O.Y, &O.N);
		if (FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp((float)O.N.Z, 0.f, 1.f))) > F.SlopeMax) continue;
		O.S = FMath::Lerp(F.ScaleMin, F.ScaleMax, FRDWildWorld::Rand01(Ci * 31 + Mi, Cj, S0 + 7u)) * M.S;
		O.Yaw = FMath::Fmod(Turn + M.Yaw + 20.f * (FRDWildWorld::Rand01(Ci, Cj * 31 + Mi, S0 + 8u) - 0.5f) + 360.f, 360.f);
		Out.Add(O);
	}
	if (Out.Num() == 0) { Why = TEXT("members"); return false; }
	Why = TEXT("ok");
	return true;
}

void RDWildGroups28Chunk(const FRDWildWorld& W, FRDWChunkData& D)
{
	if (!D.Rules28.IsValid()) return;
	const double T0 = FPlatformTime::Seconds();
	const FRDWLayers28& T = *D.Rules28;
	const double Cm = D.ChunkM, X0 = D.Coord.X * Cm, Y0 = D.Coord.Y * Cm;
	TMap<uint64, FRDWChunkData::FInst> By;
	TArray<FRDWGroupMember28> Ms; FString Why; FVector2D Site;
	for (int32 K = 0; K < T.Groups.Num(); ++K)
	{
		const FRDWLayers28::FGroup& G = T.Groups[K];
		// (the cells whose site can fall in the chunk: a site lies within its own cell; the chunk holding it lays it whole)
		const int32 I0 = FMath::FloorToInt(X0 / G.CellM), I1 = FMath::FloorToInt((X0 + Cm) / G.CellM);
		const int32 J0 = FMath::FloorToInt(Y0 / G.CellM), J1 = FMath::FloorToInt((Y0 + Cm) / G.CellM);
		for (int32 Ci = I0; Ci <= I1; ++Ci)
			for (int32 Cj = J0; Cj <= J1; ++Cj)
			{
				uint32 S0 = 0;
				const FVector2D P = RDL28hSitePos(W, G, Ci, Cj, S0);
				if (P.X < X0 || P.X >= X0 + Cm || P.Y < Y0 || P.Y >= Y0 + Cm) continue;
				if (D.bTownHole && FMath::Abs(P.X - D.TownAt.X) < D.TownHalfM + G.ReachM + 6.0 && FMath::Abs(P.Y - D.TownAt.Y) < D.TownHalfM + G.ReachM + 6.0) continue;
				if (!RDWildGroupSite28(W, T, K, Ci, Cj, D.Trails28 != 0, Ms, Site, Why)) continue;
				++D.Groups28Sites;
				for (const FRDWGroupMember28& M : Ms)
				{
					const FRDWildFoliage& F = W.Biomes[M.Biome].Foliage[M.Foliage];
					FRDWChunkData::FInst& In = By.FindOrAdd(((uint64)(uint32)M.Biome << 32) | (uint32)M.Foliage);
					In.Biome = M.Biome; In.Foliage = M.Foliage; In.bNear = F.bNearOnly;
					FQuat Rq(FVector::UpVector, FMath::DegreesToRadians(M.Yaw));
					if (F.bAlign) Rq = FQuat::FindBetweenNormals(FVector::UpVector, M.N) * Rq;
					In.X.Add(FTransform(Rq, FVector((M.X - X0) * 100.0, (M.Y - Y0) * 100.0, M.Z - F.Sink * M.S), FVector(M.S)));
					++D.Groups28Members;
				}
			}
	}
	for (auto& Kv : By) if (Kv.Value.X.Num() > 0) D.Inst.Add(MoveTemp(Kv.Value));
	D.Groups28Ms += (FPlatformTime::Seconds() - T0) * 1000.0;
}

// ================================================================================================ the tests' hooks
FString ARDDungeonGenerator::GetWildGroups28Info() const
{
	int32 Appended = 0, Laid = 0;
	const FRDWLayers28* T = WildLayers28Snap.Get();
	for (int32 Bi = 0; Bi < WildBiomes.Num(); ++Bi)
		for (int32 Fi = 0; Fi < WildBiomes[Bi].Foliage.Num(); ++Fi)
			if (WildBiomes[Bi].Foliage[Fi].bGateOnly28)
			{
				++Appended;
				if (T && T->By.IsValidIndex(Bi) && T->By[Bi].IsValidIndex(Fi) && !T->By[Bi][Fi].bOff) ++Laid;
			}
	FString S = FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d|%d"), CVarRDGrass28.GetValueOnGameThread(), CVarRDMeadows28.GetValueOnGameThread(), RDWildLayers28Switch(),
		T ? (int32)T->Gates : -1, T ? T->Groups.Num() : -1, Appended, Laid, T ? T->Landmark : -1);
	if (T)
		for (const FRDWLayers28::FGroup& G : T->Groups)
			S += FString::Printf(TEXT(";%s|%d|%d|%d"), *G.Name, G.Biomes.Num(), G.Designs.Num(), G.Designs.Num() > 0 ? G.Designs[0].Num() : 0);
	return S;
}

TArray<FString> ARDDungeonGenerator::GetWildGroups28Sites(float Xm, float Ym, float MaxM, bool bRefused) const
{
	TArray<FString> Out;
	if (!Wild.IsValid() || !IsWildReady() || !WildLayers28Snap.IsValid()) return Out;
	const FRDWildWorld& W = *Wild;
	const FRDWLayers28& T = *WildLayers28Snap;
	// (every instance on the chunks near, by mesh, in world cm: a member is found laid within 30 cm of its place in plan)
	TMap<const UStaticMesh*, TArray<FVector>> Laid;
	const double R2 = FMath::Square(((double)MaxM + 60.0) * 100.0);
	const FVector2D At(Xm * 100.0, Ym * 100.0);
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C) || C->bMaking) continue;
		for (int32 Set = 0; Set < 2; ++Set)
			for (const UHierarchicalInstancedStaticMeshComponent* H : (Set == 0 ? C->Foliage : C->NearFoliage))
			{
				if (!H || !H->GetStaticMesh()) continue;
				TArray<FVector>& L = Laid.FindOrAdd(H->GetStaticMesh());
				for (int32 I = 0; I < H->GetInstanceCount(); ++I)
				{
					FTransform X; if (!H->GetInstanceTransform(I, X, true)) continue;
					if (FVector2D::DistSquared(FVector2D(X.GetLocation().X, X.GetLocation().Y), At) <= R2) L.Add(X.GetLocation());
				}
			}
	}
	const bool bTrails = RDWildTrails28Switch() != 0;
	TArray<FRDWGroupMember28> Ms; FString Why; FVector2D Site;
	for (int32 K = 0; K < T.Groups.Num(); ++K)
	{
		const FRDWLayers28::FGroup& G = T.Groups[K];
		const int32 I0 = FMath::FloorToInt((Xm - MaxM) / G.CellM), I1 = FMath::FloorToInt((Xm + MaxM) / G.CellM);
		const int32 J0 = FMath::FloorToInt((Ym - MaxM) / G.CellM), J1 = FMath::FloorToInt((Ym + MaxM) / G.CellM);
		for (int32 Ci = I0; Ci <= I1; ++Ci)
			for (int32 Cj = J0; Cj <= J1; ++Cj)
			{
				uint32 S0 = 0;
				const FVector2D P = RDL28hSitePos(W, G, Ci, Cj, S0);
				if (FVector2D::Distance(P, FVector2D(Xm, Ym)) > MaxM) continue;
				const bool bOk = RDWildGroupSite28(W, T, K, Ci, Cj, bTrails, Ms, Site, Why);
				if (!bOk && (!bRefused || Why == TEXT("draw") || Why == TEXT("biome"))) continue;
				int32 Found = 0; FString Mem;
				for (const FRDWGroupMember28& M : Ms)
				{
					const UStaticMesh* Mesh = W.Biomes.IsValidIndex(M.Biome) && WildBiomes.IsValidIndex(M.Biome) && WildBiomes[M.Biome].Foliage.IsValidIndex(M.Foliage) ? WildBiomes[M.Biome].Foliage[M.Foliage].Mesh.Get() : nullptr;
					bool bHere = false;
					if (const TArray<FVector>* L = Mesh ? Laid.Find(Mesh) : nullptr)
						for (const FVector& V : *L) if (FMath::Square(V.X - M.X * 100.0) + FMath::Square(V.Y - M.Y * 100.0) < 900.0) { bHere = true; break; }
					Found += bHere ? 1 : 0;
					Mem += FString::Printf(TEXT(";%s,%.2f,%.2f,%.1f,%d"), Mesh ? *Mesh->GetName() : TEXT("-"), M.X, M.Y, M.Z, bHere ? 1 : 0);
				}
				Out.Add(FString::Printf(TEXT("%s|%.2f|%.2f|%s|%d|%d|%.1f|%.1f|%.1f%s"), *G.Name, P.X, P.Y, *Why, Ms.Num(), Found,
					RDWildPathDist28(W, P.X, P.Y, 30.f, bTrails), RDL28hWaterDist(W, P.X, P.Y, 40.f, 2.f), RDL28hLandmarkDist(W, P.X, P.Y, 1000.f), *Mem));
			}
	}
	return Out;
}

FString ARDDungeonGenerator::GetWildMeadow28At(float Xm, float Ym, float RadiusM, bool bFull) const
{
	if (!Wild.IsValid() || !IsWildReady()) return TEXT("0");
	const FRDWildWorld& W = *Wild;
	FRDWSample Q; W.Sample(Xm, Ym, Q, true);
	const FVector2D Pw = RDWildPrevailing28(W);
	return FString::Printf(TEXT("%.4f|%.2f|%.1f|%.1f|%.4f|%.4f|%s|%.3f|%.2f"), RDWildCurve28(W, Xm, Ym, FMath::Clamp(RadiusM, 1.f, 30.f)),
		RDWildPathDist28(W, Xm, Ym, 30.f, RDWildTrails28Switch() != 0), bFull ? RDL28hWaterDist(W, Xm, Ym, 40.f, 2.f) : -1.f,
		bFull ? RDL28hLandmarkDist(W, Xm, Ym, 5000.f) : -1.f, Pw.X, Pw.Y, *W.BiomeName(Q.Biome), Q.W1, RDL28hSlope(W, Xm, Ym));
}

TArray<FString> ARDDungeonGenerator::GetWildGrass28Lines(const FString& Mesh, float MaxM) const
{
	TArray<FString> Out;
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!P) return Out;
	const FVector2D At(P->GetActorLocation().X, P->GetActorLocation().Y);
	const double R2 = FMath::Square((double)MaxM * 100.0);
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C) || C->bMaking) continue;
		for (int32 Set = 0; Set < 2; ++Set)
			for (const UHierarchicalInstancedStaticMeshComponent* H : (Set == 0 ? C->Foliage : C->NearFoliage))
			{
				if (!H || !RDL28hMeshIs(H->GetStaticMesh(), Mesh)) continue;
				const FString Mn = H->GetStaticMesh()->GetName();
				for (int32 I = 0; I < H->GetInstanceCount(); ++I)
				{
					FTransform X; if (!H->GetInstanceTransform(I, X, true)) continue;
					const FVector L = X.GetLocation();
					if (FVector2D::DistSquared(FVector2D(L.X, L.Y), At) > R2) continue;
					const FVector Up = X.GetRotation().GetUpVector();
					Out.Add(FString::Printf(TEXT("%s|%.1f|%.1f|%.1f|%.4f|%.4f|%.4f|%.4f|%d"), *Mn, L.X, L.Y, L.Z, X.GetScale3D().Z, Up.X, Up.Y, Up.Z, H->InstanceEndCullDistance));
				}
			}
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetWildLandmarks28(float Xm, float Ym, float MaxM) const
{
	TArray<FString> Out;
	if (!Wild.IsValid() || !IsWildReady()) return Out;
	const FRDWildWorld& W = *Wild;
	const FVector2D H(Xm, Ym);
	// (PR #271's review: the generator's WildTowerSite13 and RegionLandmarkOf15 ask the world's functions now, so they agree by
	// construction; each site is also checked against the rules as they stood before PR 10 (RDWildScenery13.cpp's and RDList15i.cpp's,
	// copied here unchanged), with the generator's own cell size, biomes and parsed kinds)
	auto TowerOld = [&](int32 I, int32 J, FVector2D& S) -> bool
	{
		const uint32 Hh = FRDWildWorld::Hash(I, J, W.Seed + 913u);
		S = FVector2D((I + 0.2 + 0.6 * ((Hh & 1023u) / 1023.0)) * WildLandmarkCellM, (J + 0.2 + 0.6 * (((Hh >> 10) & 1023u) / 1023.0)) * WildLandmarkCellM);
		FRDWSample Sq; W.Sample(S.X, S.Y, Sq, false);
		bool bOk = !(Sq.WaterKind != 0 || Sq.Road > 0.1f || Sq.Lava > 0.05f || !WildLandmarkBiomes.Contains(W.BiomeName(Sq.Biome)));
		if (bOk) { double Dt2 = 1e12; W.NearestTown(S.X, S.Y, Dt2); bOk = Dt2 >= 1500.0; }
		return bOk;
	};
	auto RegionOld = [&](FIntPoint Cell, int32 Slot, FVector2D& At, float& Yaw) -> int32
	{
		int32 Got = -1;
		const double X0 = W.Xs + Cell.X * W.CellM, Y0 = W.Yw + Cell.Y * W.CellM;
		if (X0 >= W.Xs && Y0 >= W.Yw && X0 + W.CellM <= W.Xn && Y0 + W.CellM <= W.Ye)
			for (int32 Try = 0; Try < 6 && Got < 0; ++Try)
			{
				const FVector2D S(X0 + (0.5 * Slot + 0.08 + 0.34 * FRDWildWorld::Rand01(Cell.X * 13 + Try, Cell.Y, W.Seed + 1601u + 7u * Slot)) * W.CellM, Y0 + (0.12 + 0.76 * FRDWildWorld::Rand01(Cell.X, Cell.Y * 13 + Try, W.Seed + 1602u + 7u * Slot)) * W.CellM);
				FRDWSample Q; W.Sample(S.X, S.Y, Q, false);
				const FString Bn = W.BiomeName(Q.Biome);
				const int32 Line = RegionLandmarkParsed15.IndexOfByPredicate([&](const FRegionLandmarkKind15& K) { return K.Biomes.Contains(Bn); });
				if (Line < 0) break;
				if (Q.WaterKind != 0 || Q.Lava > 0.05f || Q.Road > 0.02f || Q.Field > 0.05f) continue;
				bool bRing = true;
				for (int32 K = 0; K < 8 && bRing; ++K)
				{
					FRDWSample Qr; W.Sample(S.X + 70.0 * FMath::Cos(K * PI / 4.0), S.Y + 70.0 * FMath::Sin(K * PI / 4.0), Qr, false);
					bRing = Qr.WaterKind == 0 && Qr.Road <= 0.02f && Qr.Field <= 0.05f;
				}
				if (!bRing) continue;
				double Dt = 1e12; W.NearestTown(S.X, S.Y, Dt);
				if (Dt < 2500.0 || !W.ClearOfPlaces15(S, 160.0, true)) continue;
				Got = Line; At = S;
				Yaw = (float)(FRDWildWorld::Hash(Cell.X, Cell.Y, W.Seed + 1603u + 7u * Slot) % 360u);
			}
		return Got;
	};
	const bool bCellSame = FMath::IsNearlyEqual((double)WildLandmarkCellM, FRDWildWorld::LandmarkCellM28);
	const int32 I0 = FMath::FloorToInt((Xm - MaxM) / FRDWildWorld::LandmarkCellM28), I1 = FMath::FloorToInt((Xm + MaxM) / FRDWildWorld::LandmarkCellM28);
	const int32 J0 = FMath::FloorToInt((Ym - MaxM) / FRDWildWorld::LandmarkCellM28), J1 = FMath::FloorToInt((Ym + MaxM) / FRDWildWorld::LandmarkCellM28);
	for (int32 I = I0; I <= I1; ++I) for (int32 J = J0; J <= J1; ++J)
	{
		FVector2D S, S2, S3;
		const bool bW = W.LandmarkBiomes28.Num() > 0 && W.TowerSite28(I, J, S);
		const bool bG = WildLandmarkBiomes.Num() > 0 && WildTowerSite13(I, J, S2);
		const bool bO = WildLandmarkBiomes.Num() > 0 && TowerOld(I, J, S3);
		if ((bW && FVector2D::Distance(S, H) <= MaxM) || (bG && FVector2D::Distance(S2, H) <= MaxM) || (bO && FVector2D::Distance(S3, H) <= MaxM))
			Out.Add(FString::Printf(TEXT("tower|%.1f|%.1f|%d|%d"), bW ? S.X : (bO ? S3.X : S2.X), bW ? S.Y : (bO ? S3.Y : S2.Y),
				(bW == bG && (!bW || FVector2D::Distance(S, S2) < 0.01)) ? 1 : 0,
				(bCellSame && bW == bO && (!bW || FVector2D::Distance(S, S3) < 0.01)) ? 1 : 0));
	}
	if (RegionLandmarkLines15.Num() > 0)
	{
		ParseRegionLandmarks15();
		const int32 Ri0 = FMath::FloorToInt((Xm - MaxM - W.Xs) / W.CellM), Ri1 = FMath::FloorToInt((Xm + MaxM - W.Xs) / W.CellM);
		const int32 Rj0 = FMath::FloorToInt((Ym - MaxM - W.Yw) / W.CellM), Rj1 = FMath::FloorToInt((Ym + MaxM - W.Yw) / W.CellM);
		for (int32 I = Ri0; I <= Ri1; ++I) for (int32 J = Rj0; J <= Rj1; ++J)
			for (int32 Slot = 0; Slot < 2; ++Slot)
			{
				FVector2D S; float Yaw = 0.f;
				const int32 Line = W.RegionLandmark28(FIntPoint(I, J), Slot, S, Yaw);
				FRegionLandmark15 L;
				const bool bG = RegionLandmarkOf15(FIntPoint(I, J), Slot, L);
				FVector2D So; float Yo = 0.f;
				const int32 Lo = RegionOld(FIntPoint(I, J), Slot, So, Yo);
				if ((Line >= 0 && FVector2D::Distance(S, H) <= MaxM) || (bG && FVector2D::Distance(L.At, H) <= MaxM) || (Lo >= 0 && FVector2D::Distance(So, H) <= MaxM))
					Out.Add(FString::Printf(TEXT("region|%.1f|%.1f|%d|%d"), Line >= 0 ? S.X : (Lo >= 0 ? So.X : L.At.X), Line >= 0 ? S.Y : (Lo >= 0 ? So.Y : L.At.Y),
						((Line >= 0) == bG && (Line < 0 || (L.Line == Line && FVector2D::Distance(S, L.At) < 0.01))) ? 1 : 0,
						(Lo == Line && (Line < 0 || (FVector2D::Distance(S, So) < 0.01 && FMath::IsNearlyEqual(Yaw, Yo)))) ? 1 : 0));
			}
	}
	return Out;
}
