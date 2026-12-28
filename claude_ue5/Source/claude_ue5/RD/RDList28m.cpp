// The user's list of 2026-12-14 (docs/improvements28.txt; the plan docs/improvements28_plan.md), PR 15: PCG at run time (RDList28m.h).
//
// rd.WildPcg28 1: the entries of the layer kinds that have a graph (977 pcg: PCG_W28_<kind>, the generator's WildPcgKinds28 /
// WildPcgGraphs28) are passed by the C++ scatter (RDWildChunk.cpp) and laid by a UPCGComponent of the chunk running its kind's graph:
//   - the chunk's worker keeps what the scatter reads (FRDWPcgField28, immutable);
//   - the graph's points node (URDWildPcgPoints28Settings) decides each candidate by the entry's rules on that field, on PCG's workers
//     (not on the main thread; cacheable by the chunk's key: the runtime cache is pcg.Cache.Runtime.Enabled, off by default);
//   - its spawner (URDWildPcgSpawn28Settings) gives the plants to the chunk's own instanced components and its kept near set, on the game
//     thread in slices of rd.WildPcg28SliceMs (PCG calls it again while it returns false);
//   - a graph past rd.WildPcg28Timeout, or one that ends without its spawner having run, is cancelled and its plants laid from the same
//     rules (the fallback: the points made on the thread pool, then laid in slices from where the spawner stopped): a chunk always gets
//     its plants once.
// An entry whose rule looks past the chunk (PR 3's neighbourhood rules, PR 11's debris), a field crop and the PR 10 groups stay with C++.
// Not on the GPU: a C++ element runs on the CPU in 5.9 (GPU execution is PCG's compute-kernel nodes, HLSL, which cannot call the world's
// functions); see the plan's PR 15.
// The package's gate (-RDWildPcg28Gate): the same two places with the switch 0 then 1, the plants counted, a set line walked; its verdict
// in the log ("RDPCG28 gate verdict") and the mark "pcg28|fast|..." or "pcg28|notfast|..." (no mark when it failed).
#include "RD/RDList28m.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDWildChunkData.h"
#include "RD/RDLava31.h"
#include "PCGComponent.h"
#include "PCGGraph.h"
#include "PCGPin.h"
#include "PCGCommon.h"
#include "Data/PCGBasePointData.h"
#include "Data/PCGSpatialData.h"
#include "Metadata/PCGMetadata.h"
#include "Metadata/PCGMetadataAttributeTpl.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PawnMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Crc.h"
#include "Async/Async.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList28m, Log, All);

static TAutoConsoleVariable<int32> CVarRDL28mPcg(TEXT("rd.WildPcg28"), 0,
	TEXT("The wilds' scatter for the layer kinds with a graph (977 pcg): 1 PCG at run time (a UPCGComponent a kind on each chunk; its points node on PCG's ")
	TEXT("workers, its spawner on the game thread in slices), 0 the C++ scatter (the default). Read when a chunk is asked: rd.WildDropAll or a walk makes them again"));
static TAutoConsoleVariable<int32> CVarRDL28mMax(TEXT("rd.WildPcg28Max"), 8,
	TEXT("rd.WildPcg28: the chunks' graphs generating at once (the rest wait their turn, nearest first by their asking)"));
static TAutoConsoleVariable<float> CVarRDL28mSlice(TEXT("rd.WildPcg28SliceMs"), 2.f,
	TEXT("rd.WildPcg28: the spawner's (and the fallback's) laying a call on the game thread, ms (PCG calls it again while plants are left)"));
static TAutoConsoleVariable<float> CVarRDL28mTimeout(TEXT("rd.WildPcg28Timeout"), 10.f,
	TEXT("rd.WildPcg28: seconds a chunk's graph may run before it is cancelled and its plants laid by the fallback (the same rules)"));

int32 RDWildPcg28Switch() { return CVarRDL28mPcg.GetValueOnAnyThread(); }

namespace
{
	FORCEINLINE float RDL28mSmooth(float A, float B, float X) { const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return T * T * (3.f - 2.f * T); }

	const FName RDL28mAttrBiome(TEXT("RDBiome")), RDL28mAttrEntry(TEXT("RDEntry")), RDL28mAttrFar(TEXT("RDFar28")), RDL28mAttrTint(TEXT("RDTint28"));

	// (the jobs by the component that runs them: the nodes find theirs from their context's execution source, on any thread)
	FCriticalSection RDL28mLock;
	TMap<const UObject*, TSharedPtr<FRDWPcgJob28, ESPMode::ThreadSafe>> RDL28mJobs;

	struct FRDL28mStats
	{
		int32 Done = 0, Dropped = 0, Fallbacks = 0, Cached = 0, Points = 0, Laid = 0, Cands = 0, Jobs = 0, Slices = 0, Skipped = 0;
		double ChunkMsMax = 0.0, ChunkMsSum = 0.0, PointsMsMax = 0.0, PointsMsSum = 0.0, SliceMsMax = 0.0, SpawnMsMax = 0.0;
		int32 PointsN = 0;
		uint64 Frame = 0; double FrameMs = 0.0, FrameMsMax = 0.0;          // (the laying a frame: the spawner's and the fallback's)
		FString LastFallback;
	};
	FRDL28mStats RDL28mStats;

	void RDL28mFrameAdd(double Ms)
	{
		if (RDL28mStats.Frame != GFrameCounter) { RDL28mStats.Frame = GFrameCounter; RDL28mStats.FrameMs = 0.0; }
		RDL28mStats.FrameMs += Ms;
		RDL28mStats.FrameMsMax = FMath::Max(RDL28mStats.FrameMsMax, RDL28mStats.FrameMs);
	}

	// (the package's gate's state; the game thread's)
	struct FRDL28mGate
	{
		int32 Stage = -1, Pass = 0;
		double T = 0.0, Calm = 0.0, LastReal = 0.0, WalkStart = 0.0;
		FVector2D At[2] = { FVector2D::ZeroVector, FVector2D::ZeroVector };
		bool bAt[2] = { false, false };
		int32 Count[4] = { 0, 0, 0, 0 }, Laid[4] = { 0, 0, 0, 0 }, Fallbacks[4] = { 0, 0, 0, 0 }, Over50[4] = { 0, 0, 0, 0 };
		double Worst[4] = { 0, 0, 0, 0 }, FrameLayMax[4] = { 0, 0, 0, 0 }, ChunkMax[4] = { 0, 0, 0, 0 };
		int32 Switch0 = 0;
		FString Fail;
	};
	FRDL28mGate RDL28mGateS;
	const TCHAR* RDL28mGateBiomes[2] = { TEXT("grasslands"), TEXT("pine forests") };
	constexpr double RDL28mGateWalkS = 50.0, RDL28mGateWalkMps = 30.0, RDL28mGateCountR = 50.0;
}

static void RDL28mUnregister(const FRDWPcgJob28* J)
{
	FScopeLock Lk(&RDL28mLock);
	for (auto It = RDL28mJobs.CreateIterator(); It; ++It) if (It->Value.Get() == J) It.RemoveCurrent();
}

TSharedPtr<FRDWPcgJob28, ESPMode::ThreadSafe> RDWildPcg28JobOf(const UObject* Source)
{
	if (!Source) return nullptr;
	FScopeLock Lk(&RDL28mLock);
	const TSharedPtr<FRDWPcgJob28, ESPMode::ThreadSafe>* J = RDL28mJobs.Find(Source);
	return J ? *J : nullptr;
}

// ================================================================================================ the cover, the field
TSharedPtr<const FRDWPcgCover28, ESPMode::ThreadSafe> RDWildPcg28MakeCover(const TArray<FRDWildBiome>& Biomes, const TArray<FString>& Kinds, const TArray<bool>& HasGraph,
	const FRDWLayers28* Rules, int32 Layers28)
{
	TSharedPtr<FRDWPcgCover28, ESPMode::ThreadSafe> C = MakeShared<FRDWPcgCover28, ESPMode::ThreadSafe>();
	C->Kinds = Kinds; C->Table = Rules; C->Layers28 = Layers28;
	for (int32 K = 0; K < HasGraph.Num(); ++K) if (HasGraph[K]) ++C->Graphs;
	C->By.SetNum(Biomes.Num());
	for (int32 Bi = 0; Bi < Biomes.Num(); ++Bi)
	{
		const TArray<FRDWildFoliage>& Fo = Biomes[Bi].Foliage;
		C->By[Bi].SetNumZeroed(Fo.Num());
		for (int32 Fi = 0; Fi < Fo.Num(); ++Fi)
		{
			const FRDWildFoliage& F = Fo[Fi];
			if (F.Crop >= 0 || F.Steppes34 != 0) continue;          // (the list of 2026-12-28, PR 15: the lush steppes' stay with the C++ scatter)
			int32 Slot = INDEX_NONE;
			for (int32 K = 0; K < Kinds.Num(); ++K) if (HasGraph.IsValidIndex(K) && HasGraph[K] && Kinds[K].Equals(F.Kind, ESearchCase::IgnoreCase)) { Slot = K; break; }
			if (Slot == INDEX_NONE) continue;
			const FRDWLayers28::FEntry* L = (Layers28 != 0 && Rules && Rules->By.IsValidIndex(Bi) && Rules->By[Bi].IsValidIndex(Fi)) ? &Rules->By[Bi][Fi] : nullptr;
			// (a rule that looks past the chunk stays with the C++ scatter: the neighbourhood rules decide a margin of candidates round it)
			if (L && (L->bNeigh || L->bDebris)) { ++C->LeftNeigh; continue; }
			C->By[Bi][Fi] = (uint8)FMath::Min(Slot + 1, 255);
			++C->Covered;
		}
	}
	return C;
}

void RDWildPcg28Field(const FRDWildWorld& W, FRDWChunkData& D, const TArray<FRDWSample>& S, const TArray<float>& Z, int32 Nb, const TArray<FVector>& FineN,
	const TArray<float>& FineSlope, const TArray<uint8>& Wet, const TArray<FVector4>& Clears, const TArray<FVector4>& TrSegs, const TArray<double>& TrHalf,
	const TArray<FVector>& TrClear, const TArray<FVector2D>& Lm, const TMap<int32, int32>& Present)
{
	TSharedPtr<FRDWPcgField28, ESPMode::ThreadSafe> F = MakeShared<FRDWPcgField28, ESPMode::ThreadSafe>();
	const int32 Nv = D.Nv;
	F->Coord = D.Coord; F->Cm = D.ChunkM; F->St = D.StepM; F->Nv = Nv;
	F->X0 = D.Coord.X * F->Cm; F->Y0 = D.Coord.Y * F->Cm;
	F->Cells.SetNum(Nv * Nv); F->Z.SetNumUninitialized(Nv * Nv);
	for (int32 I = 0; I < Nv; ++I)
		for (int32 J = 0; J < Nv; ++J)
		{
			const FRDWSample& Q = S[(I + 1) * Nb + (J + 1)];
			FRDWPcgCell28& C = F->Cells[I * Nv + J];
			C.W1 = Q.W1; C.Canopy = Q.Canopy; C.Road = Q.Road; C.Terrace = Q.Terrace; C.Snow = Q.Snow; C.Field = Q.Field; C.Water = Q.Water;
			C.Biome = Q.Biome; C.Biome2 = Q.Biome2; C.WaterKind = Q.WaterKind; C.FarmKind = Q.FarmKind;
			F->Z[I * Nv + J] = Z[(I + 1) * Nb + (J + 1)];
		}
	F->FineN = FineN; F->FineSlope = FineSlope; F->Wet = Wet; F->Clears = Clears;
	F->TrSegs = TrSegs; F->TrHalf = TrHalf; F->TrClear = TrClear; F->Lm = Lm;
	Present.GetKeys(F->Present);
	F->Layers28 = D.Layers28; F->Jungle28 = D.Jungle28; F->Savannah28 = D.Savannah28; F->Forests28 = D.Forests28; F->Trails28 = D.Trails28;
	F->Jungle28Density = D.Jungle28Density;
	F->Lava29 = D.Lava29; F->Lava31 = D.Lava31;
	F->Clump31 = D.Clump31;          // (the list of 2026-12-24's PR 3)
	if (D.Clump31 != 0) F->Zb31 = Z;
	F->bTownHole = D.bTownHole; F->TownAt = D.TownAt; F->TownHalfM = D.TownHalfM;
	F->Rules28 = D.Rules28; F->Cover = D.Pcg28Cover;
	// (the key: what decides the chunk's plants; the job's ticket left out)
	struct FKey { int32 Cx, Cy; uint32 Seed; int32 L, Jg, Sv, Fo, Tr, Rv, Sc, Th; float Jd; double Tx, Ty, Th2; int32 Lv, Cl; } K;
	FMemory::Memzero(&K, sizeof(K));
	K.Cx = D.Coord.X; K.Cy = D.Coord.Y; K.Seed = W.Seed; K.L = D.Layers28; K.Jg = D.Jungle28; K.Sv = D.Savannah28; K.Fo = D.Forests28; K.Tr = D.Trails28;
	K.Rv = D.Rules28.IsValid() ? D.Rules28->Version : -1; K.Sc = (RDScrub18On() ? 1 : 0) + 2 * D.Pools34; K.Th = D.bTownHole ? 1 : 0; K.Jd = D.Jungle28Density;
	K.Tx = D.bTownHole ? D.TownAt.X : 0.0; K.Ty = D.bTownHole ? D.TownAt.Y : 0.0; K.Th2 = D.bTownHole ? D.TownHalfM : 0.0;
	K.Lv = D.Lava29 + 16 * D.LavaLook31; K.Cl = D.Clump31;
	F->Key = FCrc::MemCrc32(&K, sizeof(K));
	D.Pcg28Field = F;
}

// ================================================================================================ the rules (RDWildChunk.cpp's scatter, its branch without a neighbourhood rule)
int32 RDWildPcg28Scatter(const FRDWildWorld& W, const FRDWPcgField28& Fd, int32 Slot, TArray<FRDWPcgPoint28>& Out)
{
	if (!Fd.Cover.IsValid() || Fd.Nv < 2 || Fd.Cells.Num() != Fd.Nv * Fd.Nv) return 0;
	const FRDWPcgCover28& Cov = *Fd.Cover;
	const double Cm = Fd.Cm, St = Fd.St, X0 = Fd.X0, Y0 = Fd.Y0;
	const int32 Nv = Fd.Nv;
	auto Zat = [&](int32 I, int32 J) { return Fd.Z[I * Nv + J]; };
	auto Sat = [&](int32 I, int32 J) -> const FRDWPcgCell28& { return Fd.Cells[I * Nv + J]; };
	auto Nearest = [&](double Lx, double Ly, int32& I, int32& J) { I = FMath::Clamp(FMath::RoundToInt(Lx / St), 0, Nv - 1); J = FMath::Clamp(FMath::RoundToInt(Ly / St), 0, Nv - 1); };
	auto InClear = [&](double Wx, double Wy)
	{
		for (const FVector4& Cl : Fd.Clears)
		{
			const double Cdx = Wx - Cl.X, Cdy = Wy - Cl.Y;
			if (FMath::Abs(Cdx) > Cl.Z * 1.5 || FMath::Abs(Cdy) > Cl.Z * 1.5) continue;
			const double Cu = Cdx * FMath::Cos(Cl.W) + Cdy * FMath::Sin(Cl.W), Cv = -Cdx * FMath::Sin(Cl.W) + Cdy * FMath::Cos(Cl.W);
			if (FMath::Abs(Cu) < Cl.Z && FMath::Abs(Cv) < Cl.Z) return true;
		}
		return false;
	};
	auto Trail28Edge = [&](double Px, double Py, double CapM, bool bWoody) -> double
	{
		const FVector2D Pt(Px, Py);
		double Best = CapM;
		if (bWoody) for (const FVector& Cl : Fd.TrClear) if (FVector2D::Distance(Pt, FVector2D(Cl.X, Cl.Y)) < Cl.Z) return 0.0;
		for (int32 K = 0; K < Fd.TrSegs.Num(); ++K)
		{
			const FVector4& Sg = Fd.TrSegs[K];
			const double Rr = Fd.TrHalf[K] + Best;
			if (Px < FMath::Min(Sg.X, Sg.Z) - Rr || Px > FMath::Max(Sg.X, Sg.Z) + Rr || Py < FMath::Min(Sg.Y, Sg.W) - Rr || Py > FMath::Max(Sg.Y, Sg.W) + Rr) continue;
			const FVector2D A(Sg.X, Sg.Y), Bv(Sg.Z, Sg.W), Ab = Bv - A;
			const double L2 = Ab.SizeSquared();
			const double Tt = L2 > 1e-9 ? FMath::Clamp(FVector2D::DotProduct(Pt - A, Ab) / L2, 0.0, 1.0) : 0.0;
			Best = FMath::Min(Best, FMath::Max(0.0, FVector2D::Distance(Pt, A + Ab * Tt) - Fd.TrHalf[K]));
		}
		return Best;
	};
	int32 Cands = 0;
	for (const int32 Bi : Fd.Present)
	{
		if (!W.Biomes.IsValidIndex(Bi) || !Cov.By.IsValidIndex(Bi)) continue;
		const FRDWildBiome& B = W.Biomes[Bi];
		for (int32 Fi = 0; Fi < B.Foliage.Num(); ++Fi)
		{
			if (!Cov.By[Bi].IsValidIndex(Fi) || Cov.By[Bi][Fi] != Slot + 1) continue;
			const FRDWildFoliage& F = B.Foliage[Fi];
			const FRDWLayers28::FEntry* L28 = (Fd.Layers28 != 0 && Fd.Rules28.IsValid() && Fd.Rules28->By.IsValidIndex(Bi) && Fd.Rules28->By[Bi].IsValidIndex(Fi)) ? &Fd.Rules28->By[Bi][Fi] : nullptr;
			if (F.bGateOnly28 && (!L28 || L28->bOff)) continue;
			if (F.bSavannahOnly28 && Fd.Savannah28 == 0) continue;
			if (!RDWildJungle28Lays(F, Fd.Jungle28)) continue;
			if (!RDWildLava29Lays(F, Fd.Lava29)) continue;
			if (F.Steppes34 != 0) continue;
			const float Dn28 = L28 ? L28->Density : F.Density;
			if (Dn28 <= 0.f || F.Crop >= 0) continue;
			double Sp; int32 Ng; RDWildCells28(Cm, Dn28, Fd.Layers28 != 0, Sp, Ng);
			const bool bTree = F.Kind == TEXT("tree");
			const bool bCrop = F.Kind == TEXT("crop");
			const FRDWildLayer28* R28 = L28 && L28->bAny ? &L28->L : nullptr;
			const bool bFar28 = R28 && FMath::Clamp(R28->FarCullM, 0.f, 40.f) * 100.f > 0.f && R28->FarShare > 0.f;
			const bool bTr28 = (Fd.TrSegs.Num() > 0 || Fd.TrClear.Num() > 0) && !(R28 && R28->bUsePaths);
			const bool bTr28Woody = bTree || F.Kind == TEXT("bush") || F.Kind == TEXT("log");
			const bool bTr28Big = bTree || F.Kind == TEXT("log") || F.Kind == TEXT("rock");
			const double Tr28Keep = (bTr28Big ? 1.2 : F.Kind == TEXT("bush") ? 0.8 : 0.15)
				+ (L28 && L28->bDebris ? L28->DebrisReach / 100.0 * F.ScaleMax * (R28 && R28->bUseScale ? FMath::Max(1.f, R28->ScaleMulMax) : 1.f) : 0.0);
			const double Tr28Soft = bTr28Big ? 1.0 : F.Kind == TEXT("bush") ? 1.5 : 1.2;
			for (int32 Gi = 0; Gi < Ng; ++Gi)
				for (int32 Gj = 0; Gj < Ng; ++Gj)
				{
					++Cands;
					const int32 Wx = Fd.Coord.X * Ng + Gi, Wy = Fd.Coord.Y * Ng + Gj;
					const uint32 Hs = L28 ? L28->Salt : (uint32)(Bi * 131 + Fi * 7919);
					const double Lx = (Gi + FRDWildWorld::Rand01(Wx, Wy, Hs + 1u)) * Sp, Ly = (Gj + FRDWildWorld::Rand01(Wx, Wy, Hs + 2u)) * Sp;
					int32 I, J; Nearest(Lx, Ly, I, J);
					const FRDWPcgCell28& Q = Sat(I, J);
					FRDWLayer28Eval E28;
					float Wb = Q.Biome == Bi ? Q.W1 : (Q.Biome2 == Bi ? 1.f - Q.W1 : 0.f);
					if (Wb <= 0.f) continue;
					if (bTree && B.Canopy > 0.05f) Wb *= FMath::Clamp(Q.Canopy / B.Canopy, 0.f, 1.2f);
					if (F.Clump > 0.f) Wb *= RDL28mSmooth(-0.1f, 0.35f, FRDWildWorld::Fbm(X0 + Lx, Y0 + Ly, 1.0 / 60.0, 2, Hs + 3u)) * F.Clump + (1.f - F.Clump);
					if (F.Grove > 0.f) Wb *= FMath::Lerp(1.f, W.Grove(X0 + Lx, Y0 + Ly), FMath::Clamp(F.Grove, 0.f, 1.f));
					if (Q.Road > 0.15f || Q.Terrace > 0.f || (Q.Snow > 0.85f && !bTree && F.Kind != TEXT("rock") && F.Kind != TEXT("ice"))) continue;
					if (Fd.Clears.Num() > 0 && InClear(X0 + Lx, Y0 + Ly)) continue;
					if (bCrop ? Q.Field < 0.5f : (Q.Field > 0.3f && F.Kind != TEXT("rock"))) continue;
					if (Q.FarmKind == 4 && F.Kind != TEXT("grass") && F.Kind != TEXT("flower")) continue;
					if (F.NearWater < 0.f) { if (!Q.WaterKind || Q.WaterKind == 1) continue; }
					else if (Q.WaterKind) continue;
					else if (F.NearWater > 0.f && !Fd.Wet[I * Nv + J]) continue;
					if (Fd.FineSlope[I * Nv + J] > F.SlopeMax) continue;
					if (Fd.bTownHole && FMath::Abs(X0 + Lx - Fd.TownAt.X) < Fd.TownHalfM + 6.0 && FMath::Abs(Y0 + Ly - Fd.TownAt.Y) < Fd.TownHalfM + 6.0) continue;
					if (R28)
					{
						const int32 Ia = FMath::Clamp(FMath::FloorToInt(Lx / St), 0, Nv - 2), Ja = FMath::Clamp(FMath::FloorToInt(Ly / St), 0, Nv - 2);
						const float Ax = (float)(Lx / St - Ia), Ay = (float)(Ly / St - Ja);
						const float Za = FMath::Lerp(FMath::Lerp(Zat(Ia, Ja), Zat(Ia + 1, Ja), Ax), FMath::Lerp(Zat(Ia, Ja + 1), Zat(Ia + 1, Ja + 1), Ax), Ay);
						E28 = RDWildLayer28Eval(*R28, L28->Field, X0 + Lx, Y0 + Ly, W.FromZ(Za), Fd.FineSlope[I * Nv + J]);
						Wb *= E28.Keep;
						if (Wb <= 0.f) continue;
					}
					if (L28 && L28->bOpen)
					{
						Wb *= RDWildForest28Keep(*L28, RDWildForestOpen28(W, X0 + Lx, Y0 + Ly, Fd.TrClear));
						if (Wb <= 0.f) continue;
					}
					if (FRDWildWorld::Rand01(Wx, Wy, Hs + 4u) > Wb) continue;
					if (R28 && R28->bUseLandmark && FRDWildWorld::Rand01(Wx, Wy, Hs + 0x2810u) > RDWildLandmark28Factor(*R28, Fd.Lm, X0 + Lx, Y0 + Ly)) continue;
					if (RDWildJungle28Thinned(F, Fd.Jungle28Density, Wx, Wy, Hs)) continue;
					if (RDWildLava29Thinned(F, Fd.Lava29, Wx, Wy, Hs)) continue;
					if (Fd.Lava31.IsValid() && RDWildLava31Off(W, Fd.Lava31.Get(), F, X0 + Lx, Y0 + Ly, Wx, Wy, Hs)) continue;          // (the list of 2026-12-24, PR 4)
					if (bTr28)
					{
						const double Ed = Trail28Edge(X0 + Lx, Y0 + Ly, Tr28Keep + Tr28Soft, bTr28Woody);
						if (Ed < Tr28Keep) continue;
						if (Ed < Tr28Keep + Tr28Soft && FRDWildWorld::Rand01(Wx, Wy, Hs + 28u) > RDL28mSmooth((float)Tr28Keep, (float)(Tr28Keep + Tr28Soft), (float)Ed)) continue;
					}
					const int32 I0 = FMath::Clamp(FMath::FloorToInt(Lx / St), 0, Nv - 2), J0 = FMath::Clamp(FMath::FloorToInt(Ly / St), 0, Nv - 2);
					const float Fx = (float)(Lx / St - I0), Fy = (float)(Ly / St - J0);
					float Zc = FMath::Lerp(FMath::Lerp(Zat(I0, J0), Zat(I0 + 1, J0), Fx), FMath::Lerp(Zat(I0, J0 + 1), Zat(I0 + 1, J0 + 1), Fx), Fy);
					if (RDScrub18On())
						Zc = Fx + Fy <= 1.f ? Zat(I0, J0) + (Zat(I0 + 1, J0) - Zat(I0, J0)) * Fx + (Zat(I0, J0 + 1) - Zat(I0, J0)) * Fy
							: Zat(I0 + 1, J0 + 1) + (Zat(I0, J0 + 1) - Zat(I0 + 1, J0 + 1)) * (1.f - Fx) + (Zat(I0 + 1, J0) - Zat(I0 + 1, J0 + 1)) * (1.f - Fy);
					if (F.NearWater < 0.f) Zc = W.ToZ(Q.Water) + 3.f;
					float Sc = FMath::Lerp(F.ScaleMin, F.ScaleMax, FRDWildWorld::Rand01(Wx, Wy, Hs + 5u));
					if (R28) Sc *= E28.Scale;
					const float Yaw = FRDWildWorld::Rand01(Wx, Wy, Hs + 6u) * 360.f;
					FQuat Rq = FQuat(FVector::UpVector, FMath::DegreesToRadians(Yaw));
					if (R28 && R28->bUseCurve && R28->CurveLeanDeg > 0.f && E28.Rise > 0.f) Rq = RDWildLean28(W, R28->CurveLeanDeg * E28.Rise) * Rq;
					if (F.bAlign || RDScrub18Align(F)) Rq = FQuat::FindBetweenNormals(FVector::UpVector, Fd.FineN[I * Nv + J]) * Rq;
					FVector Loc(Lx * 100.0, Ly * 100.0, Zc - F.Sink * Sc - RDScrub18ExtraSink(F, Sc, Fd.FineN[I * Nv + J]));
					if (Fd.Clump31 != 0 && !RDWildClump31(F, Sc, Fd.Zb31, Nv + 2, St, Rq, Loc)) continue;          // (the list of 2026-12-24's PR 3)
					FRDWPcgPoint28& P = Out.AddDefaulted_GetRef();
					P.Xf = FTransform(Rq, Loc, FVector(Sc));
					P.Biome = Bi; P.Foliage = Fi;
					P.bFar = bFar28 && FRDWildWorld::Rand01(Wx, Wy, Hs + 8u) < R28->FarShare;
					P.Tint = (R28 && R28->bUseColor) ? E28.Tint : 0.f;
					P.Keep = FMath::Clamp(Wb, 0.f, 1.f);
				}
		}
	}
	return Cands;
}

void RDWildPcg28Group(const FRDWildWorld& W, const FRDWPcgField28& Fd, const TArray<FRDWPcgPoint28>& Pts, TArray<FRDWChunkData::FInst>& Out)
{
	TMap<FIntVector, int32> At;
	for (const FRDWPcgPoint28& P : Pts)
	{
		if (!W.Biomes.IsValidIndex(P.Biome) || !W.Biomes[P.Biome].Foliage.IsValidIndex(P.Foliage)) continue;
		const FIntVector Key(P.Biome, P.Foliage, P.bFar ? 1 : 0);
		int32* Ix = At.Find(Key);
		const FRDWLayers28::FEntry* L28 = (Fd.Layers28 != 0 && Fd.Rules28.IsValid() && Fd.Rules28->By.IsValidIndex(P.Biome) && Fd.Rules28->By[P.Biome].IsValidIndex(P.Foliage)) ? &Fd.Rules28->By[P.Biome][P.Foliage] : nullptr;
		const FRDWildLayer28* R28 = L28 && L28->bAny ? &L28->L : nullptr;
		if (!Ix)
		{
			FRDWChunkData::FInst In;
			In.Biome = P.Biome; In.Foliage = P.Foliage; In.bNear = W.Biomes[P.Biome].Foliage[P.Foliage].bNearOnly; In.bFar28 = P.bFar;
			if (R28) In.Cull28 = P.bFar ? FMath::Clamp(R28->FarCullM, 0.f, 40.f) * 100.f : FMath::Max(0.f, R28->CullM) * 100.f;
			Ix = &At.Add(Key, Out.Add(MoveTemp(In)));
		}
		FRDWChunkData::FInst& In = Out[*Ix];
		In.X.Add(P.Xf);
		if (R28 && R28->bUseColor) In.Tint28.Add(P.Tint);
	}
}

// ================================================================================================ the points node
TArray<FPCGPinProperties> URDWildPcgPoints28Settings::InputPinProperties() const
{
	return TArray<FPCGPinProperties>();
}

TArray<FPCGPinProperties> URDWildPcgPoints28Settings::OutputPinProperties() const
{
	TArray<FPCGPinProperties> P;
	P.Emplace(PCGPinConstants::DefaultOutputLabel, FPCGDataTypeIdentifier{ EPCGDataType::Point });
	return P;
}

FPCGElementPtr URDWildPcgPoints28Settings::CreateElement() const
{
	return MakeShared<FRDWildPcgPoints28Element>();
}

void FRDWildPcgPoints28Element::GetDependenciesCrc(const FPCGGetDependenciesCrcParams& InParams, FPCGCrc& OutCrc) const
{
	IPCGElement::GetDependenciesCrc(InParams, OutCrc);
	// (the chunk's key: two chunks never share their points, and a chunk made again with the same stamps may take them from the cache)
	const UPCGComponent* Comp = Cast<UPCGComponent>(InParams.ExecutionSource);
	const TSharedPtr<FRDWPcgJob28, ESPMode::ThreadSafe> J = RDWildPcg28JobOf(Comp);
	if (J.IsValid() && J->Field.IsValid()) { OutCrc.Combine(J->Field->Key); OutCrc.Combine((uint32)J->Slot); }
	else OutCrc.Combine((uint32)FPlatformTime::Cycles());          // (no job: never taken from the cache)
}

bool FRDWildPcgPoints28Element::ExecuteInternal(FPCGContext* Context) const
{
	const double T0 = FPlatformTime::Seconds();
	const URDWildPcgPoints28Settings* St = Context->GetInputSettings<URDWildPcgPoints28Settings>();
	const TSharedPtr<FRDWPcgJob28, ESPMode::ThreadSafe> J = RDWildPcg28JobOf(Context->ExecutionSource.GetObject());
	TArray<FRDWPcgPoint28> Pts; int32 Cands = 0;
	if (J.IsValid() && J->W.IsValid() && J->Field.IsValid())
	{
		if (St && !St->Kind.IsEmpty() && !St->Kind.Equals(J->Kind, ESearchCase::IgnoreCase))
			UE_LOG(LogRDList28m, Warning, TEXT("RDPCG28 points: the graph's kind %s on a job of kind %s (WildPcgKinds28 and WildPcgGraphs28 out of step?)"), *St->Kind, *J->Kind);
		Cands = RDWildPcg28Scatter(*J->W, *J->Field, J->Slot, Pts);
	}
	else UE_LOG(LogRDList28m, Warning, TEXT("RDPCG28 points: no job for the graph's source (a graph run outside the wilds?)"));
	const FVector O = J.IsValid() && J->Field.IsValid() ? FVector(J->Field->X0 * 100.0, J->Field->Y0 * 100.0, 0.0) : FVector::ZeroVector;

	UPCGBasePointData* Out = FPCGContext::NewPointData_AnyThread(Context);
	const int32 N = Pts.Num();
	Out->SetNumPoints(N);
	Out->AllocateProperties(EPCGPointNativeProperties::Transform | EPCGPointNativeProperties::Density | EPCGPointNativeProperties::BoundsMin
		| EPCGPointNativeProperties::BoundsMax | EPCGPointNativeProperties::Seed | EPCGPointNativeProperties::MetadataEntry);
	UPCGMetadata* Md = Out->MutableMetadata();
	FPCGMetadataAttribute<int32>* AB = Md ? Md->CreateAttribute<int32>(RDL28mAttrBiome, -1, false, false) : nullptr;
	FPCGMetadataAttribute<int32>* AE = Md ? Md->CreateAttribute<int32>(RDL28mAttrEntry, -1, false, false) : nullptr;
	FPCGMetadataAttribute<int32>* AF = Md ? Md->CreateAttribute<int32>(RDL28mAttrFar, 0, false, false) : nullptr;
	FPCGMetadataAttribute<float>* AT = Md ? Md->CreateAttribute<float>(RDL28mAttrTint, 0.f, true, false) : nullptr;
	{
		auto Tr = Out->GetTransformValueRange(true);
		auto De = Out->GetDensityValueRange(true);
		auto B0 = Out->GetBoundsMinValueRange(true);
		auto B1 = Out->GetBoundsMaxValueRange(true);
		auto Se = Out->GetSeedValueRange(true);
		auto Me = Out->GetMetadataEntryValueRange(true);
		for (int32 I = 0; I < N; ++I)
		{
			const FRDWPcgPoint28& P = Pts[I];
			FTransform X = P.Xf; X.AddToTranslation(O);          // (the world's: the chunk's frame is its -X / -Y corner)
			Tr[I] = X;
			De[I] = P.Keep;
			B0[I] = FVector(-50.f, -50.f, 0.f); B1[I] = FVector(50.f, 50.f, 100.f);
			Se[I] = (int32)(FCrc::MemCrc32(&P.Xf, sizeof(FVector)) & 0x7fffffffu);
			if (Md)
			{
				Me[I] = Md->AddEntry();
				if (AB) AB->SetValue(Me[I], P.Biome);
				if (AE) AE->SetValue(Me[I], P.Foliage);
				if (AF) AF->SetValue(Me[I], P.bFar ? 1 : 0);
				if (AT) AT->SetValue(Me[I], P.Tint);
			}
		}
	}
	FPCGTaggedData& O2 = Context->OutputData.TaggedData.Emplace_GetRef();
	O2.Data = Out;
	O2.Pin = PCGPinConstants::DefaultOutputLabel;
	if (J.IsValid())
	{
		J->Points.store(N); J->Cands.store(Cands);
		J->PointsUs.store((int64)((FPlatformTime::Seconds() - T0) * 1e6));
	}
	return true;
}

// ================================================================================================ the spawner
TArray<FPCGPinProperties> URDWildPcgSpawn28Settings::InputPinProperties() const
{
	TArray<FPCGPinProperties> P;
	P.Emplace(PCGPinConstants::DefaultInputLabel, FPCGDataTypeIdentifier{ EPCGDataType::Point });
	return P;
}

TArray<FPCGPinProperties> URDWildPcgSpawn28Settings::OutputPinProperties() const
{
	TArray<FPCGPinProperties> P;
	P.Emplace(PCGPinConstants::DefaultOutputLabel, FPCGDataTypeIdentifier{ EPCGDataType::Point });
	return P;
}

FPCGElementPtr URDWildPcgSpawn28Settings::CreateElement() const
{
	return MakeShared<FRDWildPcgSpawn28Element>();
}

bool FRDWildPcgSpawn28Element::ExecuteInternal(FPCGContext* Context) const
{
	FRDWildPcgSpawn28Context* Ctx = static_cast<FRDWildPcgSpawn28Context*>(Context);
	const TSharedPtr<FRDWPcgJob28, ESPMode::ThreadSafe> J = RDWildPcg28JobOf(Context->ExecutionSource.GetObject());
	++Ctx->Calls;
	if (!Ctx->bGathered)
	{
		Ctx->bGathered = true;
		TArray<FRDWPcgPoint28> Pts;
		const TArray<FPCGTaggedData> Inputs = Context->InputData.GetInputsByPin(PCGPinConstants::DefaultInputLabel);
		const FVector O = J.IsValid() && J->Field.IsValid() ? FVector(J->Field->X0 * 100.0, J->Field->Y0 * 100.0, 0.0) : FVector::ZeroVector;
		for (const FPCGTaggedData& Input : Inputs)
		{
			Context->OutputData.TaggedData.Add(Input);
			const UPCGSpatialData* Sd = Cast<UPCGSpatialData>(Input.Data);
			const UPCGBasePointData* Pd = Sd ? Sd->ToBasePointData(Context) : nullptr;
			if (!Pd) continue;
			const UPCGMetadata* Md = Pd->ConstMetadata();
			const FPCGMetadataAttribute<int32>* AB = Md ? Md->GetConstTypedAttribute<int32>(RDL28mAttrBiome) : nullptr;
			const FPCGMetadataAttribute<int32>* AE = Md ? Md->GetConstTypedAttribute<int32>(RDL28mAttrEntry) : nullptr;
			const FPCGMetadataAttribute<int32>* AF = Md ? Md->GetConstTypedAttribute<int32>(RDL28mAttrFar) : nullptr;
			const FPCGMetadataAttribute<float>* AT = Md ? Md->GetConstTypedAttribute<float>(RDL28mAttrTint) : nullptr;
			if (!AB || !AE) { UE_LOG(LogRDList28m, Warning, TEXT("RDPCG28 spawn: points without their entry (not the points node's?)")); continue; }
			const auto Tr = Pd->GetConstTransformValueRange();
			const auto De = Pd->GetConstDensityValueRange();
			const auto Me = Pd->GetConstMetadataEntryValueRange();
			const int32 N = Pd->GetNumPoints();
			Pts.Reserve(Pts.Num() + N);
			for (int32 I = 0; I < N; ++I)
			{
				const PCGMetadataEntryKey Key = Me.Num() > I ? Me[I] : PCGInvalidEntryKey;
				FRDWPcgPoint28& P = Pts.AddDefaulted_GetRef();
				P.Xf = Tr[I]; P.Xf.AddToTranslation(-O);
				P.Keep = De.Num() > I ? De[I] : 1.f;
				P.Biome = AB->GetValueFromItemKey(Key); P.Foliage = AE->GetValueFromItemKey(Key);
				P.bFar = AF ? AF->GetValueFromItemKey(Key) != 0 : false;
				P.Tint = AT ? AT->GetValueFromItemKey(Key) : 0.f;
			}
		}
		if (J.IsValid() && J->W.IsValid() && J->Field.IsValid() && !J->bGrouped)
		{
			J->Hold = MakeShared<FRDWChunkData, ESPMode::ThreadSafe>();
			RDWildPcg28Group(*J->W, *J->Field, Pts, J->Hold->Inst);
			J->bGrouped = true;
			if (J->Points.load() < 0) { J->Points.store(Pts.Num()); ++RDL28mStats.Cached; }          // (the points node did not run: the cache's)
		}
	}
	if (!J.IsValid() || !J->bGrouped) return true;
	ARDDungeonGenerator* G = J->Gen.Get();
	if (!G) return true;
	const bool bDone = G->LayWildPcg28(*J, FMath::Max(0.25f, CVarRDL28mSlice.GetValueOnGameThread()));
	if (bDone) J->bSpawned = true;
	return bDone;
}

// ================================================================================================ the generator's side
void ARDDungeonGenerator::StampWildPcg28(FRDWChunkData& D)
{
	D.Pcg28 = RDWildPcg28Switch() != 0 ? 1 : 0;
	D.Pcg28Cover.Reset();
	D.Pcg28Field.Reset();
	if (D.Pcg28 == 0 || WildPcgKinds28.Num() == 0) { D.Pcg28 = 0; return; }
	TArray<bool> Has; Has.SetNum(WildPcgKinds28.Num());
	int32 Graphs = 0;
	for (int32 K = 0; K < WildPcgKinds28.Num(); ++K) { Has[K] = WildPcgGraphs28.IsValidIndex(K) && WildPcgGraphs28[K] != nullptr; Graphs += Has[K] ? 1 : 0; }
	const FRDWLayers28* Tb = D.Layers28 != 0 ? D.Rules28.Get() : nullptr;
	if (!WildPcgCover28.IsValid() || WildPcgCover28->Table != Tb || WildPcgCover28->Layers28 != D.Layers28 || WildPcgCover28->Graphs != Graphs
		|| WildPcgCover28->Kinds != WildPcgKinds28 || WildPcgCover28->By.Num() != WildBiomes.Num())
	{
		WildPcgCover28 = RDWildPcg28MakeCover(WildBiomes, WildPcgKinds28, Has, Tb, D.Layers28);
		UE_LOG(LogRDList28m, Log, TEXT("RDPCG28 cover: kinds %s, %d graphs, %d entries by the graphs, %d left to the C++ scatter (a neighbourhood rule or debris), rules %s"),
			*FString::Join(WildPcgKinds28, TEXT(",")), Graphs, WildPcgCover28->Covered, WildPcgCover28->LeftNeigh, Tb ? TEXT("on") : TEXT("off"));
	}
	if (WildPcgCover28->Covered == 0) { D.Pcg28 = 0; return; }
	D.Pcg28Cover = WildPcgCover28;
}

void ARDDungeonGenerator::StartWildPcg28(ARDWildChunk* C, const TSharedPtr<FRDWChunkData, ESPMode::ThreadSafe>& D)
{
	if (!D.IsValid()) return;
	const TSharedPtr<const FRDWPcgField28, ESPMode::ThreadSafe> Fd = D->Pcg28Field;
	D->Pcg28Field.Reset();          // (the jobs hold it; the chunk's kept data does not)
	RDL28mStats.Skipped += D->Pcg28Skipped;
	if (!C || !Fd.IsValid() || !Fd->Cover.IsValid() || !Wild.IsValid()) return;
	TSet<int32> Slots;
	for (const int32 Bi : Fd->Present)
		if (Fd->Cover->By.IsValidIndex(Bi))
			for (const uint8 V : Fd->Cover->By[Bi]) if (V) Slots.Add(V - 1);
	const double Now = FPlatformTime::Seconds();
	for (const int32 Sl : Slots)
	{
		TSharedPtr<FRDWPcgJob28, ESPMode::ThreadSafe> J = MakeShared<FRDWPcgJob28, ESPMode::ThreadSafe>();
		J->W = Wild; J->Field = Fd; J->Gen = this; J->Chunk = C; J->Coord = D->Coord; J->Slot = Sl; J->Ticket = D->Ticket;
		J->Kind = Fd->Cover->Kinds.IsValidIndex(Sl) ? Fd->Cover->Kinds[Sl] : FString();
		J->Asked = Now;
		WildPcgJobs28.Add(J);
		++RDL28mStats.Jobs;
	}
}

bool ARDDungeonGenerator::LayWildPcg28(FRDWPcgJob28& J, double BudgetMs)
{
	const double T0 = FPlatformTime::Seconds();
	auto Spent = [T0]() { return (FPlatformTime::Seconds() - T0) * 1000.0; };
	ARDWildChunk* C = J.Chunk.Get();
	// (the chunk dropped, or another made at its place since: nothing laid, the job let go)
	if (!C || WildChunks.FindRef(J.Coord) != C || !J.Hold.IsValid()) return true;          // (TickWildPcg28 lets the job go)
	const TSharedPtr<FRDWChunkData, ESPMode::ThreadSafe>* Kp = WildKept.Find(J.Coord);
	FRDWChunkData& H = *J.Hold;
	constexpr int32 RDL28mInstStep = 2500;
	int32 Batches = 0;
	while (J.GroupAt < H.Inst.Num())
	{
		if (Batches > 0 && Spent() > BudgetMs) break;
		FRDWChunkData::FInst& In = H.Inst[J.GroupAt];
		const FRDWildFoliage* F = (WildBiomes.IsValidIndex(In.Biome) && WildBiomes[In.Biome].Foliage.IsValidIndex(In.Foliage)) ? &WildBiomes[In.Biome].Foliage[In.Foliage] : nullptr;
		if (!F || !F->Mesh || In.X.Num() == 0) { ++J.GroupAt; J.InstAt = 0; continue; }
		++Batches;
		if (In.bNear)
		{
			// (the near set's: into the chunk's kept data, which SetWildNear lays from; laid now if she is near)
			if (Kp && Kp->IsValid())
			{
				const int32 Ki = (*Kp)->Inst.Add(In);
				if (C->bNear)
				{
					TMap<TPair<UStaticMesh*, int32>, UHierarchicalInstancedStaticMeshComponent*> NearCache;
					if (UHierarchicalInstancedStaticMeshComponent* Hn = WildInstComp28(C, *F, **Kp, Ki, true, NearCache))
					{
						Hn->ComponentTags.AddUnique(TEXT("rdw_pcg28"));
						J.Laid += AddWildInsts28(C, Hn, **Kp, Ki, 0, In.X.Num(), true);
					}
				}
				else J.Laid += In.X.Num();
			}
			In.X.Empty(); In.Tint28.Empty();
			++J.GroupAt; J.InstAt = 0;
			continue;
		}
		UHierarchicalInstancedStaticMeshComponent* Hc = WildInstComp28(C, *F, H, J.GroupAt, false, J.Comps);
		if (Hc && !Hc->ComponentHasTag(TEXT("rdw_pcg28")))
		{
			Hc->ComponentTags.Add(TEXT("rdw_pcg28"));
			// (a chunk already near her has its plants' collision on: SetWildNear's rule for a component made after it)
			if (C->bCollisionOn && Hc->ComponentHasTag(TEXT("rdw_col")))
			{
				Hc->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
				Hc->SetCollisionResponseToAllChannels(ECR_Block);
				Hc->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			}
		}
		const int32 N = FMath::Min(In.X.Num() - J.InstAt, RDL28mInstStep);
		const int32 Added = Hc ? AddWildInsts28(C, Hc, H, J.GroupAt, J.InstAt, N, false) : 0;
		C->Instances += Added;
		if (F->Kind == TEXT("tree")) C->Trees += Added;
		J.Laid += Added;
		J.InstAt += N;
		if (J.InstAt >= In.X.Num()) { In.X.Empty(); In.Tint28.Empty(); ++J.GroupAt; J.InstAt = 0; }
	}
	const double Ms = Spent();
	++J.Slices; J.SpawnMs += Ms; J.SliceMsMax = FMath::Max(J.SliceMsMax, Ms);
	++RDL28mStats.Slices; RDL28mStats.SliceMsMax = FMath::Max(RDL28mStats.SliceMsMax, Ms);
	RDL28mFrameAdd(Ms);
	return J.GroupAt >= H.Inst.Num();
}

void ARDDungeonGenerator::TickWildPcg28(float Dt)
{
	static bool bArgs = false;
	if (!bArgs)
	{
		bArgs = true;
		int32 V = 0;
		if (FParse::Value(FCommandLine::Get(), TEXT("-RDWildPcg28="), V)) CVarRDL28mPcg->Set(V, ECVF_SetByCommandline);
		if (FParse::Param(FCommandLine::Get(), TEXT("RDWildPcg28Gate"))) { RDL28mGateS = FRDL28mGate(); RDL28mGateS.Stage = 0; RDL28mGateS.T = FPlatformTime::Seconds(); }
		UE_LOG(LogRDList28m, Log, TEXT("RDPCG28 rd.WildPcg28 %d, %d kinds with a graph (%s)%s"), RDWildPcg28Switch(), WildPcgKinds28.Num(), *FString::Join(WildPcgKinds28, TEXT(",")),
			RDL28mGateS.Stage == 0 ? TEXT(", the gate on") : TEXT(""));
	}
	if (RDL28mGateS.Stage >= 0) TickWildPcg28Gate();
	if (WildPcgJobs28.Num() == 0) return;
	const double Now = FPlatformTime::Seconds();
	const int32 Max = FMath::Max(1, CVarRDL28mMax.GetValueOnGameThread());
	const double Timeout = FMath::Max(1.f, CVarRDL28mTimeout.GetValueOnGameThread());
	int32 Running = 0;
	for (const TSharedPtr<FRDWPcgJob28, ESPMode::ThreadSafe>& J : WildPcgJobs28) if (J->State == 1) ++Running;
	auto Finish = [&](FRDWPcgJob28& J, int32 State)
	{
		J.State = State;
		if (UPCGComponent* Pc = J.Comp.Get())
		{
			if (Pc->IsGenerating()) Pc->CancelGeneration();
			Pc->DestroyComponent();
		}
		RDL28mUnregister(&J);
		J.Comp.Reset();
		if (State == 3)
		{
			const double ChunkMs = (Now - J.Started) * 1000.0, PtsMs = J.PointsUs.load() / 1000.0;
			++RDL28mStats.Done; RDL28mStats.ChunkMsMax = FMath::Max(RDL28mStats.ChunkMsMax, ChunkMs); RDL28mStats.ChunkMsSum += ChunkMs;
			if (J.Points.load() >= 0) RDL28mStats.Points += J.Points.load();
			RDL28mStats.Cands += J.Cands.load(); RDL28mStats.Laid += J.Laid;
			if (PtsMs > 0.0) { RDL28mStats.PointsMsMax = FMath::Max(RDL28mStats.PointsMsMax, PtsMs); RDL28mStats.PointsMsSum += PtsMs; ++RDL28mStats.PointsN; }
			RDL28mStats.SpawnMsMax = FMath::Max(RDL28mStats.SpawnMsMax, J.SpawnMs);
		}
		else ++RDL28mStats.Dropped;
		J.Hold.Reset();          // (its field, world and fallback go with the job: a worker may still hold it)
	};
	auto StartFallback = [&](const TSharedPtr<FRDWPcgJob28, ESPMode::ThreadSafe>& Jp, const FString& Why)
	{
		FRDWPcgJob28& J = *Jp;
		UE_LOG(LogRDList28m, Warning, TEXT("RDPCG28 chunk %d,%d %s: the graph %s; laid by the fallback (the same rules)%s"), J.Coord.X, J.Coord.Y, *J.Kind, *Why,
			J.Laid > 0 ? *FString::Printf(TEXT(", %d laid by the spawner kept"), J.Laid) : TEXT(""));
		J.Fallback = Why; RDL28mStats.LastFallback = FString::Printf(TEXT("%d,%d %s: %s"), J.Coord.X, J.Coord.Y, *J.Kind, *Why); ++RDL28mStats.Fallbacks;
		if (UPCGComponent* Pc = J.Comp.Get())
		{
			if (Pc->IsGenerating()) Pc->CancelGeneration();
			Pc->DestroyComponent();
		}
		RDL28mUnregister(&J);
		J.Comp.Reset();
		J.State = 2;
		// (grouped already: the spawner's own plants, laid on from where it stopped; else the points made again on the thread pool)
		if (!J.bGrouped && !J.bFallbackRunning && J.W.IsValid() && J.Field.IsValid())
		{
			J.bFallbackRunning = true;
			Async(EAsyncExecution::ThreadPool, [Jp]()
			{
				TArray<FRDWPcgPoint28> Pts;
				const double T0 = FPlatformTime::Seconds();
				const int32 Cands = RDWildPcg28Scatter(*Jp->W, *Jp->Field, Jp->Slot, Pts);
				TSharedPtr<FRDWChunkData, ESPMode::ThreadSafe> Hd = MakeShared<FRDWChunkData, ESPMode::ThreadSafe>();
				RDWildPcg28Group(*Jp->W, *Jp->Field, Pts, Hd->Inst);
				Jp->Points.store(Pts.Num()); Jp->Cands.store(Cands); Jp->PointsUs.store((int64)((FPlatformTime::Seconds() - T0) * 1e6));
				Jp->FallbackHold = Hd;
				Jp->bFallbackReady.store(true, std::memory_order_release);
			});
		}
	};
	double LayLeft = FMath::Max(0.25f, CVarRDL28mSlice.GetValueOnGameThread());
	for (int32 K = 0; K < WildPcgJobs28.Num(); ++K)
	{
		const TSharedPtr<FRDWPcgJob28, ESPMode::ThreadSafe> Jp = WildPcgJobs28[K];
		FRDWPcgJob28& J = *Jp;
		ARDWildChunk* C = J.Chunk.Get();
		const bool bGone = !C || WildChunks.FindRef(J.Coord) != C;
		if (J.State == 0)
		{
			if (bGone) { Finish(J, 4); continue; }
			if (Running >= Max) continue;
			UPCGGraph* Gr = WildPcgGraphs28.IsValidIndex(J.Slot) ? WildPcgGraphs28[J.Slot].Get() : nullptr;
			J.Started = Now;
			if (!Gr) { StartFallback(Jp, TEXT("has no graph (977 pcg)")); continue; }
			UPCGComponent* Pc = NewObject<UPCGComponent>(C);
			Pc->GenerationTrigger = EPCGComponentGenerationTrigger::GenerateOnDemand;
			Pc->bIsComponentPartitioned = false;
			Pc->RegisterComponent();
			Pc->Seed = (int32)(J.Field->Key & 0x7fffffffu);
			{ FScopeLock Lk(&RDL28mLock); RDL28mJobs.Add(Pc, Jp); }
			J.Comp = Pc;
			Pc->SetGraph(Gr);
			J.State = 1; ++Running;
			Pc->GenerateLocal(true);
			continue;
		}
		if (J.State == 1)
		{
			UPCGComponent* Pc = J.Comp.Get();
			if (bGone) { Finish(J, 4); --Running; continue; }
			if (!Pc) { --Running; StartFallback(Jp, TEXT("lost its component")); continue; }
			if (!Pc->IsGenerating())
			{
				--Running;
				if (J.bSpawned) Finish(J, 3);
				else StartFallback(Jp, J.bGrouped ? TEXT("ended before its spawner laid every plant") : TEXT("ended and its spawner never ran"));
				continue;
			}
			if (Now - J.Started > Timeout) { --Running; StartFallback(Jp, FString::Printf(TEXT("ran past %.0f s"), Timeout)); }
			continue;
		}
		if (J.State == 2)
		{
			if (bGone) { Finish(J, 4); continue; }
			if (!J.bGrouped)
			{
				if (!J.bFallbackReady.load(std::memory_order_acquire)) continue;
				J.Hold = J.FallbackHold; J.FallbackHold.Reset(); J.bGrouped = true; J.GroupAt = 0; J.InstAt = 0;
			}
			if (LayLeft <= 0.0) continue;
			const double T0 = FPlatformTime::Seconds();
			if (LayWildPcg28(J, LayLeft)) { if (J.State == 2) Finish(J, 3); else Finish(J, 4); }
			LayLeft -= (FPlatformTime::Seconds() - T0) * 1000.0;
			continue;
		}
	}
	WildPcgJobs28.RemoveAll([](const TSharedPtr<FRDWPcgJob28, ESPMode::ThreadSafe>& J) { return J->State >= 3; });
}

FString ARDDungeonGenerator::GetWildPcg28Stats(bool bReset)
{
	int32 Q = 0, Gn = 0, Ly = 0;
	for (const TSharedPtr<FRDWPcgJob28, ESPMode::ThreadSafe>& J : WildPcgJobs28) { if (J->State == 0) ++Q; else if (J->State == 1) ++Gn; else if (J->State == 2) ++Ly; }
	const FRDL28mStats& S = RDL28mStats;
	IConsoleVariable* CacheV = IConsoleManager::Get().FindConsoleVariable(TEXT("pcg.Cache.Runtime.Enabled"));
	const FString Out = FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%.1f|%.1f|%.2f|%.2f|%.2f|%.2f|%d|%d|%d|%d|%.2f|%s"),
		RDWildPcg28Switch(), Q, Gn, Ly, S.Done, S.Dropped, S.Fallbacks, S.Cached, S.Points, S.Laid, S.Cands,
		S.ChunkMsMax, S.Done > 0 ? S.ChunkMsSum / S.Done : 0.0, S.PointsMsMax, S.PointsN > 0 ? S.PointsMsSum / S.PointsN : 0.0,
		S.SliceMsMax, S.FrameMsMax, S.Skipped, S.Jobs, S.Slices, CacheV ? CacheV->GetInt() : -1, S.SpawnMsMax, S.LastFallback.IsEmpty() ? TEXT("-") : *S.LastFallback.Replace(TEXT("|"), TEXT("/")));
	if (bReset) RDL28mStats = FRDL28mStats();
	return Out;
}

FString ARDDungeonGenerator::GetWildPcg28Info()
{
	TArray<bool> Has; Has.SetNum(WildPcgKinds28.Num());
	int32 Graphs = 0;
	for (int32 K = 0; K < WildPcgKinds28.Num(); ++K) { Has[K] = WildPcgGraphs28.IsValidIndex(K) && WildPcgGraphs28[K] != nullptr; Graphs += Has[K] ? 1 : 0; }
	// (the cover with the rules' table as a job would be stamped now)
	FRDWChunkData D; StampWildJob28(D);
	const TSharedPtr<const FRDWPcgCover28, ESPMode::ThreadSafe> Cv = RDWildPcg28MakeCover(WildBiomes, WildPcgKinds28, Has, D.Layers28 != 0 ? D.Rules28.Get() : nullptr, D.Layers28);
	return FString::Printf(TEXT("%d|%s|%d|%d|%d|%d"), RDWildPcg28Switch(), *FString::Join(WildPcgKinds28, TEXT(",")), Graphs, Cv->Covered, Cv->LeftNeigh, CVarRDL28mMax.GetValueOnGameThread());
}

TArray<FString> ARDDungeonGenerator::GetWildPcg28Counts(float Xm, float Ym, float Rm) const
{
	TArray<FString> Out;
	if (!Wild.IsValid()) return Out;
	const FRDWildWorld& W = *Wild;
	// (the meshes of every entry of a kind with a graph: either way, the same meshes are counted)
	TMap<const UStaticMesh*, FString> Meshes;
	for (const FRDWildBiome& B : WildBiomes)
		for (const FRDWildFoliage& F : B.Foliage)
			if (F.Mesh && F.Crop < 0 && WildPcgKinds28.ContainsByPredicate([&](const FString& K) { return K.Equals(F.Kind, ESearchCase::IgnoreCase); })) Meshes.Add(F.Mesh.Get(), F.Kind);
	// (the ground's range there, on a 5 m grid)
	float Hmin = 1e9f, Hmax = -1e9f;
	for (double Dx = -Rm; Dx <= Rm; Dx += 5.0)
		for (double Dy = -Rm; Dy <= Rm; Dy += 5.0)
			if (Dx * Dx + Dy * Dy <= (double)Rm * Rm) { const float H = W.Height(Xm + Dx, Ym + Dy); Hmin = FMath::Min(Hmin, H); Hmax = FMath::Max(Hmax, H); }
	const float Hr = FMath::Max(Hmax - Hmin, 0.01f);
	Out.Add(FString::Printf(TEXT("area|%.3f|%.2f|%.2f"), PI * Rm * Rm / 10000.0, Hmin, Hmax));
	struct FM { TArray<FVector2D> P; int32 Sl[4] = { 0, 0, 0, 0 }, Hq[4] = { 0, 0, 0, 0 }; double Sc = 0.0; };
	TMap<const UStaticMesh*, FM> By;
	int32 Others = 0;
	const double R2 = (double)Rm * Rm * 10000.0;
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value; if (!C) continue;
		const double Cx = (Kv.Key.X + 0.5) * WildChunkM, Cy = (Kv.Key.Y + 0.5) * WildChunkM;
		if (FMath::Abs(Cx - Xm) > Rm + WildChunkM || FMath::Abs(Cy - Ym) > Rm + WildChunkM) continue;
		for (int32 Set = 0; Set < 2; ++Set)
			for (const UHierarchicalInstancedStaticMeshComponent* Hc : Set == 0 ? C->Foliage : C->NearFoliage)
			{
				if (!Hc) continue;
				const UStaticMesh* M = Hc->GetStaticMesh();
				const bool bOurs = M && Meshes.Contains(M);
				const int32 N = Hc->GetInstanceCount();
				for (int32 I = 0; I < N; ++I)
				{
					FTransform T;
					if (!Hc->GetInstanceTransform(I, T, true)) continue;
					const FVector P = T.GetLocation();
					if (FMath::Square(P.X - Xm * 100.0) + FMath::Square(P.Y - Ym * 100.0) > R2) continue;
					if (!bOurs) { ++Others; continue; }
					FM& Fm = By.FindOrAdd(M);
					const double Px = P.X / 100.0, Py = P.Y / 100.0;
					Fm.P.Add(FVector2D(Px, Py));
					const float H0 = W.Height(Px, Py);
					const float Gx = (W.Height(Px + 1.0, Py) - W.Height(Px - 1.0, Py)) * 0.5f, Gy = (W.Height(Px, Py + 1.0) - W.Height(Px, Py - 1.0)) * 0.5f;
					const float Sd = FMath::RadiansToDegrees(FMath::Atan(FMath::Sqrt(Gx * Gx + Gy * Gy)));
					++Fm.Sl[FMath::Clamp(FMath::FloorToInt(Sd / 8.f), 0, 3)];
					++Fm.Hq[FMath::Clamp(FMath::FloorToInt((H0 - Hmin) / Hr * 4.f), 0, 3)];
					Fm.Sc += T.GetScale3D().X;
				}
			}
	}
	const double Ha = PI * Rm * Rm / 10000.0;
	for (const auto& Kv : By)
	{
		const FM& Fm = Kv.Value; const int32 N = Fm.P.Num();
		if (N == 0) continue;
		// (the nearest neighbour of each by a 2 m grid: its least and its mean)
		TMap<FIntPoint, TArray<int32>> Grid;
		for (int32 I = 0; I < N; ++I) Grid.FindOrAdd(FIntPoint(FMath::FloorToInt(Fm.P[I].X / 2.0), FMath::FloorToInt(Fm.P[I].Y / 2.0))).Add(I);
		double Least = 1e9, Sum = 0.0; int32 Nn = 0;
		for (int32 I = 0; I < N; ++I)
		{
			const FIntPoint G0(FMath::FloorToInt(Fm.P[I].X / 2.0), FMath::FloorToInt(Fm.P[I].Y / 2.0));
			double Best = 1e9;
			for (int32 Ring = 1; Ring <= 4 && Best > (Ring - 1) * 2.0; ++Ring)
				for (int32 Di = -Ring; Di <= Ring; ++Di)
					for (int32 Dj = -Ring; Dj <= Ring; ++Dj)
					{
						if (FMath::Max(FMath::Abs(Di), FMath::Abs(Dj)) != Ring && Ring > 1) continue;
						if (const TArray<int32>* L = Grid.Find(G0 + FIntPoint(Di, Dj)))
							for (const int32 Q : *L) if (Q != I) Best = FMath::Min(Best, FVector2D::Distance(Fm.P[I], Fm.P[Q]));
					}
			if (Best < 1e8) { Least = FMath::Min(Least, Best); Sum += Best; ++Nn; }
		}
		Out.Add(FString::Printf(TEXT("mesh|%s|%s|%d|%.1f|%.3f|%.3f|%.3f|%.3f|%.3f|%.3f|%.3f|%.3f|%.2f|%.2f|%.3f"), *Kv.Key->GetName(), *Meshes.FindRef(Kv.Key), N, N / Ha,
			Fm.Sl[0] / (float)N, Fm.Sl[1] / (float)N, Fm.Sl[2] / (float)N, Fm.Sl[3] / (float)N, Fm.Hq[0] / (float)N, Fm.Hq[1] / (float)N, Fm.Hq[2] / (float)N, Fm.Hq[3] / (float)N,
			Least < 1e8 ? Least : -1.0, Nn > 0 ? Sum / Nn : -1.0, Fm.Sc / N));
	}
	Out.Add(FString::Printf(TEXT("others|%d"), Others));
	return Out;
}

// ================================================================================================ the package's gate
void ARDDungeonGenerator::TickWildPcg28Gate()
{
	FRDL28mGate& Gt = RDL28mGateS;
	const double Now = FPlatformTime::Seconds();
	UWorld* Wd = GetWorld();
	APlayerController* Pc = Wd ? Wd->GetFirstPlayerController() : nullptr;
	APawn* P = Pc ? Pc->GetPawn() : nullptr;
	auto Busy = [&]() { return WildBuilding.Num() > 0 || WildInFlight.Num() > 0 || WildPcgJobs28.Num() > 0; };
	auto Fail = [&](const FString& Why)
	{
		Gt.Fail = Why; Gt.Stage = 9;
		CVarRDL28mPcg->Set(Gt.Switch0, ECVF_SetByCode);
		UE_LOG(LogRDList28m, Warning, TEXT("RDPCG28 gate verdict FAIL: %s"), *Why);
	};
	if (Gt.Stage == 0)
	{
		if (!IsWildReady() || !P || Now - Gt.T < 8.0) return;
		Gt.Switch0 = RDWildPcg28Switch();
		if (WildPcgKinds28.Num() == 0) { Fail(TEXT("no kind has a graph (977 pcg not run on this map)")); return; }
		Gt.Pass = 0; Gt.Stage = 1;
		return;
	}
	if (Gt.Stage == 1)
	{
		// (a pass: the biome Pass / 2 with the switch Pass % 2; the place found once, the same for both switches)
		const int32 Bi = Gt.Pass / 2, Sw = Gt.Pass % 2;
		CVarRDL28mPcg->Set(Sw, ECVF_SetByCode);
		WildDropAll();
		if (!Gt.bAt[Bi])
		{
			const FString R = ConsoleGoToBiome(RDL28mGateBiomes[Bi]);
			TArray<FString> Ps; R.ParseIntoArray(Ps, TEXT("|"), false);
			if (Ps.Num() < 4 || Ps[0] != TEXT("ok")) { Fail(FString::Printf(TEXT("%s not found: %s"), RDL28mGateBiomes[Bi], *R)); return; }
			Gt.At[Bi] = FVector2D(FCString::Atod(*Ps[2]), FCString::Atod(*Ps[3])); Gt.bAt[Bi] = true;
		}
		else if (!WildPutDownNear(Gt.At[Bi])) { Fail(FString::Printf(TEXT("could not put her down at %s again"), RDL28mGateBiomes[Bi])); return; }
		GetWildPcg28Stats(true);
		Gt.T = Now; Gt.Calm = 0.0; Gt.Stage = 2;
		UE_LOG(LogRDList28m, Log, TEXT("RDPCG28 gate pass %d: %s at %.0f, %.0f m, rd.WildPcg28 %d"), Gt.Pass, RDL28mGateBiomes[Bi], Gt.At[Bi].X, Gt.At[Bi].Y, Sw);
		return;
	}
	if (Gt.Stage == 2)
	{
		// (settled: nothing asked, made or generating for 1.5 s, at least 4 s after the put)
		if (Busy() || Now - Gt.T < 4.0) { Gt.Calm = 0.0; if (Now - Gt.T > 150.0) Fail(FString::Printf(TEXT("pass %d never settled (%d making, %d in flight, %d graphs)"), Gt.Pass, WildBuilding.Num(), WildInFlight.Num(), WildPcgJobs28.Num())); return; }
		if (Gt.Calm <= 0.0) { Gt.Calm = Now; return; }
		if (Now - Gt.Calm < 1.5) return;
		const FVector2D At = Gt.At[Gt.Pass / 2];
		int32 N = 0; FString Lines;
		for (const FString& L : GetWildPcg28Counts(At.X, At.Y, RDL28mGateCountR))
		{
			TArray<FString> Ps; L.ParseIntoArray(Ps, TEXT("|"), false);
			if (Ps.Num() > 4 && Ps[0] == TEXT("mesh")) { N += FCString::Atoi(*Ps[3]); Lines += FString::Printf(TEXT(" %s=%s"), *Ps[1], *Ps[3]); }
		}
		Gt.Count[Gt.Pass] = N;
		UE_LOG(LogRDList28m, Log, TEXT("RDPCG28 gate pass %d counts within %.0f m: %d (%s)"), Gt.Pass, RDL28mGateCountR, N, *Lines);
		{
			// (PR 15's review: where she was, the chunks round the place and whether they were near, what the put's graphs did)
			const APawn* Pw = UGameplayStatics::GetPlayerPawn(this, 0);
			const FVector Pl = Pw ? Pw->GetActorLocation() : FVector::ZeroVector;
			int32 Cn = 0, Cnear = 0, Cmaking = 0;
			for (const auto& Kv : WildChunks)
			{
				const ARDWildChunk* C = Kv.Value; if (!C) continue;
				const double Cx = (Kv.Key.X + 0.5) * WildChunkM, Cy = (Kv.Key.Y + 0.5) * WildChunkM;
				if (FMath::Abs(Cx - At.X) > RDL28mGateCountR + WildChunkM || FMath::Abs(Cy - At.Y) > RDL28mGateCountR + WildChunkM) continue;
				++Cn; if (C->bNear) ++Cnear; if (C->bMaking) ++Cmaking;
			}
			UE_LOG(LogRDList28m, Log, TEXT("RDPCG28 gate pass %d at the count: she %.0f m from the place, chunks %d (near %d, making %d); the put's graphs: %s"),
				Gt.Pass, FVector2D::Distance(FVector2D(Pl.X / 100.0, Pl.Y / 100.0), At), Cn, Cnear, Cmaking, *GetWildPcg28Stats(false));
		}
		GetWildPcg28Stats(true);
		Gt.WalkStart = Now; Gt.LastReal = Now; Gt.Stage = 3;
		return;
	}
	if (Gt.Stage == 3)
	{
		// (the set line: east from the place at 30 m/s for 50 s, held over the ground; each frame's time after the first second)
		const double Dtr = (Now - Gt.LastReal) * 1000.0; Gt.LastReal = Now;
		const double Tw = Now - Gt.WalkStart;
		if (Tw > 1.0) { Gt.Worst[Gt.Pass] = FMath::Max(Gt.Worst[Gt.Pass], Dtr); if (Dtr > 50.0) ++Gt.Over50[Gt.Pass]; }
		if (P && Tw < RDL28mGateWalkS)
		{
			const FVector2D At = Gt.At[Gt.Pass / 2] + FVector2D(Tw * RDL28mGateWalkMps, 0.0);
			const float Z = Wild.IsValid() ? Wild->ToZ(Wild->Height(At.X, At.Y)) + 200.f : P->GetActorLocation().Z;
			P->SetActorLocation(FVector(At.X * 100.0, At.Y * 100.0, Z), false, nullptr, ETeleportType::TeleportPhysics);
			if (UPawnMovementComponent* Mv = P->GetMovementComponent()) Mv->StopMovementImmediately();
			return;
		}
		if (Busy() && Tw < RDL28mGateWalkS + 30.0) return;          // (the last chunks' graphs given their time, the frames still counted)
		const FString S = GetWildPcg28Stats(true);
		TArray<FString> Ps; S.ParseIntoArray(Ps, TEXT("|"), false);
		if (Ps.Num() > 17)
		{
			Gt.Laid[Gt.Pass] = FCString::Atoi(*Ps[9]); Gt.Fallbacks[Gt.Pass] = FCString::Atoi(*Ps[6]);
			Gt.ChunkMax[Gt.Pass] = FCString::Atod(*Ps[11]); Gt.FrameLayMax[Gt.Pass] = FCString::Atod(*Ps[16]);
		}
		UE_LOG(LogRDList28m, Log, TEXT("RDPCG28 gate pass %d walked: worst frame %.1f ms, %d over 50 ms; the graphs: %s"), Gt.Pass, Gt.Worst[Gt.Pass], Gt.Over50[Gt.Pass], *S);
		if (++Gt.Pass < 4) { Gt.Stage = 1; return; }
		Gt.Stage = 4;
	}
	if (Gt.Stage == 4)
	{
		CVarRDL28mPcg->Set(Gt.Switch0, ECVF_SetByCode);
		// (the rules: each place's plants within 10 % of the C++ scatter's, and the graphs laid some; the speed: the graphs' worst frame
		// no worse than 50 ms or the C++ path's own, and their laying a frame within the wilds' budget (WildBuildBudgetMs, list 16's))
		bool bRules = true, bFast = true; FString Why;
		for (int32 Bi = 0; Bi < 2; ++Bi)
		{
			const int32 C0 = Gt.Count[Bi * 2], C1 = Gt.Count[Bi * 2 + 1];
			const double Rel = C0 > 0 ? FMath::Abs(C1 - C0) / (double)C0 : 1.0;
			if (C0 <= 0 || Rel > 0.10) { bRules = false; Why += FString::Printf(TEXT(" %s counts %d against %d (%.1f %%);"), RDL28mGateBiomes[Bi], C1, C0, Rel * 100.0); }
			if (Gt.Laid[Bi * 2 + 1] <= 0) { bRules = false; Why += FString::Printf(TEXT(" %s: the graphs laid nothing;"), RDL28mGateBiomes[Bi]); }
			const double Lim = FMath::Max(50.0, Gt.Worst[Bi * 2]);
			if (Gt.Worst[Bi * 2 + 1] > Lim) { bFast = false; Why += FString::Printf(TEXT(" %s worst frame %.1f ms against %.1f;"), RDL28mGateBiomes[Bi], Gt.Worst[Bi * 2 + 1], Lim); }
			if (Gt.FrameLayMax[Bi * 2 + 1] > WildBuildBudgetMs) { bFast = false; Why += FString::Printf(TEXT(" %s laying %.1f ms a frame against %.1f;"), RDL28mGateBiomes[Bi], Gt.FrameLayMax[Bi * 2 + 1], WildBuildBudgetMs); }
		}
		const FString Nums = FString::Printf(TEXT("counts %d/%d %d/%d, worst %.1f/%.1f %.1f/%.1f ms, over50 %d/%d %d/%d, laying a frame %.2f %.2f ms, chunk %.0f %.0f ms, fallbacks %d %d"),
			Gt.Count[0], Gt.Count[1], Gt.Count[2], Gt.Count[3], Gt.Worst[0], Gt.Worst[1], Gt.Worst[2], Gt.Worst[3], Gt.Over50[0], Gt.Over50[1], Gt.Over50[2], Gt.Over50[3],
			Gt.FrameLayMax[1], Gt.FrameLayMax[3], Gt.ChunkMax[1], Gt.ChunkMax[3], Gt.Fallbacks[1], Gt.Fallbacks[3]);
		if (!bRules) { Fail(Nums + TEXT(":") + Why); return; }
		UE_LOG(LogRDList28m, Log, TEXT("RDPCG28 gate verdict %s: %s%s"), bFast ? TEXT("FAST") : TEXT("NOT FAST"), *Nums, bFast ? TEXT("") : *(TEXT(":") + Why));
		WriteTestMark(TEXT("pcg28"), FString::Printf(TEXT("%s|%d/%d|%.0f/%.0f"), bFast ? TEXT("fast") : TEXT("notfast"), Gt.Count[0], Gt.Count[1], Gt.Worst[0], Gt.Worst[1]));
		Gt.Stage = 9;
	}
}

void ARDDungeonGenerator::EndPlayPcg28()
{
	// (PR 15's review: the graphs' jobs and their fields let go as play ends, not kept by the file's map until the process ends)
	RDL28mJobs.Reset();
	WildPcgJobs28.Reset();
}
