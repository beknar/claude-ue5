// The user's list of 2026-12-09, PR 6: Graymourne's docks (RDClutter26Docks.h; docs/improvements26_plan.md's "PR 6").
//   "In graymourne, the docks need more clutter and chaos to make them look organic": a layer of PR 5's clutter ("docks", run in Graymourne only:
//   the port plan with its harbour) that lays, from hashes of the town's seed alone:
//   - by PR 5's rules (RunKind: PCG at run time, or the same rules in C++), over the dock's edge and a band of quay ground 1.2 to 13.5 m from the
//     water (DockEdge points, added here) and the pier decks' sides (PR 5's): crates, barrels, sacks and baskets (Chaos-settled piles now and
//     then), fish crates and ice boxes, coiled ropes, nets lying (their materials sway), drying frames, mooring posts at the edge only, buoys,
//     anchors and traps, buckets, broken planks and debris; each kind denser at the water (its water boost) and thinning inland; wet planks and
//     water stains (decals) and the ground's wetness at the water's edge
//   - by PR 5's rules over the warehouses' wall feet (their kind only): stacked goods, clustered toward their doors
//   - by this layer's own points (laid through PR 5's one door, LayKind, its hard rules asked again): sacks, tool boxes and buckets either side of
//     each warehouse's door; fish crates, buckets and loose fish round each fish rack with fish guts and scales (decals) and flies over it; mud
//     (a decal and the ground's B channel) where the town's streets come down to the quay; a chimney and pots on each warehouse's ridge with its
//     smoke; gulls over the harbour (Hivemind's NS_Seagull, when 975 fx found it)
//   - never on a walked way: the piers' middles (PR 5's lanes), and (added to PR 5's Clutter26Lanes here) the ramps' heads, the gangplanks'
//     landings, the piers' roots and the quay's way (the line along the quay most free of the town's own things)
// rd.Docks26 0 lays none of it (rd.Clutter26 0 none of the clutter).
#include "RD/RDClutter26Docks.h"
#include "RD/RDClutter26.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Containers/Ticker.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDDocks26, Log, All);

static TAutoConsoleVariable<int32> CVarRDDocks26(TEXT("rd.Docks26"), 1,
	TEXT("The list of 2026-12-09, PR 6: Graymourne's docks' clutter (RDClutter26Docks.cpp); 0 none of it (the clutter's other layers stay)."), ECVF_Default);
static TAutoConsoleVariable<float> CVarRDDocks26SliceMs(TEXT("rd.Docks26SliceMs"), 8.f,
	TEXT("PR 6's docks: the kinds are laid over frames, a slice a frame of about this many ms (the layer's own reading of the harbour in the first; "
	     "p26b: laid in one call they were 640 ms, one kind 139 ms)."), ECVF_Default);

bool RDDocks26On() { return CVarRDDocks26.GetValueOnGameThread() != 0; }

namespace
{
	// (the dock kinds this layer runs by PR 5's rules, over the DockEdge band; the warehouses' by their wall feet; its own: the layer's points)
	// (the nets early: laid after the crates and ropes, p26b's apart rule left them no place)
	const TCHAR* const RDCl26dEdgeKinds[] = { TEXT("DkPosts"), TEXT("DkFrames"), TEXT("DkNets"), TEXT("DkCrates"), TEXT("DkBarrels"), TEXT("DkSacks"), TEXT("DkFish"),
		TEXT("DkGear"), TEXT("DkRopes"), TEXT("DkBuckets"), TEXT("DkPlanks"), TEXT("DkDebris"), TEXT("DkWetEdge"), TEXT("DkEdgeStain") };
	const TCHAR* const RDCl26dWhKind = TEXT("DkWhPiles");
	const TCHAR* const RDCl26dDoorKind = TEXT("DkWhDoor");
	const TCHAR* const RDCl26dRackKind = TEXT("DkRackBits");
	const TCHAR* const RDCl26dMudKind = TEXT("DkMud");
	const FIntPoint RDCl26dDir4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };          // (FTownBld::DoorSide's order)

	inline float RDCl26dU(uint32 H) { return (float)((H * 2654435761u) >> 8) / 16777216.f; }
	inline uint32 RDCl26dH(uint32 Seed, const FVector& P) { return HashCombine(Seed, GetTypeHash(FIntPoint(FMath::RoundToInt(P.X / 10.f), FMath::RoundToInt(P.Y / 10.f)))); }
	inline float RDCl26dYaw(const FVector& V) { return FMath::RadiansToDegrees(FMath::Atan2(V.Y, V.X)); }
	float RDCl26dSegDist(const FVector& P, const FVector& A, const FVector& B)
	{
		const FVector2D Q(P.X, P.Y), A2(A.X, A.Y), Ab = FVector2D(B.X, B.Y) - A2;
		const double L2 = Ab.SizeSquared();
		const double T = L2 > 1e-4 ? FMath::Clamp(FVector2D::DotProduct(Q - A2, Ab) / L2, 0.0, 1.0) : 0.0;
		return (float)FVector2D::Distance(Q, A2 + Ab * T);
	}

	/** the walked ways (PR 5's lanes and the docks'), read once a laying */
	struct FRDCl26dLanes
	{
		TArray<FVector> A, B; TArray<float> Half; TArray<uint8> Kind;
		/** how far a footprint of radius R at P keeps off the cores of the ways whose kinds are in the mask (bit per kind; negative: on one).
		 *  As the tests measure: a street's or path's core by the piece's place, every other way's by its footprint (R) */
		float Clear(const FVector& P, float R, uint32 KindMask) const
		{
			float Best = 1e9f;
			for (int32 I = 0; I < A.Num(); ++I)
			{
				if (!(KindMask & (1u << Kind[I]))) continue;
				Best = FMath::Min(Best, RDCl26dSegDist(P, A[I], B[I]) - Half[I] - (Kind[I] <= 1 ? 0.f : R));
			}
			return Best;
		}
	};

	/** the last laying's counts (tests) */
	struct FRDCl26dStats
	{
		TWeakObjectPtr<ARDClutter26> Of;
		bool bOn = false; double Ms = 0.0;
		/** over frames: all the slices' time, how many, the first's part before its kinds (the harbour read, the ways kept, the marks), laid to
		 *  the end; PCG's queue asked (rd.ClutterPcg26) instead of this layer's slices for the kinds by PR 5's rules */
		double TotalMs = 0.0, SyncMs = 0.0; int32 Slices = 0; bool bDone = false, bPcg = false;
		int32 Band = 0, Racks = 0, Chimneys = 0, Smokes = 0, Gulls = 0, Mud = 0, Own = 0, Flies = 0, Guts = 0, LaneRefused = 0, Keep = 0;
		TMap<FName, int32> Kinds;
		/** the layer's own kinds: their candidates, those off the ways, and what LayKind refused of the rest */
		TMap<FName, FString> OwnWhy;
		FString Why;
		TArray<FVector> RackAt; TArray<float> RackYaw; TArray<FVector> ChimneyAt; TArray<int32> ChimneyBld;
	};
	FRDCl26dStats GRDCl26dStats;

	/** the docks read once a town (the quay's way is searched: about 5 000 points asked) */
	struct FRDCl26dCache { TWeakObjectPtr<const ARDSection> Of; int32 Blds = -1, Spots = -1, Ramps = -1; FRDDocks26 D; };
	FRDCl26dCache GRDCl26dCache;
}

// ================================================================================================ the harbour read (ARDSection)
void ARDSection::Clutter26Docks(FRDDocks26& D) const
{
	if (GRDCl26dCache.Of.Get() == this && GRDCl26dCache.Blds == TownBlds.Num() && GRDCl26dCache.Spots == TownSpots.Num() && GRDCl26dCache.Ramps == TownRampTops.Num())
	{
		D = GRDCl26dCache.D;
		return;
	}
	D = FRDDocks26();
	if (!Generator || TownHarbour.Area() <= 0 || Type.Num() != N * N || Owner.Num() != N * N) return;
	const float M = TileSize24();
	const FIntRect& H = TownHarbour;
	auto IsPier = [&](const FIntPoint& T) { for (const FIntRect& R : TownPiers) if (R.Contains(T)) return true; return false; };
	auto Water = [&](const FIntPoint& T) { return In(T) && InHarbourWater(T) && !IsPier(T); };
	auto Land = [&](const FIntPoint& T) { return In(T) && !H.Contains(T) && IsWalkable(T) && Owner[Idx(T)] == 1000; };
	auto Flat = [](const FVector& V) { return FVector(V.X, V.Y, 0.f); };
	// ---- the main quay: the harbour's side with the most open ground beyond it
	int32 Best = -1, BestN = 0;
	for (int32 Sd = 0; Sd < 4; ++Sd)
	{
		int32 Cnt = 0;
		if (Sd < 2) { const int32 X = Sd == 0 ? H.Min.X - 1 : H.Max.X; for (int32 Y = H.Min.Y; Y < H.Max.Y; ++Y) if (Land(FIntPoint(X, Y))) ++Cnt; }
		else { const int32 Y = Sd == 2 ? H.Min.Y - 1 : H.Max.Y; for (int32 X = H.Min.X; X < H.Max.X; ++X) if (Land(FIntPoint(X, Y))) ++Cnt; }
		if (Cnt > BestN) { BestN = Cnt; Best = Sd; }
	}
	if (Best < 0) return;
	const FVector Lo = Flat(LocalToWorld(H.Min)) - FVector(M * 0.5f, M * 0.5f, 0.f), Hi = Flat(LocalToWorld(H.Max - FIntPoint(1, 1))) + FVector(M * 0.5f, M * 0.5f, 0.f);
	D.WaterLo = Lo; D.WaterHi = Hi;
	D.Land = FVector(RDCl26dDir4[Best].X, RDCl26dDir4[Best].Y, 0.f);
	switch (Best)
	{
	case 0: D.EdgeA = FVector(Lo.X, Lo.Y, 0.f); D.EdgeB = FVector(Lo.X, Hi.Y, 0.f); break;
	case 1: D.EdgeA = FVector(Hi.X, Lo.Y, 0.f); D.EdgeB = FVector(Hi.X, Hi.Y, 0.f); break;
	case 2: D.EdgeA = FVector(Lo.X, Lo.Y, 0.f); D.EdgeB = FVector(Hi.X, Lo.Y, 0.f); break;
	default: D.EdgeA = FVector(Lo.X, Hi.Y, 0.f); D.EdgeB = FVector(Hi.X, Hi.Y, 0.f); break;
	}
	// ---- the piers: their middles from the end on the land (root) out to their tip
	for (const FIntRect& R : TownPiers)
	{
		FRDDocks26::FPier P;
		const bool bAlongX = R.Width() >= R.Height();
		P.Lo = Flat(LocalToWorld(R.Min)) - FVector(M * 0.5f, M * 0.5f, 0.f); P.Hi = Flat(LocalToWorld(R.Max - FIntPoint(1, 1))) + FVector(M * 0.5f, M * 0.5f, 0.f);
		const FVector Mid = (P.Lo + P.Hi) * 0.5f;
		if (bAlongX)
		{
			const bool bRootLo = !Water(FIntPoint(R.Min.X - 1, R.Min.Y)) && In(FIntPoint(R.Min.X - 1, R.Min.Y));
			P.Root = FVector(bRootLo ? P.Lo.X : P.Hi.X, Mid.Y, 0.f); P.Tip = FVector(bRootLo ? P.Hi.X : P.Lo.X, Mid.Y, 0.f);
			P.Half = R.Height() * M * 0.5f;
		}
		else
		{
			const bool bRootLo = !Water(FIntPoint(R.Min.X, R.Min.Y - 1)) && In(FIntPoint(R.Min.X, R.Min.Y - 1));
			P.Root = FVector(Mid.X, bRootLo ? P.Lo.Y : P.Hi.Y, 0.f); P.Tip = FVector(Mid.X, bRootLo ? P.Hi.Y : P.Lo.Y, 0.f);
			P.Half = R.Width() * M * 0.5f;
		}
		P.U = (P.Tip - P.Root).GetSafeNormal2D();
		D.Piers.Add(P);
	}
	// ---- the gangplanks' landings (RDPort21.cpp's ships) and the pier's middle across from each
	for (const FTownSpot& Sp : TownSpots)
	{
		FTransform Xf; FVector2D Hh; FString K; FVector Pa, Pb;
		if (Sp.Kind != TS_Ship || !ShipXf21(Sp, Xf, Hh, K, Pa, Pb)) continue;
		const FVector A = Flat(Pa);
		const FRDDocks26::FPier* Pr = D.Piers.IsValidIndex(Sp.Bld) ? &D.Piers[Sp.Bld] : nullptr;
		if (!Pr) for (const FRDDocks26::FPier& Q : D.Piers) if (!Pr || RDCl26dSegDist(A, Q.Root, Q.Tip) < RDCl26dSegDist(A, Pr->Root, Pr->Tip)) Pr = &Q;
		if (!Pr) continue;
		D.Planks.Add(TPair<FVector, FVector>(A, Pr->Root + Pr->U * FVector::DotProduct(A - Pr->Root, Pr->U)));
	}
	// ---- the ramps' heads and the way inland from each (HarbourBuild's: top on the quay, foot in the water)
	for (int32 I = 0; I < TownRampTops.Num() && I < TownRampFeet.Num(); ++I)
		D.Ramps.Add(TPair<FVector, FVector>(Flat(TownRampTops[I]), (Flat(TownRampTops[I]) - Flat(TownRampFeet[I])).GetSafeNormal2D()));
	// ---- the quay's way: the line along the main quay, 2 to 15 m in, where the town's own things (its blocked tiles, footprints, spots and posts)
	// leave the most room; cut to its first and last free point
	{
		const FVector Al = (D.EdgeB - D.EdgeA).GetSafeNormal2D();
		const float Len = FVector::Dist2D(D.EdgeA, D.EdgeB);
		auto Free = [&](const FVector& P)
		{
			if (!Clutter26TileWhy(P, 0).IsEmpty() || !Clutter26FootWhy(P, 50.f).IsEmpty()) return false;
			for (const FTownSpot& Sp : TownSpots)
			{
				if (Sp.Kind == TS_Pier || Sp.Kind == TS_Ship || Sp.Kind == TS_Boat || Sp.Kind == TS_Wreck) continue;
				if (FVector::DistSquared2D(Sp.At, P) < FMath::Square(Sp.Kind == TS_Well ? 350.f : 150.f)) return false;
			}
			for (const auto& Po : TownPosts) if (FVector::DistSquared2D(Po.At, P) < FMath::Square(100.f)) return false;
			return true;
		};
		int32 BestFree = -1; float BestOff = 0.f; int32 BestFirst = -1, BestLast = -1;
		const int32 Ns = FMath::Max(1, FMath::FloorToInt(Len / 100.f));
		for (float Off = 200.f; Off <= 1500.f; Off += 50.f)
		{
			int32 Nf = 0, First = -1, Last = -1;
			for (int32 I = 0; I < Ns; ++I)
			{
				const FVector P = D.EdgeA + Al * ((I + 0.5f) * 100.f) + D.Land * Off;
				if (!Free(P)) continue;
				++Nf; if (First < 0) First = I; Last = I;
			}
			if (Nf > BestFree) { BestFree = Nf; BestOff = Off; BestFirst = First; BestLast = Last; }
		}
		D.QuaySamples = Ns; D.QuayFree = FMath::Max(BestFree, 0); D.QuayOff = BestOff;
		if (BestFree >= 10 && BestLast > BestFirst)
		{
			D.QuayA = D.EdgeA + Al * ((BestFirst + 0.5f) * 100.f) + D.Land * BestOff;
			D.QuayB = D.EdgeA + Al * ((BestLast + 0.5f) * 100.f) + D.Land * BestOff;
			D.QuayHalf = 120.f;
		}
	}
	// ---- the band of quay ground: open ground 1.2 to 13.5 m from the water, two points a tile, each's way out from the nearest water
	{
		const FIntRect Rr(H.Min - FIntPoint(6, 6), H.Max + FIntPoint(6, 6));
		for (int32 X = Rr.Min.X; X < Rr.Max.X; ++X)
			for (int32 Y = Rr.Min.Y; Y < Rr.Max.Y; ++Y)
			{
				const FIntPoint T(X, Y);
				if (!Land(T) || IsPier(T)) continue;
				const FVector C = Flat(LocalToWorld(T));
				// (two points a tile on a diagonal, the other diagonal on the next tile: four a tile were 2408 points and 666 ms of laying with
				// the C++ back-end in n26g, and the kinds' pruning kept few of them)
				const bool bEven = ((X + Y) & 1) == 0;
				const int32 Ks[2] = { bEven ? 0 : 1, bEven ? 3 : 2 };
				for (const int32 K : Ks)
				{
					const FVector P = C + FVector((K & 1) ? M * 0.25f : -M * 0.25f, (K & 2) ? M * 0.25f : -M * 0.25f, 0.f);
					// (the nearest water: the nearest point of the nearest water tile within 6 tiles)
					float Bd = 1e9f; FVector Bq = P;
					for (int32 Dx = -6; Dx <= 6; ++Dx)
						for (int32 Dy = -6; Dy <= 6; ++Dy)
						{
							const FIntPoint O = T + FIntPoint(Dx, Dy);
							if (!Water(O)) continue;
							const FVector Oc = Flat(LocalToWorld(O));
							const FVector Q(FMath::Clamp(P.X, Oc.X - M * 0.5f, Oc.X + M * 0.5f), FMath::Clamp(P.Y, Oc.Y - M * 0.5f, Oc.Y + M * 0.5f), 0.f);
							const float Dd = FVector::Dist2D(P, Q);
							if (Dd < Bd) { Bd = Dd; Bq = Q; }
						}
					if (Bd < 120.f || Bd > 1350.f) continue;
					FRDClutterPoint26 Pt; Pt.Zone = ERDClutterZone26::DockEdge; Pt.At = P; Pt.Out = (P - Bq).GetSafeNormal2D(); Pt.Bld = -1;
					if (Pt.Out.IsNearlyZero()) Pt.Out = D.Land;
					D.Band.Add(Pt);
				}
			}
	}
	D.bOk = true;
	GRDCl26dCache.Of = this; GRDCl26dCache.Blds = TownBlds.Num(); GRDCl26dCache.Spots = TownSpots.Num(); GRDCl26dCache.Ramps = TownRampTops.Num(); GRDCl26dCache.D = D;
}

void ARDSection::Clutter26DockLanes(TArray<FVector>& A, TArray<FVector>& B, TArray<float>& Half, TArray<uint8>& Kind) const
{
	if (TownHarbour.Area() <= 0) return;
	FRDDocks26 D;
	Clutter26Docks(D);
	if (!D.bOk) return;
	auto Add = [&](const FVector& P0, const FVector& P1, float H, uint8 K) { A.Add(FVector(P0.X, P0.Y, 0.f)); B.Add(FVector(P1.X, P1.Y, 0.f)); Half.Add(H); Kind.Add(K); };
	// (a ramp's head: 3.5 m inland from its top, its width (280 cm) and a margin)
	for (const TPair<FVector, FVector>& R : D.Ramps) Add(R.Key - R.Value * 30.f, R.Key + R.Value * 350.f, 170.f, 4);
	// (a gangplank's landing: across the pier from its middle to the plank's end, and a little past it)
	for (const TPair<FVector, FVector>& P : D.Planks) Add(P.Value, P.Key + (P.Key - P.Value).GetSafeNormal2D() * 20.f, 110.f, 4);
	// (a pier's root: its middle 6 m on inland from the quay's edge)
	for (const FRDDocks26::FPier& P : D.Piers) Add(P.Root + P.U * 150.f, P.Root - P.U * 600.f, 130.f, 4);
	// (the quay's way)
	if (D.QuayHalf > 0.f) Add(D.QuayA, D.QuayB, D.QuayHalf, 5);
}

// ================================================================================================ the layer
namespace
{
	/** a place of the layer's own for a kind (as PR 5's PointXf and jitter): off its wall or thing by its offset and radius along Out */
	FRDClutterLayIn26 RDCl26dIn(const ARDClutter26& C, const ARDSection& S, const FRDClutterKind26& K, const FVector& P, const FVector& Out, ERDClutterZone26 Z, uint32 Salt)
	{
		const uint32 H = RDCl26dH(C.TownSeed ^ Salt, P);
		const FVector O = Out.GetSafeNormal2D().IsNearlyZero() ? FVector::ForwardVector : Out.GetSafeNormal2D();
		const FVector At = P + O * (K.WallOffset + K.Radius);
		const float Yaw = (K.bFaceOut ? RDCl26dYaw(O) : 0.f) + (RDCl26dU(H ^ 0x7A11u) - 0.5f) * 2.f * K.YawJitter;
		const float Sc = FMath::Lerp(K.Scale.X, K.Scale.Y, RDCl26dU(H ^ 0x51CAu));
		FRDClutterLayIn26 L;
		L.Xf = FTransform(FRotator(0.f, Yaw, 0.f), FVector(At.X, At.Y, 0.f), FVector(Sc));
		L.Hash = H; L.Zone = Z; L.DWater = S.Clutter26WaterDist(At);
		return L;
	}

	/** what LayKind refused, by its reason, since a snapshot (each kind's diagnosis) */
	FString RDCl26dRefusedSince(const ARDClutter26& C, const TMap<FName, int32>& Was)
	{
		TArray<TPair<FName, int32>> D;
		for (const auto& Kv : C.RefusedWhy) { const int32* W = Was.Find(Kv.Key); const int32 N0 = Kv.Value - (W ? *W : 0); if (N0 > 0) D.Add(TPair<FName, int32>(Kv.Key, N0)); }
		D.Sort([](const TPair<FName, int32>& A, const TPair<FName, int32>& B) { return A.Value > B.Value; });
		FString Out;
		for (int32 I = 0; I < D.Num() && I < 4; ++I) Out += FString::Printf(TEXT("%s%s=%d"), I ? TEXT(",") : TEXT(""), *D[I].Key.ToString(), D[I].Value);
		return Out;
	}

	// ---- the laying over frames (p26b: the fifteen kinds laid in one call by PR 5's C++ back-end were 640 ms, one kind 139 ms; now a queue of
	// kinds, each's places chosen (PR 5's RunCpp's rules: the points, density x draw over the threshold, pruned, turned and scaled) and laid
	// through LayKind a few at a time, until rd.Docks26SliceMs is spent, a slice a frame)
	struct FRDCl26dCand { int32 I; float Score; };
	/** a kind to lay: its places (own: made by the layer; bSelect: chosen from the zones' points, a share of them a slice), where it is */
	struct FRDCl26dJob
	{
		FName Kind; bool bSelect = false; bool bOwn = false; uint8 Backend = 2;
		TArray<FRDClutterLayIn26> In;
		TArray<FRDCl26dCand> Cands;
		int32 Scan = 0; bool bSelected = false;
		int32 Next = 0, Lane = 0, Laid = 0, Frames = 0, Points = 0, Kept = 0;
		double Ms = 0.0, MaxMs = 0.0;
		/** a place's cost in LayKind as measured (ms): a batch is as many as the slice has time left for, 1 to 8 */
		double PerMs = 1.0;
		bool bStarted = false;
		TMap<FName, int32> Was;
	};
	struct FRDCl26dWork
	{
		uint32 Gen = 0;
		TWeakObjectPtr<ARDClutter26> Of;
		TArray<FRDCl26dJob> Jobs;
		int32 J = 0;
		FRDCl26dLanes Ln;
		int32 Laid0 = 0, KeepAt = -1;
		float QuayOff = 0.f; int32 QuayFree = 0, QuaySamples = 0;
	};
	FRDCl26dWork GRDCl26dWork;
	uint32 GRDCl26dGen = 0;

	/** a kind's places from the zones' points, as PR 5's RunCpp chooses them (its hash, density x draw over the threshold, pruned, turned and
	 *  scaled), and off the ways by the test's own measure: the points scanned until the slice's budget is spent; true when chosen */
	bool RDCl26dSelect(const ARDClutter26& C, const FRDClutterKind26& K, const FRDCl26dLanes& Ln, FRDCl26dJob& Jb, double T0, double Budget)
	{
		const uint32 Mask = ARDClutter26::ZoneMask(K);
		const uint32 Kh = HashCombine(C.TownSeed ^ 0x26C1u, GetTypeHash(K.Name));
		while (Jb.Scan < C.Points.Num())
		{
			if (FPlatformTime::Seconds() - T0 >= Budget) return false;
			const int32 End = FMath::Min(Jb.Scan + 128, C.Points.Num());
			for (int32 I = Jb.Scan; I < End; ++I)
			{
				const FRDClutterPoint26& P = C.Points[I];
				if (!C.PointFor(K, P, Mask)) continue;
				++Jb.Points;
				const float Score = C.PointDensity(K, P) * RDCl26dU(HashCombine(Kh, P.Hash));
				if (Score >= K.Threshold && Score > 0.f) Jb.Cands.Add({ I, Score });
			}
			Jb.Scan = End;
		}
		TArray<FRDCl26dCand>& Kept = Jb.Cands;
		Jb.Kept = Kept.Num();
		Kept.Sort([](const FRDCl26dCand& A, const FRDCl26dCand& B) { return A.Score > B.Score; });
		// (self-pruning by cells of the pruning distance)
		const float Pr = FMath::Max(K.Prune, 1.f);
		TMap<FIntPoint, TArray<FVector>> Cells;
		for (const FRDCl26dCand& Kc : Kept)
		{
			const FRDClutterPoint26& P = C.Points[Kc.I];
			const FIntPoint Cp(FMath::FloorToInt(P.At.X / Pr), FMath::FloorToInt(P.At.Y / Pr));
			bool bNear = false;
			for (int32 Dx = -1; Dx <= 1 && !bNear; ++Dx)
				for (int32 Dy = -1; Dy <= 1 && !bNear; ++Dy)
					if (const TArray<FVector>* Ce = Cells.Find(Cp + FIntPoint(Dx, Dy)))
						for (const FVector& T : *Ce) if (FVector::DistSquared2D(T, P.At) < Pr * Pr) { bNear = true; break; }
			if (bNear) continue;
			Cells.FindOrAdd(Cp).Add(P.At);
			const uint32 H = HashCombine(Kh ^ 0x7A11u, P.Hash);
			FTransform Xf = C.PointXf(K, P);
			const float Yaw = Xf.Rotator().Yaw + (RDCl26dU(H) - 0.5f) * 2.f * K.YawJitter;
			const float Sc = FMath::Lerp(K.Scale.X, K.Scale.Y, RDCl26dU(H ^ 0x51CAu));
			Xf.SetRotation(FRotator(0.f, Yaw, 0.f).Quaternion()); Xf.SetScale3D(FVector(Sc));
			if (!K.bFlat && Ln.Clear(Xf.GetLocation(), K.Radius * Sc * 0.5f, ~0u) < 0.f) { ++Jb.Lane; continue; }
			FRDClutterLayIn26 L; L.Xf = Xf; L.Hash = P.Hash; L.DWater = P.DWater; L.Zone = P.Zone; L.Bld = P.Bld;
			Jb.In.Add(L);
		}
		Jb.Cands.Empty();
		Jb.bSelected = true;
		return true;
	}

	/** the queue from where it stopped until the slice's budget is spent (from T0: the layer's start in the first); true when all is laid */
	bool RDCl26dRun(ARDClutter26& C, double T0)
	{
		FRDCl26dWork& W = GRDCl26dWork;
		FRDCl26dStats& St = GRDCl26dStats;
		const double Budget = FMath::Max(1.f, CVarRDDocks26SliceMs.GetValueOnGameThread()) / 1000.0;
		while (W.J < W.Jobs.Num())
		{
			// (nothing begun past the budget: the first slice's is spent by the layer's reading of the harbour, its kinds wait a frame)
			if (FPlatformTime::Seconds() - T0 >= Budget) break;
			FRDCl26dJob& Jb = W.Jobs[W.J];
			const double Js = FPlatformTime::Seconds();
			const FRDClutterKind26* K = C.FindKind(Jb.Kind);
			if (!K || !C.KindHere(*K))
			{
				St.OwnWhy.Add(Jb.Kind, K ? TEXT("not here") : TEXT("no kind (975 level with clutter26_docks.json)"));
				++W.J;
				continue;
			}
			if (!Jb.bStarted) { Jb.bStarted = true; Jb.Was = C.RefusedWhy; }
			if (Jb.bSelect && !Jb.bSelected && !RDCl26dSelect(C, *K, W.Ln, Jb, T0, Budget))
			{
				const double Part = (FPlatformTime::Seconds() - Js) * 1000.0;
				Jb.Ms += Part; Jb.MaxMs = FMath::Max(Jb.MaxMs, Part); ++Jb.Frames;
				break;
			}
			// (r26b: 16 places a call reached 50.7 ms in one frame of an 8 ms slice; now as many as the time left allows at the cost measured,
			// one at the least, the clock asked after every call)
			while (Jb.Next < Jb.In.Num())
			{
				const double Left = (Budget - (FPlatformTime::Seconds() - T0)) * 1000.0;
				if (Left <= 0.0) break;
				const int32 Nb = FMath::Clamp((int32)(Left / FMath::Max(Jb.PerMs, 0.05)), 1, FMath::Min(8, Jb.In.Num() - Jb.Next));
				TArray<FRDClutterLayIn26> Batch;
				Batch.Append(Jb.In.GetData() + Jb.Next, Nb);
				Jb.Next += Nb;
				const double Cs = FPlatformTime::Seconds();
				Jb.Laid += C.LayKind(*K, Batch, Jb.Backend, K->Max);
				const double Per = (FPlatformTime::Seconds() - Cs) * 1000.0 / Nb;
				Jb.PerMs = FMath::Max(Per, Jb.PerMs * 0.7 + Per * 0.3);          // (up at once, down slowly: a pile's settling is dear)
			}
			const double Spent = (FPlatformTime::Seconds() - Js) * 1000.0;
			Jb.Ms += Spent; Jb.MaxMs = FMath::Max(Jb.MaxMs, Spent); ++Jb.Frames;
			if (Jb.Next >= Jb.In.Num())
			{
				St.Kinds.FindOrAdd(K->Name) += Jb.Laid;
				if (Jb.bOwn) St.Own += Jb.Laid;
				St.LaneRefused += Jb.Lane;
				St.OwnWhy.Add(K->Name, FString::Printf(TEXT("%d candidates, %d on a way, %d laid; %s"), Jb.In.Num() + Jb.Lane, Jb.Lane, Jb.Laid, *RDCl26dRefusedSince(C, Jb.Was)));
				if (Jb.bSelect)
				{
					// (a run as PR 5's back-end records it: its frames and its longest)
					ARDClutter26::FRun Run; Run.Kind = K->Name; Run.Backend = 0; Run.Points = Jb.Points; Run.Kept = Jb.Kept; Run.Pruned = Jb.In.Num(); Run.Laid = Jb.Laid;
					Run.Ms = Jb.Ms; Run.Frames = Jb.Frames; Run.MaxFrameMs = Jb.MaxMs;
					C.Runs.Add(Run);
				}
				++W.J;
			}
			if (FPlatformTime::Seconds() - T0 >= Budget) break;
		}
		const double Slice = (FPlatformTime::Seconds() - T0) * 1000.0;
		St.Ms = FMath::Max(St.Ms, Slice); St.TotalMs += Slice; ++St.Slices;
		if (W.J < W.Jobs.Num()) return false;
		St.bDone = true;
		if (const int32* Mu = St.Kinds.Find(FName(RDCl26dMudKind))) St.Mud = *Mu;
		FString Ks; for (const auto& Kv : St.Kinds) Ks += FString::Printf(TEXT(" %s=%d"), *Kv.Key.ToString(), Kv.Value);
		UE_LOG(LogRDDocks26, Log, TEXT("RDDOCKS26 %s: %d band points, %d racks, %d chimneys, %d smokes, %d gulls, %d flies, %d guts, %d mud, own %d (%d off the ways), %d ways' records, %d laid, quay's way %.0f cm in, %d of %d free, %d slices, %.1f ms the longest (the first %.1f), %.1f ms in all:%s"),
			*C.TownName, St.Band, St.Racks, St.Chimneys, St.Smokes, St.Gulls, St.Flies, St.Guts, St.Mud, St.Own, St.LaneRefused, St.Keep, C.Laid.Num() - W.Laid0 - St.Keep,
			W.QuayOff, W.QuayFree, W.QuaySamples, St.Slices, St.Ms, St.SyncMs, St.TotalMs, *Ks);
		for (const auto& Kv : St.OwnWhy) UE_LOG(LogRDDocks26, Log, TEXT("RDDOCKS26 kind %s: %s"), *Kv.Key.ToString(), *Kv.Value);
		return true;
	}

	void RDCl26dLayer(ARDClutter26& C)
	{
		ARDSection* S = C.Section.Get();
		ARDDungeonGenerator* G = C.Gen.Get();
		FRDCl26dStats& St = GRDCl26dStats;
		St = FRDCl26dStats(); St.Of = &C;
		GRDCl26dWork = FRDCl26dWork(); GRDCl26dWork.Gen = ++GRDCl26dGen;          // (a slice of an earlier laying still ticking stops at the new number)
		if (!S || !G) { St.Why = TEXT("no town"); St.bDone = true; return; }
		if (!RDDocks26On()) { St.Why = TEXT("rd.Docks26 0"); St.bDone = true; return; }
		// (Graymourne: the port plan with its harbour; TownPlan outlives its town (heaven.md), so the harbour of this section is asked too)
		if (G->TownPlan != 3 || !S->HasHarbour() || C.bModern) { St.Why = TEXT("not the port"); St.bDone = true; return; }
		const double T0 = FPlatformTime::Seconds();
		St.bOn = true;
		FRDDocks26 D;
		S->Clutter26Docks(D);
		if (!D.bOk) { St.Why = TEXT("no quay"); St.bDone = true; return; }
		FRDCl26dWork& W = GRDCl26dWork;
		W.Of = &C; W.QuayOff = D.QuayOff; W.QuayFree = D.QuayFree; W.QuaySamples = D.QuaySamples;
		FRDCl26dLanes& Ln = W.Ln;
		S->Clutter26Lanes(Ln.A, Ln.B, Ln.Half, Ln.Kind);
		const float M = S->TileSize24();
		W.Laid0 = C.Laid.Num();
		// ---- the walked ways kept: a record along each dock way (the piers' middles, the ramps' heads, the gangplanks' landings, the piers' roots,
		// the quay's way) with the way's half width as its footprint and no instance. LayKind's apart rule keeps every later piece (and a pile, by
		// the pile's own radius) off it, in both back-ends. (g26b: PR 5's lane rule asks a pile's point, not the pile's radius; piles chosen at the
		// piers' sides spilled over their middles and stopped her on three piers)
		for (int32 I = 0; I < Ln.A.Num(); ++I)
		{
			if (Ln.Kind[I] < 3 || Ln.Kind[I] > 5) continue;
			const float L = FVector::Dist2D(Ln.A[I], Ln.B[I]);
			const int32 Steps = FMath::Max(1, FMath::CeilToInt(L / 75.f));
			for (int32 J = 0; J <= Steps; ++J)
			{
				FRDClutterLaid26 Rec; Rec.Kind = FName(TEXT("DkKeep")); Rec.Piece = FName(TEXT("keep")); Rec.At = FMath::Lerp(Ln.A[I], Ln.B[I], (float)J / Steps);
				Rec.R = Ln.Half[I] + 25.f; Rec.bSolid = false; Rec.Backend = 2; Rec.Zone = ERDClutterZone26::Ground;
				const int32 Ki = C.Laid.Add(Rec); ++St.Keep;
				if (W.KeepAt < 0) W.KeepAt = Ki;
			}
		}
		// ---- the band of quay ground as DockEdge points (PR 5's zone: only the dock kinds read it)
		St.Band = C.AddZone(ERDClutterZone26::DockEdge, D.Band);
		// (a job of the layer's own places, off the ways as the test measures them: the way's half and half the piece's radius; PR 5's door
		// asks the town's rules, not its lanes. A pile is kept off them by the ways' records)
		auto Own = [&](const TCHAR* KindName, const TArray<FRDClutterLayIn26>& In, uint32 WayKinds)
		{
			FRDCl26dJob Jb; Jb.Kind = FName(KindName); Jb.bOwn = true; Jb.Backend = 2;
			const FRDClutterKind26* K = C.FindKind(Jb.Kind);
			for (const FRDClutterLayIn26& L : In)
			{
				if (K && !K->bFlat && Ln.Clear(L.Xf.GetLocation(), K->Radius * (float)L.Xf.GetScale3D().X * 0.5f, WayKinds) < 0.f) { ++Jb.Lane; continue; }
				Jb.In.Add(L);
			}
			W.Jobs.Add(MoveTemp(Jb));
		};
		auto Select = [&](const TCHAR* KindName)
		{
			FRDCl26dJob Jb; Jb.Kind = FName(KindName); Jb.bSelect = true; Jb.Backend = 0;
			W.Jobs.Add(MoveTemp(Jb));
		};
		// ---- the warehouses' doors: along the door's wall 1.6 to 5 m from its middle, at the wall's foot and a step out
		{
			TArray<FRDClutterLayIn26> In;
			const FRDClutterKind26* K = C.FindKind(FName(RDCl26dDoorKind));
			for (int32 Bi = 0; K && Bi < S->TownBlds.Num(); ++Bi)
			{
				const ARDSection::FTownBld& B = S->TownBlds[Bi];
				if (B.Kind != TK_Warehouse || B.State == 1 || B.DoorSide < 0 || B.DoorSide > 3) continue;
				const FVector Dv(RDCl26dDir4[B.DoorSide].X, RDCl26dDir4[B.DoorSide].Y, 0.f), Al(-Dv.Y, Dv.X, 0.f);
				const FVector Door = S->LocalToWorld(B.DoorTile) * FVector(1, 1, 0) + Dv * (M * 0.5f);
				for (const float Sd : { -1.f, 1.f })
					for (const float O : { 160.f, 220.f, 290.f, 360.f, 430.f, 500.f })
						for (const float Ex : { 20.f, 75.f })
						{
							const FVector P = Door + Al * (Sd * O) + Dv * Ex;
							if (RDCl26dU(RDCl26dH(C.TownSeed ^ 0xD00Bu, P)) >= K->Density) continue;
							In.Add(RDCl26dIn(C, *S, *K, P, Dv, ERDClutterZone26::WallFoot, 0xD00Cu));
						}
			}
			Own(RDCl26dDoorKind, In, ~0u);
		}
		// ---- the fish racks (TS_DockProps: a rack, its fish and rope, a net, cages, a barrel in a row 9 m along the quay, its 2.6 x 9 m blocked):
		// fish crates, buckets and loose fish round them, fish guts and scales on the ground, flies over the rack
		{
			TArray<FRDClutterLayIn26> In;
			const FRDClutterKind26* K = C.FindKind(FName(RDCl26dRackKind));
			const FRDClutterDecal26* Guts = G->ClutterDecals26.FindByPredicate([](const FRDClutterDecal26& X) { return X.Name == FName(TEXT("FishGuts")); });
			const FRDClutterDecal26* Scales = G->ClutterDecals26.FindByPredicate([](const FRDClutterDecal26& X) { return X.Name == FName(TEXT("FishScales")); });
			for (const ARDSection::FTownSpot& Sp : S->TownSpots)
			{
				if (Sp.Kind != TS_DockProps) continue;
				++St.Racks; St.RackAt.Add(Sp.At); St.RackYaw.Add(Sp.Yaw);
				const FRotator Ro(0.f, Sp.Yaw, 0.f);
				const FVector Ax = Ro.RotateVector(FVector(1, 0, 0)), Ay = Ro.RotateVector(FVector(0, 1, 0)), At(Sp.At.X, Sp.At.Y, 0.f);
				if (K)
				{
					for (const float Sd : { -1.f, 1.f })
						for (const float Dx : { 170.f, 260.f })
							for (int32 J = -4; J <= 4; ++J)
							{
								const FVector P = At + Ax * (Sd * Dx) + Ay * (J * 135.f);
								if (RDCl26dU(RDCl26dH(C.TownSeed ^ 0xF15Au, P)) < K->Density) In.Add(RDCl26dIn(C, *S, *K, P, Ax * Sd, ERDClutterZone26::Ground, 0xF15Bu));
							}
					for (const float Sd : { -1.f, 1.f })
						for (const float Dy : { 520.f, 620.f })
							for (const float J : { -90.f, 0.f, 90.f })
							{
								const FVector P = At + Ay * (Sd * Dy) + Ax * J;
								if (RDCl26dU(RDCl26dH(C.TownSeed ^ 0xF15Au, P)) < K->Density) In.Add(RDCl26dIn(C, *S, *K, P, Ay * Sd, ERDClutterZone26::Ground, 0xF15Bu));
							}
				}
				// (the guts and scales under and beside the rack: decals draw on the ground whatever stands there; the water and off the town not)
				for (int32 J = 0; J < 3; ++J)
				{
					const uint32 Hh = RDCl26dH(C.TownSeed ^ (0x6075u + J), At);
					const FVector P = At + Ax * ((RDCl26dU(Hh) - 0.5f) * 320.f) + Ay * ((RDCl26dU(Hh ^ 0x11u) - 0.5f) * 800.f);
					const FString Tw = S->Clutter26TileWhy(P, 0);
					if (!Tw.IsEmpty() && Tw != TEXT("a blocked tile")) continue;
					const FRDClutterDecal26* Dd = (J == 2) ? Scales : Guts;
					if (!Dd) continue;
					const FVector Gp(P.X, P.Y, S->CrowdGroundZ24(FVector2D(P.X, P.Y)));
					if (C.AddDecal(Dd->Name, Gp, FVector::UpVector, FMath::Lerp(Dd->Size.X, Dd->Size.Y, RDCl26dU(Hh ^ 0x5Au)), RDCl26dU(Hh ^ 0x77u) * 360.f) >= 0) ++St.Guts;
				}
				// (flies over the fish hung on the rack)
				if (C.AddFx(TEXT("Flies26"), FVector(At.X, At.Y, S->CrowdGroundZ24(FVector2D(At.X, At.Y)) + 120.f)) >= 0) ++St.Flies;
			}
			// (the town's streets and lanes not asked: the racks stand in the quay road's core (4 tiles wide, its core 1.3 to 10.7 m off the water) and
			// p26b's 118 places were all on it; the bits are small and not solid (no collision, no footprint), beside the rack that stands there
			// already. The dock's ways (the piers, heads, landings, roots and the quay's way) and the doors' are still kept)
			Own(RDCl26dRackKind, In, ~0x3u);
		}
		// ---- the kinds by PR 5's rules over the dock's edge and the band (piers' sides included), then the warehouses' wall feet: over frames by
		// this layer with the C++ back-end's rules, or PCG's queue when rd.ClutterPcg26 asks for it
		St.bPcg = RDClutterPcg26On();
		for (const TCHAR* Kn : RDCl26dEdgeKinds)
		{
			if (St.bPcg) { if (C.FindKind(FName(Kn))) C.RunKind(FName(Kn), 1); }
			else Select(Kn);
		}
		if (St.bPcg) { if (C.FindKind(FName(RDCl26dWhKind))) C.RunKind(FName(RDCl26dWhKind), 1); }
		else Select(RDCl26dWhKind);
		// ---- mud where the town's streets and lanes come down to the quay: their cores 3 to 14 m from the water, a point every 1.5 m, 5 m apart
		{
			TArray<FRDClutterLayIn26> In; TArray<FVector> Taken;
			for (int32 I = 0; I < Ln.A.Num(); ++I)
			{
				if (Ln.Kind[I] > 1) continue;
				const float L = FVector::Dist2D(Ln.A[I], Ln.B[I]);
				for (float T = 0.f; T <= L; T += 150.f)
				{
					const FVector P = FMath::Lerp(Ln.A[I], Ln.B[I], L > 1.f ? T / L : 0.f);
					const float Dw = S->Clutter26WaterDist(P);
					if (Dw < 300.f || Dw > 1400.f || D.OnPier(P)) continue;
					bool bNear = false; for (const FVector& Q : Taken) if (FVector::DistSquared2D(Q, P) < FMath::Square(500.f)) { bNear = true; break; }
					if (bNear) continue;
					Taken.Add(P);
					FRDClutterLayIn26 Li; Li.Hash = RDCl26dH(C.TownSeed ^ 0x3D0Du, P); Li.Zone = ERDClutterZone26::Ground; Li.DWater = Dw;
					Li.Xf = FTransform(FRotator(0.f, RDCl26dU(Li.Hash) * 360.f, 0.f), FVector(P.X, P.Y, 0.f), FVector(1.f));
					In.Add(Li);
				}
			}
			Own(RDCl26dMudKind, In, ~0u);
		}
		// ---- a chimney on each warehouse's ridge, its smoke over it (a gabled roof rises a tile a tile from the walls' top, 300 cm a storey)
		for (int32 Bi = 0; Bi < S->TownBlds.Num(); ++Bi)
		{
			const ARDSection::FTownBld& B = S->TownBlds[Bi];
			if (B.Kind != TK_Warehouse || B.State == 1) continue;
			const int32 Nx = B.Max.X - B.Min.X, Ny = B.Max.Y - B.Min.Y;
			const FVector Lo = S->LocalToWorld(B.Min) * FVector(1, 1, 0) - FVector(M * 0.5f, M * 0.5f, 0.f), Hi = S->LocalToWorld(B.Max - FIntPoint(1, 1)) * FVector(1, 1, 0) + FVector(M * 0.5f, M * 0.5f, 0.f);
			const FVector Ctr = (Lo + Hi) * 0.5f;
			const int32 Span = FMath::Min(Nx, Ny);
			const float Ridge = S->GetActorLocation().Z + 2.f + B.Storeys * 300.f + Span * M * 0.5f;
			// (on the ridge a tile in from an end (by a hash); a square roof's ridge passes its middle either way)
			const float End = RDCl26dU(RDCl26dH(C.TownSeed ^ 0xC41Bu, Ctr)) < 0.5f ? -1.f : 1.f;
			FVector P = Ctr;
			if (Nx > Ny) P.X = Ctr.X + End * ((Hi.X - Lo.X) * 0.5f - M);
			else if (Ny > Nx) P.Y = Ctr.Y + End * ((Hi.Y - Lo.Y) * 0.5f - M);
			float Top = Ridge + 30.f;
			const FVector4f Data(0.3f, 0.85f, 0.6f, 0.f);
			FRDClutterLaid26 Rec; Rec.Kind = FName(TEXT("DkChimney")); Rec.R = 0.f; Rec.bSolid = false; Rec.Backend = 2; Rec.Data = Data; Rec.Zone = ERDClutterZone26::Ground;
			const FName Seg(TEXT("Town.Clutter26.Chimney")), Pots(TEXT("Town.Clutter26.ChimneyPots"));
			if (const FRDPiece* Ps = G->Piece(Seg))
			{
				const FVector Base(P.X, P.Y, Ridge - 60.f);
				Rec.Piece = Seg; Rec.At = Base; Rec.Top = Ps->Size.Z;
				if (C.LayInstance(Seg, FTransform(FRotator(0.f, Nx >= Ny ? 0.f : 90.f, 0.f), Base), Data, Rec) >= 0)
				{
					Top = Base.Z + Ps->Size.Z;
					++St.Chimneys; St.ChimneyAt.Add(FVector(P.X, P.Y, Top)); St.ChimneyBld.Add(Bi);
					if (const FRDPiece* Pp = G->Piece(Pots))
					{
						Rec.Piece = Pots; Rec.At = FVector(P.X, P.Y, Top); Rec.Top = Pp->Size.Z;
						if (C.LayInstance(Pots, FTransform(FRotator::ZeroRotator, FVector(P.X, P.Y, Top)), Data, Rec) >= 0) Top += Pp->Size.Z;
					}
				}
			}
			if (C.AddFx(TEXT("ChimneySmoke26"), FVector(P.X, P.Y, Top)) >= 0) ++St.Smokes;
		}
		// ---- gulls over the harbour (Gulls26: Hivemind's NS_Seagull when 975 fx found it; its own offset lifts it 12 m): over the water a third
		// and two thirds along the quay, 25 m out, and over its middle
		{
			const FVector Al = (D.EdgeB - D.EdgeA);
			const FVector Wz(0.f, 0.f, S->GetActorLocation().Z);
			for (const float F : { 0.3f, 0.7f })
				if (C.AddFx(TEXT("Gulls26"), D.EdgeA + Al * F - D.Land * 2500.f + Wz) >= 0) ++St.Gulls;
			if (C.AddFx(TEXT("Gulls26"), (D.WaterLo + D.WaterHi) * 0.5f + Wz) >= 0) ++St.Gulls;
			if (St.Gulls == 0) UE_LOG(LogRDDocks26, Log, TEXT("RDDOCKS26 no gulls: the generator has no Gulls26 effect (975 fx found no gull system)"));
		}
		St.SyncMs = (FPlatformTime::Seconds() - T0) * 1000.0;
		// ---- the queue: the first slice now (its time from the layer's start), the rest a frame each
		if (RDCl26dRun(C, T0)) return;
		const TWeakObjectPtr<ARDClutter26> Weak(&C);
		const uint32 Gn = W.Gen;
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak, Gn](float) -> bool
		{
			ARDClutter26* Cp = Weak.Get();
			if (!Cp || GRDCl26dWork.Gen != Gn || GRDCl26dWork.Of.Get() != Cp) return false;
			// (the clutter cleared since (rd.Clutter26 0, the town gone) or the layer switched off: what is left is not laid)
			const FRDCl26dWork& Wk = GRDCl26dWork;
			if (!RDDocks26On() || Cp->Laid.Num() < Wk.Laid0 || (Wk.KeepAt >= 0 && (!Cp->Laid.IsValidIndex(Wk.KeepAt) || Cp->Laid[Wk.KeepAt].Kind != FName(TEXT("DkKeep")))))
			{
				GRDCl26dStats.Why = TEXT("stopped: the clutter cleared"); GRDCl26dStats.bDone = true;
				return false;
			}
			return !RDCl26dRun(*Cp, FPlatformTime::Seconds());
		}));
	}

	FRDClutterLayer26 GRDCl26dLayer(TEXT("docks"), 10, &RDCl26dLayer);
}

// ================================================================================================ the tests' lines
TArray<FString> URDDocks26Lib::GetDocks26Lines(ARDDungeonGenerator* Gen)
{
	TArray<FString> Out;
	if (!Gen) return Out;
	ARDSection* S = Gen->GetSection(FIntPoint::ZeroValue);
	ARDClutter26* C = Gen->Clutter26.Get();
	const FRDCl26dStats& St = GRDCl26dStats;
	const bool bMine = C && St.Of.Get() == C;
	// (St.Ms: the longest slice; then whether it is laid to the end, its slices, all their time, the first's part before its kinds, PCG asked)
	Out.Add(FString::Printf(TEXT("docks|%d|%.2f|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%s|%d|%d|%.2f|%.2f|%d"), bMine && St.bOn ? 1 : 0, bMine ? St.Ms : 0.0, bMine ? St.Band : 0, bMine ? St.Racks : 0,
		bMine ? St.Chimneys : 0, bMine ? St.Smokes : 0, bMine ? St.Gulls : 0, bMine ? St.Mud : 0, bMine ? St.Own : 0, bMine ? St.Flies : 0, bMine ? St.Guts : 0, bMine ? St.LaneRefused : 0,
		bMine ? *St.Why : (C ? TEXT("not laid by this clutter") : TEXT("no clutter")), (!bMine || St.bDone) ? 1 : 0, bMine ? St.Slices : 0, bMine ? St.TotalMs : 0.0,
		bMine ? St.SyncMs : 0.0, (bMine && St.bPcg) ? 1 : 0));
	if (!S) return Out;
	FRDDocks26 D;
	S->Clutter26Docks(D);
	if (!D.bOk) return Out;
	Out.Add(FString::Printf(TEXT("edge|%.0f|%.0f|%.0f|%.0f|%.2f|%.2f"), D.EdgeA.X, D.EdgeA.Y, D.EdgeB.X, D.EdgeB.Y, D.Land.X, D.Land.Y));
	Out.Add(FString::Printf(TEXT("quay|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%d|%d"), D.QuayA.X, D.QuayA.Y, D.QuayB.X, D.QuayB.Y, D.QuayHalf, D.QuayOff, D.QuayFree, D.QuaySamples));
	for (int32 I = 0; I < D.Piers.Num(); ++I)
		Out.Add(FString::Printf(TEXT("pier|%d|%.0f|%.0f|%.0f|%.0f|%.0f"), I, D.Piers[I].Root.X, D.Piers[I].Root.Y, D.Piers[I].Tip.X, D.Piers[I].Tip.Y, D.Piers[I].Half));
	for (const TPair<FVector, FVector>& R : D.Ramps) Out.Add(FString::Printf(TEXT("ramp|%.0f|%.0f|%.2f|%.2f"), R.Key.X, R.Key.Y, R.Value.X, R.Value.Y));
	for (const TPair<FVector, FVector>& P : D.Planks) Out.Add(FString::Printf(TEXT("plank|%.0f|%.0f|%.0f|%.0f"), P.Key.X, P.Key.Y, P.Value.X, P.Value.Y));
	if (bMine)
	{
		for (int32 I = 0; I < St.RackAt.Num(); ++I) Out.Add(FString::Printf(TEXT("rack|%.0f|%.0f|%.0f|%.1f"), St.RackAt[I].X, St.RackAt[I].Y, St.RackAt[I].Z, St.RackYaw[I]));
		for (int32 I = 0; I < St.ChimneyAt.Num(); ++I) Out.Add(FString::Printf(TEXT("chimney|%d|%.0f|%.0f|%.0f"), St.ChimneyBld[I], St.ChimneyAt[I].X, St.ChimneyAt[I].Y, St.ChimneyAt[I].Z));
		for (const auto& Kv : St.OwnWhy) Out.Add(FString::Printf(TEXT("own|%s|%s"), *Kv.Key.ToString(), *Kv.Value));
		Out.Add(FString::Printf(TEXT("keep|%d"), St.Keep));
	}
	if (C)
		for (const FRDClutterLaid26& L : C->Laid)
		{
			// (the ways' records are no pieces: not listed)
			if (!L.Kind.ToString().StartsWith(TEXT("Dk")) || L.Kind == FName(TEXT("DkKeep"))) continue;
			Out.Add(FString::Printf(TEXT("dw|%s|%s|%.0f|%.0f|%.0f|%.0f|%.0f|%d|%s|%d|%.3f"), *L.Kind.ToString(), *L.Piece.ToString(), L.At.X, L.At.Y, L.At.Z, S->Clutter26WaterDist(L.At), L.R,
				L.bSolid ? 1 : 0, RDClutterZoneName26(L.Zone), D.OnPier(L.At) ? 1 : 0, L.Data.W));
		}
	return Out;
}
