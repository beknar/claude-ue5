// The user's list of 2026-12-14 (docs/improvements28.txt; the plan docs/improvements28_plan.md), PR 12: the savannahs. "Grass: high,
// near-continuous, strong height and colour variation, wind; trees (acacia-style): very low, widely spaced, a least distance so they do not
// cluster, the flatter ground preferred; shrubs and rocks: sparse, often near trees or along trails."
//
// Everything is behind rd.Savannah28 (1 by default; 0 the savannahs as before), read once as a chunk's job is asked (StampWildJob28) and
// stamped into it (FRDWChunkData::Savannah28), never read by a worker:
//   - the entries 977 savannah appends to the savannahs' table (SourceArt/wilderness/savannah28.json's "entries": more tall and short dry
//     grass, savannah shrubs, rocks) carry bSavannahOnly28 and are laid only with the switch on (RDWildChunk.cpp's loop and FRDWScatter28's
//     Gather skip them off). They come after every other entry, so with the switch off every other entry keeps its salt (by its biome, mesh
//     and occurrence) and its plants;
//   - the json's "rules" go onto the savannahs' entries' SavannahLayer28 (bSavannahRule28), which rd.Savannah28's table takes instead of
//     Layer28 (RDWildLayers28Build's bSavannah28: WildSavannah28Snap beside WildLayers28Snap). Off, the job is given the table before and
//     layers28.json's shared rules run as they did. (PR 5's review: a feature's rule in the shared json ran whatever its switch.)
// What the rules use beside PR 2's and PR 3's: a near-trails rule (FRDWildLayer28::bUseNearTrails: PR 5's trails alone, the nearer of a tree
// and a trail counting where the tree rule is set too) for the shrubs and rocks, and a least distance taken across a named group of entries
// (LeastGroup: the two acacia meshes thinned together; by the mesh alone two acacias of the two meshes stood any distance apart). Both are
// RDList28a.cpp's FRDWScatter28's, decided over the chunk's margin as every neighbourhood rule (no seam whatever order the chunks come in).
// The swaying is PR 8's (977 wind, run after 977 savannah so the appended grasses take it); the colour goes into custom data float 0 as
// PR 2's (no wild material reads it yet: PR 14).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDWildChunkData.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/Crc.h"
#include "Async/ParallelFor.h"

namespace
{
	TAutoConsoleVariable<int32> CVarRDSavannah28(TEXT("rd.Savannah28"), 1, TEXT("The savannahs of the list of 2026-12-14's PR 12 (977 savannah: their appended grasses, shrubs and rocks, their rules) (1), or the savannahs as before it (0); chunks asked after the change"));

	FString RDL28jWhat(const FRDWildLayer28& L)
	{
		TArray<FString> W;
		if (L.bUseNoise) W.Add(TEXT("noise")); if (L.bUseHeight) W.Add(TEXT("height")); if (L.bUseSlope) W.Add(TEXT("slope"));
		if (L.bUseScale) W.Add(TEXT("scale")); if (L.bUseColor) W.Add(TEXT("color")); if (L.CullM > 0.f) W.Add(TEXT("cull"));
		if (L.FarCullM > 0.f && L.FarShare > 0.f) W.Add(TEXT("far"));
		if (L.bUseCurve) W.Add(TEXT("curve")); if (L.bUseWater) W.Add(TEXT("water")); if (L.bUseTrees) W.Add(TEXT("trees"));
		if (L.bUsePaths) W.Add(TEXT("paths")); if (L.LeastM > 0.f) W.Add(TEXT("least")); if (L.bUseEdge) W.Add(TEXT("edge"));
		if (L.bUseNearTrails) W.Add(TEXT("neartrails")); if (!L.LeastGroup.IsEmpty()) W.Add(FString::Printf(TEXT("group=%s"), *L.LeastGroup));
		return FString::Join(W, TEXT(","));
	}

	float RDL28jPct(TArray<float> V, float Q)
	{
		if (V.Num() == 0) return -1.f;
		V.Sort();
		return V[FMath::Clamp(FMath::FloorToInt(Q * (V.Num() - 1)), 0, V.Num() - 1)];
	}

	float RDL28jMean(const TArray<float>& V)
	{
		if (V.Num() == 0) return -1.f;
		double S = 0.0; for (const float X : V) S += X;
		return (float)(S / V.Num());
	}

	/** the world's slope at a point (degrees, from Height 2 m each way: as the probes of PR 2 read it) */
	float RDL28jSlope(const FRDWildWorld& W, double X, double Y)
	{
		const float Gx = (W.Height(X + 2.0, Y) - W.Height(X - 2.0, Y)) / 4.f, Gy = (W.Height(X, Y + 2.0) - W.Height(X, Y - 2.0)) / 4.f;
		return FMath::RadiansToDegrees(FMath::Atan(FMath::Sqrt(Gx * Gx + Gy * Gy)));
	}

	/** points in 16 m cells, for the nearest of them */
	struct FRDL28jGrid
	{
		TArray<FVector2D> P; TMap<FIntPoint, TArray<int32>> Cells;
		void Add(const FVector2D& Q) { const int32 N = P.Add(Q); Cells.FindOrAdd(FIntPoint(FMath::FloorToInt(Q.X / 16.0), FMath::FloorToInt(Q.Y / 16.0))).Add(N); }
		/** the nearest point's distance (MaxM when none within), Skip an index left out (the point itself) */
		float Nearest(const FVector2D& Q, float MaxM, int32 Skip = -1, int32* OutK = nullptr) const
		{
			double Best = MaxM; int32 Bk = -1;
			const int32 Ci = FMath::FloorToInt(Q.X / 16.0), Cj = FMath::FloorToInt(Q.Y / 16.0), Rn = FMath::CeilToInt(MaxM / 16.0);
			for (int32 I = Ci - Rn; I <= Ci + Rn; ++I)
				for (int32 J = Cj - Rn; J <= Cj + Rn; ++J)
					if (const TArray<int32>* L = Cells.Find(FIntPoint(I, J)))
						for (const int32 K : *L) { if (K == Skip) continue; const double D = FVector2D::Distance(P[K], Q); if (D < Best) { Best = D; Bk = K; } }
			if (OutK) *OutK = Bk;
			return (float)Best;
		}
		/** the points with an index over K within R of point K: their indices */
		void Within(int32 K, float R, TArray<int32>& Out) const
		{
			Out.Reset();
			const FVector2D& Q = P[K];
			const int32 Ci = FMath::FloorToInt(Q.X / 16.0), Cj = FMath::FloorToInt(Q.Y / 16.0), Rn = FMath::CeilToInt(R / 16.0);
			for (int32 I = Ci - Rn; I <= Ci + Rn; ++I)
				for (int32 J = Cj - Rn; J <= Cj + Rn; ++J)
					if (const TArray<int32>* L = Cells.Find(FIntPoint(I, J)))
						for (const int32 O : *L) if (O > K && FVector2D::Distance(P[O], Q) < R) Out.Add(O);
		}
	};
}

int32 RDWildSavannah28Switch() { return CVarRDSavannah28.GetValueOnAnyThread(); }

TArray<FRDWildBiome> RDWildSavannah28Strip(const TArray<FRDWildBiome>& Biomes)
{
	TArray<FRDWildBiome> Out = Biomes;
	for (FRDWildBiome& B : Out)
	{
		B.Foliage.RemoveAll([](const FRDWildFoliage& F) { return F.bSavannahOnly28; });
		for (FRDWildFoliage& F : B.Foliage) { F.bSavannahRule28 = false; F.SavannahLayer28 = FRDWildLayer28(); }
	}
	return Out;
}

FString ARDDungeonGenerator::GetWildSavannah28Info() const
{
	int32 Only = 0, Ruled = 0;
	FString Rest;
	for (const FRDWildBiome& B : WildBiomes)
		for (const FRDWildFoliage& F : B.Foliage)
		{
			if (!F.bSavannahOnly28 && !F.bSavannahRule28) continue;
			Only += F.bSavannahOnly28 ? 1 : 0; Ruled += F.bSavannahRule28 ? 1 : 0;
			Rest += FString::Printf(TEXT(";%s|%s|%d|%d|%s"), *B.Name, F.Mesh ? *F.Mesh->GetName() : TEXT("-"), F.bSavannahOnly28 ? 1 : 0, F.bSavannahRule28 ? 1 : 0,
				*RDL28jWhat(F.bSavannahRule28 ? F.SavannahLayer28 : F.Layer28));
		}
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d"), RDWildSavannah28Switch(), WildLayers28Version, Only, Ruled,
		// (PR #273's review: the table the jobs take with both switches as they are, rd.Forests28's too: WildLayers28SnapFS28 by default)
		WildLayers28Pick(RDWildForests28Switch() != 0, true).IsValid() ? WildLayers28Pick(RDWildForests28Switch() != 0, true)->Rules : -1,
		WildLayers28Pick(RDWildForests28Switch() != 0, true).IsValid() ? WildLayers28Pick(RDWildForests28Switch() != 0, true)->Neigh : -1,
		WildLayers28Snap.IsValid() ? WildLayers28Snap->Rules : -1) + Rest;
}

bool ARDDungeonGenerator::ViewSavannah28(float Xm, float Ym, float UpM, float Yaw, float PitchDeg)
{
	if (UpM <= 0.f) return ViewFromAbove28(0.f, 0.f, 0.f, 0.f);          // (her view back, the camera taken away)
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !Wild.IsValid() || !Wild->bReady || !GetWorld()) return false;
	ACameraActor* Cam = Cast<ACameraActor>(WildTrailCam28.Get());
	if (!IsValid(Cam))
	{
		FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Cam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform::Identity, Sp);
		if (!Cam) return false;
		Cam->GetCameraComponent()->SetConstraintAspectRatio(false);
		Cam->GetCameraComponent()->SetFieldOfView(70.f);
		WildTrailCam28 = Cam;
	}
	// (over the world's ground: the drawn ground is within centimetres of it on the savannahs' gentle slopes)
	const float Gz = Wild->ToZ(Wild->Height(Xm, Ym));
	Cam->SetActorLocationAndRotation(FVector(Xm * 100.0, Ym * 100.0, Gz + UpM * 100.0), FRotator(FMath::Clamp(PitchDeg, -90.f, 30.f), Yaw, 0.f));
	PC->SetViewTarget(Cam);
	return true;
}

// ---- RDWildProbe -Savannah28: the savannahs measured without a game
bool RDWildSavannah28Probe(const FRDWildWorld& W, const FRDWildWorld& W0, const TArray<FRDWildBiome>& Biomes, const TArray<FRDWildBiome>& Biomes0, double X, double Y, double Half, double ChunkM, double StepM, FString& Out)
{
	const int32 Si = Biomes.IndexOfByPredicate([](const FRDWildBiome& B) { return B.Name.Equals(TEXT("savannahs"), ESearchCase::IgnoreCase); });
	if (Si < 0) { Out += TEXT("savannah|none such\n"); return false; }
	int32 NOnly = 0, NRule = 0;
	for (const FRDWildFoliage& F : Biomes[Si].Foliage) { NOnly += F.bSavannahOnly28 ? 1 : 0; NRule += F.bSavannahRule28 ? 1 : 0; }
	Out += FString::Printf(TEXT("table|savannah entries %d (%d only, %d with a savannah rule)|without PR 12 %d\n"), Biomes[Si].Foliage.Num(), NOnly, NRule, Biomes0.IsValidIndex(Si) ? Biomes0[Si].Foliage.Num() : -1);
	// (its point: as the layers' probe finds a biome's)
	bool bFound = false; double Px = X, Py = Y;
	for (int32 Ring = 0; Ring <= 80 && !bFound; ++Ring)
		for (int32 Q = 0; Q < FMath::Max(1, Ring * 8) && !bFound; ++Q)
		{
			const double A = 2.0 * UE_DOUBLE_PI * Q / FMath::Max(1, Ring * 8), Rm = Ring * 1000.0;
			const double Qx = X + Rm * FMath::Cos(A), Qy = Y + Rm * FMath::Sin(A);
			FRDWSample S; W.Sample(Qx, Qy, S, true, 2.f);
			if (S.Biome == Si && S.W1 >= 0.85f && !S.WaterKind && S.Road < 0.05f && S.Field < 0.3f) { Px = Qx; Py = Qy; bFound = true; }
		}
	if (!bFound) { Out += TEXT("savannah|no point within 80 km\n"); return false; }
	const TSharedPtr<const FRDWLayers28, ESPMode::ThreadSafe> T0 = RDWildLayers28Build(Biomes0, 1), TOff = RDWildLayers28Build(Biomes, 2), TOn = RDWildLayers28Build(Biomes, 3, 0, nullptr, false, true);
	const int32 C0x = FMath::FloorToInt((Px - Half) / ChunkM), C0y = FMath::FloorToInt((Py - Half) / ChunkM);
	const int32 Nc = FMath::Max(1, FMath::CeilToInt(2.0 * Half / ChunkM));
	// (0 the table without PR 12 on its own world, 1 rd.Savannah28 0, 2 rd.Savannah28 1, 3 the same in the reverse order one at a time;
	// each with rd.WildLayers28 1 and rd.Trails28 1; the tables without PR 10's gates and groups and PR 11's forests' table: the
	// savannahs carry none of them)
	TArray<FRDWChunkData> Runs[4];
	double Ms[4] = { 0, 0, 0, 0 };
	for (int32 R = 0; R < 4; ++R)
	{
		Runs[R].SetNum(Nc * Nc);
		const double T1 = FPlatformTime::Seconds();
		auto Make = [&](int32 K)
		{
			FRDWChunkData& D = Runs[R][K];
			D.Coord = FIntPoint(C0x + K / Nc, C0y + K % Nc); D.ChunkM = ChunkM; D.StepM = StepM; D.bCollision = false;
			D.Layers28 = 1; D.Trails28 = 1; D.Savannah28 = R >= 2 ? 1 : 0;
			D.Rules28 = R == 0 ? T0 : R == 1 ? TOff : TOn;
			RDWildComputeChunk(R == 0 ? W0 : W, D);
		};
		if (R < 3) ParallelFor(Nc * Nc, Make);
		else for (int32 K = Nc * Nc - 1; K >= 0; --K) Make(K);
		Ms[R] = (FPlatformTime::Seconds() - T1) * 1000.0;
	}
	auto Digest = [](const TArray<FRDWChunkData>& Rs, int32& N)
	{
		uint32 Dg = 0; N = 0;
		for (const FRDWChunkData& D : Rs) for (const FRDWChunkData::FInst& In : D.Inst)
			for (const FTransform& T : In.X)
			{
				const FVector L = T.GetLocation();
				const int32 V[9] = { D.Coord.X, D.Coord.Y, In.Biome, In.Foliage, FMath::RoundToInt(L.X), FMath::RoundToInt(L.Y), FMath::RoundToInt(L.Z), FMath::RoundToInt(T.GetScale3D().Z * 1000.f), In.bFar28 ? 1 : 0 };
				Dg = FCrc::MemCrc32(V, sizeof(V), Dg); ++N;
			}
		return Dg;
	};
	int32 N0 = 0, N1 = 0, N2 = 0, N3 = 0;
	const uint32 D0 = Digest(Runs[0], N0), D1 = Digest(Runs[1], N1), D2 = Digest(Runs[2], N2), D3 = Digest(Runs[3], N3);
	double Wk[4] = { 0, 0, 0, 0 };
	for (int32 R = 0; R < 4; ++R) for (const FRDWChunkData& D : Runs[R]) Wk[R] += D.Ms;
	Out += FString::Printf(TEXT("savannah|at %.0f %.0f|%d chunks|ms before %.0f off %.0f on %.0f|worker ms before %.0f off %.0f on %.0f\n"), Px, Py, Nc * Nc, Ms[0], Ms[1], Ms[2], Wk[0], Wk[1], Wk[2]);
	Out += FString::Printf(TEXT("off|before %08x %d|off %08x %d|same %d\n"), D0, N0, D1, N1, D0 == D1 && N0 == N1 ? 1 : 0);
	Out += FString::Printf(TEXT("order|on %08x %d|reversed %08x %d|same %d\n"), D2, N2, D3, N3, D2 == D3 && N2 == N3 ? 1 : 0);
	{
		int32 Cands = 0, Margin = 0, Thinned = 0; double NMs = 0.0;
		for (const FRDWChunkData& D : Runs[2]) { Cands += D.Neigh28Cands; Margin += D.Neigh28Margin; Thinned += D.Neigh28Thinned; NMs += D.Neigh28Ms; }
		Out += FString::Printf(TEXT("neigh|on|ms %.0f of %.0f|candidates %d margin %d thinned %d\n"), NMs, Wk[2], Cands, Margin, Thinned);
	}
	// ---- the measures, rd.Savannah28 0 and 1 (runs 1 and 2)
	const FBox2D Sq(FVector2D(Px - Half, Py - Half), FVector2D(Px + Half, Py + Half));
	for (int32 R = 1; R <= 2; ++R)
	{
		const TCHAR* Rn = R == 1 ? TEXT("off") : TEXT("on");
		FRDL28jGrid Trees, Acacias;
		TArray<FIntPoint> AcaciaChunk;
		struct FPl { FVector2D P; int32 Fi = 0; float Sc = 1.f, Ti = 0.f; bool bFar = false, bTint = false; };
		TArray<FPl> Pl;          // (the savannahs' own entries' plants)
		for (const FRDWChunkData& D : Runs[R])
			for (const FRDWChunkData::FInst& In : D.Inst)
			{
				if (!Biomes.IsValidIndex(In.Biome) || !Biomes[In.Biome].Foliage.IsValidIndex(In.Foliage)) continue;
				const FRDWildFoliage& F = Biomes[In.Biome].Foliage[In.Foliage];
				const bool bTree = F.Kind == TEXT("tree");
				for (int32 I = 0; I < In.X.Num(); ++I)
				{
					const FVector L = In.X[I].GetLocation();
					const FVector2D Wp(D.Coord.X * ChunkM + L.X / 100.0, D.Coord.Y * ChunkM + L.Y / 100.0);
					if (bTree) Trees.Add(Wp);
					if (In.Biome != Si) continue;
					if (bTree) { Acacias.Add(Wp); AcaciaChunk.Add(D.Coord); }
					FPl P; P.P = Wp; P.Fi = In.Foliage; P.Sc = In.X[I].GetScale3D().Z; P.bFar = In.bFar28;
					if (In.Tint28.IsValidIndex(I)) { P.Ti = In.Tint28[I]; P.bTint = true; }
					Pl.Add(P);
				}
			}
		// (the acacias: each one's nearest acacia (both meshes), the pairs nearer than 16 m (across a chunk's edge apart), their ground's slope)
		{
			TArray<float> Nn, Sl; int32 Under = 0, UnderEdge = 0;
			TArray<int32> Near;
			for (int32 K = 0; K < Acacias.P.Num(); ++K)
			{
				if (!Sq.IsInside(Acacias.P[K])) continue;
				Nn.Add(Acacias.Nearest(Acacias.P[K], 200.f, K));
				// (every pair nearer than 16 m, each once)
				Acacias.Within(K, 16.f, Near);
				for (const int32 O : Near) { ++Under; if (AcaciaChunk[O] != AcaciaChunk[K]) ++UnderEdge; }
				Sl.Add(RDL28jSlope(W, Acacias.P[K].X, Acacias.P[K].Y));
			}
			int32 Over8 = 0; for (const float S : Sl) if (S > 8.f) ++Over8;
			// (the ground the acacias could stand on: the square's savannah points, a 20 m lattice, their slopes)
			TArray<float> Gs;
			for (double Gx = Sq.Min.X + 10.0; Gx < Sq.Max.X; Gx += 20.0)
				for (double Gy = Sq.Min.Y + 10.0; Gy < Sq.Max.Y; Gy += 20.0)
				{
					FRDWSample S; W.Sample(Gx, Gy, S, false);
					if (S.Biome != Si || S.WaterKind || S.Road > 0.15f) continue;
					Gs.Add(RDL28jSlope(W, Gx, Gy));
				}
			int32 GOver8 = 0; for (const float S : Gs) if (S > 8.f) ++GOver8;
			Out += FString::Printf(TEXT("acacias|%s|n %d|nn min %.2f p10 %.2f median %.2f|pairs under 16 m %d (across chunk edges %d)|slope mean %.2f p90 %.2f over 8 %.3f|ground slope mean %.2f over 8 %.3f\n"),
				Rn, Nn.Num(), RDL28jPct(Nn, 0.f), RDL28jPct(Nn, 0.1f), RDL28jPct(Nn, 0.5f), Under, UnderEdge, RDL28jMean(Sl), RDL28jPct(Sl, 0.9f),
				Sl.Num() ? (float)Over8 / Sl.Num() : -1.f, RDL28jMean(Gs), Gs.Num() ? (float)GOver8 / Gs.Num() : -1.f);
		}
		// (the shrubs and rocks: the nearer of a tree and a trail's edge, against random points of the square's savannah)
		auto NearOf = [&](const FVector2D& Q) { return FMath::Min(Trees.Nearest(Q, 60.f), RDWildTrailDist28(W, Q.X, Q.Y, 60.f)); };
		TArray<float> Rnd;
		for (int32 K = 0; K < 1500; ++K)
		{
			const FVector2D Q(Sq.Min.X + FRDWildWorld::Rand01(K, R, 0x28C01u) * 2.0 * Half, Sq.Min.Y + FRDWildWorld::Rand01(K, R, 0x28C02u) * 2.0 * Half);
			FRDWSample S; W.Sample(Q.X, Q.Y, S, false);
			if (S.Biome != Si || S.WaterKind || S.Road > 0.15f) continue;
			Rnd.Add(NearOf(Q));
		}
		for (const TCHAR* Kind : { TEXT("bush"), TEXT("rock") })
		{
			TArray<float> Dv;
			for (const FPl& P : Pl) if (Sq.IsInside(P.P) && Biomes[Si].Foliage[P.Fi].Kind == Kind) Dv.Add(NearOf(P.P));
			const float Mr = RDL28jPct(Rnd, 0.5f), Md = RDL28jPct(Dv, 0.5f);
			Out += FString::Printf(TEXT("near|%s|%s|n %d|median %.2f mean %.2f|random n %d median %.2f mean %.2f|ratio %.3f\n"), Rn, Kind, Dv.Num(), Md, RDL28jMean(Dv), Rnd.Num(), Mr, RDL28jMean(Rnd),
				Mr > 0.f && Md >= 0.f ? Md / Mr : -1.f);
		}
		// (the grasses, entry by entry: their count, scale's spread, far form and colour)
		for (int32 Fi = 0; Fi < Biomes[Si].Foliage.Num(); ++Fi)
		{
			const FRDWildFoliage& F = Biomes[Si].Foliage[Fi];
			if (F.Kind != TEXT("grass")) continue;
			TArray<float> Sc, Ti; int32 Far = 0;
			for (const FPl& P : Pl) if (P.Fi == Fi && Sq.IsInside(P.P)) { Sc.Add(P.Sc); if (P.bTint) Ti.Add(P.Ti); if (P.bFar) ++Far; }
			Out += FString::Printf(TEXT("grass|%s|%s|%d|only %d|n %d|per ha %.0f|scale p10 %.3f p90 %.3f|far %d|tinted %d p10 %.3f p90 %.3f\n"), Rn, F.Mesh ? *F.Mesh->GetName() : TEXT("-"), Fi,
				F.bSavannahOnly28 ? 1 : 0, Sc.Num(), Sc.Num() / (4.0 * Half * Half / 10000.0), RDL28jPct(Sc, 0.1f), RDL28jPct(Sc, 0.9f), Far, Ti.Num(), RDL28jPct(Ti, 0.1f), RDL28jPct(Ti, 0.9f));
		}
	}
	return true;
}
