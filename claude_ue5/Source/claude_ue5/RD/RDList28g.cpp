// The user's list of 2026-12-14 (docs/improvements28.txt; the plan docs/improvements28_plan.md), PR 9: the farms. Behind rd.Farms28 (1 by
// default; 0 the farms exactly as before the list: the job's switch is stamped once as it is asked, and on the game thread nothing of this
// file draws from a farmstead's own stream):
//   - the fields' crops laid by their layout (977 farms, SourceArt/wilderness/farms28.json): rows with a little noise off the line and gaps
//     where a noise is low (cabbages, corn, beans...), broadcast dense and even with no rows (wheat, barley, oats...), patches of sprawling
//     crops (pumpkins); every layout thinning toward its field's edge by the field's weight without its furrows;
//   - weeds, wildflowers and tall grass in a band at the fields' edges (the farms biome's entries 977 farms appends with no density: the
//     scatter passes them by, this pass alone lays them);
//   - the farmyard groups (977 farmyard: 24 designs of carts, tools, woodpiles, hay, sacks, made by the stage with rules of spacing and
//     noise and kept in SourceArt/wilderness/farmyard28.json) at a farmstead's yard edge and at its footpaths' field gates, troughs by the
//     pens and manure heaps by the barns, each group laid as one batch of instances with its pieces on the ground under them;
//   - its fences worn: sections leaning, fallen or missing by a hash of the farm, the fence and the piece.
// The chunks' part is a pure function of the world's seed and the place (the world's samples, its hashes and noises), the same whichever
// chunk asks first; the farmsteads' part a function of the farm's id and the world's seed.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDWildChunkData.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialParameterCollection.h"
#include "Kismet/KismetMaterialLibrary.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList28g, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDFarms28(TEXT("rd.Farms28"), 1, TEXT("The farms of the list of 2026-12-14 (1): crops by layout, the fields' edges, the farmyard groups, troughs, manure, worn fences; 0 the farms as before (chunks and farmsteads made after the change)"));

	float RDL28gSmooth(float A, float B, float X)
	{
		if (B <= A) return X >= B ? 1.f : 0.f;
		const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}
	/** a sample's field weight without its furrows (an open field's strips are divided by furrows the sample's weight dips in: those are no
	 *  edge of the field), as FarmAt makes them */
	float RDL28gCF(const FRDWSample& Q, double X, double Y)
	{
		if (Q.Field <= 0.f) return 0.f;
		if (Q.StripW <= 0.f) return Q.Field;
		const double V = X * -FMath::Sin(Q.FieldAng) + Y * FMath::Cos(Q.FieldAng) + Q.StripOff;
		const double F = V / Q.StripW - FMath::FloorToDouble(V / Q.StripW);
		const float Furrow = 1.f - RDL28gSmooth(0.35f, 1.2f, (float)(FMath::Min(F, 1.0 - F) * Q.StripW));
		return FMath::Min(1.f, Q.Field / FMath::Max(0.35f, 1.f - 0.65f * Furrow));
	}
	/** the edges' band at a point: its own weight (bilinear over the 2 m grid's vertices of the world, CF(i, j) at (i St, j St)) and the
	 *  distance to the nearest vertex within two steps of its nearest whose weight is Need or more (99 none) */
	struct FRDL28gEdge { float Own = 0.f; float Near = 99.f; };
	FRDL28gEdge RDL28gEdgeAt(double Xm, double Ym, double St, float Need, TFunctionRef<float(int32, int32)> CF)
	{
		FRDL28gEdge E;
		const int32 Fi = FMath::FloorToInt(Xm / St), Fj = FMath::FloorToInt(Ym / St);
		const float Ax = (float)(Xm / St - Fi), Ay = (float)(Ym / St - Fj);
		E.Own = FMath::Lerp(FMath::Lerp(CF(Fi, Fj), CF(Fi + 1, Fj), Ax), FMath::Lerp(CF(Fi, Fj + 1), CF(Fi + 1, Fj + 1), Ax), Ay);
		const int32 Ni = FMath::RoundToInt(Xm / St), Nj = FMath::RoundToInt(Ym / St);
		for (int32 Di = -2; Di <= 2; ++Di)
			for (int32 Dj = -2; Dj <= 2; ++Dj)
				if (CF(Ni + Di, Nj + Dj) >= Need)
					E.Near = FMath::Min(E.Near, (float)FVector2D::Distance(FVector2D((Ni + Di) * St, (Nj + Dj) * St), FVector2D(Xm, Ym)));
		return E;
	}
	uint8 RDL28gLayout(const FString& S)
	{
		if (S.Equals(TEXT("broadcast"), ESearchCase::IgnoreCase)) return 2;
		if (S.Equals(TEXT("patches"), ESearchCase::IgnoreCase)) return 3;
		return 1;
	}
}

int32 RDWildFarms28Switch() { return CVarRDFarms28.GetValueOnAnyThread(); }

/** the farmyard groups' designs and the farmsteads' numbers (game thread), from the generator's WildFarmyard28 and WildFarmParams28 */
struct FRDFarmyard28Set
{
	struct FPart { int32 Mesh = -1; FVector2D At = FVector2D::ZeroVector; FRotator Rot = FRotator::ZeroRotator; FVector Scale = FVector::OneVector; bool bCollide = false; };
	struct FDesign { FName Name; uint8 Use = 0; float RadiusM = 1.f; FBox2D Box = FBox2D(ForceInit); TArray<FPart> Parts; };
	TArray<FDesign> Designs;
	TArray<int32> ByUse[4];          // (0 the yard's edge, 1 a field gate, 2 a trough, 3 a manure heap)
	TSet<const UStaticMesh*> EdgeMeshes;
	// the fences' wear: shares of a piece leaning, fallen, missing (each fence's own wear 1 -/+ Worn times them, a garden's GardenMul)
	float Lean = 0.10f, Broken = 0.03f, Missing = 0.04f, Worn = 0.6f, GardenMul = 0.6f, LeanMin = 5.f, LeanMax = 14.f, FallDeg = 82.f;
	int32 YardMin = 1, YardMax = 2, GateMax = 2, TroughMax = 2, ManureMax = 1;
	float YardRingMin = 24.f, YardRingMax = 31.f;
};

static const TCHAR* const RDL28gUses[4] = { TEXT("yard"), TEXT("gate"), TEXT("trough"), TEXT("manure") };

// ================================================================================================ the chunks (a worker)
void RDWildFarms28Chunk(const FRDWildWorld& W, FRDWChunkData& D, const FRDWFarmCtx28& X)
{
	const double T0 = FPlatformTime::Seconds();
	if (!D.FarmRules28.IsValid() || !W.Biomes.IsValidIndex(W.FarmsBiome)) return;
	const FRDWFarms28& T = *D.FarmRules28;
	const int32 Bi = W.FarmsBiome;
	const FRDWildBiome& B = W.Biomes[Bi];
	const int32 Nv = X.Nv, Nb = X.Nb;
	const double St = X.St, X0 = X.X0, Y0 = X.Y0, Cm = X.Cm;
	auto Sat = [&](int32 I, int32 J) -> const FRDWSample& { return X.S[(I + 1) * Nb + (J + 1)]; };
	auto Zat = [&](int32 I, int32 J) { return X.Z[(I + 1) * Nb + (J + 1)]; };
	auto Nearest = [&](double Lx, double Ly, int32& I, int32& J) { I = FMath::Clamp(FMath::RoundToInt(Lx / St), 0, Nv - 1); J = FMath::Clamp(FMath::RoundToInt(Ly / St), 0, Nv - 1); };
	// (the height on the drawn triangle, split from (i+1, j) to (i, j+1) as the ground mesh is wound)
	auto ZOn = [&](double Lx, double Ly) -> float
	{
		const int32 I0 = FMath::Clamp(FMath::FloorToInt(Lx / St), 0, Nv - 2), J0 = FMath::Clamp(FMath::FloorToInt(Ly / St), 0, Nv - 2);
		const float Fx = (float)(Lx / St - I0), Fy = (float)(Ly / St - J0);
		return Fx + Fy <= 1.f ? Zat(I0, J0) + (Zat(I0 + 1, J0) - Zat(I0, J0)) * Fx + (Zat(I0, J0 + 1) - Zat(I0, J0)) * Fy
			: Zat(I0 + 1, J0 + 1) + (Zat(I0, J0 + 1) - Zat(I0 + 1, J0 + 1)) * (1.f - Fx) + (Zat(I0 + 1, J0) - Zat(I0 + 1, J0 + 1)) * (1.f - Fy);
	};
	auto InTownHole = [&](double Wx, double Wy) { return D.bTownHole && FMath::Abs(Wx - D.TownAt.X) < D.TownHalfM + 6.0 && FMath::Abs(Wy - D.TownAt.Y) < D.TownHalfM + 6.0; };
	bool bAny = false;
	for (const FRDWSample& Q : X.S) if (Q.Field > 0.05f) { bAny = true; break; }
	if (!bAny) { D.Farms28Ms = (FPlatformTime::Seconds() - T0) * 1000.0; return; }
	// ---- the fields' weights without their furrows on the 2 m grid, with a border of two (the ring past the samples' own border sampled)
	const int32 Nc = Nv + 4;
	TArray<float> CF; CF.SetNumUninitialized(Nc * Nc);
	for (int32 I = -2; I <= Nv + 1; ++I)
		for (int32 J = -2; J <= Nv + 1; ++J)
		{
			const double Px = X0 + I * St, Py = Y0 + J * St;
			if (I >= -1 && I <= Nv && J >= -1 && J <= Nv) { CF[(I + 2) * Nc + (J + 2)] = RDL28gCF(Sat(I, J), Px, Py); continue; }
			FRDWSample Q; W.Sample(Px, Py, Q, true);
			CF[(I + 2) * Nc + (J + 2)] = RDL28gCF(Q, Px, Py);
		}
	const int32 Gi0 = FMath::RoundToInt(X0 / St), Gj0 = FMath::RoundToInt(Y0 / St);
	auto CFg = [&](int32 Gi, int32 Gj) -> float
	{
		const int32 I = Gi - Gi0 + 2, J = Gj - Gj0 + 2;
		return (I >= 0 && J >= 0 && I < Nc && J < Nc) ? CF[I * Nc + J] : 0.f;
	};
	auto CFat = [&](double Wx, double Wy) -> float
	{
		const int32 Fi = FMath::FloorToInt(Wx / St), Fj = FMath::FloorToInt(Wy / St);
		const float Ax = (float)(Wx / St - Fi), Ay = (float)(Wy / St - Fj);
		return FMath::Lerp(FMath::Lerp(CFg(Fi, Fj), CFg(Fi + 1, Fj), Ax), FMath::Lerp(CFg(Fi, Fj + 1), CFg(Fi + 1, Fj + 1), Ax), Ay);
	};
	// ---- the crops: each field in the chunk by its crop's layout, on the world's grids (its rows' or the world's axes), so a field goes on
	// across the chunks' edges
	struct FFieldIn { int32 Crop = -1; float Ang = 0.f; uint8 Stage = 0; FBox2D Box = FBox2D(ForceInit); };
	TMap<FIntPoint, FFieldIn> Fields;
	for (int32 I = 0; I < Nv; ++I)
		for (int32 J = 0; J < Nv; ++J)
		{
			const FRDWSample& Q = Sat(I, J);
			if (Q.FieldCrop < 0 || Q.Field < 0.3f) continue;
			FFieldIn& Fd = Fields.FindOrAdd(Q.FieldCell);
			Fd.Crop = Q.FieldCrop; Fd.Ang = Q.FieldAng; Fd.Stage = Q.FieldStage; Fd.Box += FVector2D(I * St, J * St);
		}
	TMap<int32, FRDWChunkData::FInst> ByKind, ByKindFar28;
	int32 NCrops = 0;
	for (const auto& Kv : Fields)
	{
		const FFieldIn& Fd = Kv.Value;
		if (!B.Crops.IsValidIndex(Fd.Crop)) continue;
		TArray<int32> Kinds; float Wsum = 0.f;
		for (int32 Fi = 0; Fi < B.Foliage.Num(); ++Fi) if (B.Foliage[Fi].Crop == Fd.Crop && B.Foliage[Fi].Density > 0.f) { Kinds.Add(Fi); Wsum += B.Foliage[Fi].Density; }
		if (Kinds.Num() == 0) continue;
		const FRDWFarms28::FCrop Cr = T.Crops.IsValidIndex(Fd.Crop) ? T.Crops[Fd.Crop] : FRDWFarms28::FCrop();
		const float RowM = FMath::Max(0.3f, B.Crops[Fd.Crop].RowM);
		float StepM = 1e9f; for (const int32 Fi : Kinds) StepM = FMath::Min(StepM, FMath::Max(0.25f, B.Foliage[Fi].StepM));
		const FVector2D Dir(FMath::Cos(Fd.Ang), FMath::Sin(Fd.Ang)), Acr(-Dir.Y, Dir.X);
		const FBox2D Bx(Fd.Box.Min - FVector2D(St), Fd.Box.Max + FVector2D(St));
		// (a salt of its own: the rows' old salt 0xC809 is the rows before the list)
		const uint32 Hs = HashCombine(HashCombine(GetTypeHash(Kv.Key), 0xC80928u), W.Seed);
		const double Hf = (double)(Hs & 0xFFFF) / 65536.0 * 977.0;
		// one plant at a world point (A, Bk its grid's cell for its draws): the checks every layout shares, its kind, its laying
		auto Plant = [&](int32 A, int32 Bk, double Wx, double Wy) -> bool
		{
			const double Lx = Wx - X0, Ly = Wy - Y0;
			if (Lx < 0.0 || Ly < 0.0 || Lx >= Cm || Ly >= Cm) return false;
			int32 I, J; Nearest(Lx, Ly, I, J);
			const FRDWSample& Q = Sat(I, J);
			if (Q.FieldCell != Kv.Key || Q.Field < 0.3f || Q.Road > 0.1f || Q.WaterKind || Q.Terrace > 0.f) return false;
			// (the strips divided by their furrows: none sown within 0.8 m of a strip's edge, as before)
			if (Q.StripW > 0.f)
			{
				const double Vs = Wx * Acr.X + Wy * Acr.Y + Q.StripOff;
				const double Fs = Vs / Q.StripW - FMath::FloorToDouble(Vs / Q.StripW);
				if (FMath::Min(Fs, 1.0 - Fs) * Q.StripW < 0.8) return false;
			}
			if (X.FineSlope[I * Nv + J] > 22.f) return false;
			if (InTownHole(Wx, Wy)) return false;
			// (thinning toward the field's edge: none where its weight without the furrows is ThinLo or less, all from ThinHi)
			const float Cf = CFat(Wx, Wy);
			if (FRDWildWorld::Rand01(A, Bk, Hs + 10u) >= RDL28gSmooth(T.ThinLo, T.ThinHi, Cf)) return false;
			float Pick = FRDWildWorld::Rand01(A, Bk, Hs + 4u) * Wsum; int32 Fi = Kinds.Last();
			for (const int32 Ki : Kinds) { if (Pick < B.Foliage[Ki].Density) { Fi = Ki; break; } Pick -= B.Foliage[Ki].Density; }
			const FRDWildFoliage& F = B.Foliage[Fi];
			if (F.StepM > StepM * 1.01f && FRDWildWorld::Rand01(A, Bk, Hs + 5u) > StepM / F.StepM) return false;
			const float Zc = ZOn(Lx, Ly);
			// (a crop entry's local rules (layers28.json, PR 2) as the rows before took them)
			const FRDWLayers28::FEntry* L28 = (D.Layers28 != 0 && D.Rules28.IsValid() && D.Rules28->By.IsValidIndex(Bi) && D.Rules28->By[Bi].IsValidIndex(Fi)) ? &D.Rules28->By[Bi][Fi] : nullptr;
			const FRDWildLayer28* R28 = L28 && L28->bAny ? &L28->L : nullptr;
			FRDWLayer28Eval E28;
			if (R28)
			{
				E28 = RDWildLayer28Eval(*R28, L28->Field, Wx, Wy, W.FromZ(Zc), X.FineSlope[I * Nv + J]);
				if (FRDWildWorld::Rand01(A, Bk, Hs + 9u) >= E28.Keep) return false;
			}
			float Sc = FMath::Lerp(F.ScaleMin, F.ScaleMax, FRDWildWorld::Rand01(A, Bk, Hs + 6u)) * (Fd.Stage == 1 ? 0.35f : 1.f);
			if (R28) Sc *= E28.Scale;
			const float Yaw = FRDWildWorld::Rand01(A, Bk, Hs + 7u) * 360.f;
			const bool bFarC = R28 && R28->FarCullM > 0.f && R28->FarShare > 0.f && FRDWildWorld::Rand01(A, Bk, Hs + 8u) < R28->FarShare;
			FRDWChunkData::FInst& Ins = (bFarC ? ByKindFar28 : ByKind).FindOrAdd(Fi);
			Ins.Biome = Bi; Ins.Foliage = Fi; Ins.bNear = F.bNearOnly;
			if (R28) { Ins.bFar28 = bFarC; Ins.Cull28 = bFarC ? FMath::Clamp(R28->FarCullM, 0.f, 40.f) * 100.f : FMath::Max(0.f, R28->CullM) * 100.f; }
			Ins.X.Add(FTransform(FQuat(FVector::UpVector, FMath::DegreesToRadians(Yaw)), FVector(Lx * 100.0, Ly * 100.0, Zc - F.Sink * Sc), FVector(Sc)));
			if (R28 && R28->bUseColor) Ins.Tint28.Add(E28.Tint);
			++NCrops;
			return true;
		};
		if (Cr.Layout == 2 || Cr.Layout == 3)
		{
			// broadcast: an even scatter, a jittered grid on the world's axes (no row of the field's) as dense as its rows were; patches: a
			// grid of the crop's step under a noise of its own, the sprawling plants in clusters with bare soil between
			const double Sp = Cr.Layout == 2 ? FMath::Sqrt(RowM * StepM / FMath::Max(0.2f, Cr.Density)) : StepM * FMath::Max(0.4f, T.PatchSpacing) / FMath::Sqrt(FMath::Max(0.2f, Cr.Density));
			const float Jt = Cr.Layout == 2 ? T.BroadJitter : 0.4f;
			const double Wx0 = X0 + Bx.Min.X, Wy0 = Y0 + Bx.Min.Y, Wx1 = X0 + Bx.Max.X, Wy1 = Y0 + Bx.Max.Y;
			for (int32 A = FMath::FloorToInt(Wx0 / Sp); A <= FMath::CeilToInt(Wx1 / Sp); ++A)
				for (int32 Bk = FMath::FloorToInt(Wy0 / Sp); Bk <= FMath::CeilToInt(Wy1 / Sp); ++Bk)
				{
					const double Wx = (A + 0.5 + (FRDWildWorld::Rand01(A, Bk, Hs + 1u) - 0.5) * 2.0 * Jt) * Sp;
					const double Wy = (Bk + 0.5 + (FRDWildWorld::Rand01(A, Bk, Hs + 2u) - 0.5) * 2.0 * Jt) * Sp;
					if (Cr.Layout == 3)
					{
						const float N = FRDWildWorld::Fbm(Wx, Wy, 1.0 / FMath::Max(1.f, T.PatchScaleM), 2, Hs + 12u);
						if (FRDWildWorld::Rand01(A, Bk, Hs + 3u) >= RDL28gSmooth(T.PatchAbove, T.PatchAbove + T.PatchSoft, N)) continue;
					}
					Plant(A, Bk, Wx, Wy);
				}
			continue;
		}
		// rows: the rows of before on the field's own way, each a little off its line by a noise along it (the field's wander and the row's
		// own), gaps where a noise along the row is low (a soft edge of a draw), now and then one missing
		float Umin = 1e30f, Umax = -1e30f, Vmin = 1e30f, Vmax = -1e30f;
		for (int32 Cc = 0; Cc < 4; ++Cc)
		{
			const FVector2D P(X0 + ((Cc & 1) ? Bx.Max.X : Bx.Min.X), Y0 + ((Cc & 2) ? Bx.Max.Y : Bx.Min.Y));
			const float U = (float)FVector2D::DotProduct(P, Dir), V = (float)FVector2D::DotProduct(P, Acr);
			Umin = FMath::Min(Umin, U); Umax = FMath::Max(Umax, U); Vmin = FMath::Min(Vmin, V); Vmax = FMath::Max(Vmax, V);
		}
		const float Wm = T.WobbleM;
		for (int32 Rn = FMath::FloorToInt((Vmin - Wm) / RowM) - 1; Rn <= FMath::CeilToInt((Vmax + Wm) / RowM) + 1; ++Rn)
			for (int32 Sn = FMath::FloorToInt(Umin / StepM); Sn <= FMath::CeilToInt(Umax / StepM); ++Sn)
			{
				const float J1 = FRDWildWorld::Rand01(Rn, Sn, Hs + 1u), J2 = FRDWildWorld::Rand01(Rn, Sn, Hs + 2u), J3 = FRDWildWorld::Rand01(Rn, Sn, Hs + 3u);
				if (J3 < 0.04f) continue;
				const double U = (Sn + 0.5 + (J1 - 0.5) * 0.3) * StepM;
				const double Ws = FMath::Max(1.0, (double)T.WobbleScaleM);
				const double Wob = Wm * (0.65 * FRDWildWorld::Perlin(U / Ws, Hf, W.Seed + 0x2891u) + 0.35 * FRDWildWorld::Perlin(U / (Ws * 0.45), Rn * 1.37 + Hf, W.Seed + 0x2892u));
				const double V = (Rn + 0.5 + (J2 - 0.5) * T.RowJitter) * RowM + Wob;
				const float Gn = FRDWildWorld::Perlin(U / FMath::Max(1.0, (double)T.GapScaleM), Rn * 2.71 + Hf * 0.5, W.Seed + 0x2893u);
				if (Gn < T.GapBelow + T.GapSoft && FRDWildWorld::Rand01(Rn, Sn, Hs + 11u) >= RDL28gSmooth(T.GapBelow, T.GapBelow + T.GapSoft, Gn)) continue;
				Plant(Rn, Sn, Dir.X * U + Acr.X * V, Dir.Y * U + Acr.Y * V);
			}
	}
	for (auto& Kv : ByKind) if (Kv.Value.X.Num() > 0) D.Inst.Add(MoveTemp(Kv.Value));
	for (auto& Kv : ByKindFar28) if (Kv.Value.X.Num() > 0) D.Inst.Add(MoveTemp(Kv.Value));
	D.Farms28Crops = NCrops;
	// ---- the fields' edges: weeds, wildflowers and tall grass in a band round every field (sown, fallow or burned), on the world's jittered
	// grid, thinning outward from the field, in clumps, each kind's share wandering by a noise of its own; off the yards, roads, water,
	// terraces, trails and the scenery's clearings
	int32 NEdge = 0;
	if (T.Edge.Num() > 0 && T.EdgeWsum > 0.f)
	{
		// (a vertex worth looking round: its weight low enough, a weight of NeedField or more within two steps)
		TArray<uint8> Mask; Mask.SetNumZeroed(Nv * Nv);
		for (int32 I = 0; I < Nv; ++I)
			for (int32 J = 0; J < Nv; ++J)
			{
				if (CF[(I + 2) * Nc + (J + 2)] > T.EdgeMaxField + 0.25f) continue;
				bool bNear = false;
				for (int32 Di = -2; Di <= 2 && !bNear; ++Di) for (int32 Dj = -2; Dj <= 2 && !bNear; ++Dj) bNear = CF[(I + 2 + Di) * Nc + (J + 2 + Dj)] >= T.EdgeNeedField;
				Mask[I * Nv + J] = bNear ? 1 : 0;
			}
		TMap<int32, FRDWChunkData::FInst> EdgeBy;
		const double Es = FMath::Max(0.3, (double)T.EdgeSpacingM);
		const uint32 He = W.Seed + 0x28E0u;
		for (int32 A = FMath::FloorToInt(X0 / Es) - 1; A <= FMath::CeilToInt((X0 + Cm) / Es); ++A)
			for (int32 Bk = FMath::FloorToInt(Y0 / Es) - 1; Bk <= FMath::CeilToInt((Y0 + Cm) / Es); ++Bk)
			{
				const double Wx = (A + 0.5 + (FRDWildWorld::Rand01(A, Bk, He + 1u) - 0.5) * 0.9) * Es;
				const double Wy = (Bk + 0.5 + (FRDWildWorld::Rand01(A, Bk, He + 2u) - 0.5) * 0.9) * Es;
				const double Lx = Wx - X0, Ly = Wy - Y0;
				if (Lx < 0.0 || Ly < 0.0 || Lx >= Cm || Ly >= Cm) continue;
				int32 I, J; Nearest(Lx, Ly, I, J);
				if (!Mask[I * Nv + J]) continue;
				const FRDWSample& Q = Sat(I, J);
				if (Q.WaterKind || Q.Terrace > 0.f || Q.FarmKind == 4 || Q.Snow > 0.85f) continue;
				{
					const int32 I0 = FMath::Clamp(FMath::FloorToInt(Lx / St), 0, Nv - 2), J0 = FMath::Clamp(FMath::FloorToInt(Ly / St), 0, Nv - 2);
					const float Rd = FMath::Max(FMath::Max(Sat(I0, J0).Road, Sat(I0 + 1, J0).Road), FMath::Max(Sat(I0, J0 + 1).Road, Sat(I0 + 1, J0 + 1).Road));
					const bool bWet = Sat(I0, J0).WaterKind || Sat(I0 + 1, J0).WaterKind || Sat(I0, J0 + 1).WaterKind || Sat(I0 + 1, J0 + 1).WaterKind;
					if (Rd > 0.02f || bWet) continue;
				}
				if (X.FineSlope[I * Nv + J] > T.EdgeSlopeMax) continue;
				if (InTownHole(Wx, Wy)) continue;
				const FRDL28gEdge E = RDL28gEdgeAt(Wx, Wy, St, T.EdgeNeedField, CFg);
				if (E.Own > T.EdgeMaxField || E.Near > T.EdgeBandM) continue;
				float Keep = T.EdgeKeep * (1.f - RDL28gSmooth(T.EdgeBandM * 0.55f, T.EdgeBandM, E.Near));
				Keep *= FMath::Lerp(1.f, RDL28gSmooth(-0.15f, 0.35f, FRDWildWorld::Fbm(Wx, Wy, 1.0 / FMath::Max(1.f, T.EdgeClumpM), 2, He + 3u)), FMath::Clamp(T.EdgeClump, 0.f, 1.f));
				if (FRDWildWorld::Rand01(A, Bk, He + 4u) >= Keep) continue;
				if (X.InClear(Wx, Wy)) continue;
				if (X.TrailEdge(Wx, Wy, T.EdgeTrailM + 0.5, false) < T.EdgeTrailM) continue;
				// (its kind: the weights of each role (weed, wildflower, tall grass) times a slow noise of the role's own)
				float Wr[3];
				for (int32 Rr = 0; Rr < 3; ++Rr) Wr[Rr] = 0.35f + 1.3f * FMath::Clamp(0.5f + FRDWildWorld::Fbm(Wx, Wy, 1.0 / 9.0, 2, He + 10u + Rr), 0.f, 1.f);
				float Sum = 0.f; for (const FRDWFarms28::FEdge& Ed : T.Edge) Sum += Ed.Weight * Wr[FMath::Min<int32>(Ed.Role, 2)];
				float Pick = FRDWildWorld::Rand01(A, Bk, He + 5u) * Sum; int32 Fi = T.Edge.Last().Foliage;
				for (const FRDWFarms28::FEdge& Ed : T.Edge) { const float Wk = Ed.Weight * Wr[FMath::Min<int32>(Ed.Role, 2)]; if (Pick < Wk) { Fi = Ed.Foliage; break; } Pick -= Wk; }
				if (!B.Foliage.IsValidIndex(Fi) || !B.Foliage[Fi].Mesh) continue;
				const FRDWildFoliage& F = B.Foliage[Fi];
				const float Sc = FMath::Lerp(F.ScaleMin, F.ScaleMax, FRDWildWorld::Rand01(A, Bk, He + 6u));
				const float Yaw = FRDWildWorld::Rand01(A, Bk, He + 7u) * 360.f;
				FRDWChunkData::FInst& Ins = EdgeBy.FindOrAdd(Fi);
				Ins.Biome = Bi; Ins.Foliage = Fi; Ins.bNear = F.bNearOnly;
				Ins.X.Add(FTransform(FQuat(FVector::UpVector, FMath::DegreesToRadians(Yaw)), FVector(Lx * 100.0, Ly * 100.0, ZOn(Lx, Ly) - F.Sink * Sc), FVector(Sc)));
				++NEdge;
			}
		for (auto& Kv : EdgeBy) if (Kv.Value.X.Num() > 0) D.Inst.Add(MoveTemp(Kv.Value));
	}
	D.Farms28Edge = NEdge;
	D.Farms28Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
}

// ================================================================================================ the tables (game thread)
bool ARDDungeonGenerator::WildFarms28On() const
{
	return RDWildFarms28Switch() != 0 && WildFarmParams28.Num() > 0;
}

void ARDDungeonGenerator::StampWildFarms28(FRDWChunkData& D)
{
	D.Farms28 = RDWildFarms28Switch();
	if (D.Farms28 != 0 && !WildFarms28Snap.IsValid()) RefreshWildFarms28();
	ApplyWildFarmsMpc28();
	if (D.Farms28 == 0) return;
	D.FarmRules28 = WildFarms28Snap;
}

void ARDDungeonGenerator::ApplyWildFarmsSwitch28()
{
	// (PR #270's review: MPC_RD_Farms28 is one for every chunk, while each chunk's crops were laid by the switch as its job was asked: after a
	// flip the chunks made before it would keep their layouts under the other ground. The chunks standing are made again at once, those round
	// her before the next frame, as WildPutHer makes them, without moving her)
	const int32 Sw = RDWildFarms28Switch();
	if (Sw == WildFarmsSeen28) return;
	const int32 Was = WildFarmsSeen28;
	WildFarmsSeen28 = Sw;
	if (Was < 0 || !IsWildReady() || WildChunks.Num() == 0) return;
	APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector L = Her ? Her->GetActorLocation() : FVector::ZeroVector;
	UE_LOG(LogRDList28g, Log, TEXT("RDFARMS28 rd.Farms28 %d -> %d: the %d chunks standing made again"), Was, Sw, WildChunks.Num());
	WildDropAll();
	if (Sw != 0 && !WildFarms28Snap.IsValid()) RefreshWildFarms28();
	ApplyWildFarmsMpc28();
	if (!Her) return;
	const double Cm = WildChunkM;
	const int32 Ic = FMath::FloorToInt(L.X / 100.0 / Cm), Jc = FMath::FloorToInt(L.Y / 100.0 / Cm);
	for (int32 I = Ic - 1; I <= Ic + 1; ++I)
		for (int32 J = Jc - 1; J <= Jc + 1; ++J)
		{
			TSharedPtr<FRDWChunkData, ESPMode::ThreadSafe> D = MakeShared<FRDWChunkData, ESPMode::ThreadSafe>();
			D->Coord = FIntPoint(I, J); D->ChunkM = WildChunkM; D->StepM = WildStepM; D->bSyncCollision = true; D->Ticket = ++WildTicket;
			WildTownHole(*D);
			StampWildJob28(*D);
			StampWildGround28(*D);
			RDWildComputeChunk(*Wild, *D);
			BuildWildChunk(D);
		}
}

void ARDDungeonGenerator::ApplyWildFarmsMpc28()
{
	// (the ground paints a field's furrows from its crop; a crop sown broadcast has none: MPC_RD_Farms28's Broad0..3 hold 1 for each such
	// crop of the farms biome while the farms are on. Set when the switch or the table changes, here as each chunk's job is stamped)
	const bool bOn = WildFarms28On() && WildFarms28Snap.IsValid();
	const int32 Key = bOn ? WildFarms28Snap->Version * 2 + 1 : 0;
	if (Key == WildFarmsMpcKey28) return;
	WildFarmsMpcKey28 = Key;
	UMaterialParameterCollection* Mpc = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/RandomDungeon/Wild/MPC_RD_Farms28.MPC_RD_Farms28"));
	if (!Mpc) { UE_LOG(LogRDList28g, Warning, TEXT("RDFARMS28 no MPC_RD_Farms28 (887 materials): the broadcast crops keep the ground's furrows")); return; }
	float Br[16] = {};
	int32 NBr = 0;
	if (bOn)
		for (int32 I = 0; I < WildFarms28Snap->Crops.Num() && I < 16; ++I)
			if (WildFarms28Snap->Crops[I].Layout == 2) { Br[I] = 1.f; ++NBr; }
	for (int32 Q = 0; Q < 4; ++Q)
		UKismetMaterialLibrary::SetVectorParameterValue(this, Mpc, FName(*FString::Printf(TEXT("Broad%d"), Q)), FLinearColor(Br[Q * 4], Br[Q * 4 + 1], Br[Q * 4 + 2], Br[Q * 4 + 3]));
	UE_LOG(LogRDList28g, Log, TEXT("RDFARMS28 the ground's furrows: %d broadcast crops without (rd.Farms28 %d)"), NBr, RDWildFarms28Switch());
}

int32 ARDDungeonGenerator::RefreshWildFarms28()
{
	TSharedPtr<FRDWFarms28, ESPMode::ThreadSafe> T = MakeShared<FRDWFarms28, ESPMode::ThreadSafe>();
	TSharedPtr<FRDFarmyard28Set> Y = MakeShared<FRDFarmyard28Set>();
	T->Version = ++WildFarms28Version;
	TMap<FString, float> Pm;
	for (const FString& L : WildFarmParams28) { FString K, V; if (L.Split(TEXT("="), &K, &V)) Pm.Add(K.TrimStartAndEnd(), FCString::Atof(*V.TrimStartAndEnd())); }
	auto Pf = [&](const TCHAR* K, float& Out) { if (const float* V = Pm.Find(K)) Out = *V; };
	auto Pi = [&](const TCHAR* K, int32& Out) { if (const float* V = Pm.Find(K)) Out = FMath::RoundToInt(*V); };
	Pf(TEXT("wobble_m"), T->WobbleM); Pf(TEXT("wobble_scale_m"), T->WobbleScaleM); Pf(TEXT("gap_scale_m"), T->GapScaleM); Pf(TEXT("gap_below"), T->GapBelow);
	Pf(TEXT("gap_soft"), T->GapSoft); Pf(TEXT("row_jitter"), T->RowJitter); Pf(TEXT("broad_jitter"), T->BroadJitter);
	Pf(TEXT("patch_scale_m"), T->PatchScaleM); Pf(TEXT("patch_above"), T->PatchAbove); Pf(TEXT("patch_soft"), T->PatchSoft); Pf(TEXT("patch_spacing"), T->PatchSpacing);
	Pf(TEXT("thin_lo"), T->ThinLo); Pf(TEXT("thin_hi"), T->ThinHi);
	Pf(TEXT("edge_spacing_m"), T->EdgeSpacingM); Pf(TEXT("edge_max_field"), T->EdgeMaxField); Pf(TEXT("edge_need_field"), T->EdgeNeedField); Pf(TEXT("edge_band_m"), T->EdgeBandM);
	Pf(TEXT("edge_keep"), T->EdgeKeep); Pf(TEXT("edge_clump_m"), T->EdgeClumpM); Pf(TEXT("edge_clump"), T->EdgeClump); Pf(TEXT("edge_trail_m"), T->EdgeTrailM); Pf(TEXT("edge_slope_max"), T->EdgeSlopeMax);
	Pf(TEXT("fence_lean"), Y->Lean); Pf(TEXT("fence_broken"), Y->Broken); Pf(TEXT("fence_missing"), Y->Missing); Pf(TEXT("fence_worn"), Y->Worn);
	Pf(TEXT("fence_garden_mul"), Y->GardenMul); Pf(TEXT("fence_lean_min"), Y->LeanMin); Pf(TEXT("fence_lean_max"), Y->LeanMax); Pf(TEXT("fence_fall_deg"), Y->FallDeg);
	Pi(TEXT("yard_min"), Y->YardMin); Pi(TEXT("yard_max"), Y->YardMax); Pi(TEXT("gate_max"), Y->GateMax); Pi(TEXT("trough_max"), Y->TroughMax); Pi(TEXT("manure_max"), Y->ManureMax);
	Pf(TEXT("yard_ring_min"), Y->YardRingMin); Pf(TEXT("yard_ring_max"), Y->YardRingMax);
	// (the farms biome: the world's, else the one of that name)
	int32 Fb = Wild.IsValid() ? Wild->FarmsBiome : -1;
	if (!WildBiomes.IsValidIndex(Fb)) { Fb = -1; for (int32 I = 0; I < WildBiomes.Num(); ++I) if (WildBiomes[I].Name == TEXT("farms")) { Fb = I; break; } }
	int32 NLay = 0;
	if (WildBiomes.IsValidIndex(Fb) && WildFarmCrops28.Num() > 0)
	{
		const FRDWildBiome& B = WildBiomes[Fb];
		T->Crops.SetNum(B.Crops.Num());
		for (const FString& L : WildFarmCrops28)
		{
			TArray<FString> F; L.ParseIntoArray(F, TEXT("|"), false);
			if (F.Num() < 2) continue;
			int32 Ci = -1; for (int32 K = 0; K < B.Crops.Num(); ++K) if (B.Crops[K].Name.Equals(F[0].TrimStartAndEnd(), ESearchCase::IgnoreCase)) { Ci = K; break; }
			if (Ci < 0) { UE_LOG(LogRDList28g, Warning, TEXT("RDFARMS28 the crop '%s' is not the farms biome's"), *F[0]); continue; }
			T->Crops[Ci].Layout = RDL28gLayout(F[1].TrimStartAndEnd());
			if (F.Num() > 2) T->Crops[Ci].Density = FMath::Max(0.2f, FCString::Atof(*F[2]));
			++NLay;
		}
		for (const FString& L : WildFarmEdge28)
		{
			TArray<FString> F; L.ParseIntoArray(F, TEXT("|"), false);
			if (F.Num() < 2) continue;
			const FString Path = F[0].TrimStartAndEnd();
			const float Wt = FCString::Atof(*F[1]);
			const FString RoleS = F.Num() > 2 ? F[2].TrimStartAndEnd() : FString(TEXT("weed"));
			bool bFound = false;
			for (int32 Fi = 0; Fi < B.Foliage.Num(); ++Fi)
			{
				const FRDWildFoliage& Fo = B.Foliage[Fi];
				if (!Fo.Mesh || Fo.Density > 0.f || Fo.Crop >= 0 || Fo.Mesh->GetPackage()->GetName() != Path) continue;
				FRDWFarms28::FEdge E; E.Foliage = Fi; E.Weight = FMath::Max(0.f, Wt);
				E.Role = RoleS == TEXT("flower") ? 1 : RoleS == TEXT("tall") ? 2 : 0;
				T->Edge.Add(E); T->EdgeWsum += E.Weight; Y->EdgeMeshes.Add(Fo.Mesh);
				bFound = true;
				break;
			}
			if (!bFound) UE_LOG(LogRDList28g, Warning, TEXT("RDFARMS28 the edge plant %s is no entry of the farms biome without density (977 farms)"), *Path);
		}
	}
	// ---- the groups' designs
	for (const FString& L : WildFarmyard28)
	{
		TArray<FString> F; L.ParseIntoArray(F, TEXT("|"), false);
		if (F.Num() < 4) continue;
		FRDFarmyard28Set::FDesign Dg;
		Dg.Name = FName(*F[0]);
		Dg.Use = 0; for (uint8 U = 0; U < 4; ++U) if (F[1] == RDL28gUses[U]) Dg.Use = U;
		Dg.RadiusM = FMath::Max(0.3f, FCString::Atof(*F[2]));
		TArray<FString> Ps; F[3].ParseIntoArray(Ps, TEXT(";"), true);
		for (const FString& Pt : Ps)
		{
			TArray<FString> V; Pt.ParseIntoArray(V, TEXT(","), false);
			if (V.Num() < 10) continue;
			FRDFarmyard28Set::FPart P;
			P.Mesh = FCString::Atoi(*V[0]);
			P.At = FVector2D(FCString::Atof(*V[1]), FCString::Atof(*V[2]));
			P.Rot = FRotator(FCString::Atof(*V[4]), FCString::Atof(*V[3]), FCString::Atof(*V[5]));          // (yaw, pitch, roll in the line)
			P.Scale = FVector(FCString::Atof(*V[6]), FCString::Atof(*V[7]), FCString::Atof(*V[8]));
			P.bCollide = FCString::Atoi(*V[9]) != 0;
			if (!WildFarmMeshes28.IsValidIndex(P.Mesh) || !WildFarmMeshes28[P.Mesh]) continue;
			// (its footprint in the design's frame: its box's corners turned and scaled)
			const FBox Bx = WildFarmMeshes28[P.Mesh]->GetBoundingBox();
			const FQuat Q = P.Rot.Quaternion();
			for (int32 K = 0; K < 8; ++K)
			{
				const FVector Cn((K & 1) ? Bx.Max.X : Bx.Min.X, (K & 2) ? Bx.Max.Y : Bx.Min.Y, (K & 4) ? Bx.Max.Z : Bx.Min.Z);
				const FVector R = Q.RotateVector(Cn * P.Scale) / 100.0;
				Dg.Box += FVector2D(P.At.X + R.X, P.At.Y + R.Y);
			}
			Dg.Parts.Add(P);
		}
		if (Dg.Parts.Num() == 0) continue;
		Y->ByUse[Dg.Use].Add(Y->Designs.Num());
		Y->Designs.Add(MoveTemp(Dg));
	}
	WildFarms28Snap = T; WildFarmyard28Set = Y;
	for (int32 K = 0; K < 4; ++K) WildFarms28Groups[K] = 0;
	WildFarms28Refused = 0; WildFarms28Why.Reset();
	UE_LOG(LogRDList28g, Log, TEXT("RDFARMS28 table %d: %d crops by layout, %d edge plants, designs %d yard %d gate %d trough %d manure (%d meshes), rd.Farms28 %d"),
		T->Version, NLay, T->Edge.Num(), Y->ByUse[0].Num(), Y->ByUse[1].Num(), Y->ByUse[2].Num(), Y->ByUse[3].Num(), WildFarmMeshes28.Num(), RDWildFarms28Switch());
	return NLay;
}

int32 ARDDungeonGenerator::WildFence28(int32 FarmId, int32 Fence, int32 Piece, bool bGarden, float& OutDeg) const
{
	OutDeg = 0.f;
	const FRDFarmyard28Set* Y = WildFarmyard28Set.Get();
	if (!Y || !Wild.IsValid()) return 0;
	const uint32 S = Wild->Seed;
	// (each fence its own wear: its shares times a draw between 0.4 and 1.6; a garden's low fence tended better)
	const float Wear = FMath::Lerp(1.f - Y->Worn, 1.f + Y->Worn, FRDWildWorld::Rand01(Fence, FarmId, S + 0x28F1u)) * (bGarden ? Y->GardenMul : 1.f);
	const int32 K = Fence * 4096 + Piece;
	const float U = FRDWildWorld::Rand01(K, FarmId, S + 0x28F2u);
	const float Side = FRDWildWorld::Rand01(K, FarmId, S + 0x28F3u) < 0.5f ? -1.f : 1.f;
	const float Pm = Y->Missing * Wear, Pb = Y->Broken * Wear, Pl = Y->Lean * Wear;
	if (U < Pm) return 3;
	if (U < Pm + Pb) { OutDeg = Side * Y->FallDeg; return 2; }
	if (U < Pm + Pb + Pl) { OutDeg = Side * FMath::Lerp(Y->LeanMin, Y->LeanMax, FRDWildWorld::Rand01(K, FarmId, S + 0x28F4u)); return 1; }
	return 0;
}

// ================================================================================================ a farmstead's groups (game thread)
void ARDDungeonGenerator::LayWildFarm28(ARDWildChunk* C, const FRDWildPlace& P, FRDWildFarmRec& Rec, const FRDFarmLayout28& L)
{
	if (!Wild.IsValid() || !WildFarmyard28Set.IsValid()) RefreshWildFarms28();
	const FRDFarmyard28Set* Y = WildFarmyard28Set.Get();
	if (!C || !C->Ground || !Wild.IsValid() || !Y || Y->Designs.Num() == 0) return;
	const FRDWildWorld& W = *Wild;
	const uint32 Seed = W.Seed;
	const float Ya = FMath::DegreesToRadians(P.Yaw);
	const FVector2D Fw(FMath::Cos(Ya), FMath::Sin(Ya)), Sd(-Fw.Y, Fw.X);
	auto At = [&](const FVector2D& Uv) { return P.At + Fw * Uv.X + Sd * Uv.Y; };
	auto Why = [&](const TCHAR* R) { WildFarms28Why.FindOrAdd(FName(R))++; return false; };
	// ---- what the groups keep clear of, in the farm's frame: the pens' and gardens' gates, the doors, the yard things
	TArray<FVector2D> Gates;
	for (int32 K = 0; K < L.Pens.Num(); ++K)
	{
		const FVector4& Pn = L.Pens[K];
		const int32 G = L.PenGate.IsValidIndex(K) ? L.PenGate[K] : 0;
		if (Pn.W < 0.f) { Gates.Add(FVector2D(Pn.X, Pn.Y) - FVector2D(Pn.X, Pn.Y).GetSafeNormal() * Pn.Z); continue; }
		const bool bDouble = G >= 4;
		const int32 S = G <= -2 ? -2 - G : bDouble ? G - 4 : G;
		const FVector2D Off = S == 0 ? FVector2D(-Pn.Z, 0.f) : S == 1 ? FVector2D(Pn.Z, 0.f) : S == 2 ? FVector2D(0.f, -Pn.W) : FVector2D(0.f, Pn.W);
		if (bDouble) { Gates.Add(FVector2D(Pn.X - Pn.Z * 0.5f, Pn.Y) + Off); Gates.Add(FVector2D(Pn.X + Pn.Z * 0.5f, Pn.Y) + Off); }
		else Gates.Add(FVector2D(Pn.X, Pn.Y) + Off);
	}
	struct FLaid { FVector2D Wm; float R; };
	TArray<FLaid> Laid;
	// the farm's own layout round a group (its circle in the farm's frame); a trough's own pen and a heap's own barn left out
	auto Clear = [&](const FVector2D& Uv, float R, int32 OwnPen, int32 OwnBld) -> bool
	{
		for (int32 K = 0; K < L.Blds.Num(); ++K)
		{
			if (K == OwnBld) continue;
			const FVector4& Bd = L.Blds[K];
			const float A = FMath::DegreesToRadians(L.BldYaw.IsValidIndex(K) ? L.BldYaw[K] : 0.f);
			const FVector2D Dd = Uv - FVector2D(Bd.X, Bd.Y);
			const float Lx = Dd.X * FMath::Cos(A) + Dd.Y * FMath::Sin(A), Ly = -Dd.X * FMath::Sin(A) + Dd.Y * FMath::Cos(A);
			if (FMath::Abs(Lx) < Bd.Z + R + 1.0f && FMath::Abs(Ly) < Bd.W + R + 1.0f) return Why(TEXT("building"));
		}
		for (int32 K = 0; K < L.Pens.Num(); ++K)
		{
			if (K == OwnPen) continue;
			const FVector4& Pn = L.Pens[K];
			if (Pn.W < 0.f) { if (FVector2D::Distance(Uv, FVector2D(Pn.X, Pn.Y)) < Pn.Z + R + 0.8f) return Why(TEXT("pen")); continue; }
			if (FMath::Abs(Uv.X - Pn.X) < Pn.Z + R + 0.8f && FMath::Abs(Uv.Y - Pn.Y) < Pn.W + R + 0.8f) return Why(TEXT("pen"));
		}
		for (const FVector2D& Dr : L.Doors) if (FVector2D::Distance(Uv, Dr) < R + 2.5f) return Why(TEXT("door"));
		for (int32 K = 0; K < Gates.Num(); ++K) if (FVector2D::Distance(Uv, Gates[K]) < R + 2.2f) return Why(TEXT("gate"));
		for (const FVector& Th : L.Things) if (FVector2D::Distance(Uv, FVector2D(Th.X, Th.Y)) < R + Th.Z + 0.5f) return Why(TEXT("thing"));
		const FVector2D Wm = At(Uv);
		for (const FLaid& Ld : Laid) if (FVector2D::Distance(Wm, Ld.Wm) < R + Ld.R + 0.6f) return Why(TEXT("group"));
		// (a fallen section lies beside its line with no collision: the overlap test never sees it; the standing ones are the pens' own)
		for (const FRDFarmPiece28& Fp : WildFarmPieces28)
			if (Fp.Farm == P.Id && Fp.State == 2 && FVector2D::Distance(Wm, FVector2D(Fp.At.X, Fp.At.Y) / 100.0) < R + Fp.RadiusM + 0.3f) return Why(TEXT("fence"));
		return true;
	};
	// the ground round it (world m): dry, off the roads, terraces and trails, no field (a gate's group may stand at a field's edge: below
	// 0.15), level enough
	auto Ground = [&](const FVector2D& Wm, float R) -> bool
	{
		for (int32 K = 0; K < 9; ++K)
		{
			const float A = K * PI / 4.f;
			const FVector2D Pt = K == 0 ? Wm : Wm + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R;
			FRDWSample Q; W.Sample(Pt.X, Pt.Y, Q, true);
			if (Q.WaterKind) return Why(TEXT("water"));
			if (Q.Road > 0.02f) return Why(TEXT("road"));
			if (Q.Terrace > 0.f) return Why(TEXT("terrace"));
			if (Q.Field >= 0.15f) return Why(TEXT("field"));
		}
		if (RDWildTrailDist28(W, Wm.X, Wm.Y, R + 2.f) < R + 0.4f) return Why(TEXT("trail"));
		float Zmin, Zmax;
		if (!WildFootLevel14(FVector(Wm.X * 100.0, Wm.Y * 100.0, 0.0), 0.f, R * 70.f, R * 70.f, 45.f, Zmin, Zmax)) return Why(TEXT("steep"));
		return true;
	};
	// nothing of its chunk in its box (the pieces laid, the plants 80 cm or taller but the fields' edges' own, which are cleared under it)
	auto SpotFree = [&](const FVector& Mid, float YawDeg, const FVector& Half) -> bool
	{
		const FQuat Q = FRotator(0.f, YawDeg, 0.f).Quaternion();
		FCollisionObjectQueryParams Ob; Ob.AddObjectTypesToQuery(ECC_WorldStatic); Ob.AddObjectTypesToQuery(ECC_WorldDynamic);
		FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDFarms28Spot), false);
		if (APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0)) Qp.AddIgnoredActor(Her);
		TArray<FOverlapResult> Hits;
		GetWorld()->OverlapMultiByObjectType(Hits, Mid, Q, Ob, FCollisionShape::MakeBox(Half), Qp);
		for (const FOverlapResult& H : Hits)
		{
			const UPrimitiveComponent* Pc = H.GetComponent();
			if (!Pc || Pc->GetOwner() != C || Pc == C->Ground || Pc == C->GroundCollision || Pc == C->WaterMesh) continue;
			return Why(TEXT("overlap"));
		}
		const float Rr = FMath::Max(Half.X, Half.Y) * 1.42f;
		const FBox Bw(Mid - FVector(Rr, Rr, Half.Z), Mid + FVector(Rr, Rr, Half.Z));
		for (const UHierarchicalInstancedStaticMeshComponent* Hm : C->Foliage)
		{
			if (!Hm || !Hm->GetStaticMesh() || Y->EdgeMeshes.Contains(Hm->GetStaticMesh())) continue;
			const float Mz = (float)Hm->GetStaticMesh()->GetBoundingBox().GetSize().Z;
			for (const int32 I : Hm->GetInstancesOverlappingBox(Bw, true))
			{
				FTransform It; if (!Hm->GetInstanceTransform(I, It, true)) continue;
				const FVector Lc = Q.UnrotateVector(It.GetLocation() - Mid);
				if (FMath::Abs(Lc.X) > Half.X || FMath::Abs(Lc.Y) > Half.Y) continue;
				if (Mz * (float)It.GetScale3D().Z >= 80.f) return Why(TEXT("plant"));
			}
		}
		return true;
	};
	// a design laid with its frame's middle at Uv (the farm's frame) turned YawF from the farm's way: each piece by its box's footprint on the
	// lowest ground under it, the group's ground cleared of plants
	auto Try = [&](int32 Di, uint8 Use, const FVector2D& Uv, float YawF, int32 OwnPen, int32 OwnBld) -> bool
	{
		const FRDFarmyard28Set::FDesign& Dg = Y->Designs[Di];
		const float R = Dg.RadiusM;
		if (!Clear(Uv, R, OwnPen, OwnBld)) return false;
		const FVector2D Wm = At(Uv);
		{
			const double Cm = WildChunkM, X0c = C->Coord.X * Cm, Y0c = C->Coord.Y * Cm, Rr = R + 0.5;
			if (Wm.X - Rr < X0c || Wm.X + Rr > X0c + Cm || Wm.Y - Rr < Y0c || Wm.Y + Rr > Y0c + Cm) return Why(TEXT("chunk edge"));
		}
		if (!Ground(Wm, R)) return false;
		const float Gy = P.Yaw + YawF;
		const FQuat Gq(FVector::UpVector, FMath::DegreesToRadians(Gy));
		const FVector2D Bc = Dg.Box.GetCenter(), Bh = Dg.Box.GetExtent();
		const FVector BcW = Gq.RotateVector(FVector(Bc.X, Bc.Y, 0.0));
		const FVector MidW(Wm.X * 100.0 + BcW.X * 100.0, Wm.Y * 100.0 + BcW.Y * 100.0, WildGroundZ(FVector(Wm.X * 100.0, Wm.Y * 100.0, 0.0)) + 120.0);
		if (!SpotFree(MidW, Gy, FVector(FMath::Max(10.0, Bh.X * 100.0 - 10.0), FMath::Max(10.0, Bh.Y * 100.0 - 10.0), 100.0))) return false;
		// (what it records for the tests: the rules where it stands)
		FRDWSample Q0; W.Sample(Wm.X, Wm.Y, Q0, true);
		float DoorM = 1e9f;
		for (const FVector2D& Dr : L.Doors) DoorM = FMath::Min(DoorM, (float)FVector2D::Distance(At(Dr), Wm));
		for (const FVector2D& Gt : Gates) DoorM = FMath::Min(DoorM, (float)FVector2D::Distance(At(Gt), Wm));
		const float TrailM = RDWildTrailDist28(W, Wm.X, Wm.Y, 60.f);
		for (const FRDFarmyard28Set::FPart& Pt : Dg.Parts)
		{
			UStaticMesh* M = WildFarmMeshes28.IsValidIndex(Pt.Mesh) ? WildFarmMeshes28[Pt.Mesh].Get() : nullptr;
			if (!M) continue;
			const FQuat Q = Gq * Pt.Rot.Quaternion();
			const FBox Bx = M->GetBoundingBox();
			float Zlo = 1e9f; FBox2D Fp(ForceInit);
			for (int32 K = 0; K < 8; ++K)
			{
				const FVector V = Q.RotateVector(FVector((K & 1) ? Bx.Max.X : Bx.Min.X, (K & 2) ? Bx.Max.Y : Bx.Min.Y, (K & 4) ? Bx.Max.Z : Bx.Min.Z) * Pt.Scale);
				Zlo = FMath::Min(Zlo, (float)V.Z); Fp += FVector2D(V.X, V.Y);
			}
			const FVector Pr = Gq.RotateVector(FVector(Pt.At.X, Pt.At.Y, 0.0));
			const FVector2D Pw(Wm.X * 100.0 + Pr.X * 100.0, Wm.Y * 100.0 + Pr.Y * 100.0);
			const FVector2D Fc = Fp.GetCenter(), Fh = Fp.GetExtent() * 0.9;
			float Zg = 1e9f;
			for (int32 Gi = -1; Gi <= 1; ++Gi)
				for (int32 Gj = -1; Gj <= 1; ++Gj)
					Zg = FMath::Min(Zg, WildGroundZ(FVector(Pw.X + Fc.X + Gi * Fh.X, Pw.Y + Fc.Y + Gj * Fh.Y, 0.0)));
			const FVector Loc(Pw.X, Pw.Y, Zg - Zlo - 2.0);
			UInstancedStaticMeshComponent* Is = WildFarmInstance(C, Rec, M, FTransform(Q, Loc, Pt.Scale), Pt.bCollide, nullptr);
			FRDFarmPiece28 Rp; Rp.Farm = P.Id; Rp.Use = FName(RDL28gUses[Use]); Rp.Design = Dg.Name;
			Rp.Comp = Is; Rp.Index = Is ? Is->GetInstanceCount() - 1 : -1; Rp.At = FVector(Pw.X, Pw.Y, Zg); Rp.RadiusM = R;
			Rp.TrailM = TrailM; Rp.Field = Q0.Field; Rp.Road = Q0.Road; Rp.DoorM = DoorM;
			WildFarmPieces28.Add(MoveTemp(Rp));
		}
		WildClearRect(C, FVector(MidW.X, MidW.Y, MidW.Z - 120.0), Gy, FVector2D(Bh.X * 100.0 + 30.0, Bh.Y * 100.0 + 30.0), &Rec);
		Laid.Add({ Wm, R });
		++WildFarms28Groups[Use];
		return true;
	};
	auto PickDesign = [&](uint8 Use, uint32 Salt) -> int32
	{
		const TArray<int32>& By = Y->ByUse[Use];
		return By.Num() > 0 ? By[FRDWildWorld::Hash(P.Id, (int32)Salt, Seed) % By.Num()] : -1;
	};
	auto Draw = [&](int32 K) { return FRDWildWorld::Rand01(P.Id, K, Seed + 0x28A0u); };
	// ---- troughs: outside a pen's fence on a side without its gate, along it (a round pen's away from its gate)
	int32 Nt = 0;
	for (int32 Pn = 0; Pn < L.Pens.Num() && Nt < Y->TroughMax; ++Pn)
	{
		const int32 G0 = L.PenGate.IsValidIndex(Pn) ? L.PenGate[Pn] : 0;
		if (G0 <= -2) continue;          // (a garden)
		const int32 G = G0 >= 4 ? G0 - 4 : G0;          // (a double pen's gates' side)
		const int32 Di = PickDesign(2, 2896u + Pn);
		if (Di < 0) break;
		const FRDFarmyard28Set::FDesign& Dg = Y->Designs[Di];
		const float Hd = Dg.Box.GetExtent().Y;
		const FVector4& Pv = L.Pens[Pn];
		bool bOk = false;
		if (Pv.W < 0.f)
		{
			const float Face = FMath::Atan2(-Pv.Y, -Pv.X);
			for (int32 T = 0; T < 4 && !bOk; ++T)
			{
				const float A = Face + PI + (Draw(40 + Pn * 8 + T) - 0.5f) * 2.f * FMath::DegreesToRadians(60.f);
				const FVector2D Dn(FMath::Cos(A), FMath::Sin(A));
				bOk = Try(Di, 2, FVector2D(Pv.X, Pv.Y) + Dn * (Pv.Z + 0.75f + Hd), FMath::RadiansToDegrees(A) + 90.f, Pn, -1);
			}
		}
		else
		{
			const int32 S0 = (G + 1 + (int32)(Draw(30 + Pn) * 3.f)) % 4;
			for (int32 T = 0; T < 4 && !bOk; ++T)
			{
				const int32 S = (S0 + T) % 4;
				if (S == G) continue;
				const bool bAlongV = S < 2;          // (the -U and +U sides run along V)
				const float Len = bAlongV ? Pv.W : Pv.Z;
				const float Along = (Draw(50 + Pn * 8 + T) - 0.5f) * 1.2f * FMath::Max(0.f, Len - Dg.Box.GetExtent().X);
				const FVector2D Nn = S == 0 ? FVector2D(-1, 0) : S == 1 ? FVector2D(1, 0) : S == 2 ? FVector2D(0, -1) : FVector2D(0, 1);
				const FVector2D Line = FVector2D(Pv.X, Pv.Y) + Nn * (bAlongV ? Pv.Z : Pv.W);
				const FVector2D Uv = Line + Nn * (0.75f + Hd) + (bAlongV ? FVector2D(0, Along) : FVector2D(Along, 0));
				bOk = Try(Di, 2, Uv, bAlongV ? 90.f : 0.f, Pn, -1);
			}
		}
		if (bOk) ++Nt; else ++WildFarms28Refused;
	}
	// ---- manure: a heap by the barn's side wall (the byre's muck), else behind the first pen
	for (int32 Mn = 0; Mn < Y->ManureMax; ++Mn)
	{
		const int32 Di = PickDesign(3, 2897u + Mn);
		if (Di < 0) break;
		const float R = Y->Designs[Di].RadiusM;
		int32 Bb = -1;
		for (const TCHAR* Want : { TEXT("barn"), TEXT("shed"), TEXT("coop") })
		{
			for (int32 K = 0; K < L.BldKind.Num() && Bb < 0; ++K) if (L.BldKind[K] == FName(Want)) Bb = K;
			if (Bb >= 0) break;
		}
		bool bOk = false;
		if (Bb >= 0)
		{
			const FVector4& Bd = L.Blds[Bb];
			const float A = FMath::DegreesToRadians(L.BldYaw[Bb]);
			const FVector2D Bf(FMath::Cos(A), FMath::Sin(A)), Bs(-Bf.Y, Bf.X);
			for (int32 T = 0; T < 4 && !bOk; ++T)
			{
				const float Side = ((T + (int32)(Draw(60 + Mn) * 2.f)) % 2) ? 1.f : -1.f;
				const FVector2D Uv = FVector2D(Bd.X, Bd.Y) + Bs * Side * (Bd.W + 0.9f + R) + Bf * ((Draw(70 + Mn * 8 + T) - 0.5f) * Bd.Z);
				bOk = Try(Di, 3, Uv, Draw(80 + T) * 360.f, -1, Bb);
			}
		}
		for (int32 Pn = 0; Pn < L.Pens.Num() && !bOk; ++Pn)
		{
			const int32 G0 = L.PenGate.IsValidIndex(Pn) ? L.PenGate[Pn] : 0;
			if (G0 <= -2 || L.Pens[Pn].W < 0.f) continue;
			const int32 G = G0 >= 4 ? G0 - 4 : G0;
			const FVector4& Pv = L.Pens[Pn];
			const int32 S = G == 0 ? 1 : G == 1 ? 0 : G == 2 ? 3 : 2;          // (the side across from its gate)
			const FVector2D Nn = S == 0 ? FVector2D(-1, 0) : S == 1 ? FVector2D(1, 0) : S == 2 ? FVector2D(0, -1) : FVector2D(0, 1);
			bOk = Try(Di, 3, FVector2D(Pv.X, Pv.Y) + Nn * ((S < 2 ? Pv.Z : Pv.W) + 1.2f + R), Draw(90) * 360.f, Pn, -1);
		}
		if (!bOk) ++WildFarms28Refused;
	}
	// ---- the yard's edge: groups on a ring round the farm's middle, facing it
	const int32 Ny = Y->YardMin + (int32)(FRDWildWorld::Hash(P.Id, 2891, Seed) % (uint32)FMath::Max(1, Y->YardMax - Y->YardMin + 1));
	for (int32 K = 0; K < Ny; ++K)
	{
		const int32 Di = PickDesign(0, 2892u + K);
		if (Di < 0) break;
		bool bOk = false;
		for (int32 T = 0; T < 14 && !bOk; ++T)
		{
			const float A = Draw(100 + K * 32 + T) * 2.f * PI;
			const float Rr = FMath::Lerp(Y->YardRingMin, Y->YardRingMax, Draw(101 + K * 32 + T + 16));
			const FVector2D Uv(FMath::Cos(A) * Rr, FMath::Sin(A) * Rr);
			bOk = Try(Di, 0, Uv, FMath::RadiansToDegrees(A) + 180.f + (Draw(102 + K * 32 + T) - 0.5f) * 60.f, -1, -1);
		}
		if (!bOk) ++WildFarms28Refused;
	}
	// ---- the field gates: the ends of the farm's footpaths (PR 5's, by its sown plots' gates), a group beside each on the side off the
	// field, a little back along the path if need be; with no footpath near, the first sown plot out along rays from the yard
	struct FEnd { FVector2D At; FVector2D Dir; };
	TArray<FEnd> Ends;
	const float Fw0 = W.FarmWeight(P.At.X, P.At.Y);
	auto AtPlot = [&](const FVector2D& Pe, const FVector2D& Dn) -> bool
	{
		for (float Rr = 0.f; Rr <= 6.f; Rr += 1.5f)
		{
			FRDWFarm Fm; W.FarmAt(Pe.X + Dn.X * Rr, Pe.Y + Dn.Y * Rr, Fw0, Fm);
			if (Fm.Kind == 2 && Fm.Crop >= 0 && Fm.Field > 0.5f) return true;
		}
		return false;
	};
	for (const FString& Ln : GetWildTrails28Near(P.At.X, P.At.Y, 240.f))
	{
		TArray<FString> F; Ln.ParseIntoArray(F, TEXT("|"), false);
		if (F.Num() < 6 || F[0] != TEXT("0") || F[4] != TEXT("1")) continue;
		TArray<FString> Pts; F[5].ParseIntoArray(Pts, TEXT(";"), true);
		if (Pts.Num() < 2) continue;
		FString A, Bq; FVector2D Pe, Pp;
		Pts.Last().Split(TEXT(","), &A, &Bq); Pe = FVector2D(FCString::Atof(*A), FCString::Atof(*Bq));
		Pts[Pts.Num() - 2].Split(TEXT(","), &A, &Bq); Pp = FVector2D(FCString::Atof(*A), FCString::Atof(*Bq));
		if (FVector2D::Distance(Pe, P.At) > 220.0) continue;
		const FVector2D Dn = (Pe - Pp).GetSafeNormal();
		if (!AtPlot(Pe, Dn)) { WildFarms28Why.FindOrAdd(FName(TEXT("end not at a plot")))++; continue; }
		Ends.Add({ Pe, Dn });
	}
	if (Ends.Num() == 0)
	{
		for (int32 K = 0; K < 16; ++K)
		{
			const float A = Ya + K * PI / 8.f;
			const FVector2D Dd(FMath::Cos(A), FMath::Sin(A));
			for (float Rr = 36.f; Rr < 160.f; Rr += 2.f)
			{
				FRDWFarm Fm; W.FarmAt(P.At.X + Dd.X * Rr, P.At.Y + Dd.Y * Rr, Fw0, Fm);
				if (Fm.Kind == 2 && Fm.Crop >= 0 && Fm.Field > 0.5f) { Ends.Add({ P.At + Dd * (Rr - 4.f), Dd }); break; }
			}
		}
	}
	Ends.Sort([](const FEnd& A, const FEnd& B) { return A.At.X != B.At.X ? A.At.X < B.At.X : A.At.Y < B.At.Y; });
	int32 Ng = 0;
	for (int32 E = 0; E < Ends.Num() && Ng < Y->GateMax; ++E)
	{
		// (the ends in an order of the farm's own)
		const int32 Ei = (E + (int32)(FRDWildWorld::Hash(P.Id, 2895, Seed) % (uint32)Ends.Num())) % Ends.Num();
		const int32 Di = PickDesign(1, 2898u + E);
		if (Di < 0) break;
		const float R = Y->Designs[Di].RadiusM;
		const FEnd& En = Ends[Ei];
		const FVector2D Pn(-En.Dir.Y, En.Dir.X);
		bool bOk = false;
		for (int32 T = 0; T < 6 && !bOk; ++T)
		{
			const float Side = (T % 2) ? -1.f : 1.f;
			const float Back = 2.5f * (T / 2);
			const FVector2D Wm = En.At - En.Dir * Back + Pn * Side * (R + 1.1f);
			const FVector2D Dw = Wm - P.At;
			const FVector2D Uv(FVector2D::DotProduct(Dw, Fw), FVector2D::DotProduct(Dw, Sd));
			bOk = Try(Di, 1, Uv, FMath::RadiansToDegrees(FMath::Atan2(En.Dir.Y, En.Dir.X)) - P.Yaw, -1, -1);
		}
		if (bOk) ++Ng; else ++WildFarms28Refused;
	}
}

// ================================================================================================ the tests' hooks
FString ARDDungeonGenerator::GetWildFarms28Info() const
{
	const FRDWFarms28* T = WildFarms28Snap.Get();
	const FRDFarmyard28Set* Y = WildFarmyard28Set.Get();
	int32 NLay = 0; if (T) for (const FRDWFarms28::FCrop& Cr : T->Crops) NLay += Cr.Layout > 0 ? 1 : 0;
	int32 St[4] = { 0, 0, 0, 0 }; int32 NPieces = 0;
	TSet<int32> Live; for (const FRDWildFarmRec& F : WildFarms) if (F.Chunk.IsValid()) Live.Add(F.Id);
	for (const FRDFarmPiece28& Fp : WildFarmPieces28) { if (!Live.Contains(Fp.Farm)) continue; ++NPieces; if (Fp.Use == TEXT("fence")) St[FMath::Min<int32>(Fp.State, 3)]++; }
	FString Why;
	for (const auto& Kv : WildFarms28Why) Why += FString::Printf(TEXT("%s%s:%d"), Why.IsEmpty() ? TEXT("") : TEXT(","), *Kv.Key.ToString(), Kv.Value);
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|why=%s"), RDWildFarms28Switch(), NLay, T ? T->Edge.Num() : -1,
		Y ? Y->ByUse[0].Num() : -1, Y ? Y->ByUse[1].Num() : -1, Y ? Y->ByUse[2].Num() : -1, Y ? Y->ByUse[3].Num() : -1, WildFarmMeshes28.Num(), NPieces,
		WildFarms28Groups[0], WildFarms28Groups[1], WildFarms28Groups[2], WildFarms28Groups[3], WildFarms28Refused, St[0], St[1], St[2], St[3], WildFarms28Version, *Why);
}

TArray<FString> ARDDungeonGenerator::GetWildFarms28Pieces(float Xm, float Ym, float Rm) const
{
	TArray<FString> Out;
	if (!Wild.IsValid()) return Out;
	const FVector2D C(Xm, Ym);
	// (the farms standing now: a farm gone with its chunk leaves its records until another is built)
	TSet<int32> Live; for (const FRDWildFarmRec& F : WildFarms) if (F.Chunk.IsValid()) Live.Add(F.Id);
	for (const FRDFarmPiece28& Fp : WildFarmPieces28)
	{
		if (!Live.Contains(Fp.Farm)) continue;
		if (FVector2D::Distance(FVector2D(Fp.At.X, Fp.At.Y) / 100.0, C) > Rm) continue;
		UInstancedStaticMeshComponent* Is = Fp.Comp.Get();
		FString Mesh = TEXT("-"); float Bottom = Fp.At.Z, Tilt = 0.f; bool bShown = false;
		FVector2D Mid(Fp.At.X, Fp.At.Y), Half(20.f, 20.f);
		if (Is && Fp.Index >= 0 && Fp.Index < Is->GetInstanceCount() && Is->GetStaticMesh())
		{
			FTransform It; Is->GetInstanceTransform(Fp.Index, It, true);
			const FBox Bx = Is->GetStaticMesh()->GetBoundingBox();
			float Zlo = 1e9f; FBox2D Fb(ForceInit);
			for (int32 K = 0; K < 8; ++K)
			{
				const FVector V = It.TransformPosition(FVector((K & 1) ? Bx.Max.X : Bx.Min.X, (K & 2) ? Bx.Max.Y : Bx.Min.Y, (K & 4) ? Bx.Max.Z : Bx.Min.Z));
				Zlo = FMath::Min(Zlo, (float)V.Z); Fb += FVector2D(V.X, V.Y);
			}
			Bottom = Zlo; Mid = Fb.GetCenter(); Half = Fb.GetExtent() * 0.9;
			Tilt = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp((float)It.GetRotation().GetUpVector().Z, -1.f, 1.f)));
			Mesh = Is->GetStaticMesh()->GetName();
			bShown = Is->IsVisible() && !Is->bHiddenInGame;
		}
		float Gmin = 1e9f, Gmax = -1e9f;
		for (int32 Gi = -2; Gi <= 2; ++Gi)
			for (int32 Gj = -2; Gj <= 2; ++Gj)
			{
				const float Z = WildGroundZ(FVector(Mid.X + Half.X * Gi * 0.5f, Mid.Y + Half.Y * Gj * 0.5f, 0.0));
				Gmin = FMath::Min(Gmin, Z); Gmax = FMath::Max(Gmax, Z);
			}
		Out.Add(FString::Printf(TEXT("%d|%s|%s|%s|%d|%.1f|%.1f|%.1f|%.1f|%.1f|%.1f|%.2f|%.2f|%.3f|%.3f|%.2f|%d|%.1f|%.1f"), Fp.Farm, *Fp.Use.ToString(), *Fp.Design.ToString(), *Mesh,
			(int32)Fp.State, Mid.X, Mid.Y, Bottom, Gmin, Gmax, Tilt, Fp.RadiusM, Fp.TrailM, Fp.Field, Fp.Road, Fp.DoorM, bShown ? 1 : 0, Half.X, Half.Y));
	}
	return Out;
}

FString ARDDungeonGenerator::GetWildFarmCrop28(float Xm, float Ym) const
{
	if (!Wild.IsValid() || !Wild->bReady) return TEXT("none|world");
	const FRDWildWorld& W = *Wild;
	FRDWSample Q; W.Sample(Xm, Ym, Q, true);
	const FRDWildBiome* B = W.Biomes.IsValidIndex(W.FarmsBiome) ? &W.Biomes[W.FarmsBiome] : nullptr;
	const FRDWFarms28* T = WildFarms28Snap.Get();
	FString Name = TEXT("-"); int32 Lay = 0; float RowM = 0.f, StepM = 0.f;
	if (B && B->Crops.IsValidIndex(Q.FieldCrop))
	{
		Name = B->Crops[Q.FieldCrop].Name; RowM = B->Crops[Q.FieldCrop].RowM;
		Lay = T && T->Crops.IsValidIndex(Q.FieldCrop) ? T->Crops[Q.FieldCrop].Layout : 0;
		StepM = 1e9f;
		for (const FRDWildFoliage& F : B->Foliage) if (F.Crop == Q.FieldCrop && F.Density > 0.f) StepM = FMath::Min(StepM, FMath::Max(0.25f, F.StepM));
		if (StepM > 1e8f) StepM = 0.f;
	}
	// (the weight without the furrows and the edges' band from the world's 2 m vertices round the point, as a chunk reads them)
	constexpr double St = 2.0;
	TMap<FIntPoint, float> Cache;
	auto CF = [&](int32 I, int32 J) -> float
	{
		if (const float* V = Cache.Find(FIntPoint(I, J))) return *V;
		FRDWSample S; W.Sample(I * St, J * St, S, true);
		const float V = RDL28gCF(S, I * St, J * St);
		Cache.Add(FIntPoint(I, J), V);
		return V;
	};
	const FRDL28gEdge E = RDL28gEdgeAt(Xm, Ym, St, T ? T->EdgeNeedField : 0.55f, CF);
	const bool bBand = T && E.Own <= T->EdgeMaxField && E.Near <= T->EdgeBandM;
	return FString::Printf(TEXT("%s|%d|%.2f|%.2f|%.4f|%d|%d|%.3f|%d|%d|%.2f"), *Name, Lay, RowM, StepM, Q.FieldAng, Q.FieldCell.X, Q.FieldCell.Y, E.Own, (int32)Q.FarmKind, bBand ? 1 : 0, E.Near);
}
