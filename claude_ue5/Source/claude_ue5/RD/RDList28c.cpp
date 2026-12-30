// The user's list of 2026-12-14 (docs/improvements28.txt; the plan docs/improvements28_plan.md), PR 5: trails. Three kinds of trail are
// functions of the world, made when a cell is first asked for and kept behind locks (never all at Init; Init empties them), so the chunk
// workers' scatter asks for them as it asks for the places and structures:
//   - a farmstead's footpaths (kind 0): from its yard's edge to the gates of its crofts' sown plots, on the grass between them (a shortest
//     path tree over a 3 m grid of the farm's own layout, FarmAt, smoothed where it stays off the fields), made per great field;
//   - animal trails (kind 1): in the grasslands, plains, meadows, savannahs and jungles, from cover (a grove, a forest's canopy) to the
//     nearest water (a pond, a lake, a river's bank), or to other cover where there is no water near, meandering by a noise;
//   - forest paths (kind 2): through the five forest biomes, between the nodes of a jittered 650 m lattice, with a small clearing (trees,
//     bushes and logs kept out) where three or more meet;
// the animal trails and forest paths per TrailCellM28 (4 km) cell. Every trail keeps off fields, yards, terraces, water, the places,
// structures, scenery, points of interest and lookouts (a disc round each), and stops at a road's edge (it joins it there, unfaded).
// A trail changes no height and is on no map. The scatter's path rule (PR 3, RDList28a.cpp) takes its distance (RDWildTrailSegs28) with
// rd.Trails28 1 as the job was asked, so the entries with a "paths" rule in layers28.json thin out toward a trail's edge. It is drawn as a
// ribbon on each chunk's drawn ground near her (within 120 m): a strip of quads along it, cut along the chunk's own drawn triangles so every
// vertex lies on the drawn surface (lifted 2.5 cm), its ends faded, built on a worker from a copy of the chunk's drawn grid and laid one a
// frame on pooled procedural mesh components (no collision, no shadow) in 977 trails' worn-earth material. RDWildTrails28Probe is
// RDWildProbe's -Trails28: each biome's trail share and what the trails cross, offline.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDList34h.h"
#include "RD/RDWild.h"
#include "RD/RDWildChunkData.h"
#include "RD/RDProcMesh21.h"
#include "ProceduralMeshComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/ScopeLock.h"
#include "Async/Async.h"
#include "Async/ParallelFor.h"
#include "Containers/Queue.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList28c, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDTrails28(TEXT("rd.Trails28"), 1, TEXT("The wilds' trails (footpaths, animal trails, forest paths) drawn near her and kept clear by the scatter's path rule (1), or none (0: no ribbon, the scatter's trail distance off for chunks asked after the change)"));
}

int32 RDWildTrails28Switch() { return CVarRDTrails28.GetValueOnAnyThread(); }
TAutoConsoleVariable<int32> CVarRDTrailRibbons28(TEXT("rd.TrailRibbons28"), 1, TEXT("The trails' ribbons shown (1), or hidden (0: the trails still keep the plants off them; the test's picture of the ground without the ribbon)"));

// ================================================================================================ the trails' store
/** one trail: its line (world m), the running length at each point, its half width (m), its kind (0 a farmstead's footpath, 1 an animal
 *  trail, 2 a forest path) and whether each end fades (an end in the open: a yard, a gate, a shore, an obstacle; an end at a junction or a
 *  road's edge does not) */
struct FRDWTrail28
{
	TArray<FVector2D> P;
	TArray<float> L;
	float HalfW = 0.5f;
	uint8 Kind = 0;
	bool bFadeA = true, bFadeB = true;
	uint32 Id = 0;
	FBox2D Box = FBox2D(ForceInit);
	void Finish()
	{
		L.SetNumUninitialized(P.Num()); Box = FBox2D(ForceInit);
		float S = 0.f;
		for (int32 I = 0; I < P.Num(); ++I) { if (I > 0) S += (float)FVector2D::Distance(P[I - 1], P[I]); L[I] = S; Box += P[I]; }
	}
	float Length() const { return L.Num() > 0 ? L.Last() : 0.f; }
};

/** a cell's trails and the forest paths' clearings (x, y, radius m) */
struct FRDWTrailSet28
{
	TArray<FRDWTrail28> Trails;
	TArray<FVector> Clearings;
	float Ms = 0.f;
};

/** the cells' trail sets, each made once by the first thread to ask (the others wait on its slot), the oldest let go past a cap */
struct FRDWTrailCache28
{
	struct FSlot { FCriticalSection Lock; TSharedPtr<const FRDWTrailSet28> Set; uint64 Use = 0; };
	FCriticalSection Lock;
	TMap<uint64, TSharedPtr<FSlot>> Slots[2];          // 0 the farmsteads' (by great field), 1 the 4 km cells'
	uint64 Clock = 0;
	int32 Made[2] = { 0, 0 };
	double MsMax[2] = { 0.0, 0.0 }, MsSum[2] = { 0.0, 0.0 };
};

TSharedPtr<FRDWTrailCache28> FRDWildWorld::NewTrailCache28() { return MakeShared<FRDWTrailCache28>(); }

namespace
{
	constexpr double RDL28cWildPadM = 1700.0;          // (a cell's trail keeps within this of its cell: a forest path to a lattice neighbour, up to 1.5 km off)
	constexpr double RDL28cFarmPadM = 250.0;           // (a footpath keeps within this of its farmstead, which stands in its own great field's cell)
	constexpr float RDL28cLiftCm = 2.5f;
	constexpr double RDL28cRibbonM = 120.0;            // (the chunks within this of her carry ribbons)

	uint64 RDL28cKey(int32 X, int32 Y) { return ((uint64)(uint32)X << 32) | (uint64)(uint32)Y; }

	double RDL28cSegDist(const FVector2D& P, const FVector2D& A, const FVector2D& B)
	{
		const FVector2D Ab = B - A; const double L2 = Ab.SizeSquared();
		const double T = L2 > 1e-9 ? FMath::Clamp(FVector2D::DotProduct(P - A, Ab) / L2, 0.0, 1.0) : 0.0;
		return FVector2D::Distance(P, A + Ab * T);
	}

	float RDL28cSmooth(float A, float B, float X)
	{
		if (B <= A) return X >= B ? 1.f : 0.f;
		const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	/** a cell's set: made by the first thread to ask (under its slot's lock: the others wait for it), kept */
	template <typename FMake>
	TSharedPtr<const FRDWTrailSet28> RDL28cSlot(const FRDWildWorld& W, int32 Layer, uint64 Key, FMake&& Make)
	{
		FRDWTrailCache28* C = W.TrailCache28.Get();
		if (!C) return Make();
		TSharedPtr<FRDWTrailCache28::FSlot> S;
		{
			FScopeLock Lk(&C->Lock);
			TMap<uint64, TSharedPtr<FRDWTrailCache28::FSlot>>& M = C->Slots[Layer];
			TSharedPtr<FRDWTrailCache28::FSlot>& R = M.FindOrAdd(Key);
			if (!R.IsValid()) R = MakeShared<FRDWTrailCache28::FSlot>();
			R->Use = ++C->Clock;
			S = R;
			// (the oldest let go past the cap: a thread still making it keeps its own pointer, only the cache forgets it)
			const int32 Cap = Layer == 0 ? 4096 : 96;
			if (M.Num() > Cap)
			{
				uint64 Old = 0, OldUse = MAX_uint64;
				for (const auto& Kv : M) if (Kv.Value != S && Kv.Value->Use < OldUse) { OldUse = Kv.Value->Use; Old = Kv.Key; }
				if (OldUse != MAX_uint64) M.Remove(Old);
			}
		}
		FScopeLock Lk2(&S->Lock);
		if (!S->Set.IsValid())
		{
			const double T0 = FPlatformTime::Seconds();
			S->Set = Make();
			const double Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
			FScopeLock Lk(&C->Lock);
			++C->Made[Layer]; C->MsMax[Layer] = FMath::Max(C->MsMax[Layer], Ms); C->MsSum[Layer] += Ms;
		}
		return S->Set;
	}

	// ---------------------------------------------------------------------------------------------- what a trail keeps off
	/** the places, structures, scenery, points of interest, lookouts, quest places and towns as discs (centre, radius m), read per cell as
	 *  the walk comes to them and kept for the making */
	struct FRDL28cObst
	{
		const FRDWildWorld& W;
		TMap<uint64, TArray<FVector>> Memo;
		explicit FRDL28cObst(const FRDWildWorld& InW) : W(InW) {}

		static double CellSize(const FRDWildWorld& Wd, int32 Layer)
		{
			switch (Layer)
			{
			case 0: return FRDWildWorld::PlaceCellM;
			case 1: return FRDWildWorld::SiteCellM;
			case 2: return FRDWildWorld::SceneryCellM;
			case 3: return FRDWildWorld::PoiCellM;
			default: return Wd.CellM;
			}
		}

		const TArray<FVector>& Cell(int32 Layer, int32 I, int32 J)
		{
			const uint64 K = ((uint64)Layer << 48) | ((uint64)(uint16)(I + 32768) << 16) | (uint64)(uint16)(J + 32768);
			if (const TArray<FVector>* F = Memo.Find(K)) return *F;
			TArray<FRDWildPlace> Ps;
			const FIntPoint C(I, J);
			switch (Layer)
			{
			case 0: W.PlacesIn(C, Ps); break;
			case 1: W.SitesIn(C, Ps); break;
			case 2: W.SceneryIn(C, Ps); break;
			case 3: W.PoisIn(C, Ps); break;
			default: { FRDWildPlace Lo; if (W.LookoutOf(C, Lo) && Lo.Id != 0) Ps.Add(Lo); } break;
			}
			TArray<FVector> Out;
			for (const FRDWildPlace& P : Ps)
			{
				float R = 0.f;
				switch (Layer)
				{
				case 0: R = P.Kind == TEXT("village") ? 118.f : (P.Kind == TEXT("town") || P.Kind == TEXT("city")) ? 0.f : 35.f; break;   // (a village's terraces and palisade; the towns apart)
				case 1: R = 62.f; break;
				case 2: R = 24.f; break;
				case 3: R = 10.f; break;
				default: R = 30.f; break;
				}
				if (R > 0.f) Out.Add(FVector(P.At.X, P.At.Y, R));
			}
			return Memo.Add(K, MoveTemp(Out));
		}

		bool Blocked(const FVector2D& P)
		{
			for (const FRDWildTown& T : W.Towns) if (FVector2D::DistSquared(P, T.Site) < FMath::Square(FMath::Max(700.0, 0.6 * (double)T.EaseM))) return true;
			for (const FRDWildPlace& Q : W.QuestPlaces) if (FVector2D::DistSquared(P, Q.At) < 40.0 * 40.0) return true;
			static const double Reach[5] = { 120.0, 64.0, 26.0, 12.0, 32.0 };
			for (int32 Ly = 0; Ly < 5; ++Ly)
			{
				const double Cs = CellSize(W, Ly);
				const int32 I0 = FMath::FloorToInt((P.X - Reach[Ly] - W.Xs) / Cs), I1 = FMath::FloorToInt((P.X + Reach[Ly] - W.Xs) / Cs);
				const int32 J0 = FMath::FloorToInt((P.Y - Reach[Ly] - W.Yw) / Cs), J1 = FMath::FloorToInt((P.Y + Reach[Ly] - W.Yw) / Cs);
				for (int32 I = I0; I <= I1; ++I)
					for (int32 J = J0; J <= J1; ++J)
					{
						const TArray<FVector>& A = Cell(Ly, I, J);
						for (const FVector& D : A) if (FVector2D::DistSquared(P, FVector2D(D.X, D.Y)) < (double)D.Z * D.Z) return true;
					}
			}
			return false;
		}
	};

	/** the ground under a point for a trail: 0 open, 1 water, 2 a road's band (a trail ends at its edge), 3 a field, a yard, a terrace, lava */
	int32 RDL28cGround(const FRDWildWorld& W, double X, double Y, FRDWSample& S, float FieldMax, float RoadMax = 0.04f)
	{
		W.Sample(X, Y, S, false);
		if (S.WaterKind != 0) return 1;
		if (S.Road > RoadMax) return 2;
		if (S.Field > FieldMax || S.FarmKind == 4 || S.Terrace > 0.f || S.Lava > 0.1f) return 3;
		return 0;
	}

	// ---------------------------------------------------------------------------------------------- the walk
	enum class ERDL28cEnd : uint8 { Reached, Water, Road, Blocked, Out, Steps };

	struct FRDL28cWalk
	{
		double StepM = 3.0;
		float Meander = 0.5f;
		double WaveM = 50.0;
		uint32 Salt = 0;
		bool bWaterEnds = false;          // (an animal trail's: water straight ahead is where it was going)
		float FieldMax = 0.12f;
		FBox2D Keep = FBox2D(ForceInit);
		int32 MaxOff = 25;                // (steps it may take out of its biomes)
		const TArray<bool>* InBiome = nullptr;
	};

	/** a meandering line from A toward B (every StepM metres): straight ahead by a noise, else turned up to 77 degrees either way round
	 *  what it keeps off (and slopes over about 27 degrees); it stops at water ahead (bWaterEnds), at a road's band (it joins it), out of
	 *  its box, or when it gets no nearer */
	ERDL28cEnd RDL28cWalkTo(const FRDWildWorld& W, FRDL28cObst& O, const FRDL28cWalk& K, const FVector2D& A, const FVector2D& B, TArray<FVector2D>& Out)
	{
		Out.Reset(); Out.Add(A);
		FVector2D P = A;
		FRDWSample S0; W.Sample(A.X, A.Y, S0, false);
		float H = S0.H;
		const double D0 = FVector2D::Distance(A, B);
		const int32 MaxSteps = FMath::CeilToInt(D0 / K.StepM * 1.8) + 30;
		double Best = D0; int32 SinceBest = 0, Off = 0;
		static const float Offs[7] = { 0.f, 0.45f, -0.45f, 0.9f, -0.9f, 1.35f, -1.35f };
		for (int32 N = 0; N < MaxSteps; ++N)
		{
			const FVector2D To = B - P;
			const double Dt = To.Size();
			if (Dt <= K.StepM * 1.2)
			{
				FRDWSample S;
				const int32 G = RDL28cGround(W, B.X, B.Y, S, K.FieldMax);
				if (G == 0 && !O.Blocked(B)) { Out.Add(B); return ERDL28cEnd::Reached; }
				return G == 1 ? ERDL28cEnd::Water : G == 2 ? ERDL28cEnd::Road : ERDL28cEnd::Reached;
			}
			const float Base = FMath::Atan2((float)To.Y, (float)To.X);
			const float Wob = K.Meander * FRDWildWorld::Perlin(P.X / K.WaveM, P.Y / K.WaveM, K.Salt) * (float)FMath::Clamp(Dt / 40.0, 0.0, 1.0);
			bool bMoved = false;
			ERDL28cEnd Why = ERDL28cEnd::Blocked;
			for (int32 Oi = 0; Oi < 7; ++Oi)
			{
				const float Ang = Base + Wob + Offs[Oi];
				const FVector2D Q = P + FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * K.StepM;
				if (!K.Keep.IsInside(Q)) { if (Oi == 0) return ERDL28cEnd::Out; continue; }
				FRDWSample S;
				const int32 G = RDL28cGround(W, Q.X, Q.Y, S, K.FieldMax);
				if (G == 1) { if (Oi == 0 && K.bWaterEnds) return ERDL28cEnd::Water; Why = ERDL28cEnd::Water; continue; }
				if (G == 2) { if (Oi == 0) return ERDL28cEnd::Road; continue; }
				if (G == 3) continue;
				if (FMath::Abs(S.H - H) > K.StepM * 0.5) continue;
				if (O.Blocked(Q)) continue;
				if (K.InBiome)
				{
					const bool bIn = K.InBiome->IsValidIndex(S.Biome) && (*K.InBiome)[S.Biome];
					if (!bIn) { if (++Off > K.MaxOff) return ERDL28cEnd::Out; }
					else Off = 0;
				}
				P = Q; H = S.H; Out.Add(P); bMoved = true;
				break;
			}
			if (!bMoved) return Why;
			const double Dn = FVector2D::Distance(P, B);
			if (Dn < Best - 0.5) { Best = Dn; SinceBest = 0; }
			else if (++SinceBest > 40) return ERDL28cEnd::Blocked;
		}
		return ERDL28cEnd::Steps;
	}

	/** Douglas-Peucker: the points of In[A..B] kept within Tol of the line, a chord also refused where Valid says so */
	template <typename FValid>
	void RDL28cDP(const TArray<FVector2D>& In, int32 A, int32 B, double Tol, FValid& Valid, TArray<int32>& Keep, int32 Depth = 0)
	{
		double Best = -1.0; int32 Bi = -1;
		for (int32 I = A + 1; I < B; ++I) { const double D = RDL28cSegDist(In[I], In[A], In[B]); if (D > Best) { Best = D; Bi = I; } }
		if (Bi >= 0 && Depth < 200 && (Best > Tol || !Valid(In[A], In[B])))
		{
			RDL28cDP(In, A, Bi, Tol, Valid, Keep, Depth + 1);
			Keep.Add(Bi);
			RDL28cDP(In, Bi, B, Tol, Valid, Keep, Depth + 1);
		}
	}

	template <typename FValid>
	TArray<FVector2D> RDL28cSimplify(const TArray<FVector2D>& In, double Tol, FValid& Valid)
	{
		if (In.Num() < 3) return In;
		TArray<int32> Keep; Keep.Add(0);
		RDL28cDP(In, 0, In.Num() - 1, Tol, Valid, Keep);
		Keep.Add(In.Num() - 1);
		TArray<FVector2D> Out; Out.Reserve(Keep.Num());
		for (const int32 K : Keep) Out.Add(In[K]);
		return Out;
	}

	/** a trail checked again every 1.5 m (the world's sample and the discs, and no water within its half width and 2.5 m to either side:
	 *  a river's or lake's drawn water reaches past the last wet sample, and a trail along a bank lay under it) and cut where it fails; the
	 *  pieces of MinLen or more kept, each fading where it was cut (unless at a road's band: it joins the road there), simplified to 20 cm */
	void RDL28cVerifyAdd(const FRDWildWorld& W, FRDL28cObst& O, const FRDWTrail28& T, float FieldMax, double MinLen, FRDWTrailSet28& Set)
	{
		if (T.P.Num() < 2) return;
		TArray<FVector2D> D;
		for (int32 I = 0; I + 1 < T.P.Num(); ++I)
		{
			const double Ln = FVector2D::Distance(T.P[I], T.P[I + 1]);
			const int32 N = FMath::Max(1, FMath::CeilToInt(Ln / 1.5));
			for (int32 K = 0; K < N; ++K) D.Add(FMath::Lerp(T.P[I], T.P[I + 1], (double)K / N));
		}
		D.Add(T.P.Last());
		TArray<uint8> Bad; Bad.SetNumZeroed(D.Num());
		for (int32 I = 0; I < D.Num(); ++I)
		{
			FRDWSample S;
			const int32 G = RDL28cGround(W, D[I].X, D[I].Y, S, FieldMax, 0.08f);
			Bad[I] = G == 2 ? 2 : G != 0 ? 1 : (O.Blocked(D[I]) ? 1 : 0);
			if (Bad[I] == 0)
			{
				const FVector2D Tg = (D[FMath::Min(I + 1, D.Num() - 1)] - D[FMath::Max(I - 1, 0)]).GetSafeNormal();
				const FVector2D Nr(-Tg.Y, Tg.X);
				const double Clear = T.HalfW + 2.5;
				for (const double Sd : { -Clear, Clear })
				{
					FRDWSample Sw; W.Sample(D[I].X + Nr.X * Sd, D[I].Y + Nr.Y * Sd, Sw, false);
					if (Sw.WaterKind != 0) { Bad[I] = 1; break; }
				}
			}
		}
		auto NoCheck = [](const FVector2D&, const FVector2D&) { return true; };
		int32 S0 = -1;
		for (int32 I = 0; I <= D.Num(); ++I)
		{
			const bool bGood = I < D.Num() && Bad[I] == 0;
			if (bGood && S0 < 0) S0 = I;
			if (!bGood && S0 >= 0)
			{
				const int32 E = I - 1;
				TArray<FVector2D> Run;
				for (int32 K = S0; K <= E; ++K) Run.Add(D[K]);
				FRDWTrail28 Pc;
				Pc.P = RDL28cSimplify(Run, 0.2, NoCheck);
				Pc.Kind = T.Kind; Pc.HalfW = T.HalfW;
				Pc.bFadeA = S0 == 0 ? T.bFadeA : Bad[S0 - 1] != 2;
				Pc.bFadeB = E == D.Num() - 1 ? T.bFadeB : Bad[E + 1] != 2;
				Pc.Id = T.Id ^ (uint32)(S0 * 2654435761u);
				Pc.Finish();
				if (Pc.Length() >= MinLen) Set.Trails.Add(MoveTemp(Pc));
				S0 = -1;
			}
		}
	}

	// ---------------------------------------------------------------------------------------------- a farmstead's footpaths
	TSharedPtr<const FRDWTrailSet28> RDL28cMakeFarm(const FRDWildWorld& W, FIntPoint G)
	{
		TSharedPtr<FRDWTrailSet28> Set = MakeShared<FRDWTrailSet28>();
		const double Gm = FRDWildWorld::GreatFieldM;
		TArray<FRDWildPlace> Fs;
		W.FarmsteadsIn(G.X * Gm, G.Y * Gm, (G.X + 1) * Gm, (G.Y + 1) * Gm, Fs);
		if (Fs.Num() == 0) return Set;
		const FVector2D Site = Fs[0].At;
		const float Fw = W.FarmWeight(Site.X, Site.Y);
		constexpr double Gs = 3.0; constexpr int32 Hn = 80; constexpr int32 N = 2 * Hn + 1; constexpr double Rmax = 236.0;
		struct FNd { float Field = 1.f; FIntPoint Plot = FIntPoint::ZeroValue; uint8 Kind = 0; bool bPass = false, bCrop = false; };
		TArray<FNd> Nd; Nd.SetNum(N * N);
		auto Pos = [&](int32 I, int32 J) { return Site + FVector2D((I - Hn) * Gs, (J - Hn) * Gs); };
		FVector2D CropMid = FVector2D::ZeroVector; int32 NCrop = 0;
		TMap<FIntPoint, int32> PlotN;
		for (int32 I = 0; I < N; ++I)
			for (int32 J = 0; J < N; ++J)
			{
				const FVector2D Q = Pos(I, J);
				if (FVector2D::Distance(Q, Site) > Rmax) continue;
				FRDWFarm F; W.FarmAt(Q.X, Q.Y, Fw, F);
				if (F.Great != G) continue;
				FNd& E = Nd[I * N + J];
				E.Kind = F.Kind; E.Field = F.Field; E.Plot = F.Plot;
				// (the grass plots, the baulks between the sown ones and the holding's pasture; never the yard)
				E.bPass = (F.Kind == 2 || F.Kind == 3) && F.Field <= 0.22f;
				E.bCrop = F.Kind == 2 && F.Field > 0.5f;
				if (E.bCrop) { CropMid += Q; ++NCrop; PlotN.FindOrAdd(F.Plot)++; }
			}
		if (NCrop < 30) return Set;
		CropMid /= NCrop;
		// (the yard's way out: the open node 35 to 41 m out most toward the sown plots)
		const FVector2D Dir = (CropMid - Site).GetSafeNormal();
		int32 Start = -1; double BestDot = -2.0;
		for (int32 I = 0; I < N; ++I)
			for (int32 J = 0; J < N; ++J)
			{
				if (!Nd[I * N + J].bPass) continue;
				const FVector2D Q = Pos(I, J) - Site; const double Ds = Q.Size();
				if (Ds < 35.0 || Ds > 41.0) continue;
				const double Dt = FVector2D::DotProduct(Q / Ds, Dir);
				if (Dt > BestDot) { BestDot = Dt; Start = I * N + J; }
			}
		if (Start < 0) return Set;
		// (the shortest ways from it over the open nodes: a step dearer the more field it is in, and by a slow noise, so they bend)
		TArray<float> Dist; Dist.Init(FLT_MAX, N * N);
		TArray<int32> Prev; Prev.Init(-1, N * N);
		typedef TPair<float, int32> FHe;
		auto Less = [](const FHe& A, const FHe& B) { return A.Key < B.Key; };
		TArray<FHe> Heap;
		Dist[Start] = 0.f; Heap.HeapPush(FHe(0.f, Start), Less);
		static const int32 DI[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, DJ[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
		const uint32 Salt = W.Seed + 2811u + (uint32)(G.X * 31 + G.Y * 17);
		while (Heap.Num() > 0)
		{
			FHe Top; Heap.HeapPop(Top, Less);
			const int32 U = Top.Value;
			if (Top.Key > Dist[U]) continue;
			const int32 Ui = U / N, Uj = U % N;
			for (int32 K = 0; K < 8; ++K)
			{
				const int32 Vi = Ui + DI[K], Vj = Uj + DJ[K];
				if (Vi < 0 || Vj < 0 || Vi >= N || Vj >= N) continue;
				const int32 V = Vi * N + Vj;
				if (!Nd[V].bPass) continue;
				const FVector2D Q = Pos(Vi, Vj);
				const float Nz = 0.5f + 0.5f * FRDWildWorld::Perlin(Q.X / 22.0, Q.Y / 22.0, Salt);
				const float C = (float)((K < 4 ? 1.0 : 1.41421356) * Gs) * (1.f + 7.f * Nd[V].Field + 0.4f * Nz);
				if (Dist[U] + C < Dist[V]) { Dist[V] = Dist[U] + C; Prev[V] = U; Heap.HeapPush(FHe(Dist[V], V), Less); }
			}
		}
		// (each sown plot's gate: the open node beside it nearest the yard by the ways; the eight nearest plots)
		TMap<FIntPoint, int32> Gate;
		for (int32 U = 0; U < N * N; ++U)
		{
			if (!Nd[U].bPass || Nd[U].Field > 0.12f || Dist[U] == FLT_MAX) continue;
			const int32 Ui = U / N, Uj = U % N;
			for (int32 K = 0; K < 8; ++K)
			{
				const int32 Vi = Ui + DI[K], Vj = Uj + DJ[K];
				if (Vi < 0 || Vj < 0 || Vi >= N || Vj >= N) continue;
				const FNd& V = Nd[Vi * N + Vj];
				if (!V.bCrop) continue;
				const int32* Pn = PlotN.Find(V.Plot);
				if (!Pn || *Pn < 25) continue;
				const int32* Gp = Gate.Find(V.Plot);
				if (!Gp || Dist[U] < Dist[*Gp]) Gate.Add(V.Plot, U);
			}
		}
		TArray<int32> Gates; Gate.GenerateValueArray(Gates);
		Gates.Sort([&Dist](int32 A, int32 B) { return Dist[A] < Dist[B]; });
		if (Gates.Num() > 8) Gates.SetNum(8);
		if (Gates.Num() == 0) return Set;
		// (the tree of those ways, and its lines from one fork, gate or end to the next)
		TMap<int32, TArray<int32>> Kids;
		TSet<int32> In; In.Add(Start);
		TSet<int32> GateSet; GateSet.Append(Gates);
		for (const int32 Gn : Gates)
		{
			int32 U = Gn;
			while (U >= 0 && !In.Contains(U)) { In.Add(U); const int32 P = Prev[U]; if (P < 0) break; Kids.FindOrAdd(P).AddUnique(U); U = P; }
		}
		FRDL28cObst O(W);
		auto Valid = [&](const FVector2D& A, const FVector2D& B)
		{
			const double Ln = FVector2D::Distance(A, B);
			const int32 Ns = FMath::Max(1, FMath::CeilToInt(Ln / 1.5));
			for (int32 K = 0; K <= Ns; ++K)
			{
				const FVector2D Q = FMath::Lerp(A, B, (double)K / Ns);
				FRDWFarm F; W.FarmAt(Q.X, Q.Y, Fw, F);
				if (F.Great != G || (F.Kind != 2 && F.Kind != 3) || F.Field > 0.25f) return false;
			}
			return true;
		};
		const float HalfW = 0.42f + 0.14f * FRDWildWorld::Rand01(G.X, G.Y, W.Seed + 2812u);
		TArray<int32> Stack; Stack.Add(Start);
		int32 Li = 0;
		while (Stack.Num() > 0)
		{
			const int32 B = Stack.Pop();
			const TArray<int32>* Ks = Kids.Find(B);
			if (!Ks) continue;
			const TArray<int32> KsCopy = *Ks;
			for (const int32 C : KsCopy)
			{
				TArray<FVector2D> Ln; Ln.Add(Pos(B / N, B % N));
				int32 U = C;
				for (;;)
				{
					Ln.Add(Pos(U / N, U % N));
					const TArray<int32>* Kk = Kids.Find(U);
					if (!Kk || Kk->Num() != 1 || GateSet.Contains(U)) break;
					U = (*Kk)[0];
				}
				const TArray<int32>* Kk = Kids.Find(U);
				const bool bLeaf = !Kk || Kk->Num() == 0;
				if (!bLeaf) Stack.Add(U);
				// (simplified where the chord stays off the fields, its corners cut once where that stays off too)
				TArray<FVector2D> Sm = RDL28cSimplify(Ln, 1.2, Valid);
				if (Sm.Num() >= 3)
				{
					TArray<FVector2D> Ch; Ch.Add(Sm[0]);
					for (int32 K = 0; K + 1 < Sm.Num(); ++K)
					{
						if (K > 0) Ch.Add(FMath::Lerp(Sm[K], Sm[K + 1], 0.25));
						if (K + 2 < Sm.Num()) Ch.Add(FMath::Lerp(Sm[K], Sm[K + 1], 0.75));
					}
					Ch.Add(Sm.Last());
					bool bOk = true;
					for (int32 K = 0; K + 1 < Ch.Num() && bOk; ++K) bOk = Valid(Ch[K], Ch[K + 1]);
					if (bOk) Sm = MoveTemp(Ch);
				}
				FRDWTrail28 T;
				T.P = MoveTemp(Sm); T.Kind = 0; T.HalfW = HalfW;
				T.bFadeA = B == Start; T.bFadeB = bLeaf;
				T.Id = FRDWildWorld::Hash(G.X, G.Y, W.Seed + 2813u + (uint32)Li++);
				T.Finish();
				RDL28cVerifyAdd(W, O, T, 0.3f, 10.0, *Set);
			}
		}
		return Set;
	}

	// ---------------------------------------------------------------------------------------------- the animal trails and forest paths
	bool RDL28cWaterNear(const FRDWildWorld& W, const FVector2D& P, double R, FVector2D& OutT)
	{
		double Best = R; bool bAny = false;
		const int32 I0 = FMath::FloorToInt((P.X - R) / W.HashM), I1 = FMath::FloorToInt((P.X + R) / W.HashM);
		const int32 J0 = FMath::FloorToInt((P.Y - R) / W.HashM), J1 = FMath::FloorToInt((P.Y + R) / W.HashM);
		auto Lake = [&](const FRDWildWorld::FLake& L)
		{
			if (L.Kind == 6) return;          // (a hot spring is no drinking place)
			const double D = FVector2D::Distance(P, L.C) - L.R;
			if (D < Best && D > 8.0) { Best = D; OutT = L.C + (P - L.C).GetSafeNormal() * (L.R + 3.0); bAny = true; }
		};
		for (int32 I = I0; I <= I1; ++I)
			for (int32 J = J0; J <= J1; ++J)
			{
				const FIntPoint C(I, J);
				for (auto It = W.PondHash.CreateConstKeyIterator(C); It; ++It) if (W.Ponds.IsValidIndex(It.Value())) Lake(W.Ponds[It.Value()]);
				for (auto It = W.LakeHash.CreateConstKeyIterator(C); It; ++It) if (W.Lakes.IsValidIndex(It.Value())) Lake(W.Lakes[It.Value()]);
				for (auto It = W.SegHash.CreateConstKeyIterator(C); It; ++It)
				{
					const uint32 V = It.Value();
					if ((V >> 31) != 0) continue;          // (a road's)
					const int32 Ri = (V >> 16) & 0x7FFF, Sg = V & 0xFFFF;
					if (!W.Rivers.IsValidIndex(Ri) || !W.Rivers[Ri].P.IsValidIndex(Sg + 1)) continue;
					const FRDWildWorld::FRiver& Rv = W.Rivers[Ri];
					const FVector2D A = Rv.P[Sg], B = Rv.P[Sg + 1], Ab = B - A;
					const double L2 = Ab.SizeSquared();
					const double T = L2 > 1e-9 ? FMath::Clamp(FVector2D::DotProduct(P - A, Ab) / L2, 0.0, 1.0) : 0.0;
					const FVector2D Q = A + Ab * T;
					const double Hw = 0.5 * (Rv.W.IsValidIndex(Sg) ? Rv.W[Sg] : 10.f);
					const double D = FVector2D::Distance(P, Q) - Hw;
					if (D < Best && D > 8.0) { Best = D; OutT = Q + (P - Q).GetSafeNormal() * (Hw + 3.0); bAny = true; }
				}
			}
		return bAny;
	}

	struct FRDL28cNode { bool bOk = false; FVector2D P = FVector2D::ZeroVector; };

	TSharedPtr<const FRDWTrailSet28> RDL28cMakeWild(const FRDWildWorld& W, FIntPoint Cell)
	{
		TSharedPtr<FRDWTrailSet28> Set = MakeShared<FRDWTrailSet28>();
		const double Cm = FRDWildWorld::TrailCellM28;
		const FVector2D C0(W.Xs + Cell.X * Cm, W.Yw + Cell.Y * Cm);
		const FBox2D Own(C0, C0 + FVector2D(Cm, Cm));
		if (Own.Max.X < W.Xs || Own.Min.X > W.Xn || Own.Max.Y < W.Yw || Own.Min.Y > W.Ye) return Set;
		const FBox2D Keep = Own.ExpandBy(RDL28cWildPadM - 50.0);
		TArray<bool> IsAnimal, IsForest, IsEither;
		IsAnimal.Init(false, W.Biomes.Num()); IsForest.Init(false, W.Biomes.Num()); IsEither.Init(false, W.Biomes.Num());
		bool bAnyA = false, bAnyF = false;
		for (const TCHAR* Nm : { TEXT("grasslands"), TEXT("plains"), TEXT("meadows"), TEXT("savannahs"), TEXT("jungles"), TEXT("dinosaur steppes") })
			if (const int32* B = W.BiomeIndex.Find(Nm)) { IsAnimal[*B] = true; IsEither[*B] = true; bAnyA = true; }
		for (const TCHAR* Nm : { TEXT("pine forests"), TEXT("boreal pine forest"), TEXT("taigas"), TEXT("temperate autumn forests"), TEXT("temperate aspen") })
			if (const int32* B = W.BiomeIndex.Find(Nm)) { IsForest[*B] = true; IsEither[*B] = true; bAnyF = true; }
		FRDL28cObst O(W);
		auto Open = [&](const FRDWSample& S)
		{
			return S.WaterKind == 0 && S.Road < 0.01f && S.Field < 0.05f && S.FarmKind == 0 && S.Terrace <= 0.f && S.Lava < 0.05f;
		};
		// ---- the animal trails: cover (a grove, a canopy) to the nearest water within 800 m, or to other cover
		if (bAnyA)
		{
			TArray<FVector2D> Cov;
			constexpr double Gc = 250.0; constexpr int32 Ng = 16;
			for (int32 I = 0; I < Ng && Cov.Num() < 14; ++I)
				for (int32 J = 0; J < Ng && Cov.Num() < 14; ++J)
				{
					const int32 Wi = Cell.X * Ng + I, Wj = Cell.Y * Ng + J;
					if (FRDWildWorld::Rand01(Wi, Wj, W.Seed + 2821u) > 0.5f) continue;
					const FVector2D P = C0 + FVector2D((I + 0.2 + 0.6 * FRDWildWorld::Rand01(Wi, Wj, W.Seed + 2822u)) * Gc, (J + 0.2 + 0.6 * FRDWildWorld::Rand01(Wi, Wj, W.Seed + 2823u)) * Gc);
					FRDWSample S; W.Sample(P.X, P.Y, S, false);
					if (!IsAnimal.IsValidIndex(S.Biome) || !IsAnimal[S.Biome] || S.W1 < 0.55f || !Open(S)) continue;
					if (FMath::Max(W.Grove(P.X, P.Y), S.Canopy) < 0.4f) continue;
					if (O.Blocked(P)) continue;
					Cov.Add(P);
				}
			for (int32 K = 0; K < Cov.Num(); ++K)
			{
				const FVector2D P = Cov[K];
				FVector2D T;
				const bool bWater = RDL28cWaterNear(W, P, 800.0, T);
				if (!bWater)
				{
					int32 Bm = -1; double Bd = 650.0;
					for (int32 M = K + 1; M < Cov.Num(); ++M) { const double D = FVector2D::Distance(P, Cov[M]); if (D >= 120.0 && D < Bd) { Bd = D; Bm = M; } }
					if (Bm < 0) continue;
					T = Cov[Bm];
				}
				FRDL28cWalk Wk;
				Wk.StepM = 3.0; Wk.Meander = 0.7f; Wk.WaveM = 40.0; Wk.Salt = FRDWildWorld::Hash(Cell.X * 64 + K, Cell.Y, W.Seed + 2824u);
				Wk.bWaterEnds = bWater; Wk.FieldMax = 0.12f; Wk.Keep = Keep; Wk.InBiome = &IsEither; Wk.MaxOff = 30;
				TArray<FVector2D> Pts;
				const ERDL28cEnd E = RDL28cWalkTo(W, O, Wk, P, T, Pts);
				FRDWTrail28 Tr;
				Tr.P = MoveTemp(Pts); Tr.Kind = 1;
				Tr.HalfW = 0.40f + 0.12f * FRDWildWorld::Rand01(Cell.X * 64 + K, Cell.Y, W.Seed + 2825u);          // (0.8 to 1.04 m wide)
				Tr.bFadeA = true; Tr.bFadeB = E != ERDL28cEnd::Road;
				Tr.Id = FRDWildWorld::Hash(Cell.X * 64 + K, Cell.Y, W.Seed + 2826u);
				Tr.Finish();
				if (Tr.Length() >= 30.f) RDL28cVerifyAdd(W, O, Tr, 0.2f, 20.0, *Set);
			}
		}
		// ---- the forest paths: a jittered 650 m lattice's nodes in the forests, joined to their neighbours by chance
		if (bAnyF)
		{
			constexpr double Fs = 650.0;
			TMap<FIntPoint, FRDL28cNode> Memo;
			auto Node = [&](int32 I, int32 J) -> FRDL28cNode
			{
				if (const FRDL28cNode* F = Memo.Find(FIntPoint(I, J))) return *F;
				FRDL28cNode Nn;
				Nn.P = FVector2D(W.Xs + (I + 0.2 + 0.6 * FRDWildWorld::Rand01(I, J, W.Seed + 2801u)) * Fs, W.Yw + (J + 0.2 + 0.6 * FRDWildWorld::Rand01(I, J, W.Seed + 2802u)) * Fs);
				if (FRDWildWorld::Rand01(I, J, W.Seed + 2803u) < 0.85f && Nn.P.X > W.Xs && Nn.P.X < W.Xn && Nn.P.Y > W.Yw && Nn.P.Y < W.Ye)
				{
					FRDWSample S; W.Sample(Nn.P.X, Nn.P.Y, S, false);
					Nn.bOk = IsForest.IsValidIndex(S.Biome) && IsForest[S.Biome] && S.W1 >= 0.5f && Open(S);
				}
				Memo.Add(FIntPoint(I, J), Nn);
				return Nn;
			};
			static const int32 EI[4] = { 1, 0, 1, 1 }, EJ[4] = { 0, 1, 1, -1 };
			static const float EP[4] = { 0.6f, 0.6f, 0.15f, 0.15f };
			auto Edge = [&](int32 I, int32 J, int32 D)
			{
				return FRDWildWorld::Rand01(I * 4 + D, J, W.Seed + 2804u) < EP[D] && Node(I, J).bOk && Node(I + EI[D], J + EJ[D]).bOk;
			};
			auto Degree = [&](int32 I, int32 J)
			{
				int32 Dg = 0;
				for (int32 D = 0; D < 4; ++D) Dg += (Edge(I, J, D) ? 1 : 0) + (Edge(I - EI[D], J - EJ[D], D) ? 1 : 0);
				return Dg;
			};
			const int32 I0 = FMath::FloorToInt((Own.Min.X - W.Xs) / Fs) - 1, I1 = FMath::FloorToInt((Own.Max.X - W.Xs) / Fs) + 1;
			const int32 J0 = FMath::FloorToInt((Own.Min.Y - W.Yw) / Fs) - 1, J1 = FMath::FloorToInt((Own.Max.Y - W.Yw) / Fs) + 1;
			for (int32 I = I0; I <= I1; ++I)
				for (int32 J = J0; J <= J1; ++J)
				{
					const FRDL28cNode A = Node(I, J);
					if (!A.bOk || !Own.IsInside(A.P)) continue;
					const int32 Da = Degree(I, J);
					// (where three or more meet: a small clearing, no tree, bush or log in it)
					if (Da >= 3 && !O.Blocked(A.P)) Set->Clearings.Add(FVector(A.P.X, A.P.Y, 5.0 + 4.0 * FRDWildWorld::Rand01(I, J, W.Seed + 2805u)));
					for (int32 D = 0; D < 4; ++D)
					{
						if (!Edge(I, J, D)) continue;
						const FRDL28cNode B = Node(I + EI[D], J + EJ[D]);
						const int32 Db = Degree(I + EI[D], J + EJ[D]);
						FRDL28cWalk Wk;
						Wk.StepM = 3.0; Wk.Meander = 0.5f; Wk.WaveM = 70.0; Wk.Salt = FRDWildWorld::Hash(I * 4 + D, J, W.Seed + 2806u);
						Wk.bWaterEnds = false; Wk.FieldMax = 0.12f; Wk.Keep = Keep; Wk.InBiome = &IsForest; Wk.MaxOff = 25;
						const float Hw = 0.5f + 0.3f * FRDWildWorld::Rand01(I * 4 + D, J, W.Seed + 2807u);
						const uint32 Id = FRDWildWorld::Hash(I * 4 + D, J, W.Seed + 2808u);
						TArray<FVector2D> Pts;
						const ERDL28cEnd E = RDL28cWalkTo(W, O, Wk, A.P, B.P, Pts);
						FRDWTrail28 Tr;
						Tr.P = MoveTemp(Pts); Tr.Kind = 2; Tr.HalfW = Hw; Tr.Id = Id;
						Tr.bFadeA = Da < 2; Tr.bFadeB = E == ERDL28cEnd::Reached ? Db < 2 : E != ERDL28cEnd::Road;
						Tr.Finish();
						const float Got = Tr.Length();
						if (Got >= 20.f) RDL28cVerifyAdd(W, O, Tr, 0.2f, 20.0, *Set);
						// (stopped short: the other end's half, walked back toward this one)
						if (E != ERDL28cEnd::Reached && Got < 0.85 * FVector2D::Distance(A.P, B.P))
						{
							const ERDL28cEnd E2 = RDL28cWalkTo(W, O, Wk, B.P, A.P, Pts);
							FRDWTrail28 Tb;
							Tb.P = MoveTemp(Pts); Tb.Kind = 2; Tb.HalfW = Hw; Tb.Id = Id ^ 0x5bd1e995u;
							Tb.bFadeA = Db < 2; Tb.bFadeB = E2 != ERDL28cEnd::Road;
							Tb.Finish();
							if (Tb.Length() >= 20.f) RDL28cVerifyAdd(W, O, Tb, 0.2f, 20.0, *Set);
						}
					}
				}
		}
		return Set;
	}

	/** the trails within a box: each trail's distance from its edge at a point (MaxM when none is nearer) */
	float RDL28cDistIn(const TArray<TSharedPtr<const FRDWTrailSet28>>& Sets, const FVector2D& P, float MaxM, const FRDWTrail28** OutT = nullptr, double* OutCenter = nullptr)
	{
		double Best = MaxM, BestC = 1e9;
		for (const TSharedPtr<const FRDWTrailSet28>& S : Sets)
			for (const FRDWTrail28& T : S->Trails)
			{
				if (!T.Box.ExpandBy(MaxM + T.HalfW + 1.0).IsInside(P)) continue;
				for (int32 I = 0; I + 1 < T.P.Num(); ++I)
				{
					const double Dc = RDL28cSegDist(P, T.P[I], T.P[I + 1]);
					const double De = FMath::Max(0.0, Dc - T.HalfW);
					if (De < Best || (De == Best && Dc < BestC)) { Best = De; BestC = Dc; if (OutT) *OutT = &T; }
				}
			}
		if (OutCenter) *OutCenter = BestC;
		return (float)Best;
	}
}

// ================================================================================================ the world's queries (any thread)
void FRDWildWorld::TrailsIn28(const FBox2D& B, TArray<TSharedPtr<const FRDWTrailSet28>>& Out) const
{
	if (!bReady || !B.bIsValid) return;
	// (the farmsteads': a footpath keeps within 250 m of its farmstead, which stands in its own great field's cell)
	if (FarmsBiome >= 0)
	{
		const double Gm = GreatFieldM, Pad = RDL28cFarmPadM;
		const int32 I0 = FMath::FloorToInt((B.Min.X - Pad) / Gm), I1 = FMath::FloorToInt((B.Max.X + Pad) / Gm);
		const int32 J0 = FMath::FloorToInt((B.Min.Y - Pad) / Gm), J1 = FMath::FloorToInt((B.Max.Y + Pad) / Gm);
		for (int32 Gi = I0; Gi <= I1; ++Gi)
			for (int32 Gj = J0; Gj <= J1; ++Gj)
			{
				const float Pr = Rand01(Gi, Gj, Seed + 85u);
				if (Pr < 0.40f || Pr >= 0.90f) continue;          // (only the crofts have a farmstead: FarmsteadsIn's own draw)
				TSharedPtr<const FRDWTrailSet28> S = RDL28cSlot(*this, 0, RDL28cKey(Gi, Gj), [this, Gi, Gj]() { return RDL28cMakeFarm(*this, FIntPoint(Gi, Gj)); });
				if (S.IsValid() && (S->Trails.Num() > 0 || S->Clearings.Num() > 0)) Out.Add(S);
			}
	}
	// (the 4 km cells': a trail keeps within RDL28cWildPadM of its cell)
	const double Cm = TrailCellM28, Pad = RDL28cWildPadM;
	const int32 I0 = FMath::FloorToInt((B.Min.X - Pad - Xs) / Cm), I1 = FMath::FloorToInt((B.Max.X + Pad - Xs) / Cm);
	const int32 J0 = FMath::FloorToInt((B.Min.Y - Pad - Yw) / Cm), J1 = FMath::FloorToInt((B.Max.Y + Pad - Yw) / Cm);
	for (int32 I = I0; I <= I1; ++I)
		for (int32 J = J0; J <= J1; ++J)
		{
			TSharedPtr<const FRDWTrailSet28> S = RDL28cSlot(*this, 1, RDL28cKey(I, J), [this, I, J]() { return RDL28cMakeWild(*this, FIntPoint(I, J)); });
			if (S.IsValid() && (S->Trails.Num() > 0 || S->Clearings.Num() > 0)) Out.Add(S);
		}
}

float RDWildTrailDist28(const FRDWildWorld& W, double X, double Y, float MaxM)
{
	const FVector2D P(X, Y);
	TArray<TSharedPtr<const FRDWTrailSet28>> Sets;
	W.TrailsIn28(FBox2D(P - FVector2D(MaxM + 2.0), P + FVector2D(MaxM + 2.0)), Sets);
	return RDL28cDistIn(Sets, P, MaxM);
}

void RDWildTrailSegs28(const FRDWildWorld& W, const FBox2D& Box, TArray<FVector4>& OutSegs, TArray<double>& OutHalf, TArray<FVector>& OutClear)
{
	TArray<TSharedPtr<const FRDWTrailSet28>> Sets;
	W.TrailsIn28(Box, Sets);
	for (const TSharedPtr<const FRDWTrailSet28>& S : Sets)
	{
		for (const FRDWTrail28& T : S->Trails)
		{
			const FBox2D Bx = Box.ExpandBy(T.HalfW + 0.5);
			if (!T.Box.Intersect(Bx)) continue;
			for (int32 I = 0; I + 1 < T.P.Num(); ++I)
			{
				const FVector2D& A = T.P[I]; const FVector2D& B = T.P[I + 1];
				if (FMath::Max(A.X, B.X) < Bx.Min.X || FMath::Min(A.X, B.X) > Bx.Max.X || FMath::Max(A.Y, B.Y) < Bx.Min.Y || FMath::Min(A.Y, B.Y) > Bx.Max.Y) continue;
				OutSegs.Add(FVector4(A.X, A.Y, B.X, B.Y));
				OutHalf.Add(T.HalfW);
			}
		}
		for (const FVector& C : S->Clearings)
			if (Box.ExpandBy(C.Z).IsInside(FVector2D(C.X, C.Y))) OutClear.Add(C);
	}
}

// ================================================================================================ the ribbons
/** the ribbons' state in play: a record per chunk near her (its component, the ground it was built for), the jobs' results */
struct FRDWTrailsRt28
{
	struct FRec { TWeakObjectPtr<UProceduralMeshComponent> Comp; uint64 Key = 0, Want = 0; bool bPending = false; int32 Tris = 0; };
	/** one chunk's ribbon: a copy of its drawn grid (heights cm, normals, colours) in, the mesh out (built on a worker) */
	struct FJob
	{
		FIntPoint Coord = FIntPoint::ZeroValue; uint64 Key = 0;
		FVector Org = FVector::ZeroVector;          // (the chunk's actor: its drawn vertices are relative to it, cm)
		double X0 = 0.0, Y0 = 0.0, ChunkM = 250.0, StCm = 200.0;
		int32 M = 0;
		TArray<int32> Ix; TArray<float> Z; TArray<FVector3f> N; TArray<FColor> C;
		TArray<FVector> V; TArray<int32> T; TArray<FVector> Nr; TArray<FVector2D> UV; TArray<FColor> Col; TArray<FProcMeshTangent> Tan;
		double Ms = 0.0; int32 Trails = 0;
	};
	TMap<FIntPoint, FRec> Recs;
	TQueue<TSharedPtr<FJob, ESPMode::ThreadSafe>, EQueueMode::Mpsc> Done;
	TArray<TWeakObjectPtr<UProceduralMeshComponent>> Free;
	int32 InFlight = 0, Built = 0, Applied = 0;
	double BuildMsMax = 0.0, ApplyMsMax = 0.0;
	float Timer = 0.f;
	bool bWarned = false;
};

namespace
{
	/** a ribbon's vertex as it is cut: local cm, across (-1 one edge, 1 the other), alpha (0-1) */
	struct FRDL28cRv { double X, Y; float U, A; };

	FRDL28cRv RDL28cLerpRv(const FRDL28cRv& P, const FRDL28cRv& Q, double T)
	{
		return { P.X + (Q.X - P.X) * T, P.Y + (Q.Y - P.Y) * T, P.U + (Q.U - P.U) * (float)T, P.A + (Q.A - P.A) * (float)T };
	}

	/** a convex polygon cut by a line: the part where D(v) <= 0 */
	template <typename FD>
	void RDL28cClip(const TArray<FRDL28cRv>& In, FD&& D, TArray<FRDL28cRv>& Out)
	{
		Out.Reset();
		const int32 N = In.Num();
		for (int32 I = 0; I < N; ++I)
		{
			const FRDL28cRv& P = In[I]; const FRDL28cRv& Q = In[(I + 1) % N];
			const double Dp = D(P), Dq = D(Q);
			if (Dp <= 0.0) Out.Add(P);
			if ((Dp < 0.0 && Dq > 0.0) || (Dp > 0.0 && Dq < 0.0)) Out.Add(RDL28cLerpRv(P, Q, Dp / (Dp - Dq)));
		}
	}

	/** a piece lying in one drawn triangle of cell (A, B) (bUpper: the one over its diagonal), its heights, normals and colours from that
	 *  triangle's corners, fanned into triangles facing up (the procedural mesh faces up where cross(V1 - V0, V2 - V0) points down) */
	void RDL28cEmit(FRDWTrailsRt28::FJob& J, const TArray<FRDL28cRv>& Poly, int32 A, int32 B, bool bUpper)
	{
		if (Poly.Num() < 3) return;
		double Area = 0.0;
		for (int32 I = 0; I < Poly.Num(); ++I) { const FRDL28cRv& P = Poly[I]; const FRDL28cRv& Q = Poly[(I + 1) % Poly.Num()]; Area += P.X * Q.Y - Q.X * P.Y; }
		if (FMath::Abs(Area) < 2.0) return;          // (under a square centimetre)
		const int32 M = J.M;
		const double Xa = J.Ix[A] * J.StCm, Xb = J.Ix[A + 1] * J.StCm, Ya = J.Ix[B] * J.StCm, Yb = J.Ix[B + 1] * J.StCm;
		const int32 I00 = A * M + B, I10 = (A + 1) * M + B, I01 = A * M + B + 1, I11 = (A + 1) * M + B + 1;
		const int32 Base = J.V.Num();
		for (const FRDL28cRv& P : Poly)
		{
			const double Fa = FMath::Clamp((P.X - Xa) / FMath::Max(1.0, Xb - Xa), 0.0, 1.0), Fb = FMath::Clamp((P.Y - Ya) / FMath::Max(1.0, Yb - Ya), 0.0, 1.0);
			double W00 = 0, W10 = 0, W01 = 0, W11 = 0;
			if (!bUpper) { W10 = Fa; W01 = Fb; W00 = FMath::Max(0.0, 1.0 - Fa - Fb); }
			else { W01 = 1.0 - Fa; W10 = 1.0 - Fb; W11 = FMath::Max(0.0, Fa + Fb - 1.0); }
			const double Ws = FMath::Max(1e-6, W00 + W10 + W01 + W11);
			W00 /= Ws; W10 /= Ws; W01 /= Ws; W11 /= Ws;
			const float Z = (float)(W00 * J.Z[I00] + W10 * J.Z[I10] + W01 * J.Z[I01] + W11 * J.Z[I11]);
			FVector Nr = FVector(J.N[I00]) * W00 + FVector(J.N[I10]) * W10 + FVector(J.N[I01]) * W01 + FVector(J.N[I11]) * W11;
			Nr = Nr.GetSafeNormal(); if (Nr.IsNearlyZero()) Nr = FVector::UpVector;
			auto Ch = [&](uint8 A0, uint8 A1, uint8 A2, uint8 A3) { return (uint8)FMath::Clamp(FMath::RoundToInt(W00 * A0 + W10 * A1 + W01 * A2 + W11 * A3), 0, 255); };
			const FColor& C00 = J.C[I00]; const FColor& C10 = J.C[I10]; const FColor& C01 = J.C[I01]; const FColor& C11 = J.C[I11];
			J.V.Add(FVector(P.X, P.Y, Z + RDL28cLiftCm));
			J.Nr.Add(Nr);
			J.UV.Add(FVector2D(P.U, 0.0));
			J.Col.Add(FColor(Ch(C00.R, C10.R, C01.R, C11.R), Ch(C00.G, C10.G, C01.G, C11.G), Ch(C00.B, C10.B, C01.B, C11.B), (uint8)FMath::Clamp(FMath::RoundToInt(P.A * 255.f), 0, 255)));
			const FVector Tg = (FVector(1, 0, 0) - Nr * Nr.X).GetSafeNormal();
			J.Tan.Add(FProcMeshTangent(Tg.IsNearlyZero() ? FVector(1, 0, 0) : Tg, false));
		}
		// (Area > 0: counter-clockwise seen from above, cross(V1 - V0, V2 - V0) up: reversed)
		for (int32 I = 1; I + 1 < Poly.Num(); ++I)
		{
			if (Area > 0.0) { J.T.Add(Base); J.T.Add(Base + I + 1); J.T.Add(Base + I); }
			else { J.T.Add(Base); J.T.Add(Base + I); J.T.Add(Base + I + 1); }
		}
	}

	/** a triangle of the ribbon cut along the chunk's drawn cells and their diagonals (from (a + 1, b) to (a, b + 1)) */
	void RDL28cCutTri(FRDWTrailsRt28::FJob& J, const FRDL28cRv& P0, const FRDL28cRv& P1, const FRDL28cRv& P2)
	{
		const double Mnx = FMath::Min3(P0.X, P1.X, P2.X), Mxx = FMath::Max3(P0.X, P1.X, P2.X);
		const double Mny = FMath::Min3(P0.Y, P1.Y, P2.Y), Mxy = FMath::Max3(P0.Y, P1.Y, P2.Y);
		const double Ext = J.Ix.Last() * J.StCm;
		if (Mxx < 0.0 || Mxy < 0.0 || Mnx > Ext || Mny > Ext) return;
		const int32 M = J.M;
		auto CellOf = [&](double L) { int32 A = 0; while (A + 2 < M && J.Ix[A + 1] * J.StCm <= L) ++A; return A; };
		const int32 A0 = CellOf(FMath::Max(0.0, Mnx)), A1 = CellOf(FMath::Min(Ext, Mxx));
		const int32 B0 = CellOf(FMath::Max(0.0, Mny)), B1 = CellOf(FMath::Min(Ext, Mxy));
		TArray<FRDL28cRv> Tri = { P0, P1, P2 }, Ta, Tb, Lo, Up;
		for (int32 A = A0; A <= A1; ++A)
			for (int32 B = B0; B <= B1; ++B)
			{
				const double Xa = J.Ix[A] * J.StCm, Xb = J.Ix[A + 1] * J.StCm, Ya = J.Ix[B] * J.StCm, Yb = J.Ix[B + 1] * J.StCm;
				RDL28cClip(Tri, [Xa](const FRDL28cRv& V) { return Xa - V.X; }, Ta);
				RDL28cClip(Ta, [Xb](const FRDL28cRv& V) { return V.X - Xb; }, Tb);
				RDL28cClip(Tb, [Ya](const FRDL28cRv& V) { return Ya - V.Y; }, Ta);
				RDL28cClip(Ta, [Yb](const FRDL28cRv& V) { return V.Y - Yb; }, Tb);
				if (Tb.Num() < 3) continue;
				const double Wa = FMath::Max(1.0, Xb - Xa), Wb = FMath::Max(1.0, Yb - Ya);
				auto Diag = [Xa, Ya, Wa, Wb](const FRDL28cRv& V) { return (V.X - Xa) / Wa + (V.Y - Ya) / Wb - 1.0; };
				RDL28cClip(Tb, Diag, Lo);
				RDL28cClip(Tb, [&Diag](const FRDL28cRv& V) { return -Diag(V); }, Up);
				RDL28cEmit(J, Lo, A, B, false);
				RDL28cEmit(J, Up, A, B, true);
			}
	}

	/** a chunk's ribbon: every trail crossing it, a strip sampled every 1.5 m or less, its edges HalfW either side, alpha by its ends' fade
	 *  and its kind, cut along the drawn triangles (a worker's: the world's trails are thread-safe, the grid is the job's copy) */
	void RDL28cBuildRibbon(const FRDWildWorld& W, FRDWTrailsRt28::FJob& J)
	{
		const double T0 = FPlatformTime::Seconds();
		const FBox2D Box(FVector2D(J.X0, J.Y0), FVector2D(J.X0 + J.ChunkM, J.Y0 + J.ChunkM));
		TArray<TSharedPtr<const FRDWTrailSet28>> Sets;
		W.TrailsIn28(Box.ExpandBy(2.0), Sets);
		static const float Strength[3] = { 1.f, 0.8f, 0.95f };
		for (const TSharedPtr<const FRDWTrailSet28>& S : Sets)
			for (const FRDWTrail28& T : S->Trails)
			{
				const FBox2D Near = Box.ExpandBy(T.HalfW + 2.0);
				if (!T.Box.Intersect(Near) || T.P.Num() < 2) continue;
				// (the samples along it, every 1.5 m or less, and the running length at each)
				TArray<FVector2D> Sp; TArray<float> Sl;
				for (int32 I = 0; I + 1 < T.P.Num(); ++I)
				{
					const double Ln = FVector2D::Distance(T.P[I], T.P[I + 1]);
					const int32 N = FMath::Max(1, FMath::CeilToInt(Ln / 1.5));
					for (int32 K = 0; K < N; ++K) { Sp.Add(FMath::Lerp(T.P[I], T.P[I + 1], (double)K / N)); Sl.Add(T.L[I] + (float)(Ln * K / N)); }
				}
				Sp.Add(T.P.Last()); Sl.Add(T.Length());
				const float Tot = T.Length();
				const float St = Strength[FMath::Clamp((int32)T.Kind, 0, 2)];
				bool bAny = false;
				TArray<FRDL28cRv> Le, Ri;
				Le.SetNumUninitialized(Sp.Num()); Ri.SetNumUninitialized(Sp.Num());
				for (int32 K = 0; K < Sp.Num(); ++K)
				{
					const FVector2D Dv = (Sp[FMath::Min(K + 1, Sp.Num() - 1)] - Sp[FMath::Max(K - 1, 0)]).GetSafeNormal();
					const FVector2D Nv(-Dv.Y, Dv.X);
					const float A = St * (T.bFadeA ? RDL28cSmooth(0.f, 6.f, Sl[K]) : 1.f) * (T.bFadeB ? RDL28cSmooth(0.f, 6.f, Tot - Sl[K]) : 1.f);
					const FVector2D Pl = (Sp[K] + Nv * T.HalfW - FVector2D(J.X0, J.Y0)) * 100.0, Pr = (Sp[K] - Nv * T.HalfW - FVector2D(J.X0, J.Y0)) * 100.0;
					Le[K] = { Pl.X, Pl.Y, -1.f, A }; Ri[K] = { Pr.X, Pr.Y, 1.f, A };
				}
				for (int32 K = 0; K + 1 < Sp.Num(); ++K)
				{
					if (!Near.IsInside(Sp[K]) && !Near.IsInside(Sp[K + 1])) continue;
					bAny = true;
					RDL28cCutTri(J, Le[K], Ri[K], Ri[K + 1]);
					RDL28cCutTri(J, Le[K], Ri[K + 1], Le[K + 1]);
				}
				if (bAny) ++J.Trails;
			}
		J.Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
	}

	/** the drawn surface's height (cm, relative to the chunk's corner) at a local point, as RDList18.cpp's RDL18DrawnZ */
	bool RDL28cDrawnZ(const ARDWildChunk* C, int32 Nv, double StCm, double Lx, double Ly, float& Z)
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
		if (Lx < 0.0 || Ly < 0.0 || Lx > (Nv - 1) * StCm || Ly > (Nv - 1) * StCm) return false;
		auto Cell = [&](double L, int32& A, double& F)
		{
			const double G = L / StCm;
			A = 0; while (A + 2 < M && Ix[A + 1] <= G) ++A;
			F = FMath::Clamp((G - Ix[A]) / FMath::Max(1, Ix[A + 1] - Ix[A]), 0.0, 1.0);
		};
		int32 A, B; double Fa, Fb; Cell(Lx, A, Fa); Cell(Ly, B, Fb);
		auto Pz = [&](int32 a, int32 b) { return S->ProcVertexBuffer[a * M + b].Position.Z; };
		const double Z00 = Pz(A, B), Z10 = Pz(A + 1, B), Z01 = Pz(A, B + 1), Z11 = Pz(A + 1, B + 1);
		Z = Fa + Fb <= 1.0 ? (float)(Z00 + (Z10 - Z00) * Fa + (Z01 - Z00) * Fb) : (float)(Z11 + (Z01 - Z11) * (1.0 - Fa) + (Z10 - Z11) * (1.0 - Fb));
		return true;
	}

	uint64 RDL28cChunkKey(const ARDWildChunk* C)
	{
		const FProcMeshSection* S = C && C->Ground ? C->Ground->GetProcMeshSection(0) : nullptr;
		uint64 K = (uint64)(uint32)C->Ticket16;
		K = K * 1000003ull ^ (uint64)(uint32)C->DrawEvery16;
		K = K * 1000003ull ^ (uint64)(S ? S->ProcVertexBuffer.Num() : 0);
		K = K * 1000003ull ^ (uint64)(UPTRINT)(S ? S->ProcVertexBuffer.GetData() : nullptr);
		return K == 0 ? 1 : K;
	}
}

void ARDDungeonGenerator::ReleaseWildTrails28()
{
	if (!WildTrailsRt28.IsValid()) return;
	FRDWTrailsRt28& R = *WildTrailsRt28;
	for (auto& Kv : R.Recs)
		if (UProceduralMeshComponent* P = Kv.Value.Comp.Get()) { P->ClearAllMeshSections(); P->SetVisibility(false); R.Free.Add(P); }
	R.Recs.Reset();
}

void ARDDungeonGenerator::TickWildTrails28(float Dt, const FVector2D& Her)
{
	if (!WildTrailsRt28.IsValid()) WildTrailsRt28 = MakeShared<FRDWTrailsRt28, ESPMode::ThreadSafe>();
	FRDWTrailsRt28& R = *WildTrailsRt28;
	auto Release = [&R](FRDWTrailsRt28::FRec& Rc)
	{
		if (UProceduralMeshComponent* P = Rc.Comp.Get()) { P->ClearAllMeshSections(); P->SetVisibility(false); R.Free.Add(P); }
		Rc.Comp = nullptr; Rc.Tris = 0;
	};
	const bool bOn = RDWildTrails28Switch() != 0 && Wild.IsValid() && Wild->bReady;
	// ---- the built ones laid: one a frame (the stale ones let go)
	{
		TSharedPtr<FRDWTrailsRt28::FJob, ESPMode::ThreadSafe> J;
		while (R.Done.Dequeue(J))
		{
			R.InFlight = FMath::Max(0, R.InFlight - 1);
			FRDWTrailsRt28::FRec* Rc = R.Recs.Find(J->Coord);
			if (!Rc) continue;
			Rc->bPending = false;
			if (!bOn || Rc->Want != J->Key) continue;
			{
				// (its chunk gone or being made again since the job was asked: dropped; the record goes on the next pass)
				TObjectPtr<ARDWildChunk>* Cp = WildChunks.Find(J->Coord);
				const ARDWildChunk* Cc = Cp ? Cp->Get() : nullptr;
				if (!IsValid(Cc) || Cc->bMaking) continue;
			}
			const double T0 = FPlatformTime::Seconds();
			++R.Built; R.BuildMsMax = FMath::Max(R.BuildMsMax, J->Ms);
			Rc->Key = J->Key;
			if (J->T.Num() == 0) { Release(*Rc); break; }
			UProceduralMeshComponent* P = Rc->Comp.Get();
			while (!P && R.Free.Num() > 0) P = R.Free.Pop().Get();
			if (!P)
			{
				P = RDNewProcMesh21(this);
				P->SetUsingAbsoluteLocation(true); P->SetUsingAbsoluteRotation(true); P->SetUsingAbsoluteScale(true);
				P->SetCollisionEnabled(ECollisionEnabled::NoCollision); P->SetCollisionProfileName(TEXT("NoCollision"));
				P->SetCastShadow(false); P->SetCanEverAffectNavigation(false); P->bUseAsyncCooking = true;
				P->SetMobility(EComponentMobility::Movable);
				P->RegisterComponent();
				WildTrailPool28.Add(P);
			}
			P->SetWorldLocationAndRotation(J->Org, FRotator::ZeroRotator);
			P->CreateMeshSection(0, J->V, J->T, J->Nr, J->UV, J->Col, J->Tan, false);
			if (WildTrailMaterial28) P->SetMaterial(0, WildTrailMaterial28);
			P->SetVisibility(CVarRDTrailRibbons28.GetValueOnGameThread() != 0);
			Rc->Comp = P; Rc->Tris = J->T.Num() / 3;
			++R.Applied; R.ApplyMsMax = FMath::Max(R.ApplyMsMax, (FPlatformTime::Seconds() - T0) * 1000.0);
			break;
		}
	}
	if (!bOn) { if (R.Recs.Num() > 0) ReleaseWildTrails28(); return; }
	{
		const bool bShow = CVarRDTrailRibbons28.GetValueOnGameThread() != 0;
		for (auto& Kv : R.Recs)
			if (UProceduralMeshComponent* P = Kv.Value.Comp.Get()) if (Kv.Value.Tris > 0 && P->IsVisible() != bShow) P->SetVisibility(bShow);
	}
	R.Timer -= Dt;
	if (R.Timer > 0.f) return;
	R.Timer = 0.25f;
	if (!WildTrailMaterial28)
	{
		if (!R.bWarned) { R.bWarned = true; UE_LOG(LogRDList28c, Warning, TEXT("RDL28C no WildTrailMaterial28 on the generator (977 trails): the trails are not drawn")); }
		return;
	}
	const double Keep = RDL28cRibbonM + 25.0;
	// ---- the records of chunks gone, made again or far: their ribbons let go
	for (auto It = R.Recs.CreateIterator(); It; ++It)
	{
		TObjectPtr<ARDWildChunk>* Cp = WildChunks.Find(It->Key);
		const ARDWildChunk* C = Cp ? Cp->Get() : nullptr;
		if (!IsValid(C) || C->bMaking || WildChunkNearM16(It->Key, Her) > Keep) { Release(It->Value); It.RemoveCurrent(); }
	}
	// ---- the chunks within reach, nearest first: a job for each whose drawn ground changed (two in flight at most)
	TArray<TPair<double, ARDWildChunk*>> Want;
	for (auto& Kv : WildChunks)
	{
		ARDWildChunk* C = Kv.Value;
		if (!IsValid(C) || C->bMaking || !C->Ground) continue;
		const double D = WildChunkNearM16(Kv.Key, Her);
		if (D > (R.Recs.Contains(Kv.Key) ? Keep : RDL28cRibbonM)) continue;
		Want.Add(TPair<double, ARDWildChunk*>(D, C));
	}
	Want.Sort([](const TPair<double, ARDWildChunk*>& A, const TPair<double, ARDWildChunk*>& B) { return A.Key < B.Key; });
	const int32 Nv = FMath::RoundToInt(WildChunkM / WildStepM) + 1;
	for (const TPair<double, ARDWildChunk*>& Wc : Want)
	{
		ARDWildChunk* C = Wc.Value;
		FRDWTrailsRt28::FRec& Rc = R.Recs.FindOrAdd(C->Coord);
		const uint64 K = RDL28cChunkKey(C);
		Rc.Want = K;
		if (Rc.Key == K || Rc.bPending || R.InFlight >= 2) continue;
		const FProcMeshSection* S = C->Ground->GetProcMeshSection(0);
		if (!S) continue;
		TSharedPtr<FRDWTrailsRt28::FJob, ESPMode::ThreadSafe> J = MakeShared<FRDWTrailsRt28::FJob, ESPMode::ThreadSafe>();
		const int32 Ev = FMath::Max(1, C->DrawEvery16);
		for (int32 I = 0; I < Nv; I += Ev) J->Ix.Add(I);
		if (J->Ix.Last() != Nv - 1) J->Ix.Add(Nv - 1);
		J->M = J->Ix.Num();
		const int32 Mm = J->M * J->M;
		if (S->ProcVertexBuffer.Num() < Mm) continue;
		J->Z.SetNumUninitialized(Mm); J->N.SetNumUninitialized(Mm); J->C.SetNumUninitialized(Mm);
		for (int32 I = 0; I < Mm; ++I)
		{
			const FProcMeshVertex& V = S->ProcVertexBuffer[I];
			J->Z[I] = (float)V.Position.Z; J->N[I] = FVector3f(V.Normal); J->C[I] = V.Color;
		}
		J->Coord = C->Coord; J->Key = K;
		J->Org = C->GetActorLocation();
		J->X0 = J->Org.X / 100.0; J->Y0 = J->Org.Y / 100.0; J->ChunkM = WildChunkM; J->StCm = WildStepM * 100.0;
		Rc.bPending = true; ++R.InFlight;
		TSharedPtr<FRDWildWorld, ESPMode::ThreadSafe> Wp = Wild;
		TSharedPtr<FRDWTrailsRt28, ESPMode::ThreadSafe> Rt = WildTrailsRt28;
		Async(EAsyncExecution::ThreadPool, [Wp, Rt, J]() { RDL28cBuildRibbon(*Wp, *J); Rt->Done.Enqueue(J); });
	}
}

// ================================================================================================ the tests' hooks
FString ARDDungeonGenerator::GetWildTrails28Info() const
{
	int32 Shown = 0, Tris = 0, InFlight = 0, Built = 0; double Bm = 0.0, Am = 0.0;
	if (WildTrailsRt28.IsValid())
	{
		const FRDWTrailsRt28& R = *WildTrailsRt28;
		for (const auto& Kv : R.Recs) if (Kv.Value.Comp.IsValid() && Kv.Value.Tris > 0) { ++Shown; Tris += Kv.Value.Tris; }
		InFlight = R.InFlight; Built = R.Built; Bm = R.BuildMsMax; Am = R.ApplyMsMax;
	}
	FString Cache = TEXT("0 0");
	if (Wild.IsValid() && Wild->TrailCache28.IsValid())
	{
		FRDWTrailCache28& C = *Wild->TrailCache28;
		FScopeLock Lk(&C.Lock);
		Cache = FString::Printf(TEXT("%d %d (made %d %d, longest %.0f %.0f ms, mean %.0f %.0f ms)"), C.Slots[0].Num(), C.Slots[1].Num(), C.Made[0], C.Made[1], C.MsMax[0], C.MsMax[1],
			C.Made[0] ? C.MsSum[0] / C.Made[0] : 0.0, C.Made[1] ? C.MsSum[1] / C.Made[1] : 0.0);
	}
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%.1f|%.1f|%s|%s"), RDWildTrails28Switch(), Shown, Tris, InFlight, Built, Bm, Am,
		WildTrailMaterial28 ? *WildTrailMaterial28->GetPathName() : TEXT("none"), *Cache);
}

TArray<FString> ARDDungeonGenerator::GetWildTrails28Near(float Xm, float Ym, float Rm) const
{
	TArray<FString> Out;
	if (!Wild.IsValid() || !Wild->bReady) return Out;
	const FVector2D P(Xm, Ym);
	TArray<TSharedPtr<const FRDWTrailSet28>> Sets;
	Wild->TrailsIn28(FBox2D(P - FVector2D(Rm), P + FVector2D(Rm)), Sets);
	for (const TSharedPtr<const FRDWTrailSet28>& S : Sets)
	{
		for (const FRDWTrail28& T : S->Trails)
		{
			if (!T.Box.ExpandBy(Rm).IsInside(P)) continue;
			bool bNear = false;
			for (int32 I = 0; I + 1 < T.P.Num() && !bNear; ++I) bNear = RDL28cSegDist(P, T.P[I], T.P[I + 1]) <= Rm;
			if (!bNear) continue;
			FString L = FString::Printf(TEXT("%d|%.3f|%u|%d|%d|"), (int32)T.Kind, T.HalfW, T.Id, T.bFadeA ? 1 : 0, T.bFadeB ? 1 : 0);
			for (int32 I = 0; I < T.P.Num(); ++I) L += FString::Printf(TEXT("%s%.2f,%.2f"), I ? TEXT(";") : TEXT(""), T.P[I].X, T.P[I].Y);
			Out.Add(MoveTemp(L));
		}
		for (const FVector& C : S->Clearings)
			if (FVector2D::Distance(P, FVector2D(C.X, C.Y)) <= Rm + C.Z) Out.Add(FString::Printf(TEXT("clearing|%.2f|%.2f|%.2f"), C.X, C.Y, C.Z));
	}
	return Out;
}

FString ARDDungeonGenerator::FindWildTrail28(const FString& Biome, float Xm, float Ym, float MaxKm, int32 Kind)
{
	if (!Wild.IsValid() || !Wild->bReady) return TEXT("none|world");
	const FRDWildWorld& W = *Wild;
	const int32* Bi = W.BiomeIndex.Find(Biome);
	if (!Bi) return TEXT("none|biome");
	const FVector2D Her(Xm, Ym);
	// (the biome's regions nearest her, their sites as the search's middles: her own point first)
	TArray<TPair<double, FVector2D>> Mids;
	Mids.Add(TPair<double, FVector2D>(0.0, Her));
	for (int32 K = 0; K < W.CellBiome.Num() && K < W.CellSite.Num(); ++K)
		if (W.CellBiome[K] == *Bi)
		{
			const double D = FVector2D::Distance(W.CellSite[K], Her);
			if (D < MaxKm * 1000.0) Mids.Add(TPair<double, FVector2D>(D, W.CellSite[K]));
		}
	Mids.Sort([](const TPair<double, FVector2D>& A, const TPair<double, FVector2D>& B) { return A.Key < B.Key; });
	if (Mids.Num() > 7) Mids.SetNum(7);
	for (const TPair<double, FVector2D>& Md : Mids)
	{
		TArray<TSharedPtr<const FRDWTrailSet28>> Sets;
		W.TrailsIn28(FBox2D(Md.Value - FVector2D(2000.0), Md.Value + FVector2D(2000.0)), Sets);
		struct FCand { double D; FVector2D P; FVector2D Dir; const FRDWTrail28* T; };
		TArray<FCand> Cands;
		for (const TSharedPtr<const FRDWTrailSet28>& S : Sets)
			for (const FRDWTrail28& T : S->Trails)
			{
				if (Kind >= 0 && T.Kind != Kind) continue;
				const float Tot = T.Length();
				if (Tot < 30.f) continue;
				for (float L = 12.f; L <= Tot - 12.f; L += 6.f)
				{
					int32 I = 0; while (I + 2 < T.P.Num() && T.L[I + 1] < L) ++I;
					const float Sg = FMath::Max(1e-3f, T.L[I + 1] - T.L[I]);
					const FVector2D P = FMath::Lerp(T.P[I], T.P[I + 1], (double)FMath::Clamp((L - T.L[I]) / Sg, 0.f, 1.f));
					FRDWSample Q; W.Sample(P.X, P.Y, Q, false);
					if (Q.Biome != *Bi || Q.W1 < 0.6f || Q.WaterKind != 0 || Q.Road > 0.f) continue;
					Cands.Add({ FVector2D::Distance(P, Her), P, (T.P[I + 1] - T.P[I]).GetSafeNormal(), &T });
				}
			}
		Cands.Sort([](const FCand& A, const FCand& B) { return A.D < B.D; });
		for (int32 C = 0; C < Cands.Num() && C < 60; ++C)
		{
			const FCand& Cd = Cands[C];
			// (no other trail within 12 m, no road within 10 m: the plants counted and the picture read are this trail's alone)
			bool bAlone = true;
			for (const TSharedPtr<const FRDWTrailSet28>& S : Sets)
			{
				for (const FRDWTrail28& T : S->Trails)
				{
					if (&T == Cd.T || !T.Box.ExpandBy(13.0).IsInside(Cd.P)) continue;
					for (int32 I = 0; I + 1 < T.P.Num() && bAlone; ++I) bAlone = RDL28cSegDist(Cd.P, T.P[I], T.P[I + 1]) > 12.0;
				}
				for (const FVector& Cl : S->Clearings) if (FVector2D::Distance(Cd.P, FVector2D(Cl.X, Cl.Y)) < Cl.Z + 10.0) bAlone = false;
				if (!bAlone) break;
			}
			for (int32 K = 0; K < 4 && bAlone; ++K)
			{
				FRDWSample Q; W.Sample(Cd.P.X + 10.0 * FMath::Cos(K * UE_HALF_PI), Cd.P.Y + 10.0 * FMath::Sin(K * UE_HALF_PI), Q, false);
				bAlone = Q.Road <= 0.f && Q.WaterKind == 0;
			}
			if (!bAlone) continue;
			return FString::Printf(TEXT("ok|%.2f|%.2f|%d|%.3f|%.4f|%.4f|%u"), Cd.P.X, Cd.P.Y, (int32)Cd.T->Kind, Cd.T->HalfW, Cd.Dir.X, Cd.Dir.Y, Cd.T->Id);
		}
	}
	return TEXT("none|no trail of the biome found");
}

FString ARDDungeonGenerator::GetWildTrailRibbons28(float Xm, float Ym, float Rm) const
{
	int32 Nv = 0, Under = 0, Over = 0, Down = 0, Ribbons = 0;
	double Mn = 1e9, Mx = -1e9;
	if (WildTrailsRt28.IsValid())
	{
		const int32 Nvc = FMath::RoundToInt(WildChunkM / WildStepM) + 1;
		const double StCm = WildStepM * 100.0;
		for (const auto& Kv : WildTrailsRt28->Recs)
		{
			UProceduralMeshComponent* P = Kv.Value.Comp.Get();
			if (!P || Kv.Value.Tris == 0) continue;
			const FProcMeshSection* S = P->GetProcMeshSection(0);
			const TObjectPtr<ARDWildChunk>* Cp = WildChunks.Find(Kv.Key);
			const ARDWildChunk* C = Cp ? Cp->Get() : nullptr;
			if (!S || !IsValid(C)) continue;
			++Ribbons;
			const FVector O = P->GetComponentLocation(), Oc = C->GetActorLocation();
			for (const FProcMeshVertex& V : S->ProcVertexBuffer)
			{
				const FVector Wp = O + V.Position;
				if (FVector2D::Distance(FVector2D(Wp.X / 100.0, Wp.Y / 100.0), FVector2D(Xm, Ym)) > Rm) continue;
				float Gz;
				if (!RDL28cDrawnZ(C, Nvc, StCm, Wp.X - Oc.X, Wp.Y - Oc.Y, Gz)) continue;
				const double Dz = Wp.Z - (Gz + Oc.Z);
				++Nv; Mn = FMath::Min(Mn, Dz); Mx = FMath::Max(Mx, Dz);
				if (Dz < 0.0) ++Under;
				if (Dz > 10.0) ++Over;
			}
			for (int32 I = 0; I + 2 < S->ProcIndexBuffer.Num(); I += 3)
			{
				const FVector A = S->ProcVertexBuffer[S->ProcIndexBuffer[I]].Position, B = S->ProcVertexBuffer[S->ProcIndexBuffer[I + 1]].Position, D = S->ProcVertexBuffer[S->ProcIndexBuffer[I + 2]].Position;
				const FVector Wa = O + A;
				if (FVector2D::Distance(FVector2D(Wa.X / 100.0, Wa.Y / 100.0), FVector2D(Xm, Ym)) > Rm) continue;
				if (FVector::CrossProduct(B - A, D - A).Z > 0.0) ++Down;          // (faces up where the cross points down)
			}
		}
	}
	return FString::Printf(TEXT("%d|%.2f|%.2f|%d|%d|%d|%d"), Nv, Nv ? Mn : 0.0, Nv ? Mx : 0.0, Under, Over, Down, Ribbons);
}

bool ARDDungeonGenerator::ViewFromAbove28(float Xm, float Ym, float UpM, float Yaw)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC) return false;
	if (UpM <= 0.f)
	{
		if (APawn* Pw = PC->GetPawn()) PC->SetViewTarget(Pw);
		if (IsValid(WildTrailCam28)) WildTrailCam28->Destroy();
		WildTrailCam28 = nullptr;
		return true;
	}
	if (!Wild.IsValid() || !Wild->bReady || !GetWorld()) return false;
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
	// (the drawn ground under the point, else the world's model)
	float Gz = Wild->ToZ(RDPool34Height(*Wild, Xm, Ym));
	const FIntPoint Co(FMath::FloorToInt(Xm / WildChunkM), FMath::FloorToInt(Ym / WildChunkM));
	if (const TObjectPtr<ARDWildChunk>* Cp = WildChunks.Find(Co))
	{
		float Dz;
		const ARDWildChunk* C = Cp->Get();
		if (IsValid(C))
		{
			const FVector O = C->GetActorLocation();
			if (RDL28cDrawnZ(C, FMath::RoundToInt(WildChunkM / WildStepM) + 1, WildStepM * 100.0, Xm * 100.0 - O.X, Ym * 100.0 - O.Y, Dz)) Gz = Dz + O.Z;
		}
	}
	Cam->SetActorLocationAndRotation(FVector(Xm * 100.0, Ym * 100.0, Gz + UpM * 100.0), FRotator(-90.f, Yaw, 0.f));
	PC->SetViewTarget(Cam);
	return true;
}

// ================================================================================================ RDWildProbe's -Trails28
bool RDWildTrails28Probe(const FRDWildWorld& W, const TArray<FString>& Want, double X, double Y, double Half, FString& Out)
{
	for (const FString& Bn : Want)
	{
		const int32* Bi = W.BiomeIndex.Find(Bn.TrimStartAndEnd());
		if (!Bi) { Out += FString::Printf(TEXT("biome|%s|missing\n"), *Bn); continue; }
		// (the biome's region whose site is nearest the point)
		double Bd = 1e18; FVector2D C(X, Y);
		for (int32 K = 0; K < W.CellBiome.Num() && K < W.CellSite.Num(); ++K)
			if (W.CellBiome[K] == *Bi) { const double D = FVector2D::Distance(W.CellSite[K], FVector2D(X, Y)); if (D < Bd) { Bd = D; C = W.CellSite[K]; } }
		if (Bd > 1e17) { Out += FString::Printf(TEXT("biome|%s|no region\n"), *Bn); continue; }
		const double T0 = FPlatformTime::Seconds();
		const FBox2D Box(C - FVector2D(Half), C + FVector2D(Half));
		TArray<TSharedPtr<const FRDWTrailSet28>> Sets;
		W.TrailsIn28(Box, Sets);
		const double Tm = (FPlatformTime::Seconds() - T0) * 1000.0;
		// (the trails in the square by kind (their length inside it), the clearings; what they cross, sampled every metre as the chunks sample)
		int32 Nk[3] = { 0, 0, 0 }, Ncl = 0;
		double Km[3] = { 0.0, 0.0, 0.0 };
		int32 Ns = 0, Fields = 0, Roads = 0, Water = 0, Terr = 0, Yards = 0, Crossed = 0;
		TArray<const FRDWTrail28*> Ts;
		for (const TSharedPtr<const FRDWTrailSet28>& S : Sets)
		{
			for (const FRDWTrail28& T : S->Trails)
			{
				if (!T.Box.Intersect(Box)) continue;
				Ts.Add(&T);
				double In = 0.0; bool bFieldHere = false;
				for (int32 I = 0; I + 1 < T.P.Num(); ++I)
				{
					const double Ln = FVector2D::Distance(T.P[I], T.P[I + 1]);
					if (Box.IsInside((T.P[I] + T.P[I + 1]) * 0.5)) In += Ln;
					const int32 N = FMath::Max(1, FMath::CeilToInt(Ln));
					for (int32 K = 0; K < N; ++K)
					{
						const FVector2D Q = FMath::Lerp(T.P[I], T.P[I + 1], (double)K / N);
						if (!Box.IsInside(Q)) continue;
						FRDWSample Sm; W.Sample(Q.X, Q.Y, Sm, true);
						++Ns;
						if (Sm.Field > 0.3f) { ++Fields; bFieldHere = true; }
						if (Sm.Road > 0.15f) ++Roads;
						if (Sm.WaterKind != 0) ++Water;
						if (Sm.Terrace > 0.f) ++Terr;
						if (Sm.FarmKind == 4) ++Yards;
					}
				}
				if (In > 0.0) { ++Nk[FMath::Clamp((int32)T.Kind, 0, 2)]; Km[FMath::Clamp((int32)T.Kind, 0, 2)] += In / 1000.0; }
				if (bFieldHere) ++Crossed;
			}
			for (const FVector& Cl : S->Clearings) if (Box.IsInside(FVector2D(Cl.X, Cl.Y))) ++Ncl;
		}
		// (the biome's ground on a 4 m grid, and the share of it on a trail (within its half width of its line))
		TMultiMap<FIntPoint, TPair<int32, int32>> Hash;          // (16 m cells -> trail, segment)
		for (int32 Ti = 0; Ti < Ts.Num(); ++Ti)
			for (int32 I = 0; I + 1 < Ts[Ti]->P.Num(); ++I)
			{
				const FVector2D& A = Ts[Ti]->P[I]; const FVector2D& B = Ts[Ti]->P[I + 1];
				const double Pd = Ts[Ti]->HalfW + 0.1;
				for (int32 Ci = FMath::FloorToInt((FMath::Min(A.X, B.X) - Pd) / 16.0); Ci <= FMath::FloorToInt((FMath::Max(A.X, B.X) + Pd) / 16.0); ++Ci)
					for (int32 Cj = FMath::FloorToInt((FMath::Min(A.Y, B.Y) - Pd) / 16.0); Cj <= FMath::FloorToInt((FMath::Max(A.Y, B.Y) + Pd) / 16.0); ++Cj)
						Hash.Add(FIntPoint(Ci, Cj), TPair<int32, int32>(Ti, I));
			}
		const int32 Ng = FMath::FloorToInt(2.0 * Half / 4.0);
		TArray<int32> RowB, RowT; RowB.SetNumZeroed(Ng); RowT.SetNumZeroed(Ng);
		ParallelFor(Ng, [&](int32 I)
		{
			for (int32 J = 0; J < Ng; ++J)
			{
				const FVector2D Q = Box.Min + FVector2D(I * 4.0 + 2.0, J * 4.0 + 2.0);
				if (W.BiomeAt(Q.X, Q.Y) != *Bi) continue;
				++RowB[I];
				for (auto It = Hash.CreateConstKeyIterator(FIntPoint(FMath::FloorToInt(Q.X / 16.0), FMath::FloorToInt(Q.Y / 16.0))); It; ++It)
				{
					const FRDWTrail28* T = Ts[It.Value().Key];
					if (RDL28cSegDist(Q, T->P[It.Value().Value], T->P[It.Value().Value + 1]) <= T->HalfW) { ++RowT[I]; break; }
				}
			}
		});
		int64 NB = 0, NT = 0;
		for (int32 I = 0; I < Ng; ++I) { NB += RowB[I]; NT += RowT[I]; }
		Out += FString::Printf(TEXT("biome|%s|site|%.0f|%.0f|half|%.0f|ground points|%lld|on trails|%lld|share|%.5f|made ms|%.0f\n"), *Bn, C.X, C.Y, Half, NB, NT, NB ? (double)NT / NB : 0.0, Tm);
		Out += FString::Printf(TEXT("kinds|%s|footpaths|%d|%.2f km|animal trails|%d|%.2f km|forest paths|%d|%.2f km|clearings|%d\n"), *Bn, Nk[0], Km[0], Nk[1], Km[1], Nk[2], Km[2], Ncl);
		Out += FString::Printf(TEXT("cross|%s|samples|%d|fields|%d|trails over a field|%d|roads|%d|water|%d|terraces|%d|yards|%d\n"), *Bn, Ns, Fields, Crossed, Roads, Water, Terr, Yards);
	}
	return true;
}
