// The user's list of 2026-12-14 (docs/improvements28.txt; the plan docs/improvements28_plan.md), PR 2: the scatter's local rules. Each
// biome's copy of a foliage entry may carry an FRDWildLayer28 (SourceArt/wilderness/layers28.json, keyed "<biome>|<mesh>", written by
// 887 data and 977 layers): a density by noise, a band of the ground's height and of its slope with soft edges, a scale and a colour by
// noise, a cull distance of its own and, for the tall grasses, a far form (a share of the entry culled farther, up to 40 m). The rules
// are made into one immutable table on the game thread (RDWildLayers28Build) and every chunk job is given the table and the switch as it
// is asked (StampWildJob28): the worker (RDWildComputeChunk) reads nothing else, so a change of the switch or the rules mid-stream never
// mixes two in one chunk. With rd.WildLayers28 1 an entry's scatter hash is salted by its biome's name, its mesh's path and which of that
// mesh's entries in the biome it is, instead of its index (an entry appended or taken away moves no other entry's plants); with 0 every
// rule is ignored and the hash is the index's: the wilds as before the list. A rule only takes plants away (it multiplies the share
// kept), so with a rule an entry's plants are a subset of its own without one. The neighbourhood rules of PR 3 add their factors in
// RDWildLayer28Eval's caller with the world's functions. The colour goes into each instance's custom data float 0: no wild material reads
// it yet (PR 14's). RDWildLayers28Probe is RDWildProbe's -Layers28: the rules' statistics measured offline.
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

	bool RDL28Any(const FRDWildLayer28& L)
	{
		return L.bUseNoise || L.bUseHeight || L.bUseSlope || L.bUseScale || L.bUseColor || L.CullM > 0.f || (L.FarCullM > 0.f && L.FarShare > 0.f);
	}

	FString RDL28What(const FRDWildLayer28& L)
	{
		TArray<FString> W;
		if (L.bUseNoise) W.Add(TEXT("noise")); if (L.bUseHeight) W.Add(TEXT("height")); if (L.bUseSlope) W.Add(TEXT("slope"));
		if (L.bUseScale) W.Add(TEXT("scale")); if (L.bUseColor) W.Add(TEXT("color")); if (L.CullM > 0.f) W.Add(TEXT("cull"));
		if (L.FarCullM > 0.f && L.FarShare > 0.f) W.Add(TEXT("far"));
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

TSharedPtr<const FRDWLayers28, ESPMode::ThreadSafe> RDWildLayers28Build(const TArray<FRDWildBiome>& Biomes, int32 Version)
{
	TSharedPtr<FRDWLayers28, ESPMode::ThreadSafe> T = MakeShared<FRDWLayers28, ESPMode::ThreadSafe>();
	T->Version = Version;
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
			E.L = F.Layer28;
			E.bAny = RDL28Any(F.Layer28);
			if (E.bAny) ++T->Rules;
		}
	}
	return T;
}

void ARDDungeonGenerator::StampWildJob28(FRDWChunkData& D)
{
	D.Layers28 = RDWildLayers28Switch();
	if (D.Layers28 == 0) return;
	if (!WildLayers28Snap.IsValid()) RefreshWildLayers28();
	D.Rules28 = WildLayers28Snap;
}

int32 ARDDungeonGenerator::RefreshWildLayers28()
{
	WildLayers28Snap = RDWildLayers28Build(WildBiomes, ++WildLayers28Version);
	UE_LOG(LogRDList28, Log, TEXT("RDL28 the scatter's rules: table %d, %d entries with a rule, rd.WildLayers28 %d"), WildLayers28Version, WildLayers28Snap->Rules, RDWildLayers28Switch());
	return WildLayers28Snap->Rules;
}

UHierarchicalInstancedStaticMeshComponent* ARDDungeonGenerator::WildInstComp28(ARDWildChunk* C, const FRDWildFoliage& F, const FRDWChunkData& D, int32 K, bool bNearSet,
	TMap<TPair<UStaticMesh*, int32>, UHierarchicalInstancedStaticMeshComponent*>& Cache)
{
	if (!C || !F.Mesh || !D.Inst.IsValidIndex(K)) return nullptr;
	const FRDWChunkData::FInst& In = D.Inst[K];
	const bool bTint = In.Tint28.Num() > 0;
	const float End = In.Cull28 > 0.f ? In.Cull28 : F.CullDistance;
	const int32 Var = (In.bFar28 ? 1 : 0) | (bTint ? 2 : 0) | (FMath::RoundToInt(End / 10.f) << 2);
	UHierarchicalInstancedStaticMeshComponent*& H = Cache.FindOrAdd(TPair<UStaticMesh*, int32>(F.Mesh, Var));
	if (H) return H;
	H = NewObject<UHierarchicalInstancedStaticMeshComponent>(C);
	H->SetStaticMesh(F.Mesh);
	H->SetupAttachment(C->Ground);
	// (as the entry's own component: its start at 0.85 of its end (0.8 for the near set), no shadow for the grasses or near the set)
	H->SetCullDistances(FMath::RoundToInt(End * (bNearSet ? 0.8f : 0.85f)), FMath::RoundToInt(End));
	H->SetCastShadow(!bNearSet && F.Kind != TEXT("grass") && F.Kind != TEXT("flower") && F.Kind != TEXT("reed"));
	H->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (F.bCollision && !bNearSet) H->ComponentTags.Add(TEXT("rdw_col"));
	H->ComponentTags.Add(TEXT("rdw_l28"));
	if (In.bFar28) H->ComponentTags.Add(TEXT("rdw_far28"));
	if (bTint) H->SetNumCustomDataFloats(1);
	for (int32 Sl = 0; Sl < F.Materials.Num(); ++Sl) if (F.Materials[Sl]) H->SetMaterial(Sl, F.Materials[Sl]);
	H->RegisterComponent();
	(bNearSet ? C->NearFoliage : C->Foliage).Add(H);
	return H;
}

int32 ARDDungeonGenerator::AddWildInsts28(ARDWildChunk* C, UHierarchicalInstancedStaticMeshComponent* H, const FRDWChunkData& D, int32 K, int32 From, int32 N, bool bClears)
{
	if (!C || !H || !D.Inst.IsValidIndex(K)) return 0;
	const FRDWChunkData::FInst& In = D.Inst[K];
	const bool bTint = In.Tint28.Num() == In.X.Num() && In.Tint28.Num() > 0;
	const bool bPal = PalisadeOverChunk22(C);
	const bool bCl = bClears && C->Clears.Num() > 0;
	const FTransform Gt = C->Ground ? C->Ground->GetComponentTransform() : C->GetActorTransform();
	TArray<FTransform> Keep; Keep.Reserve(N);
	TArray<float> Tk; if (bTint) Tk.Reserve(N);
	for (int32 I = From; I < From + N && I < In.X.Num(); ++I)
	{
		const FTransform& X = In.X[I];
		// (the near set's houses' rooms, a village palisade's bare ground: as the entry's own component)
		if (bCl && C->IsClear(X.GetLocation())) continue;
		if (bPal) { const FVector Wp = Gt.TransformPosition(X.GetLocation()); if (InPalisadeClear22(FVector2D(Wp.X, Wp.Y))) continue; }
		Keep.Add(X);
		if (bTint) Tk.Add(In.Tint28[I]);
	}
	if (Keep.Num() == 0) return 0;
	const int32 First = H->GetInstanceCount();
	H->AddInstances(Keep, false, false, false);
	if (bTint && H->NumCustomDataFloats > 0)
	{
		for (int32 Q = 0; Q < Tk.Num(); ++Q) H->SetCustomDataValue(First + Q, 0, Tk[Q], false);
		H->MarkRenderStateDirty();
	}
	return Keep.Num();
}

FString ARDDungeonGenerator::GetWildLayers28Info() const
{
	int32 Entries = 0; for (const FRDWildBiome& B : WildBiomes) Entries += B.Foliage.Num();
	FString S = FString::Printf(TEXT("%d|%d|%d|%d"), RDWildLayers28Switch(), WildLayers28Version, WildLayers28Snap.IsValid() ? WildLayers28Snap->Rules : -1, Entries);
	for (const FRDWildBiome& B : WildBiomes)
		for (const FRDWildFoliage& F : B.Foliage)
			if (RDL28Any(F.Layer28)) S += FString::Printf(TEXT(";%s|%s|%s"), *B.Name, F.Mesh ? *F.Mesh->GetName() : TEXT("-"), *RDL28What(F.Layer28));
	return S;
}

FString ARDDungeonGenerator::GetWildLayer28At(const FString& Biome, const FString& Mesh, float Xm, float Ym) const
{
	// (the rule the jobs are given (the table), at the world's own ground: its height from Height, its slope from Height 2 m each way, as
	// the chunks' 2 m grid reads it)
	if (!Wild.IsValid() || !IsWildReady() || !WildLayers28Snap.IsValid()) return TEXT("0");
	for (int32 Bi = 0; Bi < WildBiomes.Num(); ++Bi)
	{
		if (!WildBiomes[Bi].Name.Equals(Biome, ESearchCase::IgnoreCase)) continue;
		for (int32 Fi = 0; Fi < WildBiomes[Bi].Foliage.Num(); ++Fi)
		{
			if (!RDL28MeshIs(WildBiomes[Bi].Foliage[Fi].Mesh, Mesh)) continue;
			if (!WildLayers28Snap->By.IsValidIndex(Bi) || !WildLayers28Snap->By[Bi].IsValidIndex(Fi)) return TEXT("0");
			const FRDWLayers28::FEntry& E = WildLayers28Snap->By[Bi][Fi];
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
				const int32 Nc = H->NumCustomDataFloats;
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

// ---- RDWildProbe -Layers28 (RDWildProbe.cpp): the rules measured without a game. For each biome asked, a point of it (the first whose
// sample is that biome at 0.85 or more, dry and off roads, on rings round X, Y), the chunks of the square of Half round it computed three
// ways on the workers: A rd.WildLayers28 0, B 1 with every rule cleared, C 1 with the level's rules. Per entry with a rule: its counts,
// whether C is within B (by place), the share of each in its height and slope bands (against the world's own Height and a slope from it
// 2 m each way), its scale's spread and colour's spread, and the three runs' times; a digest of A for comparing builds.
bool RDWildLayers28Probe(const FRDWildWorld& W, const TArray<FRDWildBiome>& Biomes, const TArray<FString>& Want, double X, double Y, double Half, double ChunkM, double StepM, FString& Out)
{
	TArray<FRDWildBiome> Bare = Biomes;
	for (FRDWildBiome& B : Bare) for (FRDWildFoliage& F : B.Foliage) F.Layer28 = FRDWildLayer28();
	const TSharedPtr<const FRDWLayers28, ESPMode::ThreadSafe> TB = RDWildLayers28Build(Bare, 1), TC = RDWildLayers28Build(Biomes, 2);
	Out += FString::Printf(TEXT("layers28|rules %d\n"), TC->Rules);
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
		}
	}
	return true;
}
