// The user's list of 2026-12-14 (docs/improvements28.txt; the plan docs/improvements28_plan.md), PR 11: the forests. In the five forest
// biomes (pine forests, boreal pine forest, taigas, temperate autumn forests, temperate aspen) each biome's copy of an entry may carry a
// forest rule (FRDWildForest28, SourceArt/wilderness/forests28.json through wild_layers28.apply_forests, written by 977 forests, which also
// appends the debris and the clearings' grass as entries of their own with their own density 0): the trees fewer on steep ground and more in
// the hollows (a slope band and PR 3's curvature over their Layer28), the undergrowth denser near the trees (PR 3's trees rule at a raised
// density), debris lying along the slope (Wildlands' fallen trees, branches, stumps and cut wood, Foliage Meshingun's and Rivervale's leaves,
// rocks) patched by a noise, and the forest opened round the lows of a noise of its own and where three forest paths meet (PR 5's clearings),
// with grass there and no tree. The rules are read only into a second table of rules (RDWildLayers28Build's bForests28), which a chunk's job
// is given when rd.Forests28 is on as it is asked (StampWildJob28, RDList28a.cpp); with rd.Forests28 0 the job gets the table of before,
// field for field, and the appended entries (their own density 0) lay nothing: the forests as before. Everything is a function of the
// world's seed and the point (the clearings' noise, the paths' clearings, the hashes), decided the same in the chunk's own loop and in
// FRDWScatter28's margin, so no chunk's edge is a seam whatever order they are made in.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDWildChunkData.h"
#include "ProceduralMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList28i, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDForests28(TEXT("rd.Forests28"), 1, TEXT("The forests' rules of forests28.json (977 forests: trees by slope and hollows, undergrowth near the trees, debris along the slope, clearings with grass) (1), or the forests as before the list of 2026-12-14's PR 11 (0); chunks asked after the change, read only with rd.WildLayers28 1"));

	/** the clearings round the noise's lows: the world's Perlin at 1 / 140 m (its own salt off the world's seed), open where it falls under
	 *  -0.36, eased over 0.08 (a clearing about every 2 to 4 hectares of forest, 30 to 70 m across); a forest path's clearing eased over 3 m
	 *  past its radius */
	constexpr double RDL28iOpenScaleM = 140.0;
	constexpr float RDL28iOpenBelow = -0.36f, RDL28iOpenSoft = 0.08f, RDL28iPathSoftM = 3.f;

	float RDL28iSmooth(float A, float B, float X)
	{
		if (B <= A) return X >= B ? 1.f : 0.f;
		const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	float RDL28iNoiseOpen(const FRDWildWorld& W, double X, double Y)
	{
		const float N = FRDWildWorld::Perlin(X / RDL28iOpenScaleM, Y / RDL28iOpenScaleM, HashCombine(W.Seed, 0x28F0E571u));
		return 1.f - RDL28iSmooth(RDL28iOpenBelow - RDL28iOpenSoft, RDL28iOpenBelow, N);
	}

	/** the drawn surface's height at a point of a chunk (cm, the chunk's frame), as RDList18.cpp's: its grid of every DrawEvery-th vertex, each
	 *  cell's two triangles split from (a+1, b) to (a, b+1) */
	bool RDL28iDrawnZ(const ARDWildChunk* C, int32 Nv, double StCm, double Lx, double Ly, float& Z)
	{
		if (!C || !C->Ground) return false;
		const FProcMeshSection* S = C->Ground->GetProcMeshSection(0);
		if (!S) return false;
		TArray<int32> Ix;
		const int32 Ev = FMath::Max(1, C->DrawEvery16);
		for (int32 I = 0; I < Nv; I += Ev) Ix.Add(I);
		if (Ix.Last() != Nv - 1) Ix.Add(Nv - 1);
		const int32 M = Ix.Num();
		if (S->ProcVertexBuffer.Num() < M * M) return false;
		auto Cell = [&](double L, int32& A, double& F)
		{
			const double G = L / StCm;
			A = 0; while (A + 2 < M && Ix[A + 1] <= G) ++A;
			F = FMath::Clamp((G - Ix[A]) / FMath::Max(1, Ix[A + 1] - Ix[A]), 0.0, 1.0);
		};
		if (Lx < 0.0 || Ly < 0.0 || Lx > (Nv - 1) * StCm || Ly > (Nv - 1) * StCm) return false;
		int32 A, B; double Fa, Fb; Cell(Lx, A, Fa); Cell(Ly, B, Fb);
		auto Pz = [&](int32 a, int32 b) { return S->ProcVertexBuffer[a * M + b].Position.Z; };
		const float Z00 = Pz(A, B), Z10 = Pz(A + 1, B), Z01 = Pz(A, B + 1), Z11 = Pz(A + 1, B + 1);
		Z = Fa + Fb <= 1.0 ? (float)(Z00 + (Z10 - Z00) * Fa + (Z01 - Z00) * Fb) : (float)(Z11 + (Z01 - Z11) * (1.0 - Fa) + (Z10 - Z11) * (1.0 - Fb));
		return true;
	}

	/** an entry's part in the forest, for the tests: a tree, debris, the clearings' grass (open), undergrowth (a trees rule), other */
	const TCHAR* RDL28iRole(const FRDWildFoliage& F, const FRDWLayers28::FEntry& E)
	{
		if (F.Kind == TEXT("tree")) return TEXT("tree");
		if (E.bDebris) return TEXT("debris");
		if (E.OpenOut < 0.5f && E.OpenIn >= 0.5f) return TEXT("open");
		if (E.L.bUseTrees) return TEXT("under");
		return TEXT("other");
	}

	float RDL28iPct(TArray<float>& V, float Q)
	{
		if (V.Num() == 0) return 0.f;
		V.Sort();
		return V[FMath::Clamp(FMath::FloorToInt(Q * (V.Num() - 1)), 0, V.Num() - 1)];
	}

	FString RDL28iMeshName(const UStaticMesh* M) { return M ? M->GetName() : FString(TEXT("-")); }
}

int32 RDWildForests28Switch() { return CVarRDForests28.GetValueOnAnyThread(); }

FRDWildLayer28 RDWildForest28Merge(const FRDWildLayer28& Base, const FRDWildLayer28& Over)
{
	FRDWildLayer28 L = Base;
	if (Over.bUseNoise) { L.bUseNoise = true; L.NoiseScaleM = Over.NoiseScaleM; L.NoiseContrast = Over.NoiseContrast; L.NoiseThreshold = Over.NoiseThreshold; L.NoiseOctave2 = Over.NoiseOctave2; }
	if (Over.bUseHeight) { L.bUseHeight = true; L.HeightMinM = Over.HeightMinM; L.HeightMaxM = Over.HeightMaxM; L.HeightSoftM = Over.HeightSoftM; L.HeightPrefer = Over.HeightPrefer; }
	if (Over.bUseSlope) { L.bUseSlope = true; L.SlopeMinDeg = Over.SlopeMinDeg; L.SlopeMaxDeg = Over.SlopeMaxDeg; L.SlopeSoftDeg = Over.SlopeSoftDeg; L.SlopePrefer = Over.SlopePrefer; }
	if (Over.bUseScale) { L.bUseScale = true; L.ScaleNoiseM = Over.ScaleNoiseM; L.ScaleMulMin = Over.ScaleMulMin; L.ScaleMulMax = Over.ScaleMulMax; }
	if (Over.bUseColor) { L.bUseColor = true; L.ColorNoiseM = Over.ColorNoiseM; L.ColorAmount = Over.ColorAmount; }
	if (Over.CullM > 0.f) L.CullM = Over.CullM;
	if (Over.FarCullM > 0.f && Over.FarShare > 0.f) { L.FarCullM = Over.FarCullM; L.FarShare = Over.FarShare; }
	if (Over.bUseCurve) { L.bUseCurve = true; L.CurveRadiusM = Over.CurveRadiusM; L.CurveDepthM = Over.CurveDepthM; L.CurveAmount = Over.CurveAmount; L.CurveSign = Over.CurveSign; L.CurveLeanDeg = Over.CurveLeanDeg; L.CurveRiseScale = Over.CurveRiseScale; }
	if (Over.bUseWater) { L.bUseWater = true; L.WaterDistM = Over.WaterDistM; L.WaterSoftM = Over.WaterSoftM; L.WaterNear = Over.WaterNear; L.WaterFar = Over.WaterFar; }
	if (Over.bUseTrees) { L.bUseTrees = true; L.TreeDistM = Over.TreeDistM; L.TreeSoftM = Over.TreeSoftM; L.TreeNear = Over.TreeNear; L.TreeFar = Over.TreeFar; }
	if (Over.bUsePaths) { L.bUsePaths = true; L.PathDistM = Over.PathDistM; L.PathSoftM = Over.PathSoftM; }
	if (Over.LeastM > 0.f) L.LeastM = Over.LeastM;
	if (Over.bUseEdge) { L.bUseEdge = true; L.bEdgeBiome = Over.bEdgeBiome; L.EdgeLo = Over.EdgeLo; L.EdgeHi = Over.EdgeHi; L.EdgeSoft = Over.EdgeSoft; L.EdgeNear = Over.EdgeNear; L.EdgeFar = Over.EdgeFar; }
	return L;
}

float RDWildForestOpen28(const FRDWildWorld& W, double X, double Y, const TArray<FVector>& TrailClear, float* OutNoise, float* OutTrail)
{
	const float On = RDL28iNoiseOpen(W, X, Y);
	float Ot = 0.f;
	const FVector2D P(X, Y);
	for (const FVector& C : TrailClear)
	{
		const double Dd = FVector2D::Distance(P, FVector2D(C.X, C.Y));
		if (Dd >= C.Z + RDL28iPathSoftM) continue;
		Ot = FMath::Max(Ot, 1.f - RDL28iSmooth((float)C.Z, (float)C.Z + RDL28iPathSoftM, (float)Dd));
	}
	if (OutNoise) *OutNoise = On;
	if (OutTrail) *OutTrail = Ot;
	return FMath::Max(On, Ot);
}

FString ARDDungeonGenerator::GetWildForests28Info() const
{
	const TSharedPtr<const FRDWLayers28, ESPMode::ThreadSafe> T = WildLayers28SnapF28;
	int32 Added = 0;
	for (const FRDWildBiome& B : WildBiomes) for (const FRDWildFoliage& F : B.Foliage) if (F.Forest28.bAdded) ++Added;
	FString S = FString::Printf(TEXT("%d|%d|%d|%d|%d"), RDWildForests28Switch(), RDWildLayers28Switch(), WildLayers28Version, T.IsValid() ? T->Forest : -1, Added);
	if (!T.IsValid()) return S;
	for (int32 Bi = 0; Bi < WildBiomes.Num() && Bi < T->By.Num(); ++Bi)
		for (int32 Fi = 0; Fi < WildBiomes[Bi].Foliage.Num() && Fi < T->By[Bi].Num(); ++Fi)
		{
			const FRDWildFoliage& F = WildBiomes[Bi].Foliage[Fi];
			const FRDWLayers28::FEntry& E = T->By[Bi][Fi];
			if (!E.bForest) continue;
			TArray<FString> Ru;
			const FRDWildLayer28& L = E.L;
			if (L.bUseNoise) Ru.Add(TEXT("noise")); if (L.bUseSlope) Ru.Add(TEXT("slope")); if (L.bUseCurve) Ru.Add(TEXT("curve"));
			if (L.bUseTrees) Ru.Add(TEXT("trees")); if (L.bUseScale) Ru.Add(TEXT("scale")); if (L.LeastM > 0.f) Ru.Add(TEXT("least"));
			if (L.bUsePaths) Ru.Add(TEXT("paths")); if (L.bUseHeight) Ru.Add(TEXT("height")); if (L.bUseWater) Ru.Add(TEXT("water"));
			S += FString::Printf(TEXT(";%s|%s|%s|%s|%.2f|%.2f|%.2f|%.2f|%d|%.1f|%.1f|%s|%d"), *WildBiomes[Bi].Name, *RDL28iMeshName(F.Mesh), *F.Kind, RDL28iRole(F, E),
				F.Density, E.Density, E.OpenIn, E.OpenOut, E.bDebris ? 1 : 0, E.DebrisYaw, E.DebrisSink, *FString::Join(Ru, TEXT(",")), F.Forest28.bAdded ? 1 : 0);
		}
	return S;
}

FString ARDDungeonGenerator::GetWildForest28At(float Xm, float Ym) const
{
	if (!Wild.IsValid() || !IsWildReady()) return TEXT("0");
	const FRDWildWorld& W = *Wild;
	TArray<FVector> Cl;
	if (RDWildTrails28Switch() != 0)
	{
		TArray<FVector4> Sg; TArray<double> Hw;
		RDWildTrailSegs28(W, FBox2D(FVector2D(Xm - 4.0, Ym - 4.0), FVector2D(Xm + 4.0, Ym + 4.0)), Sg, Hw, Cl);
	}
	float On = 0.f, Ot = 0.f;
	const float O = RDWildForestOpen28(W, Xm, Ym, Cl, &On, &Ot);
	const float Cv = RDWildCurve28(W, Xm, Ym, 20.f);
	const float Gx = (W.Height(Xm + 2.0, Ym) - W.Height(Xm - 2.0, Ym)) / 4.f, Gy = (W.Height(Xm, Ym + 2.0) - W.Height(Xm, Ym - 2.0)) / 4.f;
	const float Sl = FMath::RadiansToDegrees(FMath::Atan(FMath::Sqrt(Gx * Gx + Gy * Gy)));
	FRDWSample Q; W.Sample(Xm, Ym, Q, true);
	const FString Bn = W.Biomes.IsValidIndex(Q.Biome) ? W.Biomes[Q.Biome].Name : FString(TEXT("-"));
	const bool bBed = RDWildTrails28Switch() != 0 && RDWildTrailDist28(W, Xm, Ym, 1.f) <= 0.f;
	return FString::Printf(TEXT("%.4f|%.4f|%.4f|%.4f|%.2f|%s|%.3f|%d"), O, On, Ot, Cv, Sl, *Bn, Q.W1, bBed ? 1 : 0);
}

FString ARDDungeonGenerator::FindWildForest28Clearing(const FString& Biome, float Xm, float Ym, float MaxKm) const
{
	if (!Wild.IsValid() || !IsWildReady()) return TEXT("none|0");
	const FRDWildWorld& W = *Wild;
	int32 Bi = -1;
	for (int32 K = 0; K < W.Biomes.Num(); ++K) if (W.Biomes[K].Name.Equals(Biome, ESearchCase::IgnoreCase)) { Bi = K; break; }
	if (Bi < 0) return TEXT("none|no such biome");
	constexpr double StepM = 24.0;
	const int32 Rn = FMath::Clamp(FMath::CeilToInt(FMath::Min(MaxKm, 10.f) * 1000.0 / StepM), 1, 420);
	int32 Tried = 0;
	for (int32 R = 0; R <= Rn; ++R)
		for (int32 Dx = -R; Dx <= R; ++Dx)
			for (int32 Dy = -R; Dy <= R; ++Dy)
			{
				if (FMath::Max(FMath::Abs(Dx), FMath::Abs(Dy)) != R) continue;
				const double X = Xm + Dx * StepM, Y = Ym + Dy * StepM;
				++Tried;
				if (RDL28iNoiseOpen(W, X, Y) < 0.97f) continue;
				FRDWSample Q; W.Sample(X, Y, Q, true);
				const float Wb = Q.Biome == Bi ? Q.W1 : (Q.Biome2 == Bi ? 1.f - Q.W1 : 0.f);
				if (Wb < 0.8f || Q.WaterKind || Q.Road > 0.f || Q.Terrace > 0.f || Q.Field > 0.f) continue;
				// (its extent: where the openness falls under 0.95 along the lines through it, 1 m steps, 90 m at most)
				double Ext[4];
				const double Dir[4][2] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };
				for (int32 K = 0; K < 4; ++K)
				{
					double D = 0.0;
					while (D < 90.0 && RDL28iNoiseOpen(W, X + Dir[K][0] * (D + 1.0), Y + Dir[K][1] * (D + 1.0)) >= 0.95f) D += 1.0;
					Ext[K] = D;
				}
				return FString::Printf(TEXT("ok|%.1f|%.1f|%.1f|%.1f|%.1f|%.1f"), X, Y, X - Ext[0], X + Ext[1], Y - Ext[2], Y + Ext[3]);
			}
	return FString::Printf(TEXT("none|%d"), Tried);
}

FString ARDDungeonGenerator::GetWildForest28Debris(float MaxM) const
{
	if (!Wild.IsValid() || !IsWildReady() || !WildLayers28SnapF28.IsValid()) return FString();
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!P) return FString();
	const FVector At = P->GetActorLocation();
	// (the debris entries' meshes, by the forests' table)
	TSet<const UStaticMesh*> Debris;
	const FRDWLayers28& T = *WildLayers28SnapF28;
	for (int32 Bi = 0; Bi < WildBiomes.Num() && Bi < T.By.Num(); ++Bi)
		for (int32 Fi = 0; Fi < WildBiomes[Bi].Foliage.Num() && Fi < T.By[Bi].Num(); ++Fi)
			if (T.By[Bi][Fi].bDebris && WildBiomes[Bi].Foliage[Fi].Mesh) Debris.Add(WildBiomes[Bi].Foliage[Fi].Mesh);
	const int32 Nv = FMath::RoundToInt(WildChunkM / WildStepM) + 1;
	const double StCm = WildStepM * 100.0;
	const bool bTrails = RDWildTrails28Switch() != 0;
	struct FAcc { TArray<float> Mid, Hi, Lo; int32 InBand = 0, OnTrail = 0; };
	TMap<FString, FAcc> By;
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C) || C->bMaking) continue;
		const FVector O = C->GetActorLocation();
		for (const TArray<TObjectPtr<UHierarchicalInstancedStaticMeshComponent>>* L : { &C->Foliage, &C->NearFoliage })
			for (const UHierarchicalInstancedStaticMeshComponent* H : *L)
			{
				if (!H || !H->GetStaticMesh() || !Debris.Contains(H->GetStaticMesh())) continue;
				const UStaticMesh* Ms = H->GetStaticMesh();
				const FBox Bx = Ms->GetBoundingBox();
				const FVector Mc = Bx.GetCenter();
				FAcc& A = By.FindOrAdd(Ms->GetName());
				for (int32 I = 0; I < H->GetInstanceCount(); ++I)
				{
					FTransform X; H->GetInstanceTransform(I, X, true);
					if (FVector::Dist2D(X.GetLocation(), At) > MaxM * 100.0) continue;
					const FVector Wm = X.TransformPosition(FVector(Mc.X, Mc.Y, Bx.Min.Z)) - O;
					float Zg; if (!RDL28iDrawnZ(C, Nv, StCm, Wm.X, Wm.Y, Zg)) continue;
					const float Dm = (float)Wm.Z - Zg;
					float Hi = -1e9f, Lo = 1e9f; bool bAll = true;
					for (int32 Cn = 0; Cn < 4; ++Cn)
					{
						const FVector Lc(Mc.X + 0.7 * (((Cn & 1) ? Bx.Max.X : Bx.Min.X) - Mc.X), Mc.Y + 0.7 * (((Cn & 2) ? Bx.Max.Y : Bx.Min.Y) - Mc.Y), Bx.Min.Z);
						const FVector Wc = X.TransformPosition(Lc) - O;
						float Zc; if (!RDL28iDrawnZ(C, Nv, StCm, Wc.X, Wc.Y, Zc)) { bAll = false; break; }
						Hi = FMath::Max(Hi, (float)Wc.Z - Zc); Lo = FMath::Min(Lo, (float)Wc.Z - Zc);
					}
					A.Mid.Add(Dm);
					if (Dm >= -30.f && Dm <= 8.f) ++A.InBand;
					if (bAll) { A.Hi.Add(Hi); A.Lo.Add(Lo); }
					const FVector Wp = X.GetLocation();
					if (bTrails && RDWildTrailDist28(*Wild, Wp.X / 100.0, Wp.Y / 100.0, 1.f) <= 0.f) ++A.OnTrail;
				}
			}
	}
	TArray<FString> Out;
	for (auto& Kv : By)
	{
		FAcc& A = Kv.Value;
		if (A.Mid.Num() == 0) continue;
		const int32 N = A.Mid.Num();
		const float P10 = RDL28iPct(A.Mid, 0.1f), P50 = RDL28iPct(A.Mid, 0.5f), P90 = RDL28iPct(A.Mid, 0.9f);
		// (PR #272's review: the instances whose corners were measured (all inside its chunk) last; 0 is no measure at all)
		Out.Add(FString::Printf(TEXT("%s|%d|%.1f|%.1f|%.1f|%d|%.1f|%.1f|%d|%d"), *Kv.Key, N, P10, P50, P90, A.InBand, RDL28iPct(A.Hi, 0.9f), RDL28iPct(A.Lo, 0.1f), A.OnTrail, A.Hi.Num()));
	}
	UE_LOG(LogRDList28i, Verbose, TEXT("RDL28i debris within %.0f m: %d meshes"), MaxM, Out.Num());
	return FString::Join(Out, TEXT(";"));
}
