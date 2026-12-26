// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 11: the marshes wet, and Nature
// Water FX. "marshes do not appear to wet at all, they should have more wet spots and places that are still water"; "import the water
// effects in the Nature Water FX pack into the game for all water/wet areas".
//   - The world (rd.Marsh29, read when the wilds' world is made: FRDWildWorld::bMarsh29; the save's WorldVersion 8, a save of 7 or less
//     loads at Brokenspire as list 14's did): the marshes' pools (MarshPools29) in the walked ground (LandHeight, so roads, rivers and
//     the collision follow) and the drawn (Sample): a noise of 120 m with a ragged 26 m edge, still water where it is low (its face 10 cm
//     under the land round it, its floor down to 1.1 m: she wades, never swims), from 0.3 of the marsh shapes' blend (list 28's started
//     at 0.45 and dipped the drawn ground only, so its few pools stood under the walked ground). Wet spots between the pools (a 14 m
//     noise's highs) and the pools' rims: FRDWSample::Marsh29, read by the ground's wet layer (RDList28d.cpp) and the "marsh" decals
//     (RDList28e.cpp, layers28.json's rows). The reeds and lilies at the pools' edges are the chunks' own near-water rule (biomes.json's
//     'w' and 'W' entries): more pools, more banks.
//   - The pack's effects (rd.WaterFx29, live; 978 water copies the pack into Content/NatureWaterFX, compiles its systems and writes them
//     here): a splash where she (RDWild11.cpp), a monster or the horse comes into water; her wake and the horse's while they move in it;
//     a stream on each steep run of a river (12 m runs, WaterStreamSlope29) and a fall where a river drops WaterFallDrop29 in a run; the
//     hot springs' steam; the rain's impacts on the water round her (the harbour, lakes, rivers, ponds and the marsh pools) while it
//     rains; a spray over the cities' fountains (Vel Morrath's and Heaven's). All near her (WaterFxReach29), capped by kind (the fountains
//     by rd.WaterFountainMax29), from a pool of components: one no longer wanted is deactivated and its particles die out, a component is
//     taken again only once its system has ended, and one playing keeps its place until a newcomer is 15 % nearer (the review of PR #283);
//     the splashes and the rain's impacts are Niagara's own pool's, each played to its end.
//   - The review of PR #283: a save records the world it was made in (version 8 with the pools, 7 without: URDSaveGame::WorldVersionFor29),
//     and the test's SetMarsh29World flips the flag only once no chunk, regrid or far land job is in flight (TryFlipMarsh29).
//   - NOT DONE (item 8 of the plan's review): the wells (still water: the pack has no system for it), the dungeons' fountain rooms
//     (their heal, speed and mana fountains keep their own effects, Mistward2), the sewers' channels and the caves' flooded tunnels
//     (other levels, with no water face the generator records to lay an effect on).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "RD/RDMonster.h"
#include "RD/RDHorse.h"
#include "RD/RDSave.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "HAL/IConsoleManager.h"
#include "Async/ParallelFor.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList29j, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDMarsh29(TEXT("rd.Marsh29"), 1,
		TEXT("The marshes' pools of the list of 2026-12-17 (wider, deeper, in the walked ground; their wet spots) when the wilds' world is made (1), or list 28's marshes (0: the world as before; read at the world's making)"));
	TAutoConsoleVariable<int32> CVarRDWaterFx29(TEXT("rd.WaterFx29"), 1,
		TEXT("Nature Water FX's effects at the wilds' water: splashes, wakes, streams, falls, steam, rain impacts, fountains (1), or none (0)"));
	TAutoConsoleVariable<int32> CVarRDWaterFountainMax29(TEXT("rd.WaterFountainMax29"), 4,
		TEXT("The cities' fountains' sprays playing at once near her, the nearest (as the rivers', springs' and rain's are capped; the review of PR #283)"));

	// (2026-12-23, TODO.md's marshes' cost: her splash, 20 s after she had come into the wetlands' water and stood still, was still playing, its
	// refraction and its spray 5.1 ms of the GPU's 30 ms frame at 4K: the pack's systems loop, and nothing had ever told one to stop)
	TAutoConsoleVariable<float> CVarRDWaterFxEnd31(TEXT("rd.WaterFxEnd31"), 1.5f,
		TEXT("Seconds a splash and a raindrop's ring of Nature Water FX play before they are told to end (their drops live out their own time). 0: never told, as before."));

	thread_local int32 GRDL29jNoMarsh = 0;

	constexpr float RDL29jPoolThr = -0.05f;          // (the pools' noise under this is still water: about a third of a whole marsh)
	constexpr int32 RDL29jPoolMax = 48;               // (the pool's components at most)
	constexpr float RDL29jRunM = 12.f;                // (a river's run: a fall's drop and a stream's slope are read over it)
	constexpr double RDL29jHyst = 1.15;               // (the review of PR #283: one playing keeps its place until a newcomer is this much nearer, or it is this much past the reach)

	const FName RDL29jStream(TEXT("stream")), RDL29jFall(TEXT("fall")), RDL29jSteam(TEXT("steam")), RDL29jRain(TEXT("rain")), RDL29jFountain(TEXT("fountain"));
	const FName RDL29jWake(TEXT("wake")), RDL29jWakeHorse(TEXT("wake_horse")), RDL29jSplash(TEXT("splash"));

	float RDL29jSmooth(float A, float B, float X) { const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return T * T * (3.f - 2.f * T); }

	/** a spot's key: its kind (1 to 255) and two numbers; never 0 */
	uint64 RDL29jKey(uint32 Kind, uint32 A, uint32 B) { return ((uint64)(Kind & 0xFF) << 56) | (((uint64)A & 0xFFFFFFFull) << 28) | ((uint64)B & 0xFFFFFFFull); }

	/** an effect wanted this tick */
	struct FRDL29jWant
	{
		FName Kind; uint64 Key = 0; FVector P = FVector::ZeroVector; float Yaw = 0.f; float Scale = 1.f; UNiagaraSystem* Sys = nullptr; double D2 = 0.0;
	};

	/** the nearest N of a kind (by D2) kept; one playing now (Live) counts as RDL29jHyst times nearer, so two near the cap's edge do not swap
	 *  at every look (the review of PR #283) */
	void RDL29jCap(TArray<FRDL29jWant>& A, int32 N, const TSet<uint64>& Live)
	{
		auto Eff = [&Live](const FRDL29jWant& X) { return Live.Contains(X.Key) ? X.D2 / (RDL29jHyst * RDL29jHyst) : X.D2; };
		A.Sort([&Eff](const FRDL29jWant& Xa, const FRDL29jWant& Xb) { return Eff(Xa) < Eff(Xb); });
		if (A.Num() > FMath::Max(0, N)) A.SetNum(FMath::Max(0, N));
	}

	/** within the reach (D2 in square metres); one playing now kept to RDL29jHyst times the reach */
	bool RDL29jInReach(uint64 Key, double D2, double Reach, const TSet<uint64>& Live)
	{
		const double R = Live.Contains(Key) ? Reach * RDL29jHyst : Reach;
		return D2 <= R * R;
	}

	/** a rain impact spawned from Niagara's pool still ours: alive, of the rain's system, where it was put (the pool gives a finished one to
	 *  any other spawn) */
	UNiagaraComponent* RDL29jRainOurs(const TWeakObjectPtr<UNiagaraComponent>& Cw, const FVector& At, const UNiagaraSystem* Sys)
	{
		UNiagaraComponent* C = Cw.Get();
		if (!C || !Sys || !C->IsActive() || C->GetAsset() != Sys || FVector::DistSquared(C->GetComponentLocation(), At) > 4.0) return nullptr;
		return C;
	}

	/** a river's runs from its first point (the same windows at every call: the keys stay): each run's first and last point, length and
	 *  drop (m). The river's last run shorter than half a run is merged into the run before it, or left out where it is the river's only
	 *  one (the review of PR #283: a few metres' leftover passed the slope test on a small drop) */
	template <typename F> void RDL29jRuns(const FRDWildWorld::FRiver& R, F&& Fn)
	{
		const int32 Np = R.P.Num();
		int32 I = 0, Pi = -1, Pj = -1;
		double Pl = 0.0;
		while (I + 1 < Np)
		{
			double L = 0.0; int32 J = I;
			while (J + 1 < Np && L < RDL29jRunM) { L += FVector2D::Distance(R.P[J], R.P[J + 1]); ++J; }
			if (J == I || L < 0.5) break;
			if (J + 1 >= Np && L < 0.5 * RDL29jRunM)
			{
				if (Pi >= 0) { Pj = J; Pl += L; }
				break;
			}
			if (Pi >= 0) Fn(Pi, Pj, Pl, R.S[Pi] - R.S[Pj]);
			Pi = I; Pj = J; Pl = L;
			I = J;
		}
		if (Pi >= 0) Fn(Pi, Pj, Pl, R.S[Pi] - R.S[Pj]);
	}
}

// ================================================================================================ the world's side
FRDWNoMarsh29::FRDWNoMarsh29() { ++GRDL29jNoMarsh; }
FRDWNoMarsh29::~FRDWNoMarsh29() { --GRDL29jNoMarsh; }
bool FRDWNoMarsh29::On() { return GRDL29jNoMarsh > 0; }

int32 RDWildMarsh29Switch() { return CVarRDMarsh29.GetValueOnAnyThread(); }
int32 RDWildWaterFx29Switch() { return CVarRDWaterFx29.GetValueOnAnyThread(); }

bool FRDWildWorld::Marsh29On() const { return bMarsh29 && GRDL29jNoMarsh == 0; }

float FRDWildWorld::MarshPools29(double X, double Y, float Marsh, float H, float* OutWater, float* OutWet) const
{
	if (OutWater) *OutWater = -1e9f;
	if (OutWet) *OutWet = 0.f;
	// (the marsh's share: from 0.3 of the blend, whole from 0.65; none on the beach's last metre over the sea)
	const float M = RDL29jSmooth(0.3f, 0.65f, Marsh) * RDL29jSmooth(0.6f, 1.2f, H);
	if (M <= 0.f) return H;
	// (the pools: a noise of 120 m with a ragged edge of 26 m, still water where it is low)
	const float Pn = Fbm(X, Y, 1.0 / 120.0, 3, Seed + 2901u) + 0.3f * Fbm(X, Y, 1.0 / 26.0, 2, Seed + 2902u);
	// (wet spots between them: a 14 m noise's highs, about a quarter of the ground, at most 0.65)
	float Wet = 0.65f * RDL29jSmooth(0.12f, 0.32f, Fbm(X, Y, 1.0 / 14.0, 2, Seed + 2903u));
	if (Pn < RDL29jPoolThr + 0.12f)
	{
		// (the rim wet; the floor 0.25 m down at the edge, down to 1.1 m in the middle (wading: the swim starts at SwimDepth's 1.2 m))
		Wet = FMath::Max(Wet, RDL29jSmooth(RDL29jPoolThr + 0.12f, RDL29jPoolThr + 0.02f, Pn));
		const float Dip = 0.25f * RDL29jSmooth(RDL29jPoolThr + 0.05f, RDL29jPoolThr, Pn) + 0.85f * RDL29jSmooth(RDL29jPoolThr, RDL29jPoolThr - 0.22f, Pn);
		const float Base = H;
		H -= Dip * M;
		// (the face 10 cm under the land round it: water only where the floor lies 2 cm or more under it)
		if (OutWater && Base - 0.1f > H + 0.02f) *OutWater = Base - 0.1f;
	}
	if (OutWet) *OutWet = FMath::Clamp(Wet * M, 0.f, 1.f);
	return H;
}

// ================================================================================================ the probe (RDWildProbe -Marsh29)
bool RDWildMarsh29Probe(const FRDWildWorld& Wn, const FRDWildWorld& Wo, int32 Squares, double HalfM, double StepM, FString& Txt)
{
	if (!Wn.bReady || !Wo.bReady) return false;
	StepM = FMath::Max(1.0, StepM);
	const int32 N = FMath::FloorToInt(2.0 * HalfM / StepM) + 1;
	for (int32 Bk = 0; Bk < Wn.Biomes.Num(); ++Bk)
	{
		if (Wn.Biomes[Bk].Shape != ERDWShape::Marsh) continue;
		// (the biome's cells away from the towns and the coast, in a hashed order)
		TArray<TPair<uint32, FVector2D>> Sites;
		for (int32 K = 0; K < Wn.CellBiome.Num(); ++K)
		{
			if (Wn.CellBiome[K] != Bk) continue;
			const FVector2D& S = Wn.CellSite[K];
			double Dt; Wn.NearestTown(S.X, S.Y, Dt);
			if (Dt < 3000.0 || Wn.Continent(S.X, S.Y) < 0.05f) continue;
			Sites.Add(TPair<uint32, FVector2D>(FRDWildWorld::Hash(K, 29, Wn.Seed + 2904u), S));
		}
		Sites.Sort([](const TPair<uint32, FVector2D>& A, const TPair<uint32, FVector2D>& B) { return A.Key < B.Key; });
		if (Sites.Num() > Squares) Sites.SetNum(Squares);
		// (each world's sums over the squares: marsh samples, water, pools, wet 0.3 or more, wet sum, the deepest pool, the walked
		// less the drawn at its largest, the largest step between neighbours)
		double Sum[2][8] = {};
		for (const TPair<uint32, FVector2D>& St : Sites)
		{
			const FVector2D C = St.Value;
			double Sq[2][8] = {};
			for (int32 Wi = 0; Wi < 2; ++Wi)
			{
				const FRDWildWorld& W = Wi == 0 ? Wn : Wo;
				TArray<float> Hs; Hs.SetNumZeroed(N * N);
				TArray<double> Part; Part.SetNumZeroed(N * 8);
				ParallelFor(N, [&](int32 I)
				{
					double* Pp = &Part[I * 8];
					for (int32 J = 0; J < N; ++J)
					{
						const double X = C.X - HalfM + I * StepM, Y = C.Y - HalfM + J * StepM;
						FRDWSample S; W.Sample(X, Y, S, true);
						Hs[I * N + J] = S.H;
						if (!W.Biomes.IsValidIndex(S.Biome) || W.Biomes[S.Biome].Shape != ERDWShape::Marsh) continue;
						Pp[0] += 1.0;
						const bool bWater = S.WaterKind != 0 && S.Water > S.H + 0.05f;
						if (bWater) Pp[1] += 1.0;
						if (bWater && S.WaterKind == 5) { Pp[2] += 1.0; Pp[5] = FMath::Max(Pp[5], (double)(S.Water - S.H)); }
						if (S.Marsh29 >= 0.3f) Pp[3] += 1.0;
						Pp[4] += S.Marsh29;
						// (the walked ground against the drawn, every fourth sample: the pools in both)
						if (((I + J) & 3) == 0) Pp[6] = FMath::Max(Pp[6], (double)FMath::Abs(W.Height(X, Y) - S.H));
					}
				});
				for (int32 I = 0; I < N; ++I)
					for (int32 Q = 0; Q < 8; ++Q)
						Sq[Wi][Q] = (Q == 5 || Q == 6) ? FMath::Max(Sq[Wi][Q], Part[I * 8 + Q]) : Sq[Wi][Q] + Part[I * 8 + Q];
				for (int32 I = 0; I + 1 < N; ++I)
					for (int32 J = 0; J + 1 < N; ++J)
						Sq[Wi][7] = FMath::Max(Sq[Wi][7], (double)FMath::Max(FMath::Abs(Hs[(I + 1) * N + J] - Hs[I * N + J]), FMath::Abs(Hs[I * N + J + 1] - Hs[I * N + J])));
				for (int32 Q = 0; Q < 8; ++Q) Sum[Wi][Q] = (Q >= 5) ? FMath::Max(Sum[Wi][Q], Sq[Wi][Q]) : Sum[Wi][Q] + Sq[Wi][Q];
			}
			auto Sh = [](const double* A, int32 Q) { return A[0] > 0.0 ? A[Q] / A[0] : 0.0; };
			Txt += FString::Printf(TEXT("marsh29|%s|%.0f|%.0f|%.0f|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%.3f|%.3f|%.2f|%.2f|%.3f|%.3f|%.3f\n"), *Wn.Biomes[Bk].Name, C.X, C.Y, Sq[0][0],
				Sh(Sq[0], 1), Sh(Sq[1], 1), Sh(Sq[0], 2), Sh(Sq[1], 2), Sh(Sq[0], 3), Sh(Sq[1], 3), Sh(Sq[0], 4), Sh(Sq[1], 4), Sq[0][5], Sq[1][5], Sq[0][6], Sq[0][7], Sq[1][7]);
		}
		auto Sh = [](const double* A, int32 Q) { return A[0] > 0.0 ? A[Q] / A[0] : 0.0; };
		Txt += FString::Printf(TEXT("marsh29sum|%s|%d|%.0f|%.4f|%.4f|%.4f|%.4f|%.4f|%.4f|%.3f|%.3f|%.2f|%.2f|%.3f|%.3f|%.3f\n"), *Wn.Biomes[Bk].Name, Sites.Num(), Sum[0][0],
			Sh(Sum[0], 1), Sh(Sum[1], 1), Sh(Sum[0], 2), Sh(Sum[1], 2), Sh(Sum[0], 3), Sh(Sum[1], 3), Sh(Sum[0], 4), Sh(Sum[1], 4), Sum[0][5], Sum[1][5], Sum[0][6], Sum[0][7], Sum[1][7]);
		UE_LOG(LogRDList29j, Display, TEXT("RDWILDPROBE marsh29 %s: %d squares, water %.1f %% (before %.1f %%), pools %.1f %% (before %.1f %%), wet %.1f %% (before %.1f %%), deepest %.2f m (before %.2f), walked less drawn %.3f m"),
			*Wn.Biomes[Bk].Name, Sites.Num(), 100.0 * Sh(Sum[0], 1), 100.0 * Sh(Sum[1], 1), 100.0 * Sh(Sum[0], 2), 100.0 * Sh(Sum[1], 2), 100.0 * Sh(Sum[0], 3), 100.0 * Sh(Sum[1], 3), Sum[0][5], Sum[1][5], Sum[0][6]);
	}
	Txt = TEXT("# marsh29|biome|x|y|marsh samples|water on|water off|pools on|pools off|wet on|wet off|wet mean on|wet mean off|deepest on|deepest off|walked-drawn on|largest step on|largest step off\n") + Txt;
	return true;
}

// ================================================================================================ the effects
void ARDDungeonGenerator::WaterFxSplash29(const FVector& At, float Hard, bool bBig, FName Who)
{
	if (RDWildWaterFx29Switch() == 0 || !GetWorld()) return;
	UNiagaraSystem* Sys = ((bBig || Hard > 0.6f) && WaterSplashBig29) ? WaterSplashBig29.Get() : WaterSplash29.Get();
	if (!Sys) return;
	const float Now = GetWorld()->GetTimeSeconds();
	// (six a second at most, none farther than 60 m from her)
	if (const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0); P && FVector::Dist2D(P->GetActorLocation(), At) > 6000.f) return;
	int32 Recent = 0;
	for (const FRDSplash29& S : WaterSplashes29) if (Now - S.T < 1.f) ++Recent;
	if (Recent >= 6) return;
	UNiagaraComponent* C31 = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Sys, At + FVector(0.f, 0.f, 2.f), FRotator::ZeroRotator, FVector(WaterSplashScale29 * (0.8f + 0.6f * FMath::Clamp(Hard, 0.f, 1.f))),
		true, true, ENCPoolMethod::AutoRelease, true);
	++WaterFxMade29.FindOrAdd(RDL29jSplash);
	WaterSplashes29.Add({ Who, At, Now, C31 });
	if (WaterSplashes29.Num() > 16) WaterSplashes29.RemoveAt(0);
}

void ARDDungeonGenerator::TickWaterFx29(float Dt, const FVector& Her)
{
	UWorld* Wd = GetWorld();
	if (!Wd || !Wild.IsValid()) return;
	const bool bOn = RDWildWaterFx29Switch() != 0;
	const FRDWildWorld& W = *Wild;
	// ---- the wakes, each frame: hers while she moves in the water, the horse's while it does
	auto Wake = [&](TObjectPtr<UNiagaraComponent>& C, UNiagaraSystem* Sys, bool bWant, const FVector& At, float Yaw, float Scale, FName Kind)
	{
		if (!bWant || !Sys) { if (C && C->IsActive()) C->Deactivate(); return; }
		if (!C)
		{
			C = NewObject<UNiagaraComponent>(this, NAME_None, RF_Transient);
			if (USceneComponent* Root = GetRootComponent()) C->SetupAttachment(Root);
			C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true);
			C->SetAutoActivate(false);
			C->ComponentTags.Add(TEXT("rd_waterfx29"));
			C->RegisterComponent();
		}
		if (C->GetAsset() != Sys) C->SetAsset(Sys);
		C->SetWorldLocationAndRotation(At, FRotator(0.f, Yaw, 0.f));
		C->SetWorldScale3D(FVector(Scale));
		if (!C->IsActive()) { C->SetVisibility(true); C->Activate(true); ++WaterFxMade29.FindOrAdd(Kind); }
	};
	{
		const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
		float Fz = 0.f;
		const FVector V = P ? P->GetVelocity() : FVector::ZeroVector;
		const bool bWant = bOn && P && bInWater && !bMounted && V.Size2D() > 80.f && WaterFaceAt(Her, Fz);
		Wake(WaterWakeComp29, WaterWake29, bWant, FVector(Her.X, Her.Y, Fz + 2.f), V.Rotation().Yaw, WaterWakeScale29, RDL29jWake);
	}
	if (Horse)
	{
		const FVector Hp = Horse->GetActorLocation();
		const FVector Hv = Dt > 0.f && !HorseWas29.IsZero() ? (Hp - HorseWas29) / Dt : FVector::ZeroVector;
		HorseWas29 = Hp;
		float Fz = 0.f;
		const bool bIn = WaterFaceAt(Hp, Fz) && Hp.Z - 60.f < Fz && Hp.Z > Fz - 400.f;          // (its root at its hooves: in once they are under the face)
		if (bOn && bIn && !bHorseWet29 && Hv.Size2D() > 50.f) WaterFxSplash29(FVector(Hp.X, Hp.Y, Fz), FMath::Clamp(-Hv.Z / 600.f, 0.f, 1.f), true, TEXT("horse"));
		bHorseWet29 = bIn;
		Wake(WaterWakeHorseComp29, WaterWakeHorse29 ? WaterWakeHorse29.Get() : WaterWake29.Get(), bOn && bIn && Hv.Size2D() > 100.f, FVector(Hp.X, Hp.Y, Fz + 2.f), Hv.Rotation().Yaw, WaterWakeScale29 * 1.6f, RDL29jWakeHorse);
	}
	else { HorseWas29 = FVector::ZeroVector; bHorseWet29 = false; Wake(WaterWakeHorseComp29, nullptr, false, FVector::ZeroVector, 0.f, 1.f, RDL29jWakeHorse); }

	WaterFxClock29 -= Dt;
	if (WaterFxClock29 > 0.f) return;
	WaterFxClock29 = 0.35f;
	const float Now = Wd->GetTimeSeconds();
	// ---- the splashes and the rain's rings that have played long enough told to end (rd.WaterFxEnd31), while they are still ours
	if (const float End31 = CVarRDWaterFxEnd31.GetValueOnGameThread(); End31 > 0.f)
	{
		for (FRDSplash29& S : WaterSplashes29)
			if (!S.bLet && Now - S.T >= End31)
			{
				S.bLet = true;
				UNiagaraComponent* C = S.C.Get();
				if (C && C->IsActive() && (C->GetAsset() == WaterSplash29.Get() || C->GetAsset() == WaterSplashBig29.Get()) && FVector::DistSquared(C->GetComponentLocation(), S.At) < 25.0) C->Deactivate();
			}
		for (FRDRain29& Rw : WaterRainLive29)
			if (!Rw.bLet && Now - Rw.T >= End31) { Rw.bLet = true; if (UNiagaraComponent* C = RDL29jRainOurs(Rw.C, Rw.At, WaterRain29)) C->Deactivate(); }
	}
	TArray<FRDL29jWant> Want;
	WaterFxCand29.Reset();
	// (the review of PR #283: the keys playing now, kept a margin past the reach and the caps)
	TSet<uint64> Live;
	for (const uint64 Lk : WaterFxKey29) if (Lk != 0) Live.Add(Lk);
	if (bOn)
	{
		const FVector2D H2(Her.X / 100.0, Her.Y / 100.0);
		const double Reach = FMath::Clamp((double)WaterFxReach29, 20.0, 400.0);
		// ---- the monsters coming into the water near her: a splash each
		for (TActorIterator<ARDMonster> It(Wd); It; ++It)
		{
			ARDMonster* M = *It;
			if (!M || M->IsDead() || M->IsHidden() || FVector::Dist2D(M->GetActorLocation(), Her) > 6000.f) { if (M) MonstersWet29.Remove(TWeakObjectPtr<ARDMonster>(M)); continue; }
			const FVector L = M->GetActorLocation();
			const float Half = M->GetCapsuleComponent() ? M->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.f;
			float Fz = 0.f;
			const bool bIn = WaterFaceAt(L, Fz) && L.Z - Half < Fz - 5.f && L.Z - Half > Fz - 400.f;
			const TWeakObjectPtr<ARDMonster> Mw(M);
			const bool bWas = MonstersWet29.Contains(Mw);
			if (bIn && !bWas) { MonstersWet29.Add(Mw); WaterFxSplash29(FVector(L.X, L.Y, Fz), FMath::Clamp(-M->GetVelocity().Z / 600.f, 0.f, 1.f), Half > 150.f, TEXT("monster")); }
			else if (!bIn && bWas) MonstersWet29.Remove(Mw);
		}
		for (auto It = MonstersWet29.CreateIterator(); It; ++It) if (!It->IsValid()) It.RemoveCurrent();
		// ---- the rivers: a stream on each steep run, a fall where a run drops WaterFallDrop29 or more (the drawn water's face there)
		TArray<FRDL29jWant> Streams, Falls;
		for (int32 Ri = 0; Ri < W.Rivers.Num(); ++Ri)
		{
			const FRDWildWorld::FRiver& R = W.Rivers[Ri];
			if (!R.Box.ExpandBy(Reach * RDL29jHyst + 50.0).IsInside(H2)) continue;
			RDL29jRuns(R, [&](int32 I, int32 J, double L, float Drop)
			{
				const bool bFall = Drop >= WaterFallDrop29, bStream = !bFall && Drop / (float)L >= WaterStreamSlope29;
				if (!bFall && !bStream) return;
				const FVector2D Pt = bFall ? R.P[I] : (R.P[I] + R.P[J]) * 0.5;
				const double D2 = FVector2D::DistSquared(Pt, H2);
				const uint64 Kx = RDL29jKey(bFall ? 1 : 2, (uint32)Ri, (uint32)I);
				if (!RDL29jInReach(Kx, D2, Reach, Live)) return;
				const FVector Pw(Pt.X * 100.0, Pt.Y * 100.0, 0.0);
				if (IsInLoadedTown(Pw)) return;
				FRDWSample Q; W.Sample(Pt.X, Pt.Y, Q, true);
				if (Q.WaterKind == 0 || Q.Lava > 0.3f) return;
				const FVector2D Dir = (R.P[J] - R.P[I]).GetSafeNormal();
				FRDL29jWant Wn; Wn.D2 = D2; Wn.Key = Kx; Wn.P = FVector(Pw.X, Pw.Y, W.ToZ(Q.Water) + 3.f); Wn.Yaw = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
				const float Wm = R.W.IsValidIndex(I) ? R.W[I] : 8.f;
				if (bFall)
				{
					const bool bBig = WaterFallBig29 && (Wm > 20.f || Drop > 5.f);
					Wn.Kind = RDL29jFall; Wn.Sys = bBig ? WaterFallBig29.Get() : WaterFall29.Get();
					Wn.Scale = WaterFallScale29 * FMath::Clamp(FMath::Max(Wm / 10.f, Drop / 4.f), 0.6f, 3.f);
					if (Wn.Sys) Falls.Add(Wn);
				}
				else
				{
					Wn.Kind = RDL29jStream; Wn.Sys = WaterStream29.Get();
					Wn.Scale = WaterStreamScale29 * FMath::Clamp(Wm / 8.f, 0.5f, 2.5f);
					if (Wn.Sys) Streams.Add(Wn);
				}
			});
		}
		WaterFxCand29.Add(RDL29jFall, Falls.Num()); WaterFxCand29.Add(RDL29jStream, Streams.Num());
		RDL29jCap(Falls, WaterFallMax29, Live); RDL29jCap(Streams, WaterStreamMax29, Live);
		Want.Append(Falls); Want.Append(Streams);
		// ---- the hot springs' steam
		if (WaterSteam29)
		{
			TArray<FRDL29jWant> Steam;
			for (int32 Pi = 0; Pi < W.Ponds.Num(); ++Pi)
			{
				const FRDWildWorld::FLake& Pd = W.Ponds[Pi];
				if (Pd.Kind != 6) continue;
				const double D2 = FVector2D::DistSquared(Pd.C, H2);
				const uint64 Kx = RDL29jKey(3, (uint32)Pi, 0);
				if (!RDL29jInReach(Kx, D2, Reach, Live)) continue;
				FRDL29jWant Wn; Wn.Kind = RDL29jSteam; Wn.Key = Kx; Wn.D2 = D2; Wn.Sys = WaterSteam29.Get();
				Wn.P = FVector(Pd.C.X * 100.0, Pd.C.Y * 100.0, W.ToZ(Pd.Level) + 20.f); Wn.Scale = WaterSteamScale29 * FMath::Clamp(Pd.R / 12.f, 0.7f, 2.5f);
				Steam.Add(Wn);
			}
			WaterFxCand29.Add(RDL29jSteam, Steam.Num());
			RDL29jCap(Steam, WaterSteamMax29, Live); Want.Append(Steam);
		}
		// ---- the cities' fountains (a town's TS_Fountain spots: Vel Morrath's and Heaven's), a spray over each near her, the nearest
		// rd.WaterFountainMax29 (the review of PR #283: they had no cap of their own)
		if (WaterFountain29)
			if (const ARDSection* S = GetSection(FIntPoint::ZeroValue))
			{
				const FRDPiece* Fp = nullptr;
				if (!S->Theme.IsNone()) Fp = Piece(FName(*(S->Theme.ToString() + TEXT(".Holy.Fountain"))));
				if (!Fp) Fp = Piece(TEXT("Holy.Fountain"));
				TArray<FRDL29jWant> Fountains;
				for (int32 Si = 0; Si < S->TownSpots.Num(); ++Si)
				{
					const ARDSection::FTownSpot& Sp = S->TownSpots[Si];
					if (Sp.Kind != TS_Fountain) continue;
					const double D2 = FVector::DistSquared2D(Sp.At, Her) / 1e4;
					const uint64 Kx = RDL29jKey(5, (uint32)Si, GetTypeHash(S->GetFName()) & 0xFFFFFFF);
					if (!RDL29jInReach(Kx, D2, Reach, Live)) continue;
					FRDL29jWant Wn; Wn.Kind = RDL29jFountain; Wn.Key = Kx; Wn.Sys = WaterFountain29.Get(); Wn.D2 = D2;
					Wn.P = Sp.At + FVector(0.f, 0.f, (Fp ? Fp->Size.Z : 200.f) * WaterFountainZ29); Wn.Yaw = Sp.Yaw; Wn.Scale = WaterFountainScale29;
					Fountains.Add(Wn);
				}
				WaterFxCand29.Add(RDL29jFountain, Fountains.Num());
				RDL29jCap(Fountains, CVarRDWaterFountainMax29.GetValueOnGameThread(), Live); Want.Append(Fountains);
			}
	}
	// ---- the rain's impacts on the water round her (the harbour's too: WaterFaceAt), each from Niagara's own pool and played to its end
	// (the review of PR #283: keyed by its 0.35 s slot, every look had let all of them go and cut each ring off), WaterRainMax29 a second
	if (bOn && WaterRain29 && SkyRain >= WaterRainMin29 && !bSkySnowing)
	{
		const float El = WaterRainT29 >= 0.f ? FMath::Clamp(Now - WaterRainT29, 0.f, 1.f) : 0.35f;
		WaterRainT29 = Now;
		const float PerS = (float)FMath::Max(0, WaterRainMax29);
		WaterRainCarry29 = FMath::Min(WaterRainCarry29 + PerS * El, FMath::Max(1.f, PerS));
		const int32 Due = FMath::FloorToInt(WaterRainCarry29);
		WaterRainCarry29 -= (float)Due;
		const int32 Slot = (int32)(++WaterRainSeq29 & 0x7FFFFFFF);
		const float Rr = FMath::Clamp(WaterRainReach29, 4.f, 80.f) * 100.f;
		int32 Got = 0;
		for (int32 K = 0; K < Due * 3 && Got < Due; ++K)
		{
			const float A = FRDWildWorld::Rand01(Slot, K, W.Seed + 2905u) * 2.f * PI, Rd = Rr * FMath::Sqrt(FRDWildWorld::Rand01(Slot, K, W.Seed + 2906u));
			const FVector Pr(Her.X + Rd * FMath::Cos(A), Her.Y + Rd * FMath::Sin(A), Her.Z);
			float Fz = 0.f;
			if (!WaterFaceAt(Pr, Fz)) continue;
			const FVector At(Pr.X, Pr.Y, Fz + 1.f);
			UNiagaraComponent* Rc = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, WaterRain29.Get(), At, FRotator::ZeroRotator, FVector(WaterRainScale29 * (0.7f + 0.6f * SkyRain)),
				true, true, ENCPoolMethod::AutoRelease, true);
			++Got; ++WaterFxMade29.FindOrAdd(RDL29jRain);
			if (Rc) WaterRainLive29.Add({ Rc, At, Now });
		}
		WaterFxCand29.Add(RDL29jRain, Got);
	}
	else { WaterRainT29 = -1.f; WaterRainCarry29 = 0.f; }
	// (their records kept 8 s, 96 at most, for the test's lines; with rd.WaterFx29 0 every one still ours put out at once)
	WaterRainLive29.RemoveAll([Now](const FRDRain29& Rw) { return !Rw.C.IsValid() || Now - Rw.T > 8.f; });
	if (WaterRainLive29.Num() > 96) WaterRainLive29.RemoveAt(0, WaterRainLive29.Num() - 96);
	if (!bOn)
	{
		for (const FRDRain29& Rw : WaterRainLive29) if (UNiagaraComponent* Rc = RDL29jRainOurs(Rw.C, Rw.At, WaterRain29)) Rc->DeactivateImmediate();
		WaterRainLive29.Reset();
	}
	// ---- the pool: what is no longer wanted deactivated and its particles let die out (the review of PR #283: hidden at once, a fall or a
	// stream popped out of sight), a component given a new effect only once its system has ended; with rd.WaterFx29 0 all put out at once
	TSet<uint64> Keep; for (const FRDL29jWant& Wn : Want) Keep.Add(Wn.Key);
	for (int32 I = 0; I < WaterFxKey29.Num(); ++I)
	{
		UNiagaraComponent* Pc = WaterFxPool29.IsValidIndex(I) ? WaterFxPool29[I].Get() : nullptr;
		if (!bOn) { WaterFxKey29[I] = 0; WaterFxKind29[I] = NAME_None; if (Pc && Pc->IsActive()) Pc->DeactivateImmediate(); continue; }
		if (WaterFxKey29[I] != 0 && !Keep.Contains(WaterFxKey29[I])) { WaterFxKey29[I] = 0; WaterFxKind29[I] = NAME_None; if (Pc) Pc->Deactivate(); }
	}
	for (const FRDL29jWant& Wn : Want)
	{
		if (!Wn.Sys || WaterFxKey29.Contains(Wn.Key)) continue;
		int32 Free = INDEX_NONE;
		for (int32 I = 0; I < WaterFxKey29.Num() && Free == INDEX_NONE; ++I)
			if (WaterFxKey29[I] == 0 && WaterFxPool29.IsValidIndex(I) && WaterFxPool29[I] && !WaterFxPool29[I]->IsActive()) Free = I;
		if (Free == INDEX_NONE)
		{
			if (WaterFxPool29.Num() >= RDL29jPoolMax) continue;
			UNiagaraComponent* Nc = NewObject<UNiagaraComponent>(this, NAME_None, RF_Transient);
			if (USceneComponent* Root = GetRootComponent()) Nc->SetupAttachment(Root);
			Nc->SetUsingAbsoluteLocation(true); Nc->SetUsingAbsoluteRotation(true); Nc->SetUsingAbsoluteScale(true);
			Nc->SetAutoActivate(false);
			Nc->ComponentTags.Add(TEXT("rd_waterfx29"));
			Nc->RegisterComponent();
			WaterFxPool29.Add(Nc); WaterFxKind29.Add(NAME_None); Free = WaterFxKey29.Add(0);
		}
		UNiagaraComponent* C = WaterFxPool29[Free].Get();
		if (!C) continue;
		if (C->GetAsset() != Wn.Sys) C->SetAsset(Wn.Sys);
		C->SetWorldLocationAndRotation(Wn.P, FRotator(0.f, Wn.Yaw, 0.f));
		C->SetWorldScale3D(FVector(Wn.Scale));
		C->SetVisibility(true);
		C->Activate(true);
		WaterFxKey29[Free] = Wn.Key; WaterFxKind29[Free] = Wn.Kind;
		++WaterFxMade29.FindOrAdd(Wn.Kind);
	}
}

// ================================================================================================ the tests
TArray<FString> ARDDungeonGenerator::GetWaterFx29Lines() const
{
	TArray<FString> Out;
	Out.Add(FString::Printf(TEXT("switch|%d|%d|%d"), RDWildWaterFx29Switch(), RDWildMarsh29Switch(), Wild.IsValid() && Wild->bMarsh29 ? 1 : 0));
	auto SysLine = [&Out](const TCHAR* Use, const UNiagaraSystem* S) { Out.Add(FString::Printf(TEXT("sys|%s|%s"), Use, S ? *S->GetPathName() : TEXT("None"))); };
	SysLine(TEXT("splash"), WaterSplash29); SysLine(TEXT("splash_big"), WaterSplashBig29); SysLine(TEXT("wake"), WaterWake29); SysLine(TEXT("wake_horse"), WaterWakeHorse29);
	SysLine(TEXT("stream"), WaterStream29); SysLine(TEXT("fall"), WaterFall29); SysLine(TEXT("fall_big"), WaterFallBig29); SysLine(TEXT("steam"), WaterSteam29);
	SysLine(TEXT("rain"), WaterRain29); SysLine(TEXT("fountain"), WaterFountain29);
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector Her = P ? P->GetActorLocation() : FVector::ZeroVector;
	TMap<FName, int32> Count;
	auto Line = [&](FName Kind, const UNiagaraComponent* C)
	{
		if (!C) return;
		const FVector L = C->GetComponentLocation();
		Out.Add(FString::Printf(TEXT("fx|%s|%.0f|%.0f|%.0f|%.1f|%d|%d|%.2f|%.0f"), *Kind.ToString(), L.X, L.Y, L.Z, FVector::Dist(L, Her) / 100.0, C->IsActive() ? 1 : 0, C->IsVisible() ? 1 : 0,
			C->GetComponentScale().X, C->GetComponentRotation().Yaw));
		if (C->IsActive()) ++Count.FindOrAdd(Kind);
	};
	for (int32 I = 0; I < WaterFxKey29.Num(); ++I) if (WaterFxKey29[I] != 0 && WaterFxPool29.IsValidIndex(I)) Line(WaterFxKind29[I], WaterFxPool29[I].Get());
	// (the review of PR #283: the rain's impacts are Niagara's pool's, read where they were put; the pool's components let go and dying out)
	for (const FRDRain29& Rw : WaterRainLive29) if (UNiagaraComponent* Rc = RDL29jRainOurs(Rw.C, Rw.At, WaterRain29)) Line(RDL29jRain, Rc);
	int32 Fading = 0;
	for (int32 I = 0; I < WaterFxKey29.Num(); ++I) if (WaterFxKey29[I] == 0 && WaterFxPool29.IsValidIndex(I) && WaterFxPool29[I] && WaterFxPool29[I]->IsActive()) ++Fading;
	Out.Add(FString::Printf(TEXT("fading|%d|%d"), Fading, WaterFxPool29.Num()));
	if (WaterWakeComp29 && WaterWakeComp29->IsActive()) Line(RDL29jWake, WaterWakeComp29.Get());
	if (WaterWakeHorseComp29 && WaterWakeHorseComp29->IsActive()) Line(RDL29jWakeHorse, WaterWakeHorseComp29.Get());
	for (const FName& K : { RDL29jStream, RDL29jFall, RDL29jSteam, RDL29jRain, RDL29jFountain, RDL29jWake, RDL29jWakeHorse })
	{
		Out.Add(FString::Printf(TEXT("count|%s|%d"), *K.ToString(), Count.FindRef(K)));
		Out.Add(FString::Printf(TEXT("cand|%s|%d"), *K.ToString(), WaterFxCand29.FindRef(K)));
		Out.Add(FString::Printf(TEXT("made|%s|%d"), *K.ToString(), WaterFxMade29.FindRef(K)));
	}
	Out.Add(FString::Printf(TEXT("made|splash|%d"), WaterFxMade29.FindRef(RDL29jSplash)));
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	for (const FRDSplash29& S : WaterSplashes29) Out.Add(FString::Printf(TEXT("splash|%s|%.0f|%.0f|%.0f|%.2f|%d"), *S.Who.ToString(), S.At.X, S.At.Y, S.At.Z, Now - S.T, S.C.IsValid() && S.C->IsActive() ? 1 : 0));
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetMarsh29Lines(float Xm, float Ym, float RadiusM, float StepM) const
{
	TArray<FString> Out;
	if (!Wild.IsValid() || !IsWildReady()) { Out.Add(TEXT("none")); return Out; }
	const FRDWildWorld& W = *Wild;
	Out.Add(FString::Printf(TEXT("world|%d|%d"), W.bMarsh29 ? 1 : 0, WildWorldVersion29()));
	const double St = FMath::Max(1.0, (double)StepM), R = FMath::Clamp((double)RadiusM, 5.0, 400.0);
	const int32 N = FMath::FloorToInt(2.0 * R / St) + 1;
	for (int32 Wi = 0; Wi < 2; ++Wi)
	{
		TUniquePtr<FRDWNoMarsh29> G; if (Wi == 1) G = MakeUnique<FRDWNoMarsh29>();
		double A[8] = {};
		for (int32 I = 0; I < N; ++I)
			for (int32 J = 0; J < N; ++J)
			{
				const double X = Xm - R + I * St, Y = Ym - R + J * St;
				if (FMath::Square(X - Xm) + FMath::Square(Y - Ym) > R * R) continue;
				FRDWSample S; W.Sample(X, Y, S, true);
				A[0] += 1.0;
				if (!W.Biomes.IsValidIndex(S.Biome) || W.Biomes[S.Biome].Shape != ERDWShape::Marsh) continue;
				A[1] += 1.0;
				const bool bWater = S.WaterKind != 0 && S.Water > S.H + 0.05f;
				if (bWater) A[2] += 1.0;
				if (bWater && S.WaterKind == 5) { A[3] += 1.0; A[6] = FMath::Max(A[6], (double)(S.Water - S.H)); }
				if (S.Marsh29 >= 0.3f) A[4] += 1.0;
				A[5] += S.Marsh29;
				if (((I + J) & 3) == 0) A[7] = FMath::Max(A[7], (double)FMath::Abs(W.Height(X, Y) - S.H));
			}
		const double M = FMath::Max(A[1], 1.0);
		Out.Add(FString::Printf(TEXT("marsh29|%s|%.0f|%.0f|%.4f|%.4f|%.4f|%.4f|%.2f|%.3f"), Wi == 0 ? TEXT("made") : TEXT("before"), A[0], A[1], A[2] / M, A[3] / M, A[4] / M, A[5] / M, A[6], A[7]));
	}
	return Out;
}

FString ARDDungeonGenerator::FindMarshPool29(float Xm, float Ym, float RadiusM) const
{
	if (!Wild.IsValid() || !IsWildReady()) return TEXT("none");
	const FRDWildWorld& W = *Wild;
	const double R = FMath::Clamp((double)RadiusM, 5.0, 3000.0);
	// (rings 3 m apart, a point every 3 m round each: the first pool's point 0.3 m deep or more, out of the towns)
	for (double Rr = 0.0; Rr <= R; Rr += 3.0)
	{
		const int32 Na = FMath::Max(1, FMath::CeilToInt(2.0 * PI * Rr / 3.0));
		for (int32 K = 0; K < Na; ++K)
		{
			const double A = 2.0 * PI * K / Na, X = Xm + Rr * FMath::Cos(A), Y = Ym + Rr * FMath::Sin(A);
			FRDWSample S; W.Sample(X, Y, S, true);
			if (S.WaterKind != 5 || S.Water - S.H < 0.3f || IsInLoadedTown(FVector(X * 100.0, Y * 100.0, 0.0))) continue;
			// (a dry point 3 m back from its edge, toward the point asked; on a pool's own point she stands in it)
			FVector2D Back = FVector2D(Xm - X, Ym - Y).GetSafeNormal();
			if (Back.IsNearlyZero()) Back = FVector2D(1.0, 0.0);
			double Sx = X, Sy = Y;
			for (double Dd = 1.0; Dd <= 60.0; Dd += 1.0)
			{
				FRDWSample Q; W.Sample(X + Back.X * Dd, Y + Back.Y * Dd, Q, true);
				if (Q.WaterKind == 0) { Sx = X + Back.X * (Dd + 3.0); Sy = Y + Back.Y * (Dd + 3.0); break; }
			}
			return FString::Printf(TEXT("ok|%.1f|%.1f|%.2f|%.1f|%.0f|%.1f|%.1f"), X, Y, S.Water - S.H, Rr, W.ToZ(S.Water), Sx, Sy);
		}
	}
	return TEXT("none");
}

FString ARDDungeonGenerator::FindRiverFx29(float Xm, float Ym, float MaxKm, bool bFall) const
{
	if (!Wild.IsValid() || !IsWildReady()) return TEXT("none|0");
	const FRDWildWorld& W = *Wild;
	const FVector2D C(Xm, Ym);
	const double Max = FMath::Max(0.1, (double)MaxKm) * 1000.0;
	double Best = Max * Max; FString Got; int32 Runs = 0;
	for (int32 Ri = 0; Ri < W.Rivers.Num(); ++Ri)
	{
		const FRDWildWorld::FRiver& R = W.Rivers[Ri];
		if (!R.Box.ExpandBy(Max).IsInside(C)) continue;
		RDL29jRuns(R, [&](int32 I, int32 J, double L, float Drop)
		{
			++Runs;
			const bool bIs = bFall ? Drop >= WaterFallDrop29 : (Drop < WaterFallDrop29 && Drop / (float)L >= WaterStreamSlope29);
			if (!bIs) return;
			const FVector2D Pt = bFall ? R.P[I] : (R.P[I] + R.P[J]) * 0.5;
			const double D2 = FVector2D::DistSquared(Pt, C);
			if (D2 >= Best || IsInLoadedTown(FVector(Pt.X * 100.0, Pt.Y * 100.0, 0.0))) return;
			FRDWSample Q; W.Sample(Pt.X, Pt.Y, Q, true);
			if (Q.WaterKind == 0 || Q.Lava > 0.3f) return;
			// (not within 1.5 km of a town: the test stands there in the wilds)
			double Dt; W.NearestTown(Pt.X, Pt.Y, Dt);
			if (Dt < 1500.0) return;
			Best = D2;
			const FVector2D Dir = (R.P[J] - R.P[I]).GetSafeNormal();
			Got = FString::Printf(TEXT("ok|%.1f|%.1f|%.2f|%.4f|%.1f|%.3f|%.3f|%.2f"), Pt.X, Pt.Y, Drop, Drop / (float)L, R.W.IsValidIndex(I) ? R.W[I] : 0.f, Dir.X, Dir.Y, FMath::Sqrt(D2) / 1000.0);
		});
	}
	return Got.IsEmpty() ? FString::Printf(TEXT("none|%d"), Runs) : Got;
}

FString ARDDungeonGenerator::FindHotSpring29(float Xm, float Ym, float MaxKm) const
{
	if (!Wild.IsValid() || !IsWildReady()) return TEXT("none");
	const FRDWildWorld& W = *Wild;
	const FVector2D C(Xm, Ym);
	double Best = FMath::Square(FMath::Max(0.1, (double)MaxKm) * 1000.0); int32 Bi = -1;
	for (int32 Pi = 0; Pi < W.Ponds.Num(); ++Pi)
		if (W.Ponds[Pi].Kind == 6) { const double D2 = FVector2D::DistSquared(W.Ponds[Pi].C, C); if (D2 < Best) { Best = D2; Bi = Pi; } }
	if (Bi < 0) return TEXT("none");
	const FRDWildWorld::FLake& Pd = W.Ponds[Bi];
	return FString::Printf(TEXT("ok|%.1f|%.1f|%.0f|%.1f|%.2f"), Pd.C.X, Pd.C.Y, W.ToZ(Pd.Level), Pd.R, FMath::Sqrt(Best) / 1000.0);
}

bool ARDDungeonGenerator::SetMarsh29World(bool bOn)
{
	if (!Wild.IsValid()) return false;
	const bool bWas = Wild->bMarsh29;
	// (the review of PR #283: the flag is read by the chunks', the regrids' and the far land's workers; flipped under them a chunk was made
	// half one way and half the other. The chunks asked are let go (their results thrown away, WildStale), no new job is asked, and the flip
	// waits in TickWild for the last one in flight (TryFlipMarsh29); then every chunk is dropped and those round her made again at once.
	// What Init made from the world (the rivers, lakes, ponds, roads, the towns' and places' sites) keeps the setting the world was made with,
	// as does every cache built from it until it is built again (the trails' cells; the decals' are, on bMarsh29's change))
	if (!IsWildReady())
	{
		UE_LOG(LogRDList29j, Warning, TEXT("RDMARSH29 the world's marsh pools not switched: the world is not made yet"));
		return bWas;
	}
	if (bOn == bWas && Marsh29Pending29 < 0) return bWas;
	Marsh29Pending29 = bOn ? 1 : 0;
	for (const FIntPoint& Ck : WildInFlight) WildStale.Add(Ck);
	UE_LOG(LogRDList29j, Log, TEXT("RDMARSH29 the world's marsh pools to %s (are %s): waiting for %d chunk jobs, %d regrids, the far land's %s"),
		bOn ? TEXT("on") : TEXT("off"), bWas ? TEXT("on") : TEXT("off"), WildInFlight.Num(), WildRegridInFlight16, FarLandJobRunning29() ? TEXT("job") : TEXT("none"));
	TryFlipMarsh29();
	return bWas;
}

bool ARDDungeonGenerator::TryFlipMarsh29()
{
	if (Marsh29Pending29 < 0) return true;
	if (!Wild.IsValid()) { Marsh29Pending29 = -1; return true; }
	if (WildInFlight.Num() > 0 || WildRegridInFlight16 > 0 || FarLandJobRunning29()) return false;
	const bool bOn = Marsh29Pending29 != 0;
	Marsh29Pending29 = -1;
	Wild->bMarsh29 = bOn;
	const int32 Dropped = WildChunks.Num();
	WildDropAll();
	FarLandRemake29();
	// (the chunks round her made again at once, as a put does; in a town's walls its own floor holds her)
	if (APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0); Her && !IsInTownWalls(Her->GetActorLocation()))
		WildPutHer(Her->GetActorLocation().X / 100.0, Her->GetActorLocation().Y / 100.0);
	UE_LOG(LogRDList29j, Log, TEXT("RDMARSH29 the world's marsh pools %s: %d chunks dropped and those round her made again"), bOn ? TEXT("on") : TEXT("off"), Dropped);
	return true;
}

int32 ARDDungeonGenerator::WildWorldVersion29() const
{
	// (the review of PR #283: the pools move the rivers, lakes and roads, so a world made without them is version 7's: as the world was made
	// (not the test's flip of its chunks), else as it would be made now)
	return URDSaveGame::WorldVersionFor32(WildMarsh29Made29 >= 0 ? WildMarsh29Made29 != 0 : RDWildMarsh29Switch() != 0,
		WildLava29Made29 >= 0 ? WildLava29Made29 != 0 : RDLava29Switch() != 0,
		WildBiomes32Made >= 0 ? WildBiomes32Made != 0 : RDBiomes32Switch() != 0);          // (PR 13a: the lava as the pools)
}
