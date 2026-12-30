// The user's list of 2026-12-14 (docs/improvements28.txt; the plan docs/improvements28_plan.md), PR 2: the scatter's local rules. Each
// biome's copy of a foliage entry may carry an FRDWildLayer28 (SourceArt/wilderness/layers28.json, keyed "<biome>|<mesh>", written by
// 887 data and 977 layers): a density by noise, a band of the ground's height and of its slope with soft edges, a scale and a colour by
// noise, a cull distance of its own and, for the tall grasses, a far form (a share of the entry culled farther, up to 40 m). The rules
// are made into one immutable table on the game thread (RDWildLayers28Build) and every chunk job is given the table and the switch as it
// is asked (StampWildJob28): the worker (RDWildComputeChunk) reads nothing else, so a change of the switch or the rules mid-stream never
// mixes two in one chunk. With rd.WildLayers28 1 an entry's scatter hash is salted by its biome's name, its mesh's path and which of that
// mesh's entries in the biome it is, instead of its index (an entry appended or taken away moves no other entry's plants); with 0 every
// rule is ignored and the hash is the index's: the wilds as before the list. A rule only takes plants away (it multiplies the share
// kept), so with a rule an entry's plants are a subset of its own without one. The neighbourhood rules of PR 3 (curvature, water, trees,
// paths, a least distance, edges) are this file's second part, decided over a margin round the chunk. The colour goes into each instance's custom data float 0: no wild material reads
// it yet (PR 14's). RDWildLayers28Probe is RDWildProbe's -Layers28: the rules' statistics measured offline.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDWildChunkData.h"
#include "RD/RDLava31.h"
#include "RD/RDList34h.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/Crc.h"
#include "Async/ParallelFor.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList28, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDWildLayers28(TEXT("rd.WildLayers28"), 1, TEXT("The wilds' scatter rules of layers28.json and each entry's hash salted by its mesh (1), or the scatter as before the list of 2026-12-14 (0); chunks asked after the change"));

	float RDL28Smooth(float A, float B, float X)
	{
		if (B <= A) return X >= B ? 1.f : 0.f;
		const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	/** a band's factor: 1 inside [Lo, Hi], eased to the outside's over Soft past each edge; outside, 1 - Prefer */
	float RDL28Band(float V, float Lo, float Hi, float Soft, float Prefer)
	{
		const float In = Soft > 0.f ? RDL28Smooth(Lo - Soft, Lo, V) * (1.f - RDL28Smooth(Hi, Hi + Soft, V)) : (V >= Lo && V <= Hi ? 1.f : 0.f);
		return FMath::Lerp(1.f - FMath::Clamp(Prefer, 0.f, 1.f), 1.f, In);
	}

	/** a noise of about -1 to 1 (the world's Perlin) at 1 / ScaleM, its own salt */
	float RDL28Noise(double Xm, double Ym, float ScaleM, uint32 Salt)
	{
		const double Fq = 1.0 / FMath::Max(1.0, (double)ScaleM);
		return FRDWildWorld::Perlin(Xm * Fq, Ym * Fq, Salt);
	}

	/** (PR 3) a neighbourhood rule: the entry is decided by FRDWScatter28 (below) */
	bool RDL28Neigh(const FRDWildLayer28& L)
	{
		return L.bUseCurve || L.bUseWater || L.bUseTrees || L.bUsePaths || L.LeastM > 0.f || L.bUseEdge || L.bUseNearTrails;          // (PR 12: near trails)
	}

	bool RDL28Any(const FRDWildLayer28& L)
	{
		return L.bUseNoise || L.bUseHeight || L.bUseSlope || L.bUseScale || L.bUseColor || L.CullM > 0.f || (L.FarCullM > 0.f && L.FarShare > 0.f) || RDL28Neigh(L)
			|| L.bUseLandmark;          // (PR 10, RDList28h.cpp: near the landmarks, a draw after the others)
	}

	FString RDL28What(const FRDWildLayer28& L)
	{
		TArray<FString> W;
		if (L.bUseNoise) W.Add(TEXT("noise")); if (L.bUseHeight) W.Add(TEXT("height")); if (L.bUseSlope) W.Add(TEXT("slope"));
		if (L.bUseScale) W.Add(TEXT("scale")); if (L.bUseColor) W.Add(TEXT("color")); if (L.CullM > 0.f) W.Add(TEXT("cull"));
		if (L.FarCullM > 0.f && L.FarShare > 0.f) W.Add(TEXT("far"));
		if (L.bUseCurve) W.Add(TEXT("curve")); if (L.bUseWater) W.Add(TEXT("water")); if (L.bUseTrees) W.Add(TEXT("trees"));
		if (L.bUsePaths) W.Add(TEXT("paths")); if (L.LeastM > 0.f) W.Add(TEXT("least")); if (L.bUseEdge) W.Add(TEXT("edge"));
		if (L.bUseNearTrails) W.Add(TEXT("neartrails")); if (!L.LeastGroup.IsEmpty()) W.Add(TEXT("group"));          // (PR 12)
		if (L.bUseLandmark) W.Add(TEXT("landmark")); if (L.bUseCurve && L.CurveLeanDeg > 0.f) W.Add(TEXT("lean"));          // (PR 10)
		return FString::Join(W, TEXT(","));
	}

	/** a mesh named by its name ("SM_Grass_2") or its path ("/Game/.../SM_Grass_2", with or without ".SM_Grass_2"); "" every mesh */
	bool RDL28MeshIs(const UStaticMesh* M, const FString& Want)
	{
		if (!M) return false;
		if (Want.IsEmpty()) return true;
		if (Want.Contains(TEXT("/"))) { FString P = Want, Obj; Want.Split(TEXT("."), &P, &Obj); return M->GetPackage()->GetName().Equals(P, ESearchCase::IgnoreCase); }
		return M->GetName().Equals(Want, ESearchCase::IgnoreCase);
	}

	FString RDL28MeshKey(const UStaticMesh* M) { return M ? M->GetPackage()->GetName().ToLower() : FString(); }
}

int32 RDWildLayers28Switch() { return CVarRDWildLayers28.GetValueOnGameThread(); }

FRDWLayer28Eval RDWildLayer28Eval(const FRDWildLayer28& L, uint32 Salt, double Xm, double Ym, float Hm, float SlopeDeg)
{
	FRDWLayer28Eval E;
	if (L.bUseNoise)
	{
		float N = RDL28Noise(Xm, Ym, L.NoiseScaleM, Salt + 0x2801u);
		if (L.NoiseOctave2 > 0.f) N = (N + L.NoiseOctave2 * RDL28Noise(Xm + 17.31 * L.NoiseScaleM, Ym - 9.77 * L.NoiseScaleM, L.NoiseScaleM / 2.03f, Salt + 0x2802u)) / (1.f + L.NoiseOctave2);
		E.Noise = FMath::Clamp(0.5f + (N - L.NoiseThreshold) * L.NoiseContrast, 0.f, 1.f);
	}
	if (L.bUseHeight) E.Height = RDL28Band(Hm, L.HeightMinM, L.HeightMaxM, L.HeightSoftM, L.HeightPrefer);
	if (L.bUseSlope) E.Slope = RDL28Band(SlopeDeg, L.SlopeMinDeg, L.SlopeMaxDeg, L.SlopeSoftDeg, L.SlopePrefer);
	E.Keep = E.Noise * E.Height * E.Slope;
	// (the scale and the colour: a noise stretched to 0-1 (most of the Perlin's values lie within 0.6 of 0))
	if (L.bUseScale) E.Scale = FMath::Lerp(L.ScaleMulMin, L.ScaleMulMax, FMath::Clamp(0.5f + 0.8f * RDL28Noise(Xm, Ym, L.ScaleNoiseM, Salt + 0x2803u), 0.f, 1.f));
	if (L.bUseColor) E.Tint = FMath::Clamp(1.6f * RDL28Noise(Xm, Ym, L.ColorNoiseM, Salt + 0x2804u), -1.f, 1.f) * L.ColorAmount;
	return E;
}

TSharedPtr<const FRDWLayers28, ESPMode::ThreadSafe> RDWildLayers28Build(const TArray<FRDWildBiome>& Biomes, int32 Version, uint32 Gates, const TArray<FRDWildGroup28>* Groups, bool bForests28, bool bSavannah28)
{
	TSharedPtr<FRDWLayers28, ESPMode::ThreadSafe> T = MakeShared<FRDWLayers28, ESPMode::ThreadSafe>();
	T->Version = Version;
	T->Gates = Gates;          // (PR 10, RDList28h.cpp: the switches on as it is made)
	T->bForests = bForests28;
	T->bSavannah28 = bSavannah28;          // (PR 12, RDList28j.cpp)
	T->By.SetNum(Biomes.Num());
	for (int32 Bi = 0; Bi < Biomes.Num(); ++Bi)
	{
		const uint32 Bh = FCrc::StrCrc32(*Biomes[Bi].Name.ToLower());
		TMap<FString, int32> Seen;
		TArray<FRDWLayers28::FEntry>& Es = T->By[Bi];
		Es.SetNum(Biomes[Bi].Foliage.Num());
		for (int32 Fi = 0; Fi < Biomes[Bi].Foliage.Num(); ++Fi)
		{
			const FRDWildFoliage& F = Biomes[Bi].Foliage[Fi];
			const FString Mk = F.Mesh ? RDL28MeshKey(F.Mesh) : FString::Printf(TEXT("<none>|%s"), *F.Kind.ToLower());
			const int32 Occ = Seen.FindOrAdd(Mk)++;
			FRDWLayers28::FEntry& E = Es[Fi];
			E.Salt = HashCombine(HashCombine(Bh, FCrc::StrCrc32(*Mk)), (uint32)Occ * 0x9E3779B9u + 0x28u);
			E.Field = HashCombine(FCrc::StrCrc32(*Mk), 0x28F1E1Du);
			E.Group = E.Field;
			// (PR 10, RDList28h.cpp: an entry answering to a switch that is on takes its gated rule; one appended for a switch that is off is laid
			// nowhere (no rule, no neighbourhood, no margin))
			const bool bGateOn = !F.Gate28.IsEmpty() && (Gates & RDWildGateBit28(F.Gate28)) != 0;
			E.bOff = F.bGateOnly28 && !bGateOn;
			if (E.bOff) continue;
			// (PR 12, RDList28j.cpp: a savannah-only entry has no rule in a table without rd.Savannah28 (it is not laid then: its salt above
			// is still counted, so it moves no other entry); with it, an entry's SavannahLayer28 where it has one, else its rule as above)
			if (F.bSavannahOnly28 && !bSavannah28) { E.bOff = true; continue; }
			const FRDWildLayer28& Lr = bSavannah28 && F.bSavannahRule28 ? F.SavannahLayer28 : bGateOn ? F.Layer28Gated : F.Layer28;
			E.L = Lr;
			E.Density = F.Density;
			// (PR 11, RDList28i.cpp: in the forests' table only, an entry's forest rule: its density, its groups over its rule (the gated one
			//  with a switch on), its clearings' shares and its debris; the table without it is the one before PR 11, field for field)
			if (bForests28 && F.Forest28.bOn)
			{
				const FRDWildForest28& Fo = F.Forest28;
				E.bForest = true; ++T->Forest;
				E.L = RDWildForest28Merge(Lr, Fo.Layer);
				if (Fo.Density > 0.f) E.Density = Fo.Density;
				E.OpenIn = FMath::Clamp(Fo.OpenIn, 0.f, 1.f); E.OpenOut = FMath::Clamp(Fo.OpenOut, 0.f, 1.f);
				E.bOpen = E.OpenIn < 1.f || E.OpenOut < 1.f;
				E.bDebris = Fo.bDebris; E.DebrisYaw = Fo.DebrisYawDeg; E.DebrisJitter = FMath::Clamp(Fo.DebrisJitterDeg, 0.f, 180.f); E.DebrisSink = Fo.DebrisSink;
				E.DebrisReach = FMath::Clamp(Fo.DebrisReach, 0.f, 2000.f);
				if (E.bDebris)
					T->MaxDebrisKeepM = FMath::Max(T->MaxDebrisKeepM, 2.2f + E.DebrisReach / 100.f * F.ScaleMax * (E.L.bUseScale ? FMath::Max(1.f, E.L.ScaleMulMax) : 1.f));
			}
			if (!E.L.LeastGroup.IsEmpty()) E.Group = HashCombine(FCrc::StrCrc32(*E.L.LeastGroup.ToLower()), 0x28A91u);          // (PR 12)
			E.bAny = RDL28Any(E.L);
			if (E.bAny) ++T->Rules;
			if (Lr.bUseLandmark) { ++T->Landmark; T->MaxLandmarkM = FMath::Max(T->MaxLandmarkM, FMath::Clamp(Lr.LandmarkDistM + FMath::Max(0.f, Lr.LandmarkSoftM), 0.f, 400.f)); }
			// (PR 3: the margins the jobs look into, each capped as FRDWScatter28 reads it)
			E.bNeigh = E.Density > 0.f && F.Crop < 0 && RDL28Neigh(E.L);
			if (E.bNeigh)
			{
				const FRDWildLayer28& L = E.L;
				++T->Neigh;
				if (L.bUseNearTrails) T->MaxTrailM = FMath::Max(T->MaxTrailM, FMath::Clamp(L.NearTrailDistM + FMath::Max(0.f, L.NearTrailSoftM), 0.f, 30.f));
				T->MaxLeastM = FMath::Max(T->MaxLeastM, FMath::Clamp(L.LeastM, 0.f, 16.f));
				if (L.bUseTrees) T->MaxTreeM = FMath::Max(T->MaxTreeM, FMath::Clamp(L.TreeDistM + FMath::Max(0.f, L.TreeSoftM), 0.f, 30.f));
				if (L.bUseWater) T->MaxWaterM = FMath::Max(T->MaxWaterM, FMath::Clamp(L.WaterDistM + FMath::Max(0.f, L.WaterSoftM), 0.f, 30.f));
				if (L.bUsePaths) T->MaxPathM = FMath::Max(T->MaxPathM, FMath::Clamp(L.PathDistM + FMath::Max(0.f, L.PathSoftM), 0.f, 30.f));
				if (F.NearWater > 0.f) T->MaxWaterM = FMath::Max(T->MaxWaterM, 10.f);
			}
		}
	}
	if (Groups) RDWildGroups28Fill(*T, Biomes, *Groups, Gates);          // (PR 10: the groups of the switches on)
	return T;
}

void ARDDungeonGenerator::StampWildJob28(FRDWChunkData& D)
{
	D.Trails28 = RDWildTrails28Switch();          // (PR 5: the trails in the scatter's path rule, read once for the job)
	D.Jungle28Density = RDWildJungle28Density();
	D.Blend28 = RDWildBlend28Switch();            // (PR 14, RDList28l.cpp: the marked plants' root colour, read once for the job, whatever the layers' switch)
	D.Lava29 = RDLava29Switch();                  // (the list of 2026-12-17's PR 13b, RDList29x.cpp: the burned land, read once for the job, whatever the layers' switch)
	D.Clump31 = RDWildClump31Switch();            // (the list of 2026-12-24's PR 3, RDList31b.cpp: the low plants' outlines, read once for the job)
	StampWildFarms28(D);                          // (PR 9, RDList28g.cpp: rd.Farms28 and the farms' table, read once for the job)
	D.Layers28 = RDWildLayers28Switch();
	// (PR 13: the jungle's dressing or PR 4's stand-ins, read once for the job; with the layers' switch at 0 PR 4's, the wilds before
	// the list, as PR 12's savannahs: PR #274's review)
	D.Jungle28 = D.Layers28 != 0 ? RDWildJungle28Switch() : 0;
	D.Forests28 = 0;
	D.Savannah28 = 0;
	if (D.Layers28 == 0) { StampWildPcg28(D); return; }          // (PR 15, RDList28m.cpp: rd.WildPcg28 and the graphs' cover, read once for the job)
	// (PR 10, RDList28h.cpp: rd.Grass28 and rd.Meadows28 as they are now: tables made with others are made again)
	if (!WildLayers28Snap.IsValid() || !WildLayers28SnapF28.IsValid() || !WildSavannah28Snap.IsValid() || !WildLayers28SnapFS28.IsValid() || WildLayers28Snap->Gates != RDWildGates28())
		RefreshWildLayers28();
	// (PR 11: rd.Forests28 picks the forests' table; PR 12 (RDList28j.cpp): rd.Savannah28 the savannahs'; both read once for the job,
	// the table for the pair of them (at 0 and 0 the table before PRs 11 and 12))
	D.Forests28 = RDWildForests28Switch() != 0 ? 1 : 0;
	D.Savannah28 = RDWildSavannah28Switch() != 0 ? 1 : 0;
	D.Rules28 = WildLayers28Pick(D.Forests28 != 0, D.Savannah28 != 0);
	StampWildPcg28(D);          // (PR 15, RDList28m.cpp: after the table, whose neighbourhood rules and debris it leaves to the C++ scatter)
}

int32 ARDDungeonGenerator::RefreshWildLayers28()
{
	const uint32 Gates28 = RDWildGates28();
	WildLayers28Snap = RDWildLayers28Build(WildBiomes, ++WildLayers28Version, Gates28, &WildGroups28);
	WildLayers28SnapF28 = RDWildLayers28Build(WildBiomes, WildLayers28Version, Gates28, &WildGroups28, true);          // (PR 11: the forests' table, RDList28i.cpp)
	WildSavannah28Snap = RDWildLayers28Build(WildBiomes, WildLayers28Version, Gates28, &WildGroups28, false, true);          // (PR 12: rd.Savannah28's table, RDList28j.cpp)
	WildLayers28SnapFS28 = RDWildLayers28Build(WildBiomes, WildLayers28Version, Gates28, &WildGroups28, true, true);          // (both switches on)
	UE_LOG(LogRDList28, Log, TEXT("RDL28 the scatter's rules: table %d, %d entries with a rule (%d with a neighbourhood rule), rd.WildLayers28 %d, switches %u, %d groups; the forests' table %d entries with a forest rule, rd.Forests28 %d"),
		WildLayers28Version, WildLayers28Snap->Rules, WildLayers28Snap->Neigh, RDWildLayers28Switch(), Gates28, WildLayers28Snap->Groups.Num(), WildLayers28SnapF28->Forest, RDWildForests28Switch());
	return WildLayers28Snap->Rules;
}

UHierarchicalInstancedStaticMeshComponent* ARDDungeonGenerator::WildInstComp28(ARDWildChunk* C, const FRDWildFoliage& F, const FRDWChunkData& D, int32 K, bool bNearSet,
	TMap<TPair<UStaticMesh*, int32>, UHierarchicalInstancedStaticMeshComponent*>& Cache)
{
	if (!C || !F.Mesh || !D.Inst.IsValidIndex(K)) return nullptr;
	const FRDWChunkData::FInst& In = D.Inst[K];
	const bool bTint = In.Tint28.Num() > 0;
	const bool bBlend = In.Root28.Num() > 0;          // (PR 14, RDList28l.cpp: the root's colour beside the tint)
	const float End = In.Cull28 > 0.f ? In.Cull28 : F.CullDistance;
	const int32 Var = (In.bFar28 ? 1 : 0) | (bTint ? 2 : 0) | (bBlend ? 4 : 0) | (FMath::RoundToInt(End / 10.f) << 3);
	UHierarchicalInstancedStaticMeshComponent*& H = Cache.FindOrAdd(TPair<UStaticMesh*, int32>(F.Mesh, Var));
	if (H) return H;
	H = NewObject<UHierarchicalInstancedStaticMeshComponent>(C);
	H->SetStaticMesh(F.Mesh);
	H->SetupAttachment(C->Ground);
	// (as the entry's own component: its start at 0.85 of its end (0.8 for the near set), no shadow for the grasses or near the set)
	H->SetCullDistances(FMath::RoundToInt(End * (bNearSet ? 0.8f : 0.85f)), FMath::RoundToInt(End));
	H->SetCastShadow(!bNearSet && F.Kind != TEXT("grass") && F.Kind != TEXT("flower") && F.Kind != TEXT("reed"));
	H->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	H->bReceivesDecals = false;          // (PR 7, RDList28e.cpp: only the ground takes the wilds' decals)
	if (F.bCollision && !bNearSet) H->ComponentTags.Add(TEXT("rdw_col"));
	H->ComponentTags.Add(TEXT("rdw_l28"));
	if (In.bFar28) H->ComponentTags.Add(TEXT("rdw_far28"));
	if (bBlend) { H->SetNumCustomDataFloats(RDWildBlend28Floats); H->ComponentTags.Add(TEXT("rdw_blend28")); }
	else if (bTint) H->SetNumCustomDataFloats(1);
	if (bTint) H->ComponentTags.Add(TEXT("rdw_tint28"));          // (float 0 a tint: PR #275's review, a blend's untinted 0 is none)
	for (int32 Sl = 0; Sl < F.Materials.Num(); ++Sl) if (F.Materials[Sl]) H->SetMaterial(Sl, F.Materials[Sl]);
	WildWindComp28(H);          // (PR 8: a swaying plant's offset distance and shadow rule, RDList28f.cpp)
	RDPlantsHold34(H);
	(bNearSet ? C->NearFoliage : C->Foliage).Add(H);
	return H;
}

int32 ARDDungeonGenerator::AddWildInsts28(ARDWildChunk* C, UHierarchicalInstancedStaticMeshComponent* H, const FRDWChunkData& D, int32 K, int32 From, int32 N, bool bClears)
{
	if (!C || !H || !D.Inst.IsValidIndex(K)) return 0;
	const FRDWChunkData::FInst& In = D.Inst[K];
	const bool bTint = In.Tint28.Num() == In.X.Num() && In.Tint28.Num() > 0;
	const bool bBlend = In.Root28.Num() == In.X.Num() && In.Root28.Num() > 0;
	const bool bPal = PalisadeOverChunk22(C);
	const bool bCl = bClears && C->Clears.Num() > 0;
	const FTransform Gt = C->Ground ? C->Ground->GetComponentTransform() : C->GetActorTransform();
	TArray<FTransform> Keep; Keep.Reserve(N);
	TArray<float> Tk; if (bTint) Tk.Reserve(N);
	TArray<FVector3f> Rk; if (bBlend) Rk.Reserve(N);
	for (int32 I = From; I < From + N && I < In.X.Num(); ++I)
	{
		const FTransform& X = In.X[I];
		// (the near set's houses' rooms, a village palisade's bare ground: as the entry's own component)
		if (bCl && C->IsClear(X.GetLocation())) continue;
		if (bPal) { const FVector Wp = Gt.TransformPosition(X.GetLocation()); if (InPalisadeClear22(FVector2D(Wp.X, Wp.Y))) continue; }
		Keep.Add(X);
		if (bTint) Tk.Add(In.Tint28[I]);
		if (bBlend) Rk.Add(In.Root28[I]);
	}
	if (Keep.Num() == 0) return 0;
	const int32 First = H->GetInstanceCount();
	H->AddInstances(Keep, false, false, false);
	if (bBlend && H->NumCustomDataFloats >= RDWildBlend28Floats)
	{
		// (PR 14: [0] the tint (0 untinted), [1..3] the root's colour, [4] the blend's strength)
		for (int32 Q = 0; Q < Rk.Num(); ++Q)
		{
			const float Cd[RDWildBlend28Floats] = { bTint ? Tk[Q] : 0.f, Rk[Q].X, Rk[Q].Y, Rk[Q].Z, 1.f };
			H->SetCustomData(First + Q, TArrayView<const float>(Cd, RDWildBlend28Floats), false);
		}
		H->MarkRenderStateDirty();
	}
	else if (bTint && H->NumCustomDataFloats > 0)
	{
		for (int32 Q = 0; Q < Tk.Num(); ++Q) H->SetCustomDataValue(First + Q, 0, Tk[Q], false);
		H->MarkRenderStateDirty();
	}
	return Keep.Num();
}

FString ARDDungeonGenerator::GetWildLayers28Info() const
{
	int32 Entries = 0; for (const FRDWildBiome& B : WildBiomes) Entries += B.Foliage.Num();
	FString S = FString::Printf(TEXT("%d|%d|%d|%d|%d"), RDWildLayers28Switch(), WildLayers28Version, WildLayers28Snap.IsValid() ? WildLayers28Snap->Rules : -1, Entries, WildLayers28Snap.IsValid() ? WildLayers28Snap->Neigh : -1);
	for (const FRDWildBiome& B : WildBiomes)
		for (const FRDWildFoliage& F : B.Foliage)
			if (RDL28Any(F.Layer28)) S += FString::Printf(TEXT(";%s|%s|%s"), *B.Name, F.Mesh ? *F.Mesh->GetName() : TEXT("-"), *RDL28What(F.Layer28));
	return S;
}

FString ARDDungeonGenerator::GetWildLayer28At(const FString& Biome, const FString& Mesh, float Xm, float Ym) const
{
	// (the rule the jobs are given (the table), at the world's own ground: its height from Height, its slope from Height 2 m each way, as
	// the chunks' 2 m grid reads it)
	// (PR 12: the table a job would be given now, for rd.Forests28 and rd.Savannah28 as they are)
	const TSharedPtr<const FRDWLayers28, ESPMode::ThreadSafe>& Snap = WildLayers28Pick(RDWildForests28Switch() != 0, RDWildSavannah28Switch() != 0);
	if (!Wild.IsValid() || !IsWildReady() || !Snap.IsValid()) return TEXT("0");
	for (int32 Bi = 0; Bi < WildBiomes.Num(); ++Bi)
	{
		if (!WildBiomes[Bi].Name.Equals(Biome, ESearchCase::IgnoreCase)) continue;
		for (int32 Fi = 0; Fi < WildBiomes[Bi].Foliage.Num(); ++Fi)
		{
			if (!RDL28MeshIs(WildBiomes[Bi].Foliage[Fi].Mesh, Mesh)) continue;
			if (!Snap->By.IsValidIndex(Bi) || !Snap->By[Bi].IsValidIndex(Fi)) return TEXT("0");
			const FRDWLayers28::FEntry& E = Snap->By[Bi][Fi];
			const FRDWildWorld& W = *Wild;
			const float H = W.Height(Xm, Ym);
			const float Gx = (W.Height(Xm + 2.0, Ym) - W.Height(Xm - 2.0, Ym)) / 4.f, Gy = (W.Height(Xm, Ym + 2.0) - W.Height(Xm, Ym - 2.0)) / 4.f;
			const float Sl = FMath::RadiansToDegrees(FMath::Atan(FMath::Sqrt(Gx * Gx + Gy * Gy)));
			const FRDWLayer28Eval R = RDWildLayer28Eval(E.L, E.Field, Xm, Ym, H, Sl);
			return FString::Printf(TEXT("1|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%.2f|%.2f"), R.Keep, R.Noise, R.Height, R.Slope, R.Scale, R.Tint, H, Sl);
		}
	}
	return TEXT("0");
}

TArray<FString> ARDDungeonGenerator::GetWildLayers28Lines(const FString& Mesh, float MaxM) const
{
	// (every instance of the mesh on the wild chunks within MaxM of her (in plan): "<mesh>|<x>|<y>|<z>|<scale>|<yaw>|<tint or ->|<end cull
	// cm>|<far 0/1>|<near set 0/1>", world cm; the same line for the same plant whichever component it is on)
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
				if (!H || !RDL28MeshIs(H->GetStaticMesh(), Mesh)) continue;
				const FString Mn = H->GetStaticMesh()->GetName();
				const bool bFar = H->ComponentHasTag(TEXT("rdw_far28"));
				const int32 Nc = H->ComponentHasTag(TEXT("rdw_tint28")) ? H->NumCustomDataFloats : 0;          // (only a tinted component's float 0 is a tint)
				for (int32 I = 0; I < H->GetInstanceCount(); ++I)
				{
					FTransform T; if (!H->GetInstanceTransform(I, T, true)) continue;
					const FVector L = T.GetLocation();
					if (FVector2D::DistSquared(FVector2D(L.X, L.Y), At) > R2) continue;
					const FString Tint = Nc > 0 && H->PerInstanceSMCustomData.IsValidIndex(I * Nc) ? FString::Printf(TEXT("%.4f"), H->PerInstanceSMCustomData[I * Nc]) : FString(TEXT("-"));
					Out.Add(FString::Printf(TEXT("%s|%.1f|%.1f|%.1f|%.4f|%.2f|%s|%d|%d|%d"), *Mn, L.X, L.Y, L.Z, T.GetScale3D().Z, T.Rotator().Yaw, *Tint, H->InstanceEndCullDistance, bFar ? 1 : 0, Set));
				}
			}
	}
	return Out;
}

// ---- PR 3's statistics for an entry with a neighbourhood rule, B (the rules cleared) against C (the level's rules), each measured by the
// world's own functions, not the rule's lattices: the curvature (RDWildCurve28 at the instance), the water (the world's samples on the 2 m
// grid, rings out to the rule's reach), the trees (the run's own tree instances), the paths (RDWildPathDist28), the least distance (every
// pair of the entry's instances, those across a chunk's edge apart) and the edge's band (the sample at the instance)
static FString RDL28NeighStats(const FRDWildWorld& W, const TArray<FRDWildBiome>& Biomes, const TArray<FRDWChunkData>& RB, const TArray<FRDWChunkData>& RC, int32 Bi, int32 Fi, double ChunkM, const FString& Bn, const FString& Mn, bool bTrails)
{
	const FRDWildLayer28& L = Biomes[Bi].Foliage[Fi].Layer28;
	struct FP { double X, Y; float S; int32 Cx, Cy; };
	auto Pts = [&](const TArray<FRDWChunkData>& Rs, TFunctionRef<bool(int32, int32)> Want, TArray<FP>& O)
	{
		for (const FRDWChunkData& D : Rs) for (const FRDWChunkData::FInst& In : D.Inst)
		{
			if (!Want(In.Biome, In.Foliage)) continue;
			for (const FTransform& T : In.X) { const FVector L0 = T.GetLocation(); O.Add({ D.Coord.X * ChunkM + L0.X / 100.0, D.Coord.Y * ChunkM + L0.Y / 100.0, (float)T.GetScale3D().Z, D.Coord.X, D.Coord.Y }); }
		}
	};
	TArray<FP> P[2];
	Pts(RB, [&](int32 B0, int32 F0) { return B0 == Bi && F0 == Fi; }, P[0]);
	Pts(RC, [&](int32 B0, int32 F0) { return B0 == Bi && F0 == Fi; }, P[1]);
	const int32 Stride = FMath::Max(1, FMath::Max(P[0].Num(), P[1].Num()) / 4000);
	FString Ln = FString::Printf(TEXT("neigh|%s|%s|B %d|C %d|stride %d"), *Bn, *Mn, P[0].Num(), P[1].Num(), Stride);
	auto Kept = [](int32 C, int32 B) { return B > 0 ? (double)C / B : -1.0; };
	if (L.bUseCurve)
	{
		const float Dp = FMath::Max(0.01f, L.CurveDepthM), Rr = FMath::Clamp(L.CurveRadiusM, 1.f, 30.f);
		int32 N[2][3] = { { 0, 0, 0 }, { 0, 0, 0 } }; double Sc[2][3] = { { 0, 0, 0 }, { 0, 0, 0 } };
		for (int32 R = 0; R < 2; ++R)
			for (int32 K = 0; K < P[R].Num(); K += Stride)
			{
				const float Cv = RDWildCurve28(W, P[R][K].X, P[R][K].Y, Rr);
				const int32 Cl = Cv > Dp / 3.f ? 0 : (Cv < -Dp / 3.f ? 2 : 1);
				++N[R][Cl]; Sc[R][Cl] += P[R][K].S;
			}
		Ln += FString::Printf(TEXT("|curve hollow B %d C %d rise B %d C %d flat B %d C %d|kept hollow %.3f flat %.3f rise %.3f|scale hollow B %.3f C %.3f rise B %.3f C %.3f"),
			N[0][0], N[1][0], N[0][2], N[1][2], N[0][1], N[1][1], Kept(N[1][0], N[0][0]), Kept(N[1][1], N[0][1]), Kept(N[1][2], N[0][2]),
			N[0][0] ? Sc[0][0] / N[0][0] : 0.0, N[1][0] ? Sc[1][0] / N[1][0] : 0.0, N[0][2] ? Sc[0][2] / N[0][2] : 0.0, N[1][2] ? Sc[1][2] / N[1][2] : 0.0);
	}
	if (L.bUseWater)
	{
		TMap<FIntPoint, bool> WetC;
		auto WetAt = [&](int32 Ix, int32 Iy) { if (const bool* B = WetC.Find(FIntPoint(Ix, Iy))) return *B; FRDWSample Q; W.Sample(Ix * 2.0, Iy * 2.0, Q, true); return WetC.Add(FIntPoint(Ix, Iy), Q.WaterKind != 0); };
		const float Reach = L.WaterDistM + L.WaterSoftM + 2.f;
		auto Dist = [&](double X, double Y)
		{
			const int32 Cx = FMath::RoundToInt(X / 2.0), Cy = FMath::RoundToInt(Y / 2.0), Rn = FMath::CeilToInt(Reach / 2.0);
			double Best = Reach;
			for (int32 C = 0; C <= Rn; ++C)
			{
				if (C * 2.0 - 1.5 > Best) break;
				for (int32 Dx = -C; Dx <= C; ++Dx) for (int32 Dy = -C; Dy <= C; ++Dy)
					if (FMath::Max(FMath::Abs(Dx), FMath::Abs(Dy)) == C && WetAt(Cx + Dx, Cy + Dy))
						Best = FMath::Min(Best, FMath::Sqrt(FMath::Square((Cx + Dx) * 2.0 - X) + FMath::Square((Cy + Dy) * 2.0 - Y)));
			}
			return Best;
		};
		int32 N[2][2] = { { 0, 0 }, { 0, 0 } };
		for (int32 R = 0; R < 2; ++R)
			for (int32 K = 0; K < P[R].Num(); K += Stride)
			{
				const double Dw = Dist(P[R][K].X, P[R][K].Y);
				if (Dw <= L.WaterDistM) ++N[R][0]; else if (Dw > L.WaterDistM + L.WaterSoftM) ++N[R][1];
			}
		Ln += FString::Printf(TEXT("|water near B %d C %d far B %d C %d|kept near %.3f far %.3f"), N[0][0], N[1][0], N[0][1], N[1][1], Kept(N[1][0], N[0][0]), Kept(N[1][1], N[0][1]));
	}
	if (L.bUseTrees)
	{
		int32 N[2][3] = { { 0, 0, 0 }, { 0, 0, 0 } };          // near its own chunk's tree, near another chunk's, far
		for (int32 R = 0; R < 2; ++R)
		{
			TArray<FP> Tr;
			Pts(R ? RC : RB, [&](int32 B0, int32 F0) { return Biomes.IsValidIndex(B0) && Biomes[B0].Foliage.IsValidIndex(F0) && Biomes[B0].Foliage[F0].Kind == TEXT("tree"); }, Tr);
			TMap<FIntPoint, TArray<int32>> Cells;
			for (int32 K = 0; K < Tr.Num(); ++K) Cells.FindOrAdd(FIntPoint(FMath::FloorToInt(Tr[K].X / 8.0), FMath::FloorToInt(Tr[K].Y / 8.0))).Add(K);
			for (int32 K = 0; K < P[R].Num(); K += Stride)
			{
				const FP& A = P[R][K];
				double Best = 1e9; int32 Bt = -1;
				const int32 Ci = FMath::FloorToInt(A.X / 8.0), Cj = FMath::FloorToInt(A.Y / 8.0);
				for (int32 I = Ci - 4; I <= Ci + 4; ++I) for (int32 J = Cj - 4; J <= Cj + 4; ++J)
					if (const TArray<int32>* Lc = Cells.Find(FIntPoint(I, J)))
						for (const int32 T : *Lc) { const double Dd = FMath::Sqrt(FMath::Square(Tr[T].X - A.X) + FMath::Square(Tr[T].Y - A.Y)); if (Dd < Best) { Best = Dd; Bt = T; } }
				if (Best <= L.TreeDistM) ++N[R][Tr[Bt].Cx == A.Cx && Tr[Bt].Cy == A.Cy ? 0 : 1];
				else if (Best > L.TreeDistM + L.TreeSoftM) ++N[R][2];
			}
		}
		Ln += FString::Printf(TEXT("|trees near own B %d C %d near other chunk's B %d C %d far B %d C %d|kept near own %.3f other %.3f far %.3f"),
			N[0][0], N[1][0], N[0][1], N[1][1], N[0][2], N[1][2], Kept(N[1][0], N[0][0]), Kept(N[1][1], N[0][1]), Kept(N[1][2], N[0][2]));
	}
	if (L.bUsePaths)
	{
		int32 In[2] = { 0, 0 }, Soft[2] = { 0, 0 }; float MinC = 1e9f;
		for (int32 R = 0; R < 2; ++R)
			for (int32 K = 0; K < P[R].Num(); K += Stride)
			{
				const float Pd = RDWildPathDist28(W, P[R][K].X, P[R][K].Y, 30.f, bTrails);
				if (Pd < L.PathDistM) ++In[R]; else if (Pd < L.PathDistM + L.PathSoftM) ++Soft[R];
				if (R == 1) MinC = FMath::Min(MinC, Pd);
			}
		Ln += FString::Printf(TEXT("|paths within B %d C %d soft band B %d C %d|C nearest %.2f m"), In[0], In[1], Soft[0], Soft[1], MinC);
	}
	if (L.LeastM > 0.f)
	{
		const double Lm = FMath::Clamp(L.LeastM, 0.f, 16.f);
		int32 Close[2] = { 0, 0 }, Across[2] = { 0, 0 }; double MinNn[2] = { 1e9, 1e9 };
		for (int32 R = 0; R < 2; ++R)
		{
			const double Cs = FMath::Max(2.0 * Lm, 4.0);
			TMap<FIntPoint, TArray<int32>> Cells;
			for (int32 K = 0; K < P[R].Num(); ++K) Cells.FindOrAdd(FIntPoint(FMath::FloorToInt(P[R][K].X / Cs), FMath::FloorToInt(P[R][K].Y / Cs))).Add(K);
			for (int32 K = 0; K < P[R].Num(); ++K)
			{
				const FP& A = P[R][K];
				const FIntPoint Ca(FMath::FloorToInt(A.X / Cs), FMath::FloorToInt(A.Y / Cs));
				for (int32 I = -1; I <= 1; ++I) for (int32 J = -1; J <= 1; ++J)
					if (const TArray<int32>* Lc = Cells.Find(Ca + FIntPoint(I, J)))
						for (const int32 O : *Lc)
						{
							if (O <= K) continue;
							const double Dd = FMath::Sqrt(FMath::Square(P[R][O].X - A.X) + FMath::Square(P[R][O].Y - A.Y));
							MinNn[R] = FMath::Min(MinNn[R], Dd);
							if (Dd < Lm) { ++Close[R]; if (P[R][O].Cx != A.Cx || P[R][O].Cy != A.Cy) ++Across[R]; }
						}
			}
		}
		Ln += FString::Printf(TEXT("|least %.2f m|pairs under it B %d C %d|across a chunk's edge B %d C %d|nearest pair B %.2f C %.2f"), Lm, Close[0], Close[1], Across[0], Across[1], MinNn[0], MinNn[1]);
	}
	if (L.bUseEdge)
	{
		int32 N[2][2] = { { 0, 0 }, { 0, 0 } };
		for (int32 R = 0; R < 2; ++R)
			for (int32 K = 0; K < P[R].Num(); K += Stride)
			{
				FRDWSample Q; W.Sample(FMath::RoundToDouble(P[R][K].X / 2.0) * 2.0, FMath::RoundToDouble(P[R][K].Y / 2.0) * 2.0, Q, true);
				const float V = L.bEdgeBiome ? (Q.Biome == Bi ? Q.W1 : (Q.Biome2 == Bi ? 1.f - Q.W1 : 0.f)) : Q.Field;
				++N[R][V >= L.EdgeLo && V <= L.EdgeHi ? 0 : 1];
			}
		Ln += FString::Printf(TEXT("|edge in band B %d C %d out B %d C %d|kept in %.3f out %.3f"), N[0][0], N[1][0], N[0][1], N[1][1], Kept(N[1][0], N[0][0]), Kept(N[1][1], N[0][1]));
	}
	return Ln;
}

// ---- RDWildProbe -Layers28 (RDWildProbe.cpp): the rules measured without a game. For each biome asked, a point of it (the first whose
// sample is that biome at 0.85 or more, dry and off roads, on rings round X, Y), the chunks of the square of Half round it computed three
// ways on the workers: A rd.WildLayers28 0, B 1 with every rule cleared, C 1 with the level's rules. Per entry with a rule: its counts,
// whether C is within B (by place), the share of each in its height and slope bands (against the world's own Height and a slope from it
// 2 m each way), its scale's spread and colour's spread, and the three runs' times; a digest of A for comparing builds.
bool RDWildLayers28Probe(const FRDWildWorld& W, const TArray<FRDWildBiome>& Biomes, const TArray<FString>& Want, double X, double Y, double Half, double ChunkM, double StepM, FString& Out, int32 Trails28,
	uint32 Gates28, const TArray<FRDWildGroup28>* Groups28, bool bForests28)
{
	TArray<FRDWildBiome> Bare = Biomes;
	for (FRDWildBiome& B : Bare) for (FRDWildFoliage& F : B.Foliage) F.Layer28 = FRDWildLayer28();
	// (PR 10: C with the switches asked (-Layers28Gates=, 0 none) and their groups, so its order| digest covers them too)
	const TSharedPtr<const FRDWLayers28, ESPMode::ThreadSafe> TB = RDWildLayers28Build(Bare, 1), TC = RDWildLayers28Build(Biomes, 2, Gates28, Groups28, bForests28);          // (PR 11's review: -Layers28Forests, the forests' table)
	Out += FString::Printf(TEXT("layers28|rules %d|switches %u|groups %d|forests %d\n"), TC->Rules, Gates28, TC->Groups.Num(), TC->Forest);
	for (const FString& Bn : Want)
	{
		const int32 Bi = Biomes.IndexOfByPredicate([&](const FRDWildBiome& B) { return B.Name.Equals(Bn, ESearchCase::IgnoreCase); });
		if (Bi < 0) { Out += FString::Printf(TEXT("biome|%s|none such\n"), *Bn); continue; }
		// (its point)
		bool bFound = false; double Px = X, Py = Y;
		for (int32 Ring = 0; Ring <= 80 && !bFound; ++Ring)
			for (int32 Q = 0; Q < FMath::Max(1, Ring * 8) && !bFound; ++Q)
			{
				const double A = 2.0 * UE_DOUBLE_PI * Q / FMath::Max(1, Ring * 8), Rm = Ring * 1000.0;
				const double Qx = X + Rm * FMath::Cos(A), Qy = Y + Rm * FMath::Sin(A);
				FRDWSample S; W.Sample(Qx, Qy, S, true, 2.f);
				if (S.Biome == Bi && S.W1 >= 0.85f && !S.WaterKind && S.Road < 0.05f && S.Field < 0.3f) { Px = Qx; Py = Qy; bFound = true; }
			}
		if (!bFound) { Out += FString::Printf(TEXT("biome|%s|no point within 80 km\n"), *Bn); continue; }
		const int32 C0x = FMath::FloorToInt((Px - Half) / ChunkM), C0y = FMath::FloorToInt((Py - Half) / ChunkM);
		const int32 Nc = FMath::Max(1, FMath::CeilToInt(2.0 * Half / ChunkM));
		TArray<FRDWChunkData> Runs[3];
		double Ms[3] = { 0, 0, 0 };
		for (int32 R = 0; R < 3; ++R)
		{
			Runs[R].SetNum(Nc * Nc);
			const double T0 = FPlatformTime::Seconds();
			ParallelFor(Nc * Nc, [&](int32 K)
			{
				FRDWChunkData& D = Runs[R][K];
				D.Coord = FIntPoint(C0x + K / Nc, C0y + K % Nc); D.ChunkM = ChunkM; D.StepM = StepM; D.bCollision = false;
				D.Layers28 = R == 0 ? 0 : 1; D.Rules28 = R == 1 ? TB : R == 2 ? TC : TSharedPtr<const FRDWLayers28, ESPMode::ThreadSafe>();
				D.Trails28 = R == 0 ? 0 : Trails28;          // (A the wilds before the list; B and C as asked)
				RDWildComputeChunk(W, D);
			});
			Ms[R] = (FPlatformTime::Seconds() - T0) * 1000.0;
		}
		double SumMs[3] = { 0, 0, 0 };
		for (int32 R = 0; R < 3; ++R) for (const FRDWChunkData& D : Runs[R]) SumMs[R] += D.Ms;
		// (A's digest: every instance's place, scale and yaw, in order)
		uint32 Dig = 0; int32 NA = 0;
		for (const FRDWChunkData& D : Runs[0]) for (const FRDWChunkData::FInst& In : D.Inst)
			for (const FTransform& T : In.X)
			{
				const FVector L = T.GetLocation();
				const int32 V[6] = { In.Biome, In.Foliage, FMath::RoundToInt(L.X), FMath::RoundToInt(L.Y), FMath::RoundToInt(L.Z), FMath::RoundToInt(T.GetScale3D().Z * 1000.f) };
				Dig = FCrc::MemCrc32(V, sizeof(V), Dig); ++NA;
			}
		Out += FString::Printf(TEXT("biome|%s|%d|at %.0f %.0f|%d chunks|ms A %.0f B %.0f C %.0f|worker ms A %.0f B %.0f C %.0f|digestA %08x|%d instances\n"),
			*Bn, Bi, Px, Py, Nc * Nc, Ms[0], Ms[1], Ms[2], SumMs[0], SumMs[1], SumMs[2], Dig, NA);
		// (PR 3: C made again one chunk at a time in the reverse order: the same instances, chunk by chunk; and the neighbourhood rules' work)
		{
			auto Digest = [](const TArray<FRDWChunkData>& Rs, int32& N)
			{
				uint32 Dg = 0; N = 0;
				for (const FRDWChunkData& D : Rs) for (const FRDWChunkData::FInst& In : D.Inst)
					for (const FTransform& T : In.X)
					{
						const FVector L = T.GetLocation();
						const int32 V[7] = { In.Biome, In.Foliage, FMath::RoundToInt(L.X), FMath::RoundToInt(L.Y), FMath::RoundToInt(L.Z), FMath::RoundToInt(T.GetScale3D().Z * 1000.f), In.bFar28 ? 1 : 0 };
						Dg = FCrc::MemCrc32(V, sizeof(V), Dg); ++N;
					}
				return Dg;
			};
			TArray<FRDWChunkData> Rev; Rev.SetNum(Nc * Nc);
			for (int32 K = Nc * Nc - 1; K >= 0; --K)
			{
				FRDWChunkData& D = Rev[K];
				D.Coord = FIntPoint(C0x + K / Nc, C0y + K % Nc); D.ChunkM = ChunkM; D.StepM = StepM; D.bCollision = false;
				D.Layers28 = 1; D.Rules28 = TC; D.Trails28 = Trails28;
				RDWildComputeChunk(W, D);
			}
			int32 Nc1 = 0, Nc2 = 0;
			const uint32 Dc = Digest(Runs[2], Nc1), Dr = Digest(Rev, Nc2);
			int32 Cands = 0, Margin = 0, Thinned = 0, Samples = 0; double NMs = 0.0;
			for (const FRDWChunkData& D : Runs[2]) { Cands += D.Neigh28Cands; Margin += D.Neigh28Margin; Thinned += D.Neigh28Thinned; Samples += D.Neigh28Samples; NMs += D.Neigh28Ms; }
			Out += FString::Printf(TEXT("order|%s|C %08x %d|reversed %08x %d|same %d|neigh ms %.0f of %.0f|candidates %d margin %d thinned %d samples beyond %d\n"),
				*Bn, Dc, Nc1, Dr, Nc2, Dc == Dr && Nc1 == Nc2 ? 1 : 0, NMs, SumMs[2], Cands, Margin, Thinned, Samples);
		}
		// (per entry of this biome with a rule)
		for (int32 Fi = 0; Fi < Biomes[Bi].Foliage.Num(); ++Fi)
		{
			const FRDWLayers28::FEntry& E = TC->By[Bi][Fi];
			if (!E.bAny) continue;
			const FRDWildLayer28& L = E.L;
			struct FAcc { int32 N = 0, InH = 0, InS = 0, Far = 0; TArray<float> Sc, Ti; TSet<FIntPoint> At; };
			FAcc Acc[3];
			for (int32 R = 0; R < 3; ++R)
				for (const FRDWChunkData& D : Runs[R])
					for (const FRDWChunkData::FInst& In : D.Inst)
					{
						if (In.Biome != Bi || In.Foliage != Fi) continue;
						FAcc& A = Acc[R];
						for (int32 I = 0; I < In.X.Num(); ++I)
						{
							const FVector L0 = In.X[I].GetLocation();
							const double Wx = D.Coord.X * ChunkM + L0.X / 100.0, Wy = D.Coord.Y * ChunkM + L0.Y / 100.0;
							++A.N; if (In.bFar28) ++A.Far;
							A.At.Add(FIntPoint(FMath::RoundToInt(Wx * 100.0), FMath::RoundToInt(Wy * 100.0)));
							A.Sc.Add(In.X[I].GetScale3D().Z);
							if (In.Tint28.IsValidIndex(I)) A.Ti.Add(In.Tint28[I]);
							const float H = W.Height(Wx, Wy);
							const float Gx = (W.Height(Wx + 2.0, Wy) - W.Height(Wx - 2.0, Wy)) / 4.f, Gy = (W.Height(Wx, Wy + 2.0) - W.Height(Wx, Wy - 2.0)) / 4.f;
							const float Sl = FMath::RadiansToDegrees(FMath::Atan(FMath::Sqrt(Gx * Gx + Gy * Gy)));
							if (H >= L.HeightMinM - L.HeightSoftM && H <= L.HeightMaxM + L.HeightSoftM) ++A.InH;
							if (Sl >= L.SlopeMinDeg - L.SlopeSoftDeg && Sl <= L.SlopeMaxDeg + L.SlopeSoftDeg) ++A.InS;
						}
					}
			int32 NotInB = 0; for (const FIntPoint& Q : Acc[2].At) if (!Acc[1].At.Contains(Q)) ++NotInB;
			auto Pct = [](TArray<float> V, float Q) { if (V.Num() == 0) return 0.f; V.Sort(); return V[FMath::Clamp(FMath::FloorToInt(Q * (V.Num() - 1)), 0, V.Num() - 1)]; };
			const FString Mn = Biomes[Bi].Foliage[Fi].Mesh ? Biomes[Bi].Foliage[Fi].Mesh->GetName() : TEXT("-");
			Out += FString::Printf(TEXT("entry|%s|%s|%s|A %d|B %d|C %d|C not in B %d|C far %d|height in band B %.3f C %.3f|slope in band B %.3f C %.3f|scale p10 B %.3f C %.3f p90 B %.3f C %.3f|tint p10 %.3f p90 %.3f\n"),
				*Bn, *Mn, *RDL28What(L), Acc[0].N, Acc[1].N, Acc[2].N, NotInB, Acc[2].Far,
				Acc[1].N ? (float)Acc[1].InH / Acc[1].N : 0.f, Acc[2].N ? (float)Acc[2].InH / Acc[2].N : 0.f,
				Acc[1].N ? (float)Acc[1].InS / Acc[1].N : 0.f, Acc[2].N ? (float)Acc[2].InS / Acc[2].N : 0.f,
				Pct(Acc[1].Sc, 0.1f), Pct(Acc[2].Sc, 0.1f), Pct(Acc[1].Sc, 0.9f), Pct(Acc[2].Sc, 0.9f), Pct(Acc[2].Ti, 0.1f), Pct(Acc[2].Ti, 0.9f));
			if (E.bNeigh) Out += RDL28NeighStats(W, Biomes, Runs[1], Runs[2], Bi, Fi, ChunkM, Bn, Mn, Trails28 != 0) + TEXT("\n");
		}
	}
	return true;
}

// ================================================================================================ PR 3: the scatter's neighbourhood rules.
// PR 2's rules (above) read the plant's own point; these look round it: the ground's hollows and rises (the curvature of the
// world's BareHeight, the loaded town's sunk ground left out), the water near (the world's water on a 4 m lattice), the trees near, the
// roads and tracks (and PR 5's trails, RDWildTrailDist28), a least distance between an entry's plants (priority thinning: of two within
// it, the one of the higher hash stays) and the edges of fields and of a biome's patch. An entry with one of them is decided here, on the
// chunk's worker, from the job alone (the world, the job's table, its town hole): every candidate (the chunk's and a margin's round it,
// as far as a rule looks) is decided by the world's functions exactly as the chunk owning it decides it (its sample at its nearest 2 m
// vertex, its slope from the vertices round it, the clump, the grove, the clearings, PR 2's rules, the keep draw), so the trees a chunk
// sees past its edge are its neighbour's, and two plants either side of an edge are thinned the same by both chunks: no seam, in any
// order the chunks are made. Where it cannot be exact it errs one way, never toward two plants closer than the least distance: a
// neighbour's biome is taken as present wherever its weight is (the chunk tests every 7th vertex), and a tree with NearWater reads the
// world's water within 10 m (the chunk's own mask is dilated inside the chunk). Nothing here reads a UObject or a console variable.
namespace
{
	float RDL28bSmooth(float A, float B, float X)
	{
		if (B <= A) return X >= B ? 1.f : 0.f;
		const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	/** RDWildChunk.cpp's own smoothstep (the clump's), the same float arithmetic */
	FORCEINLINE float RDL28bChunkSmooth(float A, float B, float X) { const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return T * T * (3.f - 2.f * T); }

	/** a band's share: 1 inside [Lo, Hi], eased to 0 over Soft past each edge */
	float RDL28bBand(float V, float Lo, float Hi, float Soft)
	{
		return Soft > 0.f ? RDL28bSmooth(Lo - Soft, Lo, V) * (1.f - RDL28bSmooth(Hi, Hi + Soft, V)) : (V >= Lo && V <= Hi ? 1.f : 0.f);
	}

	double RDL28bSegDist(const FVector2D& P, const FVector2D& A, const FVector2D& B)
	{
		const FVector2D Ab = B - A;
		const double L2 = Ab.SizeSquared();
		const double T = L2 > 1e-9 ? FMath::Clamp(FVector2D::DotProduct(P - A, Ab) / L2, 0.0, 1.0) : 0.0;
		return FVector2D::Distance(P, A + Ab * T);
	}

	/** a road's bed from its line: a major road's shoulder ends 4.3 to 4.9 m out, a track's 1.7 to 2.6 m (RDWildWorld.cpp's Feature) */
	constexpr double RDL28bMajorHalfM = 4.9, RDL28bTrackHalfM = 2.2;
}

float RDWildCurve28(const FRDWildWorld& W, double X, double Y, float RadiusM)
{
	const double R = FMath::Max(1.0, (double)RadiusM);
	const float C = W.BareHeight(X, Y);
	return 0.25f * (W.BareHeight(X + R, Y) + W.BareHeight(X - R, Y) + W.BareHeight(X, Y + R) + W.BareHeight(X, Y - R)) - C;
}

// (RDWildTrailDist28: PR 5's trails, RDList28c.cpp)

float RDWildPathDist28(const FRDWildWorld& W, double X, double Y, float MaxM, bool bTrails)
{
	const double R = FMath::Max(0.0, (double)MaxM) + RDL28bMajorHalfM;
	const FVector2D P(X, Y);
	double Best = MaxM;
	const int32 I0 = FMath::FloorToInt((X - R) / W.HashM), I1 = FMath::FloorToInt((X + R) / W.HashM);
	const int32 J0 = FMath::FloorToInt((Y - R) / W.HashM), J1 = FMath::FloorToInt((Y + R) / W.HashM);
	for (int32 I = I0; I <= I1; ++I)
		for (int32 J = J0; J <= J1; ++J)
			for (auto It = W.SegHash.CreateConstKeyIterator(FIntPoint(I, J)); It; ++It)
			{
				const uint32 V = It.Value();
				if ((V >> 31) == 0) continue;
				const int32 Ri = (V >> 16) & 0x7FFF, Sg = V & 0xFFFF;
				if (!W.Roads.IsValidIndex(Ri) || !W.Roads[Ri].P.IsValidIndex(Sg + 1)) continue;
				const double Hw = W.Roads[Ri].bTrack ? RDL28bTrackHalfM : RDL28bMajorHalfM;
				Best = FMath::Min(Best, FMath::Max(0.0, RDL28bSegDist(P, W.Roads[Ri].P[Sg], W.Roads[Ri].P[Sg + 1]) - Hw));
			}
	return bTrails ? FMath::Min((float)Best, RDWildTrailDist28(W, X, Y, MaxM)) : (float)Best;
}

// ---- the job's state
struct FRDWScatter28::FImpl
{
	const FRDWildWorld& W;
	FRDWChunkData& D;
	const TArray<FRDWSample>& S;
	const TArray<FVector4>& Clears;
	TArray<int32> Present;
	double Cm = 250.0, St = 2.0, X0 = 0.0, Y0 = 0.0;
	int32 Nv = 0, Nb = 0, Steps = 0;
	const FRDWLayers28* T = nullptr;
	/** the box every query falls in (world metres) */
	FBox2D Box = FBox2D(ForceInit);
	double MLeast = 0.0, MTree = 0.0;
	/** world samples beyond the chunk's own (2 m vertex index) */
	TMap<FIntPoint, FRDWSample> Cache;
	/** the water's 4 m lattice over the box: 0 not asked, 1 dry, 2 wet */
	TArray<uint8> Wet; int32 WetX0 = 0, WetY0 = 0, WetN = 0;
	/** the curvature's lattices, by radius (cm): BareHeight at its nodes (radius / 2 apart), the curvature at its nodes */
	struct FCurveLat { double Step = 3.0; TMap<FIntPoint, float> H, C; };
	TMap<int32, FCurveLat> Curves;
	/** the roads' segments over the box, and their half widths; PR 5's trails' (with rd.Trails28 as the job was asked) and the forest paths'
	 *  clearings (x, y, radius) */
	bool bSegs = false; TArray<FVector4> Segs; TArray<double> SegHalf;
	TArray<FVector> TrailClear;
	/** the trees round the chunk, as their own chunks lay them, in 8 m cells */
	bool bTrees = false; TArray<FVector2D> Trees; TMap<FIntPoint, TArray<int32>> TreeCells;
	/** (PR 12) PR 5's trails alone over the box grown by the widest near-trails rule (none with rd.Trails28 0 as the job was asked) */
	bool bTrSegs = false; TArray<FVector4> TrSegs; TArray<double> TrHalf; TArray<FVector> TrClear;

	struct FFlags { bool bTree = false, bRock = false, bIce = false, bGrassy = false, bWoody = false; };
	struct FCand { double X = 0.0, Y = 0.0; float Pri = 0.f; int32 Wx = 0, Wy = 0; int32 Cell = -1; bool bOwn = false; bool bMine = true; float Lm = 0.f; FRDWLayer28Eval E; };

	FImpl(const FRDWildWorld& InW, FRDWChunkData& InD, const TArray<FRDWSample>& InS, const TArray<FVector4>& InClears)
		: W(InW), D(InD), S(InS), Clears(InClears) {}

	// (a world vertex's sample: the chunk's own (its border of one too), or the world's, kept)
	const FRDWSample& Vtx(int32 Ix, int32 Iy)
	{
		const int32 I = Ix - D.Coord.X * Steps, J = Iy - D.Coord.Y * Steps;
		if (I >= -1 && I <= Nv && J >= -1 && J <= Nv) return S[(I + 1) * Nb + (J + 1)];
		if (const FRDWSample* Q = Cache.Find(FIntPoint(Ix, Iy))) return *Q;
		FRDWSample& Q = Cache.Add(FIntPoint(Ix, Iy));
		W.Sample(Ix * St, Iy * St, Q, true);
		RDPool34Lay(D.PoolsNear34.Get(), Ix * St, Iy * St, Q);          // (the list of 2026-12-28, PR 15: the steppes' pools, as the chunk's own samples)
		return Q;
	}

	float Zv(int32 Ix, int32 Iy) { return W.ToZ(Vtx(Ix, Iy).H); }

	/** the slope the chunk reads at a vertex (its normal from the vertices either side, RDWildGroundVertex's degrees) */
	float SlopeAt(int32 Ix, int32 Iy)
	{
		const float Dx = (Zv(Ix + 1, Iy) - Zv(Ix - 1, Iy)) / (float)(2.0 * St * 100.0), Dy = (Zv(Ix, Iy + 1) - Zv(Ix, Iy - 1)) / (float)(2.0 * St * 100.0);
		const FVector Nr = FVector(-Dx, -Dy, 1.f).GetSafeNormal();
		return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp((float)Nr.Z, 0.f, 1.f)));
	}

	bool InClear(double Wx, double Wy) const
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

	// ---- the water: the distance to the nearest wet node of the 4 m lattice (MaxM when none within)
	bool WetAt(int32 Lx, int32 Ly)
	{
		const int32 I = Lx - WetX0, J = Ly - WetY0;
		if (I < 0 || J < 0 || I >= WetN || J >= WetN)
			return Vtx(Lx * 2, Ly * 2).WaterKind != 0;          // (outside the box: asked again each time, rare)
		uint8& V = Wet[I * WetN + J];
		if (V == 0) V = Vtx(Lx * 2, Ly * 2).WaterKind != 0 ? 2 : 1;
		return V == 2;
	}

	float WaterDist(double X, double Y, float MaxM)
	{
		const int32 Cx = FMath::RoundToInt(X / 4.0), Cy = FMath::RoundToInt(Y / 4.0);
		double Best = MaxM;
		const int32 Rn = FMath::CeilToInt(MaxM / 4.0) + 1;
		for (int32 C = 0; C <= Rn; ++C)
		{
			// (every node of ring C is at least 4 C less the half diagonal from the point)
			if (C * 4.0 - 2.9 > Best) break;
			for (int32 Dx = -C; Dx <= C; ++Dx)
				for (int32 Dy = -C; Dy <= C; ++Dy)
				{
					if (FMath::Max(FMath::Abs(Dx), FMath::Abs(Dy)) != C) continue;
					if (!WetAt(Cx + Dx, Cy + Dy)) continue;
					Best = FMath::Min(Best, FMath::Sqrt(FMath::Square((Cx + Dx) * 4.0 - X) + FMath::Square((Cy + Dy) * 4.0 - Y)));
				}
		}
		return (float)Best;
	}

	// ---- the curvature: BareHeight on a lattice radius / 2 apart, the curvature at its nodes, bilinear between them
	float CurveAt(double X, double Y, float RadiusM)
	{
		const int32 Key = FMath::Max(100, FMath::RoundToInt(RadiusM * 100.f));
		FCurveLat& L = Curves.FindOrAdd(Key);
		L.Step = Key / 200.0;
		auto Hn = [&](int32 I, int32 J) -> float
		{
			if (const float* Hp = L.H.Find(FIntPoint(I, J))) return *Hp;
			const float Hv = W.BareHeight(I * L.Step, J * L.Step);
			L.H.Add(FIntPoint(I, J), Hv);
			return Hv;
		};
		auto Cn = [&](int32 I, int32 J) -> float
		{
			if (const float* Cp = L.C.Find(FIntPoint(I, J))) return *Cp;
			const float Cv = 0.25f * (Hn(I + 2, J) + Hn(I - 2, J) + Hn(I, J + 2) + Hn(I, J - 2)) - Hn(I, J);
			L.C.Add(FIntPoint(I, J), Cv);
			return Cv;
		};
		const double Fx = X / L.Step, Fy = Y / L.Step;
		const int32 I = FMath::FloorToInt(Fx), J = FMath::FloorToInt(Fy);
		const float Ax = (float)(Fx - I), Ay = (float)(Fy - J);
		return FMath::Lerp(FMath::Lerp(Cn(I, J), Cn(I + 1, J), Ax), FMath::Lerp(Cn(I, J + 1), Cn(I + 1, J + 1), Ax), Ay);
	}

	// ---- the roads and tracks: the distance from their beds (and PR 5's trails; bWoody: the forest paths' clearings too)
	float PathDist(double X, double Y, float MaxM, bool bWoody = false)
	{
		if (!bSegs)
		{
			bSegs = true;
			const double Pm = (T ? T->MaxPathM : 0.0) + RDL28bMajorHalfM + 2.0;
			const FBox2D Sb(Box.Min - FVector2D(Pm), Box.Max + FVector2D(Pm));
			TSet<uint32> Seen;
			const int32 I0 = FMath::FloorToInt(Sb.Min.X / W.HashM), I1 = FMath::FloorToInt(Sb.Max.X / W.HashM);
			const int32 J0 = FMath::FloorToInt(Sb.Min.Y / W.HashM), J1 = FMath::FloorToInt(Sb.Max.Y / W.HashM);
			for (int32 I = I0; I <= I1; ++I)
				for (int32 J = J0; J <= J1; ++J)
					for (auto It = W.SegHash.CreateConstKeyIterator(FIntPoint(I, J)); It; ++It)
					{
						const uint32 V = It.Value();
						if ((V >> 31) == 0) continue;
						bool bDup = false; Seen.Add(V, &bDup); if (bDup) continue;
						const int32 Ri = (V >> 16) & 0x7FFF, Sg = V & 0xFFFF;
						if (!W.Roads.IsValidIndex(Ri) || !W.Roads[Ri].P.IsValidIndex(Sg + 1)) continue;
						const FVector2D& A = W.Roads[Ri].P[Sg]; const FVector2D& B = W.Roads[Ri].P[Sg + 1];
						if (FMath::Max(A.X, B.X) < Sb.Min.X || FMath::Min(A.X, B.X) > Sb.Max.X || FMath::Max(A.Y, B.Y) < Sb.Min.Y || FMath::Min(A.Y, B.Y) > Sb.Max.Y) continue;
						Segs.Add(FVector4(A.X, A.Y, B.X, B.Y));
						SegHalf.Add(W.Roads[Ri].bTrack ? RDL28bTrackHalfM : RDL28bMajorHalfM);
					}
			// (PR 5: the trails' segments over the same box, each its own half width; none with rd.Trails28 0 as the job was asked)
			if (D.Trails28 != 0) RDWildTrailSegs28(W, Sb, Segs, SegHalf, TrailClear);
		}
		const FVector2D Pt(X, Y);
		double Best = MaxM;
		for (int32 K = 0; K < Segs.Num(); ++K)
		{
			const FVector4& Sg = Segs[K];
			const double Rr = Best + SegHalf[K];
			if (X < FMath::Min(Sg.X, Sg.Z) - Rr || X > FMath::Max(Sg.X, Sg.Z) + Rr || Y < FMath::Min(Sg.Y, Sg.W) - Rr || Y > FMath::Max(Sg.Y, Sg.W) + Rr) continue;
			Best = FMath::Min(Best, FMath::Max(0.0, RDL28bSegDist(Pt, FVector2D(Sg.X, Sg.Y), FVector2D(Sg.Z, Sg.W)) - SegHalf[K]));
		}
		if (bWoody) for (const FVector& Cl : TrailClear) Best = FMath::Min(Best, FMath::Max(0.0, FVector2D::Distance(Pt, FVector2D(Cl.X, Cl.Y)) - Cl.Z));
		return (float)Best;
	}

	// ---- (PR 12) the trails near: the distance from the nearest trail's edge (roads and tracks not counted), MaxM when none is nearer
	float NearTrailDist(double X, double Y, float MaxM)
	{
		if (!bTrSegs)
		{
			bTrSegs = true;
			const double Tm = (T ? T->MaxTrailM : 0.0) + 4.0;
			if (D.Trails28 != 0) RDWildTrailSegs28(W, FBox2D(Box.Min - FVector2D(Tm), Box.Max + FVector2D(Tm)), TrSegs, TrHalf, TrClear);
		}
		const FVector2D Pt(X, Y);
		double Best = MaxM;
		for (int32 K = 0; K < TrSegs.Num(); ++K)
		{
			const FVector4& Sg = TrSegs[K];
			const double Rr = Best + TrHalf[K];
			if (X < FMath::Min(Sg.X, Sg.Z) - Rr || X > FMath::Max(Sg.X, Sg.Z) + Rr || Y < FMath::Min(Sg.Y, Sg.W) - Rr || Y > FMath::Max(Sg.Y, Sg.W) + Rr) continue;
			Best = FMath::Min(Best, FMath::Max(0.0, RDL28bSegDist(Pt, FVector2D(Sg.X, Sg.Y), FVector2D(Sg.Z, Sg.W)) - TrHalf[K]));
		}
		return (float)Best;
	}

	// ---- (PR 11) the forests' openness: the forest paths' clearings over the box (and 4 m more, past a clearing's soft edge), with
	// rd.Trails28 as the job was asked, then RDWildForestOpen28 as the chunk's own loop asks it
	bool bFo28 = false; TArray<FVector> Fo28Clear;
	float Open28(double X, double Y)
	{
		if (!bFo28)
		{
			bFo28 = true;
			if (D.Trails28 != 0) { TArray<FVector4> Sg; TArray<double> Hw; RDWildTrailSegs28(W, Box.ExpandBy(4.0), Sg, Hw, Fo28Clear); }
		}
		return RDWildForestOpen28(W, X, Y, Fo28Clear);
	}

	// ---- the trees near
	float TreeDist(double X, double Y, float MaxM)
	{
		if (!bTrees) MakeTrees();
		double Best = MaxM;
		const int32 Ci = FMath::FloorToInt(X / 8.0), Cj = FMath::FloorToInt(Y / 8.0), Rn = FMath::CeilToInt(MaxM / 8.0);
		for (int32 I = Ci - Rn; I <= Ci + Rn; ++I)
			for (int32 J = Cj - Rn; J <= Cj + Rn; ++J)
				if (const TArray<int32>* L = TreeCells.Find(FIntPoint(I, J)))
					for (const int32 K : *L) Best = FMath::Min(Best, FVector2D::Distance(Trees[K], FVector2D(X, Y)));
		return (float)Best;
	}

	FFlags FlagsOf(const FRDWildFoliage& F) const
	{
		FFlags Fl;
		Fl.bTree = F.Kind == TEXT("tree"); Fl.bRock = F.Kind == TEXT("rock"); Fl.bIce = F.Kind == TEXT("ice");
		Fl.bGrassy = F.Kind == TEXT("grass") || F.Kind == TEXT("flower");
		Fl.bWoody = Fl.bTree || F.Kind == TEXT("bush") || F.Kind == TEXT("log");          // (PR 5: kept out of the forest paths' clearings too)
		return Fl;
	}

	const FRDWLayers28::FEntry* EntryOf(int32 Bi, int32 Fi) const
	{
		return T && T->By.IsValidIndex(Bi) && T->By[Bi].IsValidIndex(Fi) ? &T->By[Bi][Fi] : nullptr;
	}

	/** one candidate, decided as RDWildComputeChunk decides it in the chunk (Cx, Cy), then the neighbourhood's factors (bTreeRule: the
	 *  trees near counted) */
	bool Decide(int32 Bi, int32 Fi, const FRDWLayers28::FEntry* L28, const FFlags& Fl, int32 Ng, double Sp, int32 Cx, int32 Cy, int32 Gi, int32 Gj, bool bTreeRule, FCand& Out)
	{
		const FRDWildBiome& B = W.Biomes[Bi];
		const FRDWildFoliage& F = B.Foliage[Fi];
		const int32 Wx = Cx * Ng + Gi, Wy = Cy * Ng + Gj;
		const uint32 Hs = L28 ? L28->Salt : (uint32)(Bi * 131 + Fi * 7919);
		const double Lx = (Gi + FRDWildWorld::Rand01(Wx, Wy, Hs + 1u)) * Sp, Ly = (Gj + FRDWildWorld::Rand01(Wx, Wy, Hs + 2u)) * Sp;
		const double Xc0 = Cx * Cm, Yc0 = Cy * Cm;
		const int32 I = FMath::Clamp(FMath::RoundToInt(Lx / St), 0, Nv - 1), J = FMath::Clamp(FMath::RoundToInt(Ly / St), 0, Nv - 1);
		const int32 Ix = Cx * Steps + I, Iy = Cy * Steps + J;
		// (a copy: the samples kept beyond the chunk grow as the slope, the water and the trees are asked, and a reference into them would move)
		const FRDWSample Q = Vtx(Ix, Iy);
		float Wb = Q.Biome == Bi ? Q.W1 : (Q.Biome2 == Bi ? 1.f - Q.W1 : 0.f);
		if (Wb <= 0.f) return false;
		const float Wbiome = Wb;
		if (Fl.bTree && B.Canopy > 0.05f) Wb *= FMath::Clamp(Q.Canopy / B.Canopy, 0.f, 1.2f);
		if (F.Clump > 0.f) Wb *= RDL28bChunkSmooth(-0.1f, 0.35f, FRDWildWorld::Fbm(Xc0 + Lx, Yc0 + Ly, 1.0 / 60.0, 2, Hs + 3u)) * F.Clump + (1.f - F.Clump);
		if (F.Grove > 0.f) Wb *= FMath::Lerp(1.f, W.Grove(Xc0 + Lx, Yc0 + Ly), FMath::Clamp(F.Grove, 0.f, 1.f));
		if (Q.Road > 0.15f || Q.Terrace > 0.f || (Q.Snow > 0.85f && !Fl.bTree && !Fl.bRock && !Fl.bIce)) return false;
		if (Clears.Num() > 0 && InClear(Xc0 + Lx, Yc0 + Ly)) return false;
		if (Q.Field > 0.3f && !Fl.bRock) return false;
		if (Q.FarmKind == 4 && !Fl.bGrassy) return false;
		// (the list of 2026-12-28, PR 15: the wading reeds; the steppes' woods, open sides and shores, as the chunk's own loop takes them)
		if (F.bWade34) { if (!RDSteppes34Wades(Q, Q.WaterKind == 0 && WaterDist(Xc0 + Lx, Yc0 + Ly, 10.f) < 10.f)) return false; }
		else if (F.NearWater < 0.f) { if (!Q.WaterKind || Q.WaterKind == 1) return false; }
		else if (Q.WaterKind) return false;
		else if (F.NearWater > 0.f && WaterDist(Xc0 + Lx, Yc0 + Ly, 10.f) > 10.f) return false;
		// (PR 15 of 2026-12-28: a steppe's plant of the land only where its whole quad is dry, as the chunk's own loop)
		if ((F.Steppes34 != 0 || D.PoolsNear34.IsValid()) && !F.bWade34 && F.NearWater >= 0.f)
		{
			const int32 Iq = Cx * Steps + FMath::Clamp(FMath::FloorToInt(Lx / St), 0, Nv - 2), Jq = Cy * Steps + FMath::Clamp(FMath::FloorToInt(Ly / St), 0, Nv - 2);
			if (Vtx(Iq, Jq).WaterKind || Vtx(Iq + 1, Jq).WaterKind || Vtx(Iq, Jq + 1).WaterKind || Vtx(Iq + 1, Jq + 1).WaterKind) return false;
		}
		const float Sl = SlopeAt(Ix, Iy);
		if (Sl > F.SlopeMax) return false;
		if (D.bTownHole && FMath::Abs(Xc0 + Lx - D.TownAt.X) < D.TownHalfM + 6.0 && FMath::Abs(Yc0 + Ly - D.TownAt.Y) < D.TownHalfM + 6.0) return false;
		const FRDWildLayer28* R28 = L28 && L28->bAny ? &L28->L : nullptr;
		FRDWLayer28Eval E;
		if (R28)
		{
			const int32 Ia = FMath::Clamp(FMath::FloorToInt(Lx / St), 0, Nv - 2), Ja = FMath::Clamp(FMath::FloorToInt(Ly / St), 0, Nv - 2);
			const int32 Iw = Cx * Steps + Ia, Jw = Cy * Steps + Ja;
			const float Ax = (float)(Lx / St - Ia), Ay = (float)(Ly / St - Ja);
			const float Za = FMath::Lerp(FMath::Lerp(Zv(Iw, Jw), Zv(Iw + 1, Jw), Ax), FMath::Lerp(Zv(Iw, Jw + 1), Zv(Iw + 1, Jw + 1), Ax), Ay);
			E = RDWildLayer28Eval(*R28, L28->Field, Xc0 + Lx, Yc0 + Ly, W.FromZ(Za), Sl);
			Wb *= E.Keep;
			if (Wb <= 0.f) return false;
		}
		// (PR 11, RDList28i.cpp: the forests' clearings, as the chunk's own loop takes them)
		if (L28 && L28->bOpen)
		{
			Wb *= RDWildForest28Keep(*L28, Open28(Xc0 + Lx, Yc0 + Ly));
			if (Wb <= 0.f) return false;
		}
		if (F.Steppes34 != 0 || D.PoolsNear34.IsValid())
		{
			Wb *= RDSteppes34Share(F, W, Xc0 + Lx, Yc0 + Ly, D.PoolsNear34.Get());
			if (Wb <= 0.f) return false;
		}
		const float Dr = FRDWildWorld::Rand01(Wx, Wy, Hs + 4u);
		if (Dr > Wb) return false;
		// (the neighbourhood: each factor 0 to 1, so the draw above already refused what they would; the costly ones asked last)
		if (R28 && L28->bNeigh)
		{
			const FRDWildLayer28& L = *R28;
			const double X = Xc0 + Lx, Y = Yc0 + Ly;
			float Fn = 1.f;
			if (L.bUseEdge)
			{
				const float V = L.bEdgeBiome ? Wbiome : Q.Field;
				Fn *= FMath::Lerp(FMath::Clamp(L.EdgeFar, 0.f, 1.f), FMath::Clamp(L.EdgeNear, 0.f, 1.f), RDL28bBand(V, L.EdgeLo, L.EdgeHi, FMath::Max(0.f, L.EdgeSoft)));
			}
			if (L.bUsePaths && Fn * Wb >= Dr)
			{
				const float Pd = FMath::Max(0.f, L.PathDistM), Ps = FMath::Max(0.f, L.PathSoftM);
				Fn *= RDL28bSmooth(Pd, Pd + Ps, PathDist(X, Y, FMath::Min(30.f, Pd + Ps + 1.f), Fl.bWoody));
			}
			if (L.bUseWater && Fn * Wb >= Dr)
			{
				const float Wd = FMath::Max(0.f, L.WaterDistM), Ws = FMath::Max(0.f, L.WaterSoftM);
				const float Near = 1.f - RDL28bSmooth(Wd, Wd + Ws, WaterDist(X, Y, FMath::Min(30.f, Wd + Ws)));
				Fn *= FMath::Lerp(FMath::Clamp(L.WaterFar, 0.f, 1.f), FMath::Clamp(L.WaterNear, 0.f, 1.f), Near);
			}
			// (PR 12: near trails too; with the tree rule, the nearer of a tree and a trail, the tree rule's factor)
			const bool bTr = L.bUseTrees && bTreeRule && !Fl.bTree, bTl = L.bUseNearTrails;
			if ((bTr || bTl) && Fn * Wb >= Dr)
			{
				float Near = 0.f;
				if (bTr)
				{
					const float Td = FMath::Max(0.f, L.TreeDistM), Ts = FMath::Max(0.f, L.TreeSoftM);
					Near = 1.f - RDL28bSmooth(Td, Td + Ts, TreeDist(X, Y, FMath::Min(30.f, Td + Ts)));
				}
				if (bTl && Near < 1.f)
				{
					const float Nd = FMath::Max(0.f, L.NearTrailDistM), Ns = FMath::Max(0.f, L.NearTrailSoftM);
					Near = FMath::Max(Near, 1.f - RDL28bSmooth(Nd, Nd + Ns, NearTrailDist(X, Y, FMath::Min(30.f, Nd + Ns))));
				}
				Fn *= bTr ? FMath::Lerp(FMath::Clamp(L.TreeFar, 0.f, 1.f), FMath::Clamp(L.TreeNear, 0.f, 1.f), Near)
					: FMath::Lerp(FMath::Clamp(L.NearTrailFar, 0.f, 1.f), FMath::Clamp(L.NearTrailNear, 0.f, 1.f), Near);
			}
			if (L.bUseCurve && Fn * Wb >= Dr)
			{
				const float Cv = CurveAt(X, Y, FMath::Clamp(L.CurveRadiusM, 1.f, 30.f));
				const float Cn = FMath::Clamp(Cv / FMath::Max(0.01f, L.CurveDepthM), -1.f, 1.f);          // (1 a full hollow, -1 a full rise)
				const float Sd = FMath::Clamp(Cn * (L.CurveSign < 0.f ? -1.f : 1.f), -1.f, 1.f);
				Fn *= 1.f - FMath::Clamp(L.CurveAmount, 0.f, 1.f) * (1.f - (Sd + 1.f) * 0.5f);
				E.Scale *= FMath::Lerp(1.f, L.CurveRiseScale, FMath::Clamp(-Cn, 0.f, 1.f));
				E.Rise = FMath::Clamp(-Cn, 0.f, 1.f);          // (PR 10: the lean on a rise, RDWildLean28)
			}
			Wb *= Fn;
			if (Wb <= 0.f || Dr > Wb) return false;
		}
		if (RDWildJungle28Thinned(F, D.Jungle28Density, Wx, Wy, Hs)) return false;          // (PR 13: as the chunk's own loop thins it)
		if (RDWildLava29Thinned(F, D.Lava29, Wx, Wy, Hs)) return false;          // (the list of 2026-12-17's PR 13b: as the chunk's own loop thins it)
		if (RDWildSteppes34Thinned(F, D.Steppes34Density, Wx, Wy, Hs)) return false;          // (the list of 2026-12-28, PR 15)
		if (D.Lava31.IsValid() && RDWildLava31Off(W, D.Lava31.Get(), F, Xc0 + Lx, Yc0 + Ly, Wx, Wy, Hs)) return false;          // (the list of 2026-12-24, PR 4)
		Out.X = Xc0 + Lx; Out.Y = Yc0 + Ly; Out.Wx = Wx; Out.Wy = Wy; Out.E = E;
		Out.Pri = FRDWildWorld::Rand01(Wx, Wy, Hs + 0x28B1u);
		Out.Lm = L28 && L28->bNeigh ? FMath::Clamp(L28->L.LeastM, 0.f, 16.f) : 0.f;
		Out.bOwn = Cx == D.Coord.X && Cy == D.Coord.Y;
		Out.Cell = Gi * Ng + Gj;
		return true;
	}

	/** an entry's candidates whose place is in the box, from every chunk the box reaches (each chunk's own grid of cells) */
	void Gather(int32 Bi, int32 Fi, const FBox2D& Bx, bool bTreeRule, TArray<FCand>& Out)
	{
		const FRDWildFoliage& F = W.Biomes[Bi].Foliage[Fi];
		const FRDWLayers28::FEntry* L28 = EntryOf(Bi, Fi);
		if (F.bGateOnly28 && (!L28 || L28->bOff)) return;          // (PR 10: an entry appended for a switch that is off)
		if (F.bSavannahOnly28 && D.Savannah28 == 0) return;          // (PR 12: not laid without rd.Savannah28, as the chunk's own loop)
		if (!RDWildJungle28Lays(F, D.Jungle28)) return;          // (PR 13: an entry the job does not lay is no neighbour either)
		if (!RDWildLava29Lays(F, D.Lava29)) return;          // (the list of 2026-12-17's PR 13b: as the chunk's own loop)
		if (!RDWildSteppes34Lays(F, D.Steppes34)) return;          // (the list of 2026-12-28, PR 15: as the chunk's own loop)
		const float Dn = L28 ? L28->Density : F.Density;          // (PR 11: the forests' table's density)
		if (Dn <= 0.f || F.Crop >= 0) return;
		double Sp; int32 Ng; RDWildCells28(Cm, Dn, true, Sp, Ng);        // (made only with rd.WildLayers28 on: whole cells)
		const FFlags Fl = FlagsOf(F);
		// (a box ending on a chunk's edge takes none of the next chunk's cells)
		const int32 Cx0 = FMath::FloorToInt(Bx.Min.X / Cm), Cx1 = FMath::FloorToInt((Bx.Max.X - 1e-6) / Cm);
		const int32 Cy0 = FMath::FloorToInt(Bx.Min.Y / Cm), Cy1 = FMath::FloorToInt((Bx.Max.Y - 1e-6) / Cm);
		for (int32 Cx = Cx0; Cx <= Cx1; ++Cx)
			for (int32 Cy = Cy0; Cy <= Cy1; ++Cy)
			{
				const double Xc0 = Cx * Cm, Yc0 = Cy * Cm;
				const int32 G0 = FMath::Clamp(FMath::FloorToInt((Bx.Min.X - Xc0) / Sp), 0, Ng - 1), G1 = FMath::Clamp(FMath::FloorToInt((Bx.Max.X - Xc0) / Sp), 0, Ng - 1);
				const int32 H0 = FMath::Clamp(FMath::FloorToInt((Bx.Min.Y - Yc0) / Sp), 0, Ng - 1), H1 = FMath::Clamp(FMath::FloorToInt((Bx.Max.Y - Yc0) / Sp), 0, Ng - 1);
				const bool bOwnChunk = Cx == D.Coord.X && Cy == D.Coord.Y;
				for (int32 Gi = G0; Gi <= G1; ++Gi)
					for (int32 Gj = H0; Gj <= H1; ++Gj)
					{
						FCand C;
						if (!Decide(Bi, Fi, L28, Fl, Ng, Sp, Cx, Cy, Gi, Gj, bTreeRule, C)) continue;
						if (!bOwnChunk && !Bx.IsInside(FVector2D(C.X, C.Y))) continue;
						Out.Add(C);
					}
			}
	}

	/** the least distance: a candidate stays unless another within the larger of their two entries' distances (LeastM the largest, the
	 *  cells' size) has the higher priority (ties by its cell); Keep for each. The larger of the two, so a pair is judged alike from
	 *  either entry's chunk (PR #264's review: at each entry's own, two entries of 6 and 4 m kept a pair 5 m apart) */
	int32 Thin(const TArray<FCand>& Cs, float LeastM, TFunctionRef<bool(const FCand&)> Ask, TArray<bool>& Keep)
	{
		Keep.Init(true, Cs.Num());
		if (LeastM <= 0.f) return 0;
		TMap<FIntPoint, TArray<int32>> Cells;
		auto CellOf = [&](double X, double Y) { return FIntPoint(FMath::FloorToInt(X / LeastM), FMath::FloorToInt(Y / LeastM)); };
		for (int32 K = 0; K < Cs.Num(); ++K) Cells.FindOrAdd(CellOf(Cs[K].X, Cs[K].Y)).Add(K);
		const double L2 = (double)LeastM * LeastM;
		int32 Out = 0;
		for (int32 K = 0; K < Cs.Num(); ++K)
		{
			if (!Ask(Cs[K])) continue;
			const FCand& A = Cs[K];
			const FIntPoint Ca = CellOf(A.X, A.Y);
			bool bBeaten = false;
			for (int32 Di = -1; Di <= 1 && !bBeaten; ++Di)
				for (int32 Dj = -1; Dj <= 1 && !bBeaten; ++Dj)
					if (const TArray<int32>* L = Cells.Find(Ca + FIntPoint(Di, Dj)))
						for (const int32 O : *L)
						{
							if (O == K) continue;
							const FCand& Bc = Cs[O];
							const double Lp = FMath::Max(A.Lm, Bc.Lm) > 0.f ? (double)FMath::Max(A.Lm, Bc.Lm) : (double)LeastM;
							if (FMath::Square(Bc.X - A.X) + FMath::Square(Bc.Y - A.Y) >= FMath::Min(L2, Lp * Lp)) continue;
							if (Bc.Pri > A.Pri || (Bc.Pri == A.Pri && (Bc.Wx > A.Wx || (Bc.Wx == A.Wx && Bc.Wy > A.Wy)))) { bBeaten = true; break; }
						}
			if (bBeaten) { Keep[K] = false; ++Out; }
		}
		return Out;
	}

	/** an entry's candidates over the box grown by the mesh's largest least distance, then (with a least distance) the same mesh's other
	 *  entries' in every biome with one, marked not bMine; the largest least distance of them (0 none). Extra grows the box besides. */
	float GatherGroup(int32 Bi, int32 Fi, const FBox2D& Area, double Extra, bool bTreeRule, TArray<FCand>& Cs)
	{
		const FRDWLayers28::FEntry* L28 = EntryOf(Bi, Fi);
		const float Own = L28 && L28->bNeigh ? FMath::Clamp(L28->L.LeastM, 0.f, 16.f) : 0.f;
		float Lg = Own;
		TArray<FIntPoint> Others;
		if (Own > 0.f && T)
			for (int32 Bj = 0; Bj < T->By.Num(); ++Bj)
				for (int32 Fj = 0; Fj < T->By[Bj].Num(); ++Fj)
				{
					if (Bj == Bi && Fj == Fi) continue;
					const FRDWLayers28::FEntry* O = EntryOf(Bj, Fj);
					// (PR 12: by the entries' group (the mesh's Field unless a rule names a LeastGroup): the two acacias thinned together)
					if (!O || !O->bNeigh || O->L.LeastM <= 0.f || O->Group != L28->Group || !W.Biomes.IsValidIndex(Bj) || !W.Biomes[Bj].Foliage.IsValidIndex(Fj)) continue;
					Others.Add(FIntPoint(Bj, Fj)); Lg = FMath::Max(Lg, FMath::Clamp(O->L.LeastM, 0.f, 16.f));
				}
		const FBox2D Bx(Area.Min - FVector2D(Lg + Extra), Area.Max + FVector2D(Lg + Extra));
		Gather(Bi, Fi, Bx, bTreeRule, Cs);
		for (const FIntPoint& O : Others)
		{
			const int32 N0 = Cs.Num();
			Gather(O.X, O.Y, Bx, bTreeRule, Cs);
			for (int32 K = N0; K < Cs.Num(); ++K) Cs[K].bMine = false;
		}
		return Lg;
	}

	/** the trees as their chunks lay them, over the box less the least distances' margin (every tree of every biome there) */
	void MakeTrees()
	{
		bTrees = true;
		const double Mt = MLeast + MTree;
		const FBox2D Tb(FVector2D(X0 - Mt, Y0 - Mt), FVector2D(X0 + Cm + Mt, Y0 + Cm + Mt));
		// (every biome's trees: a biome with no weight at a candidate is refused there by Decide. The chunk's own biomes and the margin's
		//  read every 16 m from the chunk's corner were another set for each chunk, and a tree one chunk counted the next missed (PR #264))
		for (int32 Bi = 0; Bi < W.Biomes.Num(); ++Bi)
		{
			for (int32 Fi = 0; Fi < W.Biomes[Bi].Foliage.Num(); ++Fi)
			{
				const FRDWildFoliage& F = W.Biomes[Bi].Foliage[Fi];
				const FRDWLayers28::FEntry* Et = EntryOf(Bi, Fi);
				if (F.Kind != TEXT("tree") || (Et ? Et->Density : F.Density) <= 0.f || F.Crop >= 0 || !RDWildJungle28Lays(F, D.Jungle28) || !RDWildLava29Lays(F, D.Lava29) || !RDWildSteppes34Lays(F, D.Steppes34)) continue;
				TArray<FCand> Cs;
				const float Lt = GatherGroup(Bi, Fi, FBox2D(Tb.Min, Tb.Max), 0.0, false, Cs);
				D.Neigh28Cands += Cs.Num();
				TArray<bool> Keep;
				Thin(Cs, Lt, [&](const FCand& C) { return C.bMine && Tb.IsInside(FVector2D(C.X, C.Y)); }, Keep);
				for (int32 K = 0; K < Cs.Num(); ++K)
				{
					if (!Cs[K].bMine || !Keep[K] || !Tb.IsInside(FVector2D(Cs[K].X, Cs[K].Y))) continue;
					const int32 N = Trees.Add(FVector2D(Cs[K].X, Cs[K].Y));
					TreeCells.FindOrAdd(FIntPoint(FMath::FloorToInt(Cs[K].X / 8.0), FMath::FloorToInt(Cs[K].Y / 8.0))).Add(N);
				}
			}
		}
	}
};

FRDWScatter28::FRDWScatter28(const FRDWildWorld& InW, FRDWChunkData& InD, const TArray<FRDWSample>& InS, const TArray<FVector4>& InClears, const TArray<int32>& InPresent)
	: P(MakeUnique<FImpl>(InW, InD, InS, InClears))
{
	FImpl& I = *P;
	I.Present = InPresent;
	I.Cm = InD.ChunkM; I.St = InD.StepM;
	I.Nv = FMath::RoundToInt(I.Cm / I.St) + 1; I.Nb = I.Nv + 2; I.Steps = I.Nv - 1;
	I.X0 = InD.Coord.X * I.Cm; I.Y0 = InD.Coord.Y * I.Cm;
	I.T = InD.Rules28.Get();
	I.MLeast = I.T ? I.T->MaxLeastM : 0.0;
	I.MTree = I.T ? I.T->MaxTreeM : 0.0;
	// (the box every query falls in: a least distance's margin, the trees' (and their own least distance's), the water's reach past them)
	const double Mb = 2.0 * I.MLeast + I.MTree + (I.T ? FMath::Max(I.T->MaxWaterM, 10.f) : 10.0) + 8.0;
	I.Box = FBox2D(FVector2D(I.X0 - Mb, I.Y0 - Mb), FVector2D(I.X0 + I.Cm + Mb, I.Y0 + I.Cm + Mb));
	I.WetX0 = FMath::FloorToInt(I.Box.Min.X / 4.0); I.WetY0 = FMath::FloorToInt(I.Box.Min.Y / 4.0);
	I.WetN = FMath::CeilToInt((I.Box.Max.X - I.Box.Min.X) / 4.0) + 2;
	I.Wet.SetNumZeroed(I.WetN * I.WetN);
}

FRDWScatter28::~FRDWScatter28()
{
	if (!P.IsValid()) return;
	int32 N = P->Cache.Num();
	for (const auto& Kv : P->Curves) N += Kv.Value.H.Num();
	P->D.Neigh28Samples += N;
}

bool FRDWScatter28::Own(int32 Bi, int32 Fi, TArray<FRDWScatter28Own>& Out)
{
	FImpl& I = *P;
	const FRDWLayers28::FEntry* L28 = I.EntryOf(Bi, Fi);
	if (!L28 || !L28->bNeigh || !I.W.Biomes.IsValidIndex(Bi) || !I.W.Biomes[Bi].Foliage.IsValidIndex(Fi)) return false;
	const double T0 = FPlatformTime::Seconds();
	double Sp; int32 Ng; RDWildCells28(I.Cm, L28->Density, true, Sp, Ng);          // (PR 11: the table's density, the chunk loop's)
	Out.Reset(); Out.SetNum(Ng * Ng);
	// (the same mesh's other entries with a least distance thin it too: where two biomes blend, both lay their flowers, and thinned each
	//  on its own they stood 2.8 m apart under a 4 m rule (b28c). The entries are the mesh's in every biome, whatever the chunk holds.)
	TArray<FImpl::FCand> Cs;
	const float Least = I.GatherGroup(Bi, Fi, FBox2D(FVector2D(I.X0, I.Y0), FVector2D(I.X0 + I.Cm, I.Y0 + I.Cm)), 0.0, true, Cs);
	int32 NMine = 0; while (NMine < Cs.Num() && Cs[NMine].bMine) ++NMine;
	TArray<bool> Keep;
	I.D.Neigh28Thinned += I.Thin(Cs, Least, [](const FImpl::FCand& C) { return C.bOwn && C.bMine; }, Keep);
	I.D.Neigh28Cands += Cs.Num();
	for (int32 K = 0; K < NMine; ++K)
	{
		if (!Cs[K].bOwn) { ++I.D.Neigh28Margin; continue; }
		if (!Keep[K] || !Out.IsValidIndex(Cs[K].Cell)) continue;
		Out[Cs[K].Cell].bKeep = true;
		Out[Cs[K].Cell].E = Cs[K].E;
	}
	I.D.Neigh28Ms += (FPlatformTime::Seconds() - T0) * 1000.0;
	return true;
}
