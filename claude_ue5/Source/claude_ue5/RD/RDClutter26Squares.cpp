// The user's list of 2026-12-09 (docs/improvements26.txt; the plan docs/improvements26_plan.md), PR 7: the squares' vendors.
//   "Use the previous techniques to create organic clutter around the vendors in every city's town square."
//   A layer of PR 5's clutter (RDClutter26.h), "vendors", run in every city's town: round each of the square's twelve stands (TS_Stall
//   spots, their trade Sp.Bld & 15) the StallSurround zone's points of its own (behind the keeper's room and beside the stand's back half;
//   never its front), the kinds of SourceArt/list26/clutter26_vendors.json laid on them by the stand's trade (a kind's bld_kinds tokens:
//   "trade:<key>", "at:behind|beside|front|any", "per:<n>"; Graymourne's food stall is the fishmonger's, "fish"), each through PR 5's one
//   door (ARDClutter26::LayKind: the hard rules, apart, clear of the world, the Crowd line's share, a pile, a decal, an effect, the ground's
//   paint). Before that door, the layer's own keep-outs:
//     - every stand's buyers' ground before its counter and the crowd's queue places as they are now (before the crowd stands: every
//       place RDList24g.cpp's ShopSlots24 could choose; the clutter is laid again once it stands), the main road's cart way (ShopOnMainWay24's rule), the shoppers' ways (from each of
//       the square's road mouths to each stand's first and last queue place by the crowd's own tile paths (ARDSection::CrowdTilePath24),
//       planned before the clutter stands),
//     - list 24's clutter (its rules, ARDSection::Clutter24Why, and what it laid, ARDSquareLife24::Laid) and the performers' rings.
//   The medieval cities: stools, crates, barrows and handcarts, tarps, sacks and straw, spilled produce, piles (PR 5's Chaos-settled designs),
//   goods by trade; trodden mud before the counters (the ground's B channel and footprints' decals: marks, never a piece) and mud behind;
//   flies at the food and fish stalls, dust by day. Heaven's kiosks: cardboard boxes, a trolley, a bin, bags and litter, a newspaper rack;
//   no straw or mud.
//   Every draw is a hash of the town's seed and the place (list 24's rule). rd.Vendors26 0 lays none of it.
//   PCG is not asked here: a kind's graph reads the whole of its zones' points in one job, and these kinds are laid stand by stand by trade.
#include "RD/RDClutter26.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "RD/RDCrowd24.h"
#include "RD/RDSquare24.h"
#include "RD/RDSquareLife24.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDVendors26, Log, All);

static TAutoConsoleVariable<int32> CVarRDVendors26(TEXT("rd.Vendors26"), 1,
	TEXT("The list of 2026-12-09, PR 7: the clutter round every city's square's stands by their trades (RDClutter26Squares.cpp); 0 none (asked when the town's clutter is laid: the next town, or RebuildClutter26)."), ECVF_Default);

namespace
{
	const TCHAR* const RDCl26vTrades[12] = { TEXT("weaponsmith"), TEXT("armourer"), TEXT("shieldmaker"), TEXT("jeweller"), TEXT("potions"), TEXT("food"),
		TEXT("scribe"), TEXT("bookseller"), TEXT("herbalist"), TEXT("tinker"), TEXT("chandler"), TEXT("enchanter") };
	// (the stand's frame: its counter +X, its keeper at -200; RDClutter26.cpp's Why refuses X in [-310, 400], |Y| <= 170 (with the radius))
	// (n26b: five behind and six beside were too few: behind an inner row's stand lies the outer row's buyers' ground, so its corners and a
	// second ring aside are asked too)
	const float RDCl26vBehindX = -310.f, RDCl26vSideY = 170.f, RDCl26vSideY2 = 300.f;
	const float RDCl26vBehindY[9] = { 0.f, -75.f, 75.f, -150.f, 150.f, -240.f, 240.f, -330.f, 330.f };
	const float RDCl26vSideX[4] = { -175.f, -260.f, -90.f, -345.f };
	const float RDCl26vSideX2[2] = { -130.f, -260.f };
	// (the queue's ground of every stand: ShopSlots24's front lines (205 to 360 out, offsets to -180, bent to -65 degrees, three places 80 cm
	// apart) and its side lines (0 to 180 out, 240 to 320 aside, bent to 90 degrees): all at X >= -26 and |Y| <= 506 with a place's radius)
	const float RDCl26vQueueBack = -50.f, RDCl26vQueueFront = 620.f, RDCl26vQueueSide = 520.f;
	// (the buyers' ground before a counter: to 420 cm out, the counter's width and 40 cm each side (884 vendors26's front box))
	const float RDCl26vFrontX = 420.f, RDCl26vFrontY = 210.f;
	// (a stand with fewer laid than this after the first pass gets the second)
	const int32 RDCl26vBare = 3;
	const float RDCl26vWayKeep = 60.f, RDCl26vSlotKeep = 66.f, RDCl26vMainKeep = 300.f, RDCl26vRingKeep = 360.f;

	inline float RDCl26vU(uint32 H) { return (float)((H * 2654435761u) >> 8) / 16777216.f; }
	inline uint32 RDCl26vH(uint32 A, uint32 B) { return HashCombine(A, B * 0x9E3779B9u + 0x7Cu); }
	inline FVector RDCl26vDir(float Yaw) { const float R = FMath::DegreesToRadians(Yaw); return FVector(FMath::Cos(R), FMath::Sin(R), 0.f); }
	float RDCl26vSegDist(const FVector2D& P, const FVector2D& A, const FVector2D& B)
	{
		const FVector2D Ab = B - A; const double L2 = Ab.SizeSquared();
		const double T = L2 > 1e-4 ? FMath::Clamp(FVector2D::DotProduct(P - A, Ab) / L2, 0.0, 1.0) : 0.0;
		return (float)FVector2D::Distance(P, A + Ab * T);
	}

	/** a kind of this layer: its table's tokens read */
	struct FRDCl26vKind
	{
		const FRDClutterKind26* K = nullptr;
		FRDClutterKind26 Copy;
		TArray<FString> Trades;
		/** 0 any, 1 behind, 2 beside, 3 front (marks) */
		int32 At = 0;
		int32 Per = 1;
		/** the largest of its settled piles' radii (a pile laid in a piece's stead: the keep-outs asked with it) */
		float PileR = 0.f;
	};
	struct FRDCl26vStand
	{
		int32 Spot = -1; int32 Trade = -1; FString Key; FVector At = FVector::ZeroVector; float Yaw = 0.f; TArray<FVector> Slots; int32 Laid = 0;
		/** its room, from its own laying: what it holds, and its places where nothing went but a try was refused only by this layer's things */
		int32 Room = 0, Places = 0;
		/** why its places were refused (the laying); RoomWhy the same, kept for the tests' no_room */
		TMap<FString, int32> Why, RoomWhy;
		/** its places (behind, then beside), its hash, what each kind laid at it and where */
		TArray<FRDClutterPoint26> Behind, Beside;
		uint32 Sh = 0;
		TMap<FName, int32> Got;
		TMap<FName, TArray<FVector>> TakenBy;
		/** its places' indices: something laid there; a try refused only by this layer's own things */
		TSet<int32> LaidAt, OwnAt;
	};
	struct FRDCl26vInst { int32 Stand = -1; FName Kind; FString Side; int32 L0 = 0, L1 = 0; float Scale = 1.f; };
	struct FRDCl26vMark { int32 Stand = -1; FName Kind; FString What; FVector At = FVector::ZeroVector; };
	/** what the layer laid in the town it was last run in (tests: GetVendors26Lines) */
	struct FRDCl26vState
	{
		TWeakObjectPtr<ARDClutter26> Owner;
		bool bOn = false, bCrowd = false;
		int32 Kinds = 0, Candidates = 0, WaysFailed = 0;
		double Ms = 0.0, WaysMs = 0.0;
		TArray<FRDCl26vStand> Stands;
		TArray<FRDCl26vInst> Insts;
		TArray<FRDCl26vMark> Marks;
		TArray<TArray<FVector>> Ways; TArray<int32> WayStand;
		TMap<FString, int32> Why;
	};
	FRDCl26vState GRDCl26v;
	/** the stand being laid (its refusals counted on it too) */
	int32 GRDCl26vCur = -1;

	bool RDCl26vParse(const FRDClutterKind26& K, FRDCl26vKind& Out)
	{
		for (const FString& T : K.BldKinds)
		{
			FString A, B;
			if (!T.Split(TEXT(":"), &A, &B)) continue;
			A.TrimStartAndEndInline(); B.TrimStartAndEndInline();
			if (A.Equals(TEXT("trade"), ESearchCase::IgnoreCase)) Out.Trades.Add(B.ToLower());
			else if (A.Equals(TEXT("at"), ESearchCase::IgnoreCase))
				Out.At = B.Equals(TEXT("behind"), ESearchCase::IgnoreCase) ? 1 : B.Equals(TEXT("beside"), ESearchCase::IgnoreCase) ? 2 : B.Equals(TEXT("front"), ESearchCase::IgnoreCase) ? 3 : 0;
			else if (A.Equals(TEXT("per"), ESearchCase::IgnoreCase)) Out.Per = FMath::Clamp(FCString::Atoi(*B), 0, 12);
		}
		return Out.Trades.Num() > 0;
	}

	void RDCl26vRefuse(const FString& W)
	{
		GRDCl26v.Why.FindOrAdd(W.Left(48))++;
		if (GRDCl26v.Stands.IsValidIndex(GRDCl26vCur)) GRDCl26v.Stands[GRDCl26vCur].Why.FindOrAdd(W.Left(48))++;
	}

	/** whether one of this layer's things stands within its radius, R and 30 cm of a place */
	bool RDCl26vOwnNear(const ARDClutter26& C, const FVector& At, float R)
	{
		for (const FRDCl26vInst& In : GRDCl26v.Insts)
			for (int32 I = In.L0; I < In.L1; ++I)
				if (C.Laid.IsValidIndex(I) && FVector::Dist2D(C.Laid[I].At, At) < C.Laid[I].R + R + 30.f) return true;
		return false;
	}

	/** the pile ARDClutter26::LayKind lays at a place of this hash instead of a piece, or none (its draw, copied: KindHash, RDCl26U, RDCl26H) */
	const FRDClutterPile26* RDCl26vPileAt(const ARDDungeonGenerator& G, const ARDClutter26& C, const FRDClutterKind26& K, uint32 Hash)
	{
		if (K.PileChance <= 0.f || K.Piles.Num() == 0) return nullptr;
		auto U = [](uint32 H) { return (float)((H * 2654435761u) >> 8) / 16777216.f; };
		auto Hc = [](uint32 A, uint32 B) { return HashCombine(A, B * 0x9E3779B9u + 0x26u); };
		const uint32 Kh = HashCombine(C.TownSeed ^ 0x26C1u, GetTypeHash(K.Name));
		if (U(Hc(Kh ^ 0x9113u, Hash)) >= K.PileChance) return nullptr;
		TArray<const FRDClutterPile26*> Can;
		for (const FRDClutterPile26& Pd : G.ClutterPiles26)
			for (const FName& Want : K.Piles)
			{
				const FString Ws = Want.ToString();
				if (Ws.EndsWith(TEXT("*")) ? Pd.Id.ToString().StartsWith(Ws.LeftChop(1)) : Pd.Id == Want) { Can.Add(&Pd); break; }
			}
		return Can.Num() > 0 ? Can[Hc(Kh ^ 0x1D3u, Hash) % (uint32)Can.Num()] : nullptr;
	}

	/** the layer's own keep-outs for a place of radius R ("" it may go there) */
	FString RDCl26vKeepOut(const ARDClutter26& C, const ARDSection& S, const ARDDungeonGenerator& G, const FVector& P, float R, bool bFlat)
	{
		const FVector2D Q(P.X, P.Y);
		// (every stand's buyers' ground before its counter; with the crowd's queue places known (asked below) that and no more, else (the
		// first laying, before the crowd stands) every place ShopSlots24 could choose. h26a: that whole envelope round every stand refused
		// 289 to 361 places a city (the inner rows' backs and sides lie in the outer rows' envelopes 7 m off) and 8 of 12 stands got nothing)
		const bool bSlots = G.Crowd24 && G.Crowd24->ShopStalls24.Num() > 0;
		for (const ARDSection::FTownSpot& Sp : S.TownSpots)
		{
			if (Sp.Kind != TS_Stall || FVector::Dist2D(Sp.At, P) > 1400.f) continue;
			const FVector2D D = (Q - FVector2D(Sp.At.X, Sp.At.Y)).GetRotated(-Sp.Yaw);
			if (D.X + R > 0.f && D.X - R < RDCl26vFrontX && FMath::Abs(D.Y) - R < RDCl26vFrontY) return TEXT("a stand's front");          // (from the counter's face, as 884's box: from -50 it refused the stand's own beside places at -90)
			if (!bSlots && D.X + R > RDCl26vQueueBack && D.X - R < RDCl26vQueueFront && FMath::Abs(D.Y) - R < RDCl26vQueueSide) return TEXT("a stand's queue ground (no crowd yet)");
		}
		// (the crowd's queue places now, the main road's cart way)
		if (const ARDCrowd24* Cr = G.Crowd24)
		{
			for (const FRDShopStall24& St : Cr->ShopStalls24)
				for (const FVector& Sl : St.Slots) if (FVector::Dist2D(Sl, P) < RDCl26vSlotKeep + R) return TEXT("a queue place");
			if (Cr->bMain24 && Cr->ShopCity24 != 1)
			{
				const FVector D = P - Cr->MainA24;
				const float Al = FVector::DotProduct(D, Cr->MainDir24);
				const FVector Rt(-Cr->MainDir24.Y, Cr->MainDir24.X, 0.f);
				if (Al > Cr->MainIn24 - 100.f - R && Al < Cr->MainOut24 + 100.f + R && FMath::Abs(FVector::DotProduct(D, Rt)) < RDCl26vMainKeep + R) return TEXT("the main road's cart way");
			}
		}
		// (the shoppers' ways)
		for (const TArray<FVector>& W : GRDCl26v.Ways)
			for (int32 I = 0; I + 1 < W.Num(); ++I)
				if (RDCl26vSegDist(Q, FVector2D(W[I].X, W[I].Y), FVector2D(W[I + 1].X, W[I + 1].Y)) < RDCl26vWayKeep + R) return TEXT("a shopper's way");
		// (list 24's clutter: its rules and what it laid; the performers' rings)
		const FString W24 = S.Clutter24Why(P, bFlat ? R * 0.3f : R, bFlat, true);          // (a tile a stand blocks is no one's way: n26b refused 141 to 171 a city there)
		if (!W24.IsEmpty()) return FString(TEXT("list 24: ")) + W24;
		if (const ARDSquareLife24* L = G.SquareLife24)
			for (const FRDClutter24& Cl : L->Laid)
				if ((Cl.bSolid || Cl.R >= 10.f) && FVector::Dist2D(Cl.At, P) < Cl.R + R + 10.f) return TEXT("list 24's clutter");
		if (const ARDSquare24* Sq = G.Square24)
			for (const FRDSqAct24& A : Sq->Acts) if (FVector::Dist2D(A.At, P) < RDCl26vRingKeep + R) return TEXT("a performer's ring");
		return FString();
	}

	/** where the layer's laying is (2026-12-23: in steps, a share of a frame each): its kinds, the ways' next stand and mouth, the next stand */
	struct FRDCl26vRun { TArray<FRDCl26vKind> Ks; TArray<const FRDCl26vKind*> Order2; int32 Stage = 0, Si = 0, Mo = 0, Round = 0; };
	FRDCl26vRun GRDCl26vRun;

	/** the shoppers' ways: from each road mouth of the square to each stand's first and last queue place (or its front), by the crowd's paths;
	 *  true when the last is found */
	bool RDCl26vWays(const ARDSection& S, const ARDDungeonGenerator& G, double Deadline)
	{
		const ARDCrowd24* Cr = G.Crowd24;
		if (!Cr || Cr->MouthAt24.Num() == 0) return true;
		const double T0 = FPlatformTime::Seconds();
		FRDCl26vRun& Rn = GRDCl26vRun;
		bool bAll = true;
		for (; Rn.Si < GRDCl26v.Stands.Num(); ++Rn.Si, Rn.Mo = 0)
		{
			const FRDCl26vStand& St = GRDCl26v.Stands[Rn.Si];
			TArray<FVector> Goals;
			if (St.Slots.Num() > 0) { Goals.Add(St.Slots[0]); if (St.Slots.Num() > 1) Goals.Add(St.Slots.Last()); }
			else Goals.Add(St.At + RDCl26vDir(St.Yaw) * 205.f);
			for (; Rn.Mo < Cr->MouthAt24.Num(); ++Rn.Mo)
			{
				if (FPlatformTime::Seconds() >= Deadline) { bAll = false; break; }
				for (const FVector& Go : Goals)
				{
					TArray<FVector> Path;
					if (S.CrowdTilePath24(Cr->MouthAt24[Rn.Mo], Go, Path)) { GRDCl26v.Ways.Add(Path); GRDCl26v.WayStand.Add(Rn.Si); }
					else ++GRDCl26v.WaysFailed;
				}
			}
			if (!bAll) break;
		}
		GRDCl26v.WaysMs += (FPlatformTime::Seconds() - T0) * 1000.0;
		return bAll;
	}

	/** the layer begun: its kinds, its stands; false when there is nothing to lay */
	bool RDCl26vBegin(ARDClutter26& C)
	{
		GRDCl26v = FRDCl26vState();
		GRDCl26vRun = FRDCl26vRun();
		GRDCl26vCur = -1;
		GRDCl26v.Owner = &C;
		ARDSection* S = C.Section.Get();
		ARDDungeonGenerator* G = C.Gen.Get();
		if (!S || !G) return false;
		GRDCl26v.bOn = CVarRDVendors26.GetValueOnGameThread() != 0;
		if (!GRDCl26v.bOn) return false;
		// ---- the layer's kinds (a "trade:" token), here (their era and towns), their radius the largest of their pieces'
		TArray<FRDCl26vKind>& Ks = GRDCl26vRun.Ks;
		for (const FRDClutterKind26& K : G->ClutterKinds26)
		{
			FRDCl26vKind Vk;
			if (!RDCl26vParse(K, Vk) || !C.KindHere(K)) continue;
			if (!K.Zones.Contains(FName(TEXT("StallSurround")))) continue;
			Vk.K = &K; Vk.Copy = K;
			Vk.Copy.BldKinds.Reset();          // (the tokens are this layer's, not the buildings' kinds)
			float Rmax = 0.f;
			// (the half diagonal of its footprint: a turned box's corners stay inside the radius every keep-out is asked with)
			for (const FName& Pn : K.Pieces) if (const FRDPiece* P = G->Piece(Pn)) Rmax = FMath::Max(Rmax, 0.5f * (float)FVector2D(P->Size.X, P->Size.Y).Size());
			if (Rmax > 0.f) Vk.Copy.Radius = Rmax;
			Vk.Copy.WallOffset = FMath::Max(K.WallOffset, 4.f);
			if (K.PileChance > 0.f)
				for (const FRDClutterPile26& Pd : G->ClutterPiles26)
					for (const FName& Want : K.Piles)
					{
						const FString Ws = Want.ToString();
						if (Ws.EndsWith(TEXT("*")) ? Pd.Id.ToString().StartsWith(Ws.LeftChop(1)) : Pd.Id == Want) { Vk.PileR = FMath::Max(Vk.PileR, Pd.Radius); break; }
					}
			Ks.Add(Vk);
		}
		// (the large first: a cart finds its room before the stools and sacks)
		Ks.StableSort([](const FRDCl26vKind& A, const FRDCl26vKind& B) { return A.Copy.Radius > B.Copy.Radius; });
		GRDCl26v.Kinds = Ks.Num();
		// ---- the stands, their trades and queue places
		const ARDCrowd24* Cr = G->Crowd24;
		GRDCl26v.bCrowd = Cr != nullptr;
		for (int32 I = 0; I < S->TownSpots.Num(); ++I)
		{
			const ARDSection::FTownSpot& Sp = S->TownSpots[I];
			if (Sp.Kind != TS_Stall || Sp.Bld < 0) continue;
			const int32 Trade = Sp.Bld & 15;
			if (Trade < 0 || Trade > 11) continue;
			FRDCl26vStand St; St.Spot = I; St.Trade = Trade; St.At = Sp.At; St.Yaw = Sp.Yaw;
			St.Key = (!C.bModern && G->IsSeaStall21(Trade)) ? FString(TEXT("fish")) : FString(RDCl26vTrades[Trade]);
			if (Cr) for (const FRDShopStall24& Ss : Cr->ShopStalls24) if (FVector::Dist2D(Ss.At, Sp.At) < 50.f) { St.Slots = Ss.Slots; break; }
			GRDCl26v.Stands.Add(St);
		}
		if (Ks.Num() == 0 || GRDCl26v.Stands.Num() == 0) return false;
		TArray<const FRDCl26vKind*>& Order2 = GRDCl26vRun.Order2;
		for (const FRDCl26vKind& Vk : Ks) if (!Vk.Trades.Contains(TEXT("*"))) Order2.Add(&Vk);
		for (const FRDCl26vKind& Vk : Ks) if (Vk.Trades.Contains(TEXT("*"))) Order2.Add(&Vk);
		return true;
	}

	/** a stand's places, its flies and front marks */
	void RDCl26vPlaces(ARDClutter26& C, const ARDSection* S, int32 Si)
	{
		const TArray<FRDCl26vKind>& Ks = GRDCl26vRun.Ks;
		{
			FRDCl26vStand& St = GRDCl26v.Stands[Si];
			const FVector F = RDCl26vDir(St.Yaw), Side(-F.Y, F.X, 0.f);
			St.Sh = RDCl26vH(C.TownSeed ^ 0x5A11u, (uint32)Si * 977u + (uint32)St.Trade);
			// (its points: behind the keeper's room, out -X; beside the stand's back half, out +-Y)
			for (const float Y : RDCl26vBehindY)
			{
				FRDClutterPoint26 P; P.Zone = ERDClutterZone26::StallSurround; P.At = St.At + F * RDCl26vBehindX + Side * Y; P.Out = -F;
				C.PointAttrs(P); P.Hash = RDCl26vH(P.Hash, St.Sh); St.Behind.Add(P);
			}
			for (const float Sg : { -1.f, 1.f })
			{
				for (const float X : RDCl26vSideX)
				{
					FRDClutterPoint26 P; P.Zone = ERDClutterZone26::StallSurround; P.At = St.At + F * X + Side * (Sg * RDCl26vSideY); P.Out = Side * Sg;
					C.PointAttrs(P); P.Hash = RDCl26vH(P.Hash, St.Sh ^ 0x51DEu); St.Beside.Add(P);
				}
				for (const float X : RDCl26vSideX2)
				{
					FRDClutterPoint26 P; P.Zone = ERDClutterZone26::StallSurround; P.At = St.At + F * X + Side * (Sg * RDCl26vSideY2); P.Out = Side * Sg;
					C.PointAttrs(P); P.Hash = RDCl26vH(P.Hash, St.Sh ^ 0x52DEu); St.Beside.Add(P);
				}
			}
			St.Places = St.Behind.Num() + St.Beside.Num();
			for (const FRDCl26vKind& Vk : Ks)
			{
				const FRDClutterKind26& K = Vk.Copy;
				if (!Vk.Trades.Contains(TEXT("*")) && !Vk.Trades.Contains(St.Key)) continue;
				const uint32 Kh = RDCl26vH(HashCombine(C.TownSeed ^ 0x26E7u, GetTypeHash(K.Name)), St.Sh);
				// (the flies over a food or fish stand's goods: an effect, no thing, so on the counter, where nothing else may go (n26b, q26a: laid
				// as a 30 cm place among the stand's others, they found none at two of five food stands))
				if (K.Pieces.Num() == 0 && !K.Fx.IsNone() && K.Paint <= 0.f && Vk.At != 3)
				{
					if (!Vk.Trades.Contains(St.Key) || RDCl26vU(RDCl26vH(Kh, 0xF11Eu)) >= K.FxChance) continue;
					FVector Fa = St.At + F * 40.f; Fa.Z = S->CrowdGroundZ24(FVector2D(Fa.X, Fa.Y)) + 100.f;
					if (C.AddFx(K.Fx, Fa) >= 0) GRDCl26v.Marks.Add({ Si, K.Name, K.Fx.ToString(), Fa });
					continue;
				}
				// (the front's wear: marks only, the ground's paint and a decal, never a piece; Heaven's kinds have none)
				if (Vk.At == 3)
				{
					const FVector Fa = St.At + F * 250.f;
					if (RDCl26vU(RDCl26vH(Kh, 0xF00Du)) >= K.Density) continue;
					if (K.Paint > 0.f) { C.AddGroundPaint(Fa, K.Paint, K.PaintStrength); GRDCl26v.Marks.Add({ Si, K.Name, TEXT("paint"), Fa }); }
					if (!K.Decal.IsNone() && RDCl26vU(RDCl26vH(Kh, 0xDECu)) < K.DecalChance)
					{
						const FVector Da(Fa.X, Fa.Y, S->CrowdGroundZ24(FVector2D(Fa.X, Fa.Y)));
						if (C.AddDecal(K.Decal, Da, FVector::UpVector, 220.f, St.Yaw + (RDCl26vU(RDCl26vH(Kh, 0x77u)) - 0.5f) * 40.f) >= 0) GRDCl26v.Marks.Add({ Si, K.Name, K.Decal.ToString(), Da });
					}
				}
			}
		}
	}

		// ---- the things, in two rounds: every stand its first two, then every stand the rest. w26a/w26f: laid stand by stand to the full,
		// an earlier stand's things took a later one's places (Vel Morrath's enchanter's "a footprint (Clutter26.VendLeather)" 46 times;
		// Heaven 10 stands with room, 2 of them left bare)
	void RDCl26vThings(ARDClutter26& C, ARDSection* S, ARDDungeonGenerator* G, int32 Si, int32 Cap)
	{
		const TArray<FRDCl26vKind>& Ks = GRDCl26vRun.Ks;
		const TArray<const FRDCl26vKind*>& Order2 = GRDCl26vRun.Order2;
		const uint32 StallMask = 1u << (uint32)ERDClutterZone26::StallSurround;
		{
			FRDCl26vStand& St = GRDCl26v.Stands[Si];
			if (St.Laid >= Cap) return;
			GRDCl26vCur = Si;
			// (the first round takes the stand's trade's kinds first (Order2: a kind whose trades are not "*", the fish for the fishmonger),
			// then the rest: x26a's first round gave its two to the large generic kinds, and the trade's lost their places (Vel Morrath 8,
			// Graymourne 7 stands with trade goods of 10 roomy; no fish anywhere))
			const bool bFirst = Cap == 2;
			// (two passes: the kinds at their thresholds; then, for a stand still nearly bare (n26b: half the stands had none), every kind of
			// its trade first and then the rest with any draw above 0, on both sides, each up to its own number at the stand)
			for (int32 Pass = 0; Pass < 2; ++Pass)
			for (int32 Ki = 0; Ki < (Pass == 0 && !bFirst ? Ks.Num() : Order2.Num()); ++Ki)
			{
				if (St.Laid >= Cap) break;
				if (Pass == 1 && St.Laid >= RDCl26vBare) break;
				const FRDCl26vKind& Vk = Pass == 0 && !bFirst ? Ks[Ki] : *Order2[Ki];
				if (!Vk.Trades.Contains(TEXT("*")) && !Vk.Trades.Contains(St.Key)) continue;
				if (Vk.At == 3) continue;
				if (Vk.Copy.Pieces.Num() == 0 && !Vk.Copy.Fx.IsNone() && Vk.Copy.Paint <= 0.f) continue;          // (the flies: above)
				const FRDClutterKind26& K = Vk.Copy;
				const uint32 Kh = RDCl26vH(HashCombine(C.TownSeed ^ 0x26E7u, GetTypeHash(K.Name)), St.Sh);
				// (the kind's places at this stand: its density times a draw, kept at its threshold, the higher first)
				struct FCand { const FRDClutterPoint26* P; int32 Ix; float Score; const TCHAR* Where; };
				TArray<FCand> Cand;
				auto Gather = [&](const TArray<FRDClutterPoint26>& Pts, int32 Ix0, const TCHAR* Sd)
				{
					for (int32 I = 0; I < Pts.Num(); ++I)
					{
						const FRDClutterPoint26& P = Pts[I];
						if (!C.PointFor(K, P, StallMask)) continue;
						const float Score = C.PointDensity(K, P) * RDCl26vU(RDCl26vH(Kh, P.Hash));
						if ((Pass == 1 || Score >= K.Threshold) && Score > 0.f) Cand.Add({ &P, Ix0 + I, Score, Sd });
					}
				};
				// (the second pass asks both sides of every kind: q26a's bare stands' trade kinds were behind-only or beside-only)
				if (Pass == 1 || Vk.At == 0 || Vk.At == 1) Gather(St.Behind, 0, TEXT("behind"));
				if (Pass == 1 || Vk.At == 0 || Vk.At == 2) Gather(St.Beside, St.Behind.Num(), TEXT("beside"));
				Cand.Sort([](const FCand& A, const FCand& B) { return A.Score > B.Score; });
				TArray<FVector>& Taken = St.TakenBy.FindOrAdd(K.Name);          // (the kind's places kept for the later passes' pruning)
				for (const FCand& Cd : Cand)
				{
					if (St.Got.FindOrAdd(K.Name) >= Vk.Per || St.Laid >= Cap) break;
					const FRDClutterPoint26& P = *Cd.P;
					++GRDCl26v.Candidates;
					bool bNear = false;
					for (const FVector& T : Taken) if (FVector::DistSquared2D(T, P.At) < FMath::Square(K.Prune)) { bNear = true; break; }
					if (bNear) { RDCl26vRefuse(TEXT("pruned")); continue; }
					// (the turn and scale jitter, as RunCpp)
					const uint32 H = RDCl26vH(Kh ^ 0x7A11u, P.Hash);
					FTransform Xf = C.PointXf(K, P);
					const float Yaw = Xf.Rotator().Yaw + (RDCl26vU(H) - 0.5f) * 2.f * K.YawJitter;
					const float Sc = FMath::Lerp(K.Scale.X, K.Scale.Y, RDCl26vU(H ^ 0x51CAu));
					Xf.SetRotation(FRotator(0.f, Yaw, 0.f).Quaternion()); Xf.SetScale3D(FVector(Sc));
					const FVector At = Xf.GetLocation();
					// (a pile only where LayKind's own draw lays one, with that pile's radius: n26b kept every place of a kind that may pile at
					// its largest pile's radius (crates 261 cm), and the crates, sacks and fish were laid nowhere)
					const FRDClutterPile26* Pile = RDCl26vPileAt(*G, C, K, P.Hash);
					const float R = Pile ? Pile->Radius : K.Radius * Sc;
					const FString Ko = RDCl26vKeepOut(C, *S, *G, At, R, K.bFlat);
					if (!Ko.IsEmpty())
					{
						RDCl26vRefuse(Ko);
						// (refused only by this layer's own things: the place could have held it)
						if (Ko.Contains(TEXT("(Clutter26.Vend")) || Ko.Contains(TEXT("(Clutter26.HvVend"))) St.OwnAt.Add(Cd.Ix);
						continue;
					}
					FRDClutterLayIn26 L; L.Xf = Xf; L.Hash = P.Hash; L.DWater = P.DWater; L.Zone = ERDClutterZone26::StallSurround; L.Bld = -1;
					const int32 L0 = C.Laid.Num();
					const int32 Refused0 = C.Refused;
					if (C.LayKind(K, { L }, 2, K.Max) <= 0)
					{
						// (LayKind's own refusal: its why is in the clutter's RefusedWhy; the world's rules asked again tell the place's own
						// faults from this layer's things near it (apart, something stands there))
						RDCl26vRefuse(C.Refused > Refused0 ? TEXT("PR 5's rules") : TEXT("laid nothing"));
						if (C.Why(At, K.bFlat ? R * 0.3f : R, K.bFlat ? 1u : 0u).IsEmpty() && RDCl26vOwnNear(C, At, R)) St.OwnAt.Add(Cd.Ix);
						continue;
					}
					Taken.Add(P.At);
					FRDCl26vInst In; In.Stand = Si; In.Kind = K.Name; In.Side = Cd.Where; In.L0 = L0; In.L1 = C.Laid.Num(); In.Scale = Sc;
					GRDCl26v.Insts.Add(In);
					St.LaidAt.Add(Cd.Ix);
					++St.Got.FindOrAdd(K.Name); ++St.Laid;
				}
			}
		}
		GRDCl26vCur = -1;
	}

	void RDCl26vEnd(ARDClutter26& C)
	{
		// (each stand's room, from its own laying: what it holds, and its places where nothing went but a try was refused only by this layer's
		// own things (w26a: a probe apart from the laying disagreed with it both ways); a stand holding 2 has room 2 by construction)
		for (FRDCl26vStand& St : GRDCl26v.Stands)
		{
			int32 Own = 0; for (const int32 Ix : St.OwnAt) if (!St.LaidAt.Contains(Ix)) ++Own;
			St.Room = St.Laid + Own;
			St.RoomWhy = St.Why;
		}
		for (const FRDCl26vStand& St : GRDCl26v.Stands)
			UE_LOG(LogRDVendors26, Log, TEXT("RDVENDORS26 stand %s: %d laid, room %d of %d places"), *St.Key, St.Laid, St.Room, St.Places);
		int32 Nl = 0; for (const FRDCl26vInst& In : GRDCl26v.Insts) Nl += In.L1 - In.L0;
		UE_LOG(LogRDVendors26, Log, TEXT("RDVENDORS26 %s: %d stands, %d kinds, %d placed (%d records), %d marks, %d ways (%d failed, %.1f ms), %d candidates, %.1f ms"),
			*C.TownName, GRDCl26v.Stands.Num(), GRDCl26vRun.Ks.Num(), GRDCl26v.Insts.Num(), Nl, GRDCl26v.Marks.Num(), GRDCl26v.Ways.Num(), GRDCl26v.WaysFailed, GRDCl26v.WaysMs,
			GRDCl26v.Candidates, GRDCl26v.Ms);
	}

	/** the layer laid on until Deadline: the ways, each stand's places, then its things in two rounds; the same order as in one go */
	bool RDCl26vStep(ARDClutter26& C, double Deadline, bool bFirst)
	{
		const double T0 = FPlatformTime::Seconds();
		auto Over = [&]() { return FPlatformTime::Seconds() >= Deadline; };
		auto Spent = [&](bool bDone) { GRDCl26v.Ms += (FPlatformTime::Seconds() - T0) * 1000.0; return bDone; };
		if (bFirst && !RDCl26vBegin(C)) return Spent(true);
		ARDSection* S = C.Section.Get();
		ARDDungeonGenerator* G = C.Gen.Get();
		if (!S || !G || GRDCl26v.Owner.Get() != &C) return true;
		FRDCl26vRun& Rn = GRDCl26vRun;
		if (Rn.Stage == 0)
		{
			if (!RDCl26vWays(*S, *G, Deadline)) return Spent(false);
			Rn.Stage = 1; Rn.Si = 0;
		}
		for (; Rn.Stage == 1; ++Rn.Si)
		{
			if (Rn.Si >= GRDCl26v.Stands.Num()) { Rn.Stage = 2; Rn.Si = 0; break; }
			if (Over()) return Spent(false);
			RDCl26vPlaces(C, S, Rn.Si);
		}
		for (; Rn.Round < 2; ++Rn.Round, Rn.Si = 0)
			for (; Rn.Si < GRDCl26v.Stands.Num(); ++Rn.Si)
			{
				if (Over()) return Spent(false);
				RDCl26vThings(C, S, G, Rn.Si, Rn.Round == 0 ? 2 : MAX_int32);
			}
		Spent(true);
		RDCl26vEnd(C);
		return true;
	}

	void RDCl26vLayer(ARDClutter26& C) { RDCl26vStep(C, DBL_MAX, true); }

	static FRDClutterLayer26 RDCl26vVendors(TEXT("vendors"), 70, &RDCl26vLayer, &RDCl26vStep);
}

TArray<FString> ARDDungeonGenerator::GetVendors26Lines() const
{
	TArray<FString> Out;
	const ARDClutter26* C = Clutter26.Get();
	const bool bMine = C && GRDCl26v.Owner.Get() == C;
	Out.Add(FString::Printf(TEXT("vstate|%s|%d|%d|%d|%d|%d|%.2f|%d|%d|%d|%.2f|%d"), C ? *C->TownName : TEXT(""), bMine && GRDCl26v.bOn ? 1 : 0,
		bMine ? GRDCl26v.Insts.Num() : 0, bMine ? GRDCl26v.Stands.Num() : 0, bMine ? GRDCl26v.Kinds : 0, bMine ? GRDCl26v.Marks.Num() : 0,
		bMine ? GRDCl26v.Ms : 0.0, bMine && GRDCl26v.bCrowd ? 1 : 0, bMine ? GRDCl26v.Ways.Num() : 0, bMine ? GRDCl26v.WaysFailed : 0,
		bMine ? GRDCl26v.WaysMs : 0.0, bMine ? GRDCl26v.Candidates : 0));
	if (!bMine) return Out;
	for (int32 Si = 0; Si < GRDCl26v.Stands.Num(); ++Si)
	{
		const FRDCl26vStand& St = GRDCl26v.Stands[Si];
		FString Sl;
		for (const FVector& P : St.Slots) Sl += FString::Printf(TEXT("%s%.0f,%.0f"), Sl.IsEmpty() ? TEXT("") : TEXT(";"), P.X, P.Y);
		FString Wy;
		for (const TPair<FString, int32>& W : St.Why) Wy += FString::Printf(TEXT("%s%s#%d"), Wy.IsEmpty() ? TEXT("") : TEXT("~"), *W.Key.Replace(TEXT("|"), TEXT("/")).Replace(TEXT("~"), TEXT("-")), W.Value);
		FString Rw;
		for (const TPair<FString, int32>& W : St.RoomWhy) Rw += FString::Printf(TEXT("%s%s#%d"), Rw.IsEmpty() ? TEXT("") : TEXT("~"), *W.Key.Replace(TEXT("|"), TEXT("/")).Replace(TEXT("~"), TEXT("-")), W.Value);
		Out.Add(FString::Printf(TEXT("vstand|%d|%d|%s|%.0f|%.0f|%.0f|%.1f|%d|%s|%d|%d|%s|%s"), Si, St.Trade, *St.Key, St.At.X, St.At.Y, St.At.Z, St.Yaw, St.Laid, *Sl, St.Room, St.Places, *Wy, *Rw));
	}
	// ("vinst|<stand>|<kind>|<piece>|<x>|<y>|<z>|<yaw>|<r>|<solid>|<flat>|<behind|beside>|<sx>|<sy>|<sz>|<0 one piece, 1 a pile's record, 2 a pile's piece>")
	for (const FRDCl26vInst& In : GRDCl26v.Insts)
	{
		if (!C->Laid.IsValidIndex(In.L0) || !C->Laid.IsValidIndex(In.L1 - 1) || C->Laid[In.L0].Kind != In.Kind) continue;          // (cleared and laid again without this layer)
		const bool bPileGroup = C->Laid[In.L1 - 1].Piece.ToString().StartsWith(TEXT("pile:"));
		const FRDClutterKind26* K = ClutterKinds26.FindByPredicate([&](const FRDClutterKind26& X) { return X.Name == In.Kind; });
		for (int32 I = In.L0; I < In.L1; ++I)
		{
			const FRDClutterLaid26& L = C->Laid[I];
			const int32 What = !bPileGroup ? 0 : I == In.L1 - 1 ? 1 : 2;
			FVector Sz = FVector::ZeroVector;
			if (What == 0) if (const FRDPiece* P = Piece(L.Piece)) Sz = P->Size * In.Scale;
			Out.Add(FString::Printf(TEXT("vinst|%d|%s|%s|%.0f|%.0f|%.0f|%.1f|%.0f|%d|%d|%s|%.0f|%.0f|%.0f|%d"), In.Stand, *L.Kind.ToString(), *L.Piece.ToString(),
				L.At.X, L.At.Y, L.At.Z, L.Yaw, L.R, L.bSolid ? 1 : 0, K && K->bFlat ? 1 : 0, *In.Side, Sz.X, Sz.Y, Sz.Z, What));
		}
	}
	for (const FRDCl26vMark& M : GRDCl26v.Marks)
		Out.Add(FString::Printf(TEXT("vmark|%d|%s|%s|%.0f|%.0f|%.0f"), M.Stand, *M.Kind.ToString(), *M.What, M.At.X, M.At.Y, M.At.Z));
	for (int32 I = 0; I < GRDCl26v.Ways.Num(); ++I)
	{
		FString W;
		for (const FVector& P : GRDCl26v.Ways[I]) W += FString::Printf(TEXT("%s%.0f,%.0f,%.0f"), W.IsEmpty() ? TEXT("") : TEXT(";"), P.X, P.Y, P.Z);
		Out.Add(FString::Printf(TEXT("vway|%d|%s"), GRDCl26v.WayStand.IsValidIndex(I) ? GRDCl26v.WayStand[I] : -1, *W));
	}
	for (const auto& Kv : GRDCl26v.Why) Out.Add(FString::Printf(TEXT("vwhy|%s|%d"), *Kv.Key, Kv.Value));
	return Out;
}
