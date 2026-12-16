// The user's list of 2026-12-14 (docs/improvements28.txt; the plan docs/improvements28_plan.md), PR 13: the jungle dressed. "A dense jungle
// with layers of plants, mist, insects and light through the canopy." PR 4 made the jungles a biome of their own with a broadleaf forest's
// plants as stand-ins; this PR dresses it from the tropical packs, all of it behind rd.Jungle28:
//   the plants   977 jungle appends the dressing's entries to the jungles' foliage (FRDWildFoliage::Jungle28 1: canopy, understorey, ferns,
//                vines, ground cover, rocks and logs, SourceArt/wilderness/jungle28.json) and marks PR 4's forest stand-ins (Jungle28 2). A
//                chunk's job reads the switch once as it is asked (StampWildJob28: FRDWChunkData::Jungle28, with rd.Jungle28Density) and
//                lays one side or the other (RDWildJungle28Lays: the chunk's loop, the neighbourhood's candidates and its trees), so at 0
//                every chunk is PR 4's. Their rules (density by water, slope and the trails, their cull) are layers28 rules of the same
//                json, on the dressing's own meshes only, put by wild_layers28.py with the others. Their materials: the rocks', logs' and
//                trunks' are copies with MF_RD_JungleMoss28 (moss on the faces turned up, wet and dark near the foot), made by 977 jungle.
//   the mist     ElvenWatchtower's NS_Mist01 (FrozenNorse's draws dark smoke: its masters are broken) laid low on cells round her where the
//                jungles' share is high: likelier at night and by water; a pool of components laid again as she moves.
//   the shafts   Wildlands' god rays (SM_FX_Godrays, MI_FX_Godrays) standing on cells under a closed canopy, leaning to the sun, by day
//                only and not in rain.
//   the insects  the swarms' table's jungle rows (FRDWildSwarm::Jungle28 1: butterflies, fireflies, flies, more of them and lower), laid
//                only with the switch on, and then in the jungles in place of the rows of every biome (RDWildLife.cpp).
// Every place is a pure function of the world's seed and the cell. rd.Jungle28 0: the jungles exactly as PR 4 left them.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDWildChunkData.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/Crc.h"
#include "Async/ParallelFor.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList28k, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDJungle28(TEXT("rd.Jungle28"), 1,
		TEXT("The list of 2026-12-14, PR 13: the jungle dressed (its tropical plants, moss, mist, light shafts and insects) (1), or the jungles as PR 4 left them, its forest stand-ins (0). The chunks asked after a change take it (rd.Wild drop or a walk)"));
	TAutoConsoleVariable<float> CVarRDJungle28Density(TEXT("rd.Jungle28Density"), 1.f,
		TEXT("The share of the jungle's dressing laid (0.05 to 1; its cost measured): each plant kept by a draw of its own, so the same plants stay at every density over it"));
	TAutoConsoleVariable<int32> CVarRDJungle28Mist(TEXT("rd.Jungle28Mist"), 1, TEXT("The jungle's low mist round her (1), or none (0)"));
	TAutoConsoleVariable<int32> CVarRDJungle28Shafts(TEXT("rd.Jungle28Shafts"), 1, TEXT("The jungle's light shafts under the canopy by day (1), or none (0)"));

	const FName RDL28kMistTag(TEXT("RDJungleMist28"));
	const FName RDL28kShaftTag(TEXT("RDJungleShaft28"));

	/** a cell's key (its kind in the top bits) */
	uint64 RDL28kKey(int32 Kind, int32 I, int32 J) { return (uint64(Kind + 1) << 60) ^ (uint64(uint32(I)) << 30) ^ uint64(uint32(J) & 0x3FFFFFFFu); }

	/** a spot of the mist or the shafts: its key, its place (cm, world) and its distance from her */
	struct FRDL28kSpot { uint64 Key = 0; FVector P = FVector::ZeroVector; double D2 = 0.0; };

	/** the jungles' share, dry and off the roads: the sample of a cell's spot */
	bool RDL28kJungleAt(const FRDWildWorld& W, double X, double Y, float MinShare, FRDWSample& S)
	{
		W.Sample(X, Y, S, false);
		return S.Jungle28 >= MinShare && S.Road < 0.3f && S.Terrace <= 0.f && S.Field < 0.3f && S.FarmKind != 4;          // (not in a farmyard: PR #274's review)
	}

	/** water within R m of a point (the sample there and 8 round it at R) */
	bool RDL28kWaterNear(const FRDWildWorld& W, double X, double Y, double R)
	{
		for (int32 K = 0; K < 8; ++K)
		{
			const double A = K * UE_DOUBLE_PI / 4.0;
			FRDWSample S; W.Sample(X + R * FMath::Cos(A), Y + R * FMath::Sin(A), S, false);
			if (S.WaterKind != 0 && S.WaterKind != 1) return true;
		}
		return false;
	}

	float RDL28kSlope(const FRDWildWorld& W, double X, double Y, double H = 1.0)
	{
		const float Gx = (W.Height(X + H, Y) - W.Height(X - H, Y)) / (float)(2.0 * H), Gy = (W.Height(X, Y + H) - W.Height(X, Y - H)) / (float)(2.0 * H);
		return FMath::RadiansToDegrees(FMath::Atan(FMath::Sqrt(Gx * Gx + Gy * Gy)));
	}

	/** the jungles' entries' layer by mesh: the dressing's own layer, "standin" for PR 4's stand-ins, "pr4_<kind>" for the jungles' other entries */
	TMap<const UStaticMesh*, FName> RDL28kLayers(const TArray<FRDWildBiome>& Biomes, int32& Dressed, int32& Standins)
	{
		TMap<const UStaticMesh*, FName> M; Dressed = 0; Standins = 0;
		for (const FRDWildBiome& B : Biomes)
		{
			if (!B.Name.Equals(TEXT("jungles"), ESearchCase::IgnoreCase)) continue;
			for (const FRDWildFoliage& F : B.Foliage)
			{
				if (F.Jungle28 == 1) ++Dressed; else if (F.Jungle28 == 2) ++Standins;
				if (!F.Mesh || M.Contains(F.Mesh.Get())) continue;
				M.Add(F.Mesh.Get(), F.Jungle28 == 1 ? (F.JungleLayer28.IsNone() ? FName(*F.Kind) : F.JungleLayer28) : F.Jungle28 == 2 ? FName(TEXT("standin")) : FName(*(TEXT("pr4_") + F.Kind)));
			}
		}
		return M;
	}
}

int32 RDWildJungle28Switch() { return CVarRDJungle28.GetValueOnAnyThread(); }
float RDWildJungle28Density() { return FMath::Clamp(CVarRDJungle28Density.GetValueOnAnyThread(), 0.05f, 1.f); }

float ARDDungeonGenerator::JungleNum28(const TCHAR* Name, float Default)
{
	// (by the lines' text, not their count: a line changed in play is read again, PR #274's review)
	uint32 H = 0;
	for (const FString& L : JungleFx28) H = HashCombineFast(H, GetTypeHash(L));
	if (JungleFxNumOf28 != int32(H))
	{
		JungleFxNumOf28 = int32(H); JungleFxNum28.Reset();
		for (const FString& L : JungleFx28)
		{
			FString K, V;
			if (L.Split(TEXT("="), &K, &V)) JungleFxNum28.Add(K.TrimStartAndEnd(), FCString::Atof(*V.TrimStartAndEnd()));
		}
	}
	const float* F = JungleFxNum28.Find(Name);
	return F ? *F : Default;
}

void ARDDungeonGenerator::ReleaseWildJungle28()
{
	for (int32 I = 0; I < JungleMistPool28.Num(); ++I)
	{
		if (JungleMistKey28.IsValidIndex(I)) JungleMistKey28[I] = 0;
		if (UNiagaraComponent* C = JungleMistPool28[I]) { C->Deactivate(); C->SetVisibility(false); }
	}
	for (int32 I = 0; I < JungleShaftPool28.Num(); ++I)
	{
		if (JungleShaftKey28.IsValidIndex(I)) JungleShaftKey28[I] = 0;
		if (UStaticMeshComponent* C = JungleShaftPool28[I]) C->SetVisibility(false);
	}
}

void ARDDungeonGenerator::TickWildJungle28(float Dt, const FVector2D& Her)
{
	UWorld* World = GetWorld();
	const auto AnyLaid = [this]() { return JungleMistKey28.ContainsByPredicate([](uint64 K) { return K != 0; }) || JungleShaftKey28.ContainsByPredicate([](uint64 K) { return K != 0; }); };
	if (!World || !Wild.IsValid() || !Wild->bReady) { if (AnyLaid()) ReleaseWildJungle28(); return; }
	const int32 Sw = CVarRDJungle28.GetValueOnGameThread();
#if WITH_EDITORONLY_DATA
	// (in the editor a pack's effect shows nothing while it compiles, its first time in a session (9 s for the harbour's splash): the
	// mist and the jungle's swarms asked for now)
	if (!bJungleWarmed28)
	{
		bJungleWarmed28 = true;
		int32 N = 0;
		if (JungleMist28) { JungleMist28->RequestCompile(false); ++N; }
		for (const FRDWildSwarm& S : WildSwarms) if (S.Jungle28 == 1 && S.System) { S.System->RequestCompile(false); ++N; }
		if (N) UE_LOG(LogRDList28k, Log, TEXT("RDJUNGLE28 %d effects asked to compile"), N);
	}
#endif
	const bool bOn = Sw != 0 && !bInTownWalls;
	if (!bOn)
	{
		if (AnyLaid()) ReleaseWildJungle28();
		JungleLastSwitch28 = Sw;
		return;
	}
	// (twice a second, or at once when she has moved 6 m or the switch changed)
	const double Now = World->GetRealTimeSeconds();
	const bool bMoved = FVector2D::DistSquared(Her, JungleLast28) > 36.0;
	if (!bMoved && Now < JungleNext28 && Sw == JungleLastSwitch28) return;
	JungleNext28 = Now + 0.5; JungleLast28 = Her; JungleLastSwitch28 = Sw;
	const FRDWildWorld& W = *Wild;
	{
		FRDWSample Here; W.Sample(Her.X, Her.Y, Here, false);
		JungleShare28 = Here.Jungle28; JungleCanopy28 = Here.Canopy;
	}
	const uint32 Seed = W.Seed;
	const float Night = 1.f - FMath::Clamp(DayLight, 0.f, 1.f);
	USceneComponent* Root = GetRootComponent();

	// ---- the mist: cells round her, a spot each by its hash; kept where the jungles' share is high, likelier at night and by water
	{
		TArray<FRDL28kSpot> Want;
		const bool bMist = JungleMist28 && CVarRDJungle28Mist.GetValueOnGameThread() != 0;
		if (bMist)
		{
			const double Cell = FMath::Max(8.f, JungleNum28(TEXT("mist_cell_m"), 26.f)), Reach = FMath::Clamp(JungleNum28(TEXT("mist_reach_m"), 70.f), 10.f, 200.f);
			const float Share = JungleNum28(TEXT("mist_share"), 0.55f);
			const float Chance = FMath::Lerp(JungleNum28(TEXT("mist_chance_day"), 0.3f), JungleNum28(TEXT("mist_chance_night"), 0.7f), Night);
			const float WaterBonus = JungleNum28(TEXT("mist_water_bonus"), 0.3f);
			const float Zm = JungleNum28(TEXT("mist_z_m"), 0.3f);
			const int32 I0 = FMath::FloorToInt((Her.X - Reach) / Cell), I1 = FMath::FloorToInt((Her.X + Reach) / Cell);
			const int32 J0 = FMath::FloorToInt((Her.Y - Reach) / Cell), J1 = FMath::FloorToInt((Her.Y + Reach) / Cell);
			for (int32 I = I0; I <= I1; ++I)
				for (int32 J = J0; J <= J1; ++J)
				{
					const double X = (I + 0.15 + 0.7 * FRDWildWorld::Rand01(I, J, Seed + 0x28A1u)) * Cell, Y = (J + 0.15 + 0.7 * FRDWildWorld::Rand01(I, J, Seed + 0x28A2u)) * Cell;
					const double D2 = FMath::Square(X - Her.X) + FMath::Square(Y - Her.Y);
					if (D2 > Reach * Reach) continue;
					FRDWSample S;
					if (!RDL28kJungleAt(W, X, Y, Share, S) || S.WaterKind == 1) continue;
					float P = Chance * FMath::Clamp((S.Jungle28 - Share) / FMath::Max(0.05f, 1.f - Share) * 1.5f, 0.f, 1.f);
					if (S.WaterKind != 0 || RDL28kWaterNear(W, X, Y, 12.0)) P += WaterBonus;
					if (FRDWildWorld::Rand01(I, J, Seed + 0x28A3u) >= P) continue;
					const float Hm = S.WaterKind != 0 ? FMath::Max(S.H, S.Water) : S.H;
					FRDL28kSpot Sp; Sp.Key = RDL28kKey(0, I, J); Sp.P = FVector(X * 100.0, Y * 100.0, W.ToZ(Hm) + Zm * 100.f); Sp.D2 = D2;
					Want.Add(Sp);
				}
			Want.Sort([](const FRDL28kSpot& A, const FRDL28kSpot& B) { return A.D2 < B.D2; });
			const int32 Max = FMath::Clamp(FMath::RoundToInt(JungleNum28(TEXT("mist_max"), 14.f)), 0, 64);
			if (Want.Num() > Max) Want.SetNum(Max);
		}
		TSet<uint64> Keep; for (const FRDL28kSpot& S : Want) Keep.Add(S.Key);
		for (int32 I = 0; I < JungleMistKey28.Num(); ++I)
			if (JungleMistKey28[I] != 0 && !Keep.Contains(JungleMistKey28[I]))
			{
				JungleMistKey28[I] = 0;
				if (UNiagaraComponent* C = JungleMistPool28.IsValidIndex(I) ? JungleMistPool28[I].Get() : nullptr) { C->Deactivate(); C->SetVisibility(false); }
			}
		const float Scale = JungleNum28(TEXT("mist_scale"), 1.5f);
		for (const FRDL28kSpot& S : Want)
		{
			if (JungleMistKey28.Contains(S.Key)) continue;
			int32 Free = JungleMistKey28.IndexOfByKey(0);
			if (Free == INDEX_NONE)
			{
				UNiagaraComponent* C = NewObject<UNiagaraComponent>(this, NAME_None, RF_Transient);
				if (Root) C->SetupAttachment(Root);
				C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true);
				C->SetAutoActivate(false);
				C->SetAsset(JungleMist28);
				C->ComponentTags.Add(RDL28kMistTag);
				C->RegisterComponent();
				JungleMistPool28.Add(C); Free = JungleMistKey28.Add(0);
			}
			UNiagaraComponent* C = JungleMistPool28[Free];
			if (!C) continue;
			if (C->GetAsset() != JungleMist28) C->SetAsset(JungleMist28);
			C->SetWorldLocationAndRotation(S.P, FRotator(0.f, FRDWildWorld::Rand01((int32)(S.Key & 0xFFFF), (int32)(S.Key >> 30 & 0xFFFF), Seed + 0x28A4u) * 360.f, 0.f));
			C->SetWorldScale3D(FVector(Scale));
			C->SetVisibility(true);
			C->Activate(true);
			JungleMistKey28[Free] = S.Key;
		}
	}

	// ---- the shafts: cells under a closed canopy, by day, not in rain; each leaning to the sun
	{
		TArray<FRDL28kSpot> Want;
		FVector Up = FVector::UpVector;
		if (DaySun) Up = -DaySun->GetForwardVector();
		const bool bShafts = JungleShaftMesh28 && CVarRDJungle28Shafts.GetValueOnGameThread() != 0 && DayLight >= JungleNum28(TEXT("shaft_min_day"), 0.45f)
			&& SkyRain < JungleNum28(TEXT("shaft_max_rain"), 0.3f) && Up.Z >= JungleNum28(TEXT("shaft_min_sun_z"), 0.3f);
		if (bShafts)
		{
			const double Cell = FMath::Max(6.f, JungleNum28(TEXT("shaft_cell_m"), 18.f)), Reach = FMath::Clamp(JungleNum28(TEXT("shaft_reach_m"), 50.f), 10.f, 150.f);
			const float Share = JungleNum28(TEXT("shaft_share"), 0.6f), Canopy = JungleNum28(TEXT("shaft_canopy"), 0.55f), Chance = JungleNum28(TEXT("shaft_chance"), 0.35f);
			const int32 I0 = FMath::FloorToInt((Her.X - Reach) / Cell), I1 = FMath::FloorToInt((Her.X + Reach) / Cell);
			const int32 J0 = FMath::FloorToInt((Her.Y - Reach) / Cell), J1 = FMath::FloorToInt((Her.Y + Reach) / Cell);
			for (int32 I = I0; I <= I1; ++I)
				for (int32 J = J0; J <= J1; ++J)
				{
					if (FRDWildWorld::Rand01(I, J, Seed + 0x28B3u) >= Chance) continue;
					const double X = (I + 0.2 + 0.6 * FRDWildWorld::Rand01(I, J, Seed + 0x28B1u)) * Cell, Y = (J + 0.2 + 0.6 * FRDWildWorld::Rand01(I, J, Seed + 0x28B2u)) * Cell;
					const double D2 = FMath::Square(X - Her.X) + FMath::Square(Y - Her.Y);
					if (D2 > Reach * Reach) continue;
					FRDWSample S;
					if (!RDL28kJungleAt(W, X, Y, Share, S) || S.WaterKind != 0 || S.Canopy < Canopy) continue;
					FRDL28kSpot Sp; Sp.Key = RDL28kKey(1, I, J); Sp.P = FVector(X * 100.0, Y * 100.0, W.ToZ(S.H)); Sp.D2 = D2;
					Want.Add(Sp);
				}
			Want.Sort([](const FRDL28kSpot& A, const FRDL28kSpot& B) { return A.D2 < B.D2; });
			const int32 Max = FMath::Clamp(FMath::RoundToInt(JungleNum28(TEXT("shaft_max"), 10.f)), 0, 64);
			if (Want.Num() > Max) Want.SetNum(Max);
		}
		TSet<uint64> Keep; for (const FRDL28kSpot& S : Want) Keep.Add(S.Key);
		for (int32 I = 0; I < JungleShaftKey28.Num(); ++I)
			if (JungleShaftKey28[I] != 0 && !Keep.Contains(JungleShaftKey28[I]))
			{
				JungleShaftKey28[I] = 0;
				if (UStaticMeshComponent* C = JungleShaftPool28.IsValidIndex(I) ? JungleShaftPool28[I].Get() : nullptr) C->SetVisibility(false);
			}
		if (Want.Num() > 0)
		{
			// (the mesh's height and foot from its box: scaled to shaft_height_m, its foot on the ground, its +Z toward the sun)
			const FBox Bb = JungleShaftMesh28->GetBoundingBox();
			const float Hcm = FMath::Max(1.f, (float)(Bb.Max.Z - Bb.Min.Z));
			const float Want28 = JungleNum28(TEXT("shaft_height_m"), 16.f) * 100.f;
			const float Sc = Want28 / Hcm, Wide = JungleNum28(TEXT("shaft_width"), 1.f);
			const FQuat Q = FRotationMatrix::MakeFromZ(Up.GetSafeNormal()).ToQuat();
			for (const FRDL28kSpot& S : Want)
			{
				int32 Slot = JungleShaftKey28.IndexOfByKey(S.Key);
				if (Slot == INDEX_NONE)
				{
					Slot = JungleShaftKey28.IndexOfByKey(0);
					if (Slot == INDEX_NONE)
					{
						UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
						if (Root) C->SetupAttachment(Root);
						C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true);
						C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
						C->SetCastShadow(false); C->bReceivesDecals = false;
						C->ComponentTags.Add(RDL28kShaftTag);
						C->SetStaticMesh(JungleShaftMesh28);
						if (JungleShaftMaterial28) for (int32 M = 0; M < C->GetNumMaterials(); ++M) C->SetMaterial(M, JungleShaftMaterial28);
						C->RegisterComponent();
						JungleShaftPool28.Add(C); Slot = JungleShaftKey28.Add(0);
					}
				}
				UStaticMeshComponent* C = JungleShaftPool28[Slot];
				if (!C) continue;
				const FVector Foot = S.P - Q.RotateVector(FVector(0.0, 0.0, Bb.Min.Z * Sc));
				C->SetWorldLocationAndRotation(Foot, Q);
				C->SetWorldScale3D(FVector(Sc * Wide, Sc * Wide, Sc));
				C->SetVisibility(true);
				JungleShaftKey28[Slot] = S.Key;
			}
		}
	}
}

FString ARDDungeonGenerator::GetWildJungle28Info() const
{
	int32 MistShown = 0, MistActive = 0, Shafts = 0, Swarms = 0, Dressed = 0, Standins = 0;
	for (int32 I = 0; I < JungleMistPool28.Num(); ++I)
		if (const UNiagaraComponent* C = JungleMistPool28[I]) if (JungleMistKey28.IsValidIndex(I) && JungleMistKey28[I] != 0) { ++MistShown; if (C->IsActive()) ++MistActive; }
	for (int32 I = 0; I < JungleShaftPool28.Num(); ++I)
		if (const UStaticMeshComponent* C = JungleShaftPool28[I]) if (JungleShaftKey28.IsValidIndex(I) && JungleShaftKey28[I] != 0 && C->IsVisible()) ++Shafts;
	for (const FRDSwarmInst& Si : SwarmInsts)
		if (WildSwarms.IsValidIndex(Si.Def) && WildSwarms[Si.Def].Jungle28 == 1 && Si.C.IsValid()) ++Swarms;
	RDL28kLayers(WildBiomes, Dressed, Standins);
	return FString::Printf(TEXT("%d|%.2f|%d|%d|%d|%d|%.3f|%.3f|%.3f|%s|%s|%d|%d|%.2f"), RDWildJungle28Switch(), RDWildJungle28Density(), MistShown, MistActive, Shafts, Swarms,
		JungleShare28, JungleCanopy28, DayLight, JungleMist28 ? *JungleMist28->GetPathName() : TEXT("-"), JungleShaftMesh28 ? *JungleShaftMesh28->GetName() : TEXT("-"),
		Dressed, Standins, SkyRain);
}

TArray<FString> ARDDungeonGenerator::GetWildJungle28Fx() const
{
	TArray<FString> Out;
	for (int32 I = 0; I < JungleMistPool28.Num(); ++I)
	{
		const UNiagaraComponent* C = JungleMistPool28[I];
		if (!C || !JungleMistKey28.IsValidIndex(I) || JungleMistKey28[I] == 0) continue;
		const FVector P = C->GetComponentLocation();
		Out.Add(FString::Printf(TEXT("mist|%.0f|%.0f|%.0f|%d|%d"), P.X, P.Y, P.Z, C->IsActive() ? 1 : 0, C->IsVisible() ? 1 : 0));
	}
	for (int32 I = 0; I < JungleShaftPool28.Num(); ++I)
	{
		const UStaticMeshComponent* C = JungleShaftPool28[I];
		if (!C || !JungleShaftKey28.IsValidIndex(I) || JungleShaftKey28[I] == 0) continue;
		const FVector P = C->GetComponentLocation();
		const float H = C->GetStaticMesh() ? (float)(C->GetStaticMesh()->GetBoundingBox().GetSize().Z * C->GetComponentScale().Z) : 0.f;
		Out.Add(FString::Printf(TEXT("shaft|%.0f|%.0f|%.0f|%d|%.0f|%.1f"), P.X, P.Y, P.Z, C->IsVisible() ? 1 : 0, H, C->GetComponentRotation().Pitch));
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetWildJungle28Counts(float Xm, float Ym, float Rm, float SteepDeg) const
{
	TArray<FString> Out;
	if (!Wild.IsValid() || !Wild->bReady) return Out;
	const FRDWildWorld& W = *Wild;
	const double R = FMath::Clamp((double)Rm, 5.0, 120.0), G = 2.0;
	// ---- the ground's classes on a 2 m grid (the water's mask 10 m beyond it)
	const int32 N = FMath::CeilToInt(2.0 * R / G) + 1, Mg = 5, Nw = N + 2 * Mg;
	const double X0 = Xm - R, Y0 = Ym - R;
	TArray<uint8> Wet; Wet.SetNumZeroed(Nw * Nw);
	ParallelFor(Nw, [&](int32 I)
	{
		for (int32 J = 0; J < Nw; ++J)
		{
			FRDWSample S; W.Sample(X0 + (I - Mg) * G, Y0 + (J - Mg) * G, S, false);
			Wet[I * Nw + J] = S.WaterKind != 0 && S.WaterKind != 1 ? 1 : (S.WaterKind == 1 ? 2 : 0);
		}
	});
	TArray<FVector4> Segs; TArray<double> Half; TArray<FVector> Clear;
	RDWildTrailSegs28(W, FBox2D(FVector2D(X0 - 4.0, Y0 - 4.0), FVector2D(X0 + 2.0 * R + 4.0, Y0 + 2.0 * R + 4.0)), Segs, Half, Clear);
	// (0 outside the circle, 1 water, 2 near water, 3 steep, 4 on a trail, 5 the rest; near water first, then steep, then a trail)
	TArray<uint8> Cls; Cls.SetNumZeroed(N * N);
	ParallelFor(N, [&](int32 I)
	{
		for (int32 J = 0; J < N; ++J)
		{
			const double X = X0 + I * G, Y = Y0 + J * G;
			if (FMath::Square(X - Xm) + FMath::Square(Y - Ym) > R * R) continue;
			const int32 Wi = I + Mg, Wj = J + Mg;
			if (Wet[Wi * Nw + Wj] != 0) { Cls[I * N + J] = 1; continue; }
			bool bNear = false;
			for (int32 Di = -Mg; Di <= Mg && !bNear; ++Di)
				for (int32 Dj = -Mg; Dj <= Mg && !bNear; ++Dj)
					if (Di * Di + Dj * Dj <= Mg * Mg && Wet[(Wi + Di) * Nw + (Wj + Dj)] == 1) bNear = true;
			if (bNear) { Cls[I * N + J] = 2; continue; }
			if (RDL28kSlope(W, X, Y) >= SteepDeg) { Cls[I * N + J] = 3; continue; }
			bool bTrail = false;
			for (int32 K = 0; K < Segs.Num() && !bTrail; ++K)
			{
				const FVector2D A(Segs[K].X, Segs[K].Y), B(Segs[K].Z, Segs[K].W), P(X, Y), Ab = B - A;
				const double L2 = Ab.SizeSquared(), T = L2 > 1e-9 ? FMath::Clamp(FVector2D::DotProduct(P - A, Ab) / L2, 0.0, 1.0) : 0.0;
				if (FVector2D::Distance(P, A + Ab * T) - Half[K] < 1.5) bTrail = true;
			}
			Cls[I * N + J] = bTrail ? 4 : 5;
		}
	});
	double Area[6] = { 0, 0, 0, 0, 0, 0 };
	for (uint8 C : Cls) Area[C] += G * G / 10000.0;
	const double Land = Area[2] + Area[3] + Area[4] + Area[5];
	Out.Add(FString::Printf(TEXT("area|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f"), Land, Area[2], Area[3], Area[4], Area[5], Area[1]));
	// ---- the instances, each once (a plant on both the near set and the far one), by its mesh's layer
	int32 Dressed = 0, Standins = 0;
	const TMap<const UStaticMesh*, FName> Layer = RDL28kLayers(WildBiomes, Dressed, Standins);
	TMap<FName, TArray<int32>> By;          // [n, near water, steep, trail, other]
	TSet<FIntVector> Seen;
	int32 Side[3] = { 0, 0, 0 };
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C) || C->bMaking) continue;
		for (int32 Set = 0; Set < 2; ++Set)
			for (const UHierarchicalInstancedStaticMeshComponent* H : (Set == 0 ? C->Foliage : C->NearFoliage))
			{
				if (!H || !H->GetStaticMesh()) continue;
				const FName* Ly = Layer.Find(H->GetStaticMesh());
				const FName L = Ly ? *Ly : FName(TEXT("other"));
				const FBoxSphereBounds Bd = H->Bounds;
				if (FVector2D::Distance(FVector2D(Bd.Origin.X, Bd.Origin.Y), FVector2D(Xm * 100.0, Ym * 100.0)) - Bd.SphereRadius > R * 100.0) continue;
				const int32 Mk = (int32)(GetTypeHash(H->GetStaticMesh()) & 0x7FFFFFFF);
				for (int32 I = 0; I < H->GetInstanceCount(); ++I)
				{
					FTransform T; if (!H->GetInstanceTransform(I, T, true)) continue;
					const FVector P = T.GetLocation();
					const double Px = P.X / 100.0, Py = P.Y / 100.0;
					if (FMath::Square(Px - Xm) + FMath::Square(Py - Ym) > R * R) continue;
					bool bDup = false; Seen.Add(FIntVector(FMath::RoundToInt(P.X), FMath::RoundToInt(P.Y), Mk), &bDup);
					if (bDup) continue;
					const int32 Gi = FMath::Clamp(FMath::RoundToInt((Px - X0) / G), 0, N - 1), Gj = FMath::Clamp(FMath::RoundToInt((Py - Y0) / G), 0, N - 1);
					const uint8 Cl = Cls[Gi * N + Gj];
					TArray<int32>& Row = By.FindOrAdd(L);
					if (Row.Num() == 0) Row.SetNumZeroed(5);
					++Row[0];
					if (Cl >= 2) ++Row[Cl - 1];
					++Side[L == TEXT("standin") ? 1 : (L.ToString().StartsWith(TEXT("pr4_")) || L == TEXT("other")) ? 2 : 0];
				}
			}
	}
	auto Per = [](int32 Nn, double Ha) { return Ha > 1e-4 ? Nn / Ha : 0.0; };
	for (const TPair<FName, TArray<int32>>& Kv : By)
		Out.Add(FString::Printf(TEXT("layer|%s|%d|%.1f|%.1f|%.1f|%.1f|%.1f"), *Kv.Key.ToString(), Kv.Value[0], Per(Kv.Value[0], Land),
			Per(Kv.Value[1], Area[2]), Per(Kv.Value[2], Area[3]), Per(Kv.Value[3], Area[4]), Per(Kv.Value[4], Area[5])));
	Out.Add(FString::Printf(TEXT("side|%d|%d|%d|entries %d %d"), Side[0], Side[1], Side[2], Dressed, Standins));
	return Out;
}

FString ARDDungeonGenerator::FindWildJungle28(float Xm, float Ym, float MaxKm, float SteepDeg) const
{
	if (!Wild.IsValid() || !Wild->bReady) return TEXT("none|no world");
	const FRDWildWorld& W = *Wild;
	// (round r12c: a ring search from the first jungle point covered its 1.5 km and found a share of 0.62 at most there; the jungles'
	// share is highest in their cells' hearts, tens of km off. The whole disc is read on a 1 km grid first, the land points of a share
	// of 0.6 or more kept, and the 40 highest judged for water and steep ground, the highest share first)
	const double Rmax = FMath::Clamp((double)MaxKm, 0.5, 200.0) * 1000.0, Grid = 1000.0;
	struct FCand { double X, Y; float Share; };
	TArray<FCand> Cands;
	double TopShare = 0.0; FVector2D TopAt(Xm, Ym);
	const int32 Nr = FMath::CeilToInt(Rmax / Grid);
	for (int32 I = -Nr; I <= Nr; ++I)
		for (int32 J = -Nr; J <= Nr; ++J)
		{
			if (FMath::Square((double)I) + FMath::Square((double)J) > FMath::Square((double)Nr)) continue;
			const double X = Xm + I * Grid, Y = Ym + J * Grid;
			FRDWSample S; W.Sample(X, Y, S, false);
			if (S.WaterKind != 0 || S.Road > 0.05f) continue;
			if (S.Jungle28 > TopShare) { TopShare = S.Jungle28; TopAt = FVector2D(X, Y); }
			if (S.Jungle28 >= 0.6f) Cands.Add({X, Y, S.Jungle28});
		}
	Cands.Sort([](const FCand& A, const FCand& B) { return A.Share > B.Share; });
	// (round r12d: the 40 highest (0.96) were all dry and flat; 300 are judged, the highest share with both kinds of ground first)
	if (Cands.Num() > 300) Cands.SetNum(300);
	double Best = -1.0; FString BestS = TEXT("none|no jungle point");
	float OkShare = -1.f; FString OkS;
	int32 Tried = 0;
	// (round r12e: the 300 highest were dry and flat at their own point; a jungle's water is a river or a lake between them. Each
	// candidate's 500 m square is read on a 50 m grid for water, and the round is judged 45 m from each wet point found (up to four),
	// toward the candidate, as well as at the candidate itself)
	TArray<FCand> Spots;
	for (const FCand& Cd : Cands)
	{
		Spots.Add(Cd);
		int32 Wets = 0;
		for (int32 I = -5; I <= 5 && Wets < 4; ++I)
			for (int32 J = -5; J <= 5 && Wets < 4; ++J)
			{
				const double Wx = Cd.X + I * 50.0, Wy = Cd.Y + J * 50.0;
				FRDWSample Q; W.Sample(Wx, Wy, Q, false);
				if (Q.WaterKind == 0 || Q.WaterKind == 1) continue;
				const FVector2D D = FVector2D(Cd.X - Wx, Cd.Y - Wy).GetSafeNormal();
				const FVector2D Dd = D.IsNearlyZero() ? FVector2D(1.0, 0.0) : D;
				FRDWSample Q2; W.Sample(Wx + Dd.X * 45.0, Wy + Dd.Y * 45.0, Q2, false);
				if (Q2.WaterKind != 0 || Q2.Jungle28 < 0.6f) continue;
				Spots.Add({Wx + Dd.X * 45.0, Wy + Dd.Y * 45.0, Q2.Jungle28}); ++Wets;
			}
		if (Spots.Num() > 900) break;
	}
	for (const FCand& Cd : Spots)
	{
		const double X = Cd.X, Y = Cd.Y;
		++Tried;
		// (its 60 m round on a 6 m grid, the water's mask 12 m beyond)
		const int32 Ng = 21, Mg = 2, Nw = Ng + 2 * Mg;
		TArray<uint8> Wet; Wet.SetNumZeroed(Nw * Nw);
		for (int32 I = 0; I < Nw; ++I)
			for (int32 J = 0; J < Nw; ++J)
			{
				FRDWSample Q; W.Sample(X - 60.0 + (I - Mg) * 6.0, Y - 60.0 + (J - Mg) * 6.0, Q, false);
				Wet[I * Nw + J] = Q.WaterKind != 0 && Q.WaterKind != 1 ? 1 : 0;
			}
		int32 Land = 0, Near = 0, Steep = 0;
		for (int32 I = 0; I < Ng; ++I)
			for (int32 J = 0; J < Ng; ++J)
			{
				if (FMath::Square(I - 10) + FMath::Square(J - 10) > 100) continue;
				if (Wet[(I + Mg) * Nw + (J + Mg)]) continue;
				++Land;
				bool bNear = false;
				for (int32 Di = -Mg; Di <= Mg && !bNear; ++Di) for (int32 Dj = -Mg; Dj <= Mg && !bNear; ++Dj) if (Wet[(I + Mg + Di) * Nw + (J + Mg + Dj)]) bNear = true;
				if (bNear) ++Near;
				else if (RDL28kSlope(W, X - 60.0 + I * 6.0, Y - 60.0 + J * 6.0) >= SteepDeg) ++Steep;
			}
		if (Land == 0) continue;
		const double Fn = (double)Near / Land, Fs = (double)Steep / Land;
		const FString Line = FString::Printf(TEXT("%.1f|%.1f|%.3f|%.3f|%d|%.3f"), X, Y, Fn, Fs, Tried, Cd.Share);
		// (round r15a: the first with both kinds of ground at 0.06 of the land stood at a share of 0.72 and its steep ground was
		// 0.026 ha of the test's 0.05: both 0.12 of the land, the first at a share of 0.85 or more taken, else the highest share)
		if (Fn >= 0.12 && Fs >= 0.12)
		{
			if (Cd.Share >= 0.85f) return TEXT("ok|") + Line;
			if (Cd.Share > OkShare) { OkShare = Cd.Share; OkS = TEXT("ok|") + Line; }
		}
		// (the best: both kinds of ground first, then either, then the share)
		const double Score = 4.0 * FMath::Min(Fn, Fs) + FMath::Max(Fn, Fs) + 0.5 * Cd.Share;
		if (Score > Best) { Best = Score; BestS = TEXT("best|") + Line; }
	}
	if (!OkS.IsEmpty()) return OkS;
	if (Best < 0.0 && TopShare > 0.0) return FString::Printf(TEXT("none|%.1f|%.1f|top share %.3f"), TopAt.X, TopAt.Y, TopShare);
	return BestS;
}

// ---- RDWildProbe's -Jungle28 (RDWildProbe.cpp): the table without the PR (its dressing taken out, its stand-ins made plain), for the
// probe's second world
void RDWildJungle28OldTable(TArray<FRDWildBiome>& Table, int32& Dressed, int32& Standins)
{
	Dressed = 0; Standins = 0;
	for (FRDWildBiome& B : Table)
	{
		TArray<FRDWildFoliage> Keep;
		for (FRDWildFoliage& F : B.Foliage)
		{
			if (F.Jungle28 == 1) { ++Dressed; continue; }
			if (F.Jungle28 == 2) ++Standins;
			F.Jungle28 = 0; F.JungleLayer28 = NAME_None; Keep.Add(F);
		}
		B.Foliage = MoveTemp(Keep);
	}
}

// the jungle's square round a jungle point nearest (X, Y), its chunks computed on the workers four ways with rd.Jungle28 0 (W, the level's
// table, and Wold, the table without the PR, each with rd.WildLayers28 0 and 1: the same instances both ways, or the switch's 0 is not PR
// 4's jungle) and once with 1; the dressing's layers counted a hectare of the square and of its classes (near water, steep, the rest), and
// the workers' times
bool RDWildJungle28Probe(const FRDWildWorld& W, const FRDWildWorld& Wold, double X, double Y, double Half, double ChunkM, double StepM, float SteepDeg, FString& Out)
{
	const TArray<FRDWildBiome>& Biomes = W.Biomes;
	const TArray<FRDWildBiome>& Old = Wold.Biomes;
	const int32 Jb = Biomes.IndexOfByPredicate([](const FRDWildBiome& B) { return B.Name.Equals(TEXT("jungles"), ESearchCase::IgnoreCase); });
	if (Jb < 0) { Out += TEXT("jungle28|no jungles\n"); return false; }
	int32 Dressed = 0, Standins = 0;
	for (const FRDWildFoliage& F : Biomes[Jb].Foliage) { if (F.Jungle28 == 1) ++Dressed; else if (F.Jungle28 == 2) ++Standins; }
	Out += FString::Printf(TEXT("jungle28|entries %d dressed %d stand-ins\n"), Dressed, Standins);
	// (its point: a sample of the jungles at 0.85 or more, dry and off roads, on rings round X, Y)
	bool bFound = false; double Px = X, Py = Y;
	for (int32 Ring = 0; Ring <= 120 && !bFound; ++Ring)
		for (int32 Q = 0; Q < FMath::Max(1, Ring * 8) && !bFound; ++Q)
		{
			const double A = 2.0 * UE_DOUBLE_PI * Q / FMath::Max(1, Ring * 8), Rm = Ring * 1000.0;
			FRDWSample S; W.Sample(X + Rm * FMath::Cos(A), Y + Rm * FMath::Sin(A), S, true, 2.f);
			if (S.Biome == Jb && S.W1 >= 0.85f && !S.WaterKind && S.Road < 0.05f) { Px = X + Rm * FMath::Cos(A); Py = Y + Rm * FMath::Sin(A); bFound = true; }
		}
	if (!bFound) { Out += TEXT("jungle28|no point within 120 km\n"); return false; }
	const int32 C0x = FMath::FloorToInt((Px - Half) / ChunkM), C0y = FMath::FloorToInt((Py - Half) / ChunkM);
	const int32 Nc = FMath::Max(1, FMath::CeilToInt(2.0 * Half / ChunkM));
	const TSharedPtr<const FRDWLayers28, ESPMode::ThreadSafe> TNew = RDWildLayers28Build(Biomes, 1), TOld = RDWildLayers28Build(Old, 2);
	struct FRun { const TCHAR* Name; int32 Layers; int32 Jungle; bool bOld; };
	const FRun Runs[5] = { { TEXT("now0_l0"), 0, 0, false }, { TEXT("old_l0"), 0, 0, true }, { TEXT("now0_l1"), 1, 0, false }, { TEXT("old_l1"), 1, 0, true }, { TEXT("now1_l1"), 1, 1, false } };
	TArray<FRDWChunkData> Res[5];
	uint32 Dig[5] = { 0, 0, 0, 0, 0 }; int32 Num[5] = { 0, 0, 0, 0, 0 }; double Ms[5] = { 0, 0, 0, 0, 0 };
	for (int32 R = 0; R < 5; ++R)
	{
		// (the old table's world for the old runs: the chunks read their entries through the world's biomes)
		const FRDWildWorld& Wr = Runs[R].bOld ? Wold : W;
		Res[R].SetNum(Nc * Nc);
		const double T0 = FPlatformTime::Seconds();
		ParallelFor(Nc * Nc, [&](int32 K)
		{
			FRDWChunkData& D = Res[R][K];
			D.Coord = FIntPoint(C0x + K / Nc, C0y + K % Nc); D.ChunkM = ChunkM; D.StepM = StepM; D.bCollision = false;
			D.Layers28 = Runs[R].Layers; D.Rules28 = Runs[R].Layers ? (Runs[R].bOld ? TOld : TNew) : TSharedPtr<const FRDWLayers28, ESPMode::ThreadSafe>();
			D.Trails28 = 1; D.Jungle28 = Runs[R].Jungle;
			RDWildComputeChunk(Wr, D);
		});
		Ms[R] = (FPlatformTime::Seconds() - T0) * 1000.0;
		// (a digest of every instance (its mesh, place, scale), in order; the entries by mesh so the two tables' indices do not matter)
		const TArray<FRDWildBiome>& Tb = Runs[R].bOld ? Old : Biomes;
		for (const FRDWChunkData& D : Res[R])
			for (const FRDWChunkData::FInst& In : D.Inst)
			{
				const UStaticMesh* M = Tb.IsValidIndex(In.Biome) && Tb[In.Biome].Foliage.IsValidIndex(In.Foliage) ? Tb[In.Biome].Foliage[In.Foliage].Mesh.Get() : nullptr;
				const uint32 Mh = M ? FCrc::StrCrc32(*M->GetPathName()) : 0u;
				for (const FTransform& T : In.X)
				{
					const FVector L = T.GetLocation();
					const int32 V[6] = { (int32)Mh, In.Biome, FMath::RoundToInt(L.X), FMath::RoundToInt(L.Y), FMath::RoundToInt(L.Z), FMath::RoundToInt(T.GetScale3D().Z * 1000.f) };
					Dig[R] = FCrc::MemCrc32(V, sizeof(V), Dig[R]); ++Num[R];
				}
			}
	}
	Out += FString::Printf(TEXT("square|at %.0f %.0f|%d chunks|ms %.0f %.0f %.0f %.0f %.0f\n"), Px, Py, Nc * Nc, Ms[0], Ms[1], Ms[2], Ms[3], Ms[4]);
	for (int32 R = 0; R < 5; ++R) Out += FString::Printf(TEXT("run|%s|%08x|%d\n"), Runs[R].Name, Dig[R], Num[R]);
	Out += FString::Printf(TEXT("off_is_pr4|layers0 %d|layers1 %d\n"), Dig[0] == Dig[1] && Num[0] == Num[1] ? 1 : 0, Dig[2] == Dig[3] && Num[2] == Num[3] ? 1 : 0);
	// ---- the switch's 1: the layers a hectare, and by the ground's classes (the world's functions on a 4 m grid of the square)
	const double Sx0 = C0x * ChunkM, Sy0 = C0y * ChunkM, Side = Nc * ChunkM, G = 4.0;
	const int32 Ng = FMath::FloorToInt(Side / G);
	TArray<uint8> Wet; Wet.SetNumZeroed(Ng * Ng);
	ParallelFor(Ng, [&](int32 I) { for (int32 J = 0; J < Ng; ++J) { FRDWSample S; W.Sample(Sx0 + (I + 0.5) * G, Sy0 + (J + 0.5) * G, S, false); Wet[I * Ng + J] = S.WaterKind != 0 ? 1 : 0; } });
	TArray<uint8> Cls; Cls.SetNumZeroed(Ng * Ng);          // (1 water, 2 near water (within 12 m), 3 steep, 4 the rest)
	ParallelFor(Ng, [&](int32 I)
	{
		for (int32 J = 0; J < Ng; ++J)
		{
			if (Wet[I * Ng + J]) { Cls[I * Ng + J] = 1; continue; }
			bool bNear = false;
			for (int32 Di = -3; Di <= 3 && !bNear; ++Di) for (int32 Dj = -3; Dj <= 3 && !bNear; ++Dj)
			{
				const int32 Ii = I + Di, Jj = J + Dj;
				if (Ii >= 0 && Jj >= 0 && Ii < Ng && Jj < Ng && Wet[Ii * Ng + Jj]) bNear = true;
			}
			Cls[I * Ng + J] = bNear ? 2 : (RDL28kSlope(W, Sx0 + (I + 0.5) * G, Sy0 + (J + 0.5) * G) >= SteepDeg ? 3 : 4);
		}
	});
	double Area[5] = { 0, 0, 0, 0, 0 };
	for (uint8 C : Cls) Area[C] += G * G / 10000.0;
	Out += FString::Printf(TEXT("area|land %.2f ha|near water %.2f|steep %.2f|rest %.2f|water %.2f\n"), Area[2] + Area[3] + Area[4], Area[2], Area[3], Area[4], Area[1]);
	TMap<FName, TArray<int32>> By;
	for (const FRDWChunkData& D : Res[4])
		for (const FRDWChunkData::FInst& In : D.Inst)
		{
			if (In.Biome != Jb || !Biomes[Jb].Foliage.IsValidIndex(In.Foliage)) continue;
			const FRDWildFoliage& F = Biomes[Jb].Foliage[In.Foliage];
			const FName L = F.Jungle28 == 1 ? (F.JungleLayer28.IsNone() ? FName(*F.Kind) : F.JungleLayer28) : F.Jungle28 == 2 ? FName(TEXT("standin")) : FName(*(TEXT("pr4_") + F.Kind));
			TArray<int32>& Row = By.FindOrAdd(L); if (Row.Num() == 0) Row.SetNumZeroed(4);
			for (const FTransform& T : In.X)
			{
				const double Wx = D.Coord.X * ChunkM + T.GetLocation().X / 100.0, Wy = D.Coord.Y * ChunkM + T.GetLocation().Y / 100.0;
				const int32 I = FMath::Clamp(FMath::FloorToInt((Wx - Sx0) / G), 0, Ng - 1), J = FMath::Clamp(FMath::FloorToInt((Wy - Sy0) / G), 0, Ng - 1);
				++Row[0];
				const uint8 C = Cls[I * Ng + J];
				if (C >= 2) ++Row[C - 1];
			}
		}
	auto Per = [](int32 N, double Ha) { return Ha > 1e-4 ? N / Ha : 0.0; };
	for (const TPair<FName, TArray<int32>>& Kv : By)
		Out += FString::Printf(TEXT("layer|%s|%d|%.1f/ha|near water %.1f|steep %.1f|rest %.1f\n"), *Kv.Key.ToString(), Kv.Value[0], Per(Kv.Value[0], Area[2] + Area[3] + Area[4]),
			Per(Kv.Value[1], Area[2]), Per(Kv.Value[2], Area[3]), Per(Kv.Value[3], Area[4]));
	UE_LOG(LogRDList28k, Display, TEXT("RDJUNGLE28 probe: %d dressed, %d stand-ins; off is PR 4's: %s / %s; worker ms off %.0f on %.0f"), Dressed, Standins,
		Dig[0] == Dig[1] ? TEXT("yes") : TEXT("NO"), Dig[2] == Dig[3] ? TEXT("yes") : TEXT("NO"), Ms[2], Ms[4]);
	return Dig[0] == Dig[1] && Dig[2] == Dig[3];
}
