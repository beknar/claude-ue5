// The user's list of 2026-12-09, PR 8: the medieval cities' streets (RDClutter26Streets.h; docs/improvements26_plan.md).
//
// "create organic clutter around every city's (except heaven) storage and trade buildings: Barrels, crates, sacks, baskets, woodpiles, hay
// bales, carts/handcarts, usually Against walls, near doors, stacked or leaning. for houses, Laundry lines, flower/window boxes, hanging signs,
// buckets, tools, benches On façades, between buildings, street edges. ... for work related, depending on the relevant buildings: Forge tools,
// ropes/nets (docks), pottery, firewood stacks."
//
// The layer reads each building of the town, measures its outer face, walks the runs of its walls that face the open ground and draws, kind by
// kind (the rule table's "Street*" kinds and the layer's own table below: where a kind goes, its quarter's wealth, the states it takes, a cap a
// building), a share of the buildings and a share of their places; each place is turned and set off the face by the piece it will be (its box
// through its Adjust, the same piece LayKind draws), and handed to PR 5's LayKind, whose hard rules (the town's tiles, footprints, spots, doors,
// apart, overlap, the Crowd line's share) and piles, decals and looks every layer shares. Draws are hashes of the town's seed (list 24's rule).
// No PCG: the places are a building's own (its face, its door, its windows' holes), which PCG's points could not carry.
#include "RD/RDClutter26Streets.h"
#include "RD/RDClutter26.h"
#include "RD/RDList34b.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "RD/RDTypes.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Algo/Reverse.h"
#include "Containers/Ticker.h"
#include "Misc/ScopeExit.h"
#include "CollisionQueryParams.h"
#include "WorldCollision.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDStreets26, Log, All);

static TAutoConsoleVariable<int32> CVarRDStreets26(TEXT("rd.Streets26"), 1,
	TEXT("The list of 2026-12-09, PR 8: the medieval cities' streets (the clutter's layer \"streets\": goods by the storage and trade buildings, the houses' boxes, "
	     "benches, buckets, tools, laundry and signs, the places of work's things); 0 none. Laid again by RebuildClutter26 (rd.Clutter26 0 takes all the clutter away)."),
	ECVF_Default);

bool RDStreets26On() { return CVarRDStreets26.GetValueOnGameThread() != 0; }

static TAutoConsoleVariable<float> CVarRDStreets26SliceMs(TEXT("rd.Streets26SliceMs"), 8.f,
	TEXT("PR 8's streets: the layer is laid over frames, a slice a frame of about this many ms (the plan of the fronts in the first; i26b: laid in one "
	     "go it took 203 to 304 ms a city, a hitch); 0 lays it all in one go."),
	ECVF_Default);

extern FName RDCityFace31(const ARDDungeonGenerator* G, uint8 Kind, uint8 State, uint32 Seed, const TCHAR* Part, FName Was);          // RDCity31.cpp

namespace
{
	const FIntPoint RDCl26sDir4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };          // (FTownBld::DoorSide's order)

	// (PR 5's draws, the same functions: LayKind's piece and pile are foreseen by them, so a place is set off the wall by the piece laid there)
	inline float RDCl26sU(uint32 H) { return (float)((H * 2654435761u) >> 8) / 16777216.f; }
	inline uint32 RDCl26sH(uint32 A, uint32 B) { return HashCombine(A, B * 0x9E3779B9u + 0x26u); }
	inline uint32 RDCl26sKh(const ARDClutter26& C, FName Kind) { return HashCombine(C.TownSeed ^ 0x26C1u, GetTypeHash(Kind)); }
	inline float RDCl26sYaw(const FVector& V) { return FMath::RadiansToDegrees(FMath::Atan2(V.Y, V.X)); }
	float RDCl26sSegDist(const FVector2D& P, const FVector2D& A, const FVector2D& B)
	{
		const FVector2D Ab = B - A; const double L2 = Ab.SizeSquared();
		const double T = L2 > 1e-4 ? FMath::Clamp(FVector2D::DotProduct(P - A, Ab) / L2, 0.0, 1.0) : 0.0;
		return (float)FVector2D::Distance(P, A + Ab * T);
	}

	/** where a kind is laid by the layer */
	enum class ERDCl26sPlace : uint8 { Side, Corner, Window, Board, AlleyFill, Stable, Laundry, Sign, Top };
	/** the layer's rules a kind (the rest is the kind's own, in the rule table): where, the quarter's wealth (+1 the richer the more, -1 the
	 *  poorer the more), the states it takes (1 lived in, 2 burned, 4 boarded), the most a building, a hearth needed, leaning on the wall, only on
	 *  the door's side, never on it */
	struct FRDCl26sRule
	{
		const TCHAR* Kind; ERDCl26sPlace Place; float Wealth; uint8 States; int32 PerBld; bool bHearth; bool bLean; bool bDoorOnly; bool bNoDoor;
	};
	// (in the order laid: the places of work and the goods first, the houses' things, then what fills what is left)
	const FRDCl26sRule RDCl26sRules[] = {
		{ TEXT("StreetForge"),        ERDCl26sPlace::Side,     0.f,   1, 3, false, false, false, false },
		{ TEXT("StreetToolBoards"),   ERDCl26sPlace::Board,    0.f,   1, 1, false, false, false, false },
		{ TEXT("StreetTavernYard"),   ERDCl26sPlace::Side,     0.f,   1, 6, false, false, false, false },
		{ TEXT("StreetWagon"),        ERDCl26sPlace::Side,     0.f,   1, 1, false, false, false, true },
		{ TEXT("StreetStoreCrates"),  ERDCl26sPlace::Side,     0.f,   1, 5, false, false, false, false },
		{ TEXT("StreetStoreBarrels"), ERDCl26sPlace::Side,     0.f,   1, 4, false, false, false, false },
		{ TEXT("StreetStoreSacks"),   ERDCl26sPlace::Side,     0.f,   1, 4, false, false, false, false },
		{ TEXT("StreetCarts"),        ERDCl26sPlace::Side,     0.f,   1, 1, false, false, false, false },
		{ TEXT("StreetHay"),          ERDCl26sPlace::Side,     0.f,   1, 2, false, false, false, true },
		{ TEXT("StreetWoodStack"),    ERDCl26sPlace::Side,     0.f,   1, 2, false, false, false, true },
		{ TEXT("StreetPottery"),      ERDCl26sPlace::Side,     0.f,   1, 3, false, false, false, false },
		{ TEXT("StreetNets"),         ERDCl26sPlace::Side,    -0.3f,  1, 3, false, false, false, false },
		{ TEXT("StreetCoal"),         ERDCl26sPlace::Side,    -0.3f,  1, 3, false, false, false, false },
		{ TEXT("StreetReagents"),     ERDCl26sPlace::Side,     0.3f,  1, 3, false, false, false, false },
		{ TEXT("StreetHearthWood"),   ERDCl26sPlace::Side,     0.f,   1, 1, true,  false, false, true },
		{ TEXT("StreetBenches"),      ERDCl26sPlace::Side,     0.6f,  1, 1, false, false, true,  false },
		{ TEXT("StreetCandles"),      ERDCl26sPlace::Side,     0.2f,  1, 3, false, false, true,  false },
		{ TEXT("StreetOfferings"),    ERDCl26sPlace::Side,     0.f,   1, 2, false, false, true,  false },
		{ TEXT("StreetFlowerPots"),   ERDCl26sPlace::Side,     1.f,   1, 2, false, false, true,  false },
		{ TEXT("StreetBuckets"),      ERDCl26sPlace::Side,     0.f,   1, 2, false, false, false, false },
		{ TEXT("StreetTools"),        ERDCl26sPlace::Side,    -0.3f,  1, 2, false, true,  false, false },
		{ TEXT("StreetCornerBarrels"),ERDCl26sPlace::Corner,   0.f,   1, 2, false, false, false, false },
		{ TEXT("StreetWindowBoxes"),  ERDCl26sPlace::Window,   1.f,   1, 6, false, false, false, false },
		{ TEXT("StreetDeadBoxes"),    ERDCl26sPlace::Window,  -1.f,   5, 3, false, false, false, false },
		{ TEXT("StreetRuin"),         ERDCl26sPlace::Side,     0.f,   6, 8, false, false, false, false },
		{ TEXT("StreetDebris"),       ERDCl26sPlace::Side,    -1.f,   5, 3, false, false, false, true },
		{ TEXT("StreetAlleyFill"),    ERDCl26sPlace::AlleyFill,0.f,   0, 0, false, false, false, false },
		{ TEXT("StreetStable"),       ERDCl26sPlace::Stable,   0.f,   0, 0, false, false, false, false },
		{ TEXT("StreetLaundry"),      ERDCl26sPlace::Laundry, -0.3f,  1, 0, false, false, false, false },
		{ TEXT("StreetSigns"),        ERDCl26sPlace::Sign,     0.f,   1, 1, false, false, false, false },
		{ TEXT("StreetReagentTops"),  ERDCl26sPlace::Top,      0.f,   0, 0, false, false, false, false },
	};
	/** a city's wealth over its quarters' (the mage city well kept, the port and the forge city poorer) */
	float RDCl26sCityBias(const FString& Town)
	{
		if (Town.Equals(TEXT("Kethrys Spire"), ESearchCase::IgnoreCase)) return 0.25f;
		if (Town.Equals(TEXT("Vel Morrath"), ESearchCase::IgnoreCase)) return 0.1f;
		if (Town.Equals(TEXT("Graymourne"), ESearchCase::IgnoreCase)) return -0.1f;
		if (Town.Equals(TEXT("Ashenreach"), ESearchCase::IgnoreCase)) return -0.05f;
		return 0.f;
	}
	float RDCl26sWealthMul(float Weight, float Wealth) { return FMath::Clamp(1.f + Weight * (Wealth - 0.5f) * 2.f, 0.15f, 2.f); }

	/** a place along a front: on the measured face (world, the ground's z), its way out, the wall's line under it, its zone and building */
	struct FRDCl26sPt
	{
		FVector At = FVector::ZeroVector, Line = FVector::ZeroVector, Out = FVector::ForwardVector;
		float Face = 0.f;
		ERDClutterZone26 Zone = ERDClutterZone26::WallFoot;
		int32 Bld = -1, Front = -1;
		bool bCorner = false;
		uint32 Hash = 0;
		float DDoor = 1e5f;
	};

	/** the layer's state for one clutter (the tests' and PR 9's) */
	struct FRDCl26sState
	{
		TArray<FRDStreetFront26> Fronts;
		TMap<int32, float> Faces;
		TArray<FRDStreetLaid26> Laid;
		struct FLine { FVector A, B; int32 Cloths = 0; };
		TArray<FLine> Lines;
		TMap<FString, int32> Refused;
		FString Town;
		/** the longest slice (ms: the hitch, the plan's in the first), all the slices', the plan's; how many; laid to the end */
		double Ms = 0.0, TotalMs = 0.0, PlanMs = 0.0;
		int32 Slices = 0;
		bool bDone = false;
		int32 Blds = 0, Skipped = 0;
	};
	TMap<TWeakObjectPtr<const ARDClutter26>, FRDCl26sState>& RDCl26sStates()
	{
		static TMap<TWeakObjectPtr<const ARDClutter26>, FRDCl26sState> States;
		return States;
	}

	/** a piece's box in its own frame (its Adjust applied: the frame LayKind's transform turns), or an empty box */
	FBox RDCl26sBox(const ARDDungeonGenerator* G, FName Piece)
	{
		const FRDPiece* P = G ? G->Piece(Piece) : nullptr;
		if (!P || !P->Mesh) return FBox(ForceInit);
		return P->Mesh->GetBoundingBox().TransformBy(P->Adjust);
	}
	/** the nearest a box turned by Yaw (degrees, about its pivot) and scaled comes to the wall behind it (its least x: negative behind the pivot) */
	float RDCl26sBackX(const FBox& Bx, float Yaw, float Sc)
	{
		if (!Bx.IsValid) return 0.f;
		const float Cs = FMath::Cos(FMath::DegreesToRadians(Yaw)), Sn = FMath::Sin(FMath::DegreesToRadians(Yaw));
		float MinX = 1e9f;
		for (int32 I = 0; I < 4; ++I)
		{
			const float X = (I & 1) ? Bx.Max.X : Bx.Min.X, Y = (I & 2) ? Bx.Max.Y : Bx.Min.Y;
			MinX = FMath::Min(MinX, (X * Cs - Y * Sn) * Sc);
		}
		return MinX;
	}

	/** a building's wall pieces (ARDSection::TownPiece's names: the house kit's style, or the holy, forge and mage cities' own) */
	FName RDCl26sPiece0(const ARDSection::FTownBld& B, const TCHAR* Part)
	{
		if (B.Style == 4) return FName(*FString::Printf(TEXT("Holy.%s"), Part));
		if (B.Style == 5) return FName(*FString::Printf(TEXT("Forge.%s"), Part));
		if (B.Style == 6) return FName(*FString::Printf(TEXT("Mage.%s"), Part));
		static const TCHAR* Styles[] = { TEXT("Timber"), TEXT("Stone"), TEXT("Thatch"), TEXT("Burnt") };
		return FName(*FString::Printf(TEXT("Town.%s_%s"), Styles[FMath::Min<int32>(B.Style, 3)], Part));
	}
	/** (the list of 2026-12-24, PR 6: with the city's other walls, as ARDSection::TownPiece) */
	FName RDCl26sPiece(const ARDDungeonGenerator* G, const ARDSection::FTownBld& B, const TCHAR* Part) { return RDCityFace31(G, B.Kind, B.State, B.Seed, Part, RDCl26sPiece0(B, Part)); }


	/** a building's outer face out of its wall's line (cm): the farthest its wall, window and doorway pieces' boxes reach out (their +X, the
	 *  wall's way out); -1 when none of them is in the table (a shell of its own: traced) */
	float RDCl26sFace(const ARDDungeonGenerator* G, const ARDSection::FTownBld& B, float& OutEnd)
	{
		float Face = -1.f;
		OutEnd = 60.f;
		static const TCHAR* const Parts[] = { TEXT("Wall"), TEXT("WallWindow"), TEXT("WallWindow2"), TEXT("Doorway") };
		for (const TCHAR* Part : Parts)
		{
			const FBox Bx = RDCl26sBox(G, RDCl26sPiece(G, B, Part));
			if (Bx.IsValid) Face = FMath::Max(Face, (float)Bx.Max.X);
		}
		// (the corner posts: kept clear of by their reach and 15 cm)
		const FBox Pb = RDCl26sBox(G, RDCl26sPiece(G, B, TEXT("Pillar")));
		if (Pb.IsValid) OutEnd = FMath::Max(OutEnd, (float)FMath::Max(FMath::Max(FMath::Abs(Pb.Min.X), FMath::Abs(Pb.Max.X)), FMath::Max(FMath::Abs(Pb.Min.Y), FMath::Abs(Pb.Max.Y))) + 15.f);
		return Face;
	}

	/** the walked lanes, read once a build */
	struct FRDCl26sLanes
	{
		TArray<FVector> A, B; TArray<float> H; TArray<uint8> K;
		/** the lanes by 8 m cells, each within its half width and 8 m of the cell (a place's lanes are its cell's: about 2000 lanes a city were
		 *  each asked for every place, i26b) */
		TMap<FIntPoint, TArray<int32>> Grid;
		static constexpr float Cell = 800.f;
		static FIntPoint CellOf(const FVector& P) { return FIntPoint(FMath::FloorToInt(P.X / Cell), FMath::FloorToInt(P.Y / Cell)); }
		void BuildGrid()
		{
			Grid.Reset();
			for (int32 I = 0; I < A.Num(); ++I)
			{
				const float Pad = H[I] + Cell;
				const FIntPoint C0 = CellOf(FVector(FMath::Min(A[I].X, B[I].X) - Pad, FMath::Min(A[I].Y, B[I].Y) - Pad, 0.f));
				const FIntPoint C1 = CellOf(FVector(FMath::Max(A[I].X, B[I].X) + Pad, FMath::Max(A[I].Y, B[I].Y) + Pad, 0.f));
				for (int32 Y = C0.Y; Y <= C1.Y; ++Y) for (int32 X = C0.X; X <= C1.X; ++X) Grid.FindOrAdd(FIntPoint(X, Y)).Add(I);
			}
		}
	};
	/** why a place is on a walked way: a door's way (any thing within its own reach and 15 cm of it), a lane's or street's core (a standing
	 *  thing within its reach or PathClear of it; a flat one on it) */
	FString RDCl26sLaneWhy(const FRDCl26sLanes& L, const FVector& At, float R, float PathClear, bool bFlat)
	{
		const FVector2D Q(At.X, At.Y);
		// (the cell's lanes when what is asked reaches less than the cells' pad, every lane else)
		static const TArray<int32> NoLanes;
		const bool bGrid = L.Grid.Num() > 0 && FMath::Max(R + 15.f, FMath::Max(R, PathClear)) < FRDCl26sLanes::Cell - 10.f;
		const TArray<int32>* Gi = bGrid ? L.Grid.Find(FRDCl26sLanes::CellOf(At)) : nullptr;
		if (bGrid && !Gi) Gi = &NoLanes;
		const int32 Nl = Gi ? Gi->Num() : L.A.Num();
		for (int32 Ii = 0; Ii < Nl; ++Ii)
		{
			const int32 I = Gi ? (*Gi)[Ii] : Ii;
			const float D = RDCl26sSegDist(Q, FVector2D(L.A[I].X, L.A[I].Y), FVector2D(L.B[I].X, L.B[I].Y)) - L.H[I];
			if (L.K[I] == 2) { if (D < R + 15.f) return TEXT("a door's way"); continue; }
			if (D < (bFlat ? 0.f : FMath::Max(R, PathClear))) return L.K[I] == 0 ? TEXT("a street's core") : L.K[I] == 1 ? TEXT("a lane's core") : TEXT("a pier's way");
		}
		return FString();
	}
	/** a street's tile: refused when the street is one tile wide there, or when the thing reaches more than 110 cm out of the face */
	FString RDCl26sRoadWhy(const ARDSection* S, const FVector& At, const FVector& Out, float Reach, bool& bRoad)
	{
		bRoad = false;
		const int32 Nn = S->GetTownTiles();
		const FIntPoint T = S->WorldToLocal(At);
		if (T.X < 0 || T.Y < 0 || T.X >= Nn || T.Y >= Nn) return FString();
		const int32 I = T.Y * Nn + T.X;
		if (!S->TownRoadMask.IsValidIndex(I) || S->TownRoadMask[I] == 0) return FString();
		bRoad = true;
		const float M = S->TileSize24();
		if (!S->Clutter26TileWhy(S->LocalToWorld(S->WorldToLocal(At + Out * M)), 0).IsEmpty()) return TEXT("a one-tile street");
		if (Reach > 110.f) return TEXT("into the street");
		return FString();
	}

	/** how far a piece's footprint reaches from its place (cm): the farthest corner of its box (through its Adjust) in plan, at its scale;
	 *  0 when it is not in the table. A kind's radius is its spacing, not its size: a handcart or a wagon reaches past it (g26d) */
	float RDCl26sReach(const ARDDungeonGenerator* G, FName Piece, float Sc)
	{
		const FBox Bx = RDCl26sBox(G, Piece);
		if (!Bx.IsValid) return 0.f;
		float Rr = 0.f;
		for (int32 I = 0; I < 4; ++I) Rr = FMath::Max(Rr, (float)FVector2D((I & 1) ? Bx.Max.X : Bx.Min.X, (I & 2) ? Bx.Max.Y : Bx.Min.Y).Size());
		return Rr * Sc;
	}
	/** the street's rule over a thing's whole footprint: its middle and the four points of its reach (a pile's middle on a yard tile had its
	 *  crates on the street beside it, 267 cm out of the face in Ashenreach, g26d) */
	FString RDCl26sRoadWhyAll(const ARDSection* S, const FVector& At, const FVector& Out, float Rr, float Reach, bool& bRoad)
	{
		const FVector Al(-Out.Y, Out.X, 0.f);
		const FVector Pts[] = { At, At + Out * Rr, At - Out * Rr * 0.5f, At + Al * Rr, At - Al * Rr };
		bRoad = false;
		for (const FVector& Q : Pts)
		{
			bool bR = false;
			const FString Wy = RDCl26sRoadWhy(S, Q, Out, Reach, bR);
			bRoad = bRoad || bR;
			if (!Wy.IsEmpty()) return Wy;
		}
		return FString();
	}

	/** the piece (or the pile's radius) LayKind will draw for a kind at a hash: PR 5's own draws */
	FName RDCl26sForesee(const ARDClutter26& C, const ARDDungeonGenerator* G, const FRDClutterKind26& K, uint32 Hash, float& PileR,
		TMap<FName, TArray<const FRDClutterPile26*>>* Cache = nullptr)
	{
		PileR = 0.f;
		const uint32 Kh = RDCl26sKh(C, K.Name);
		if (K.PileChance > 0.f && K.Piles.Num() > 0 && RDCl26sU(RDCl26sH(Kh ^ 0x9113u, Hash)) < K.PileChance)
		{
			TArray<const FRDClutterPile26*> Own;
			TArray<const FRDClutterPile26*>* Found = Cache ? Cache->Find(K.Name) : nullptr;
			if (!Found)
			{
				for (const FRDClutterPile26& Pd : G->ClutterPiles26)
					for (const FName& Want : K.Piles)
					{
						const FString Ws = Want.ToString();
						if (Ws.EndsWith(TEXT("*")) ? Pd.Id.ToString().StartsWith(Ws.LeftChop(1)) : Pd.Id == Want) { Own.Add(&Pd); break; }
					}
				if (Cache) Found = &Cache->Add(K.Name, Own);
			}
			const TArray<const FRDClutterPile26*>& Can = Found ? *Found : Own;
			if (Can.Num() > 0) { PileR = Can[RDCl26sH(Kh ^ 0x1D3u, Hash) % (uint32)Can.Num()]->Radius; return NAME_None; }
		}
		if (K.Pieces.Num() == 0) return NAME_None;
		return K.Pieces[RDCl26sH(Kh ^ 0x91ECu, Hash) % (uint32)K.Pieces.Num()];
	}

	bool RDCl26sKindOf(const FRDClutterKind26& K, uint8 BldKind)
	{
		return K.BldKinds.Num() == 0 || K.BldKinds.ContainsByPredicate([&](const FString& S) { return S.Equals(RDTownKindName(BldKind), ESearchCase::IgnoreCase); });
	}
	uint8 RDCl26sStateBit(uint8 State) { return State == 1 ? 2 : State == 2 ? 4 : 1; }

	// ================================================================================================ the layer
	/** a place's input to LayKind and what the layer keeps of it: the wall's line, its way out, the face, the piece's back, its scale */
	struct FRDCl26sIn { FRDClutterLayIn26 L; FVector Line = FVector::ZeroVector; FVector Out = FVector::ForwardVector; float Face = 0.f; float Back = 0.f; float Sc = 1.f; };
	/** the layer's work between its slices: the plan's places, lanes and quarters, the kind and building it is at, the batch not laid yet */
	struct FRDCl26sWork
	{
		uint32 Gen = 0;
		bool bDone = true;
		TArray<FRDCl26sPt> Pts;
		FRDCl26sLanes Lanes;
		TArray<float> Wealth;
		TArray<int32> Hearth;
		bool bAnyHearth = false;
		int32 Nb = 0;
		TMap<FName, TArray<FVector>> TakenByKind;
		TMap<int32, TArray<int32>> ByBld;
		TArray<int32> BldKeys;
		int32 RuleI = 0, BldI = 0;
		TArray<FRDCl26sIn> Pending;
		TMap<FName, TArray<const FRDClutterPile26*>> PileCan;
		double PlaceMs = 0.0, LayMs = 0.0;
		TMap<FName, double> RuleMs;
	};
	TMap<TWeakObjectPtr<const ARDClutter26>, FRDCl26sWork>& RDCl26sWorks()
	{
		static TMap<TWeakObjectPtr<const ARDClutter26>, FRDCl26sWork> Works;
		return Works;
	}
	uint32 GRDCl26sGen = 0;

	/** lays the kinds from where the last slice stopped until its budget is spent (from T0: the plan's start in the first); true when laid
	 *  to the end */
	bool RDCl26sRun(ARDClutter26& C, double T0)
	{
		FRDCl26sState* Stp = RDCl26sStates().Find(TWeakObjectPtr<const ARDClutter26>(&C));
		FRDCl26sWork* Wkp = RDCl26sWorks().Find(TWeakObjectPtr<const ARDClutter26>(&C));
		if (!Stp || !Wkp || Wkp->bDone) return true;
		FRDCl26sState& St = *Stp;
		FRDCl26sWork& Wk = *Wkp;
		ARDSection* S = C.Section.Get();
		ARDDungeonGenerator* G = C.Gen.Get();
		UWorld* W = C.GetWorld();
		if (!S || !G || !W) { Wk.bDone = true; St.bDone = true; return true; }
		const float M = S->TileSize24();
		auto Refuse = [&](const FString& Why) { St.Refused.FindOrAdd(Why)++; };
		FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDStreets26), false, &C);
		FCollisionObjectQueryParams Op; Op.AddObjectTypesToQuery(ECC_WorldStatic);
		const float Budget = CVarRDStreets26SliceMs.GetValueOnGameThread();
		auto Over = [&]() { return Budget > 0.f && (FPlatformTime::Seconds() - T0) * 1000.0 >= Budget; };
		TArray<FRDCl26sPt>& Pts = Wk.Pts;
		const FRDCl26sLanes& Lanes = Wk.Lanes;
		const TArray<float>& Wealth = Wk.Wealth;
		const TArray<int32>& Hearth = Wk.Hearth;
		const bool bAnyHearth = Wk.bAnyHearth;
		const int32 Nb = Wk.Nb;
		TMap<FName, TArray<FVector>>& TakenByKind = Wk.TakenByKind;
		const TMap<int32, TArray<int32>>& ByBld = Wk.ByBld;

		// ---- the kinds
		// (lays a batch of one kind through LayKind, every building's places in one call: LayKind counts its kind and builds its apart cells
		// over everything laid on each call, and a call a building was 2000 calls and 200 to 375 ms a city (g26d); records which building each
		// new instance is: its place's own (bOwnBld) or none)
		auto LayBatch = [&](const FRDClutterKind26& K, const TArray<FRDCl26sIn>& Batch, bool bOwnBld) -> int32
		{
			if (Batch.Num() == 0) return 0;
			TArray<FRDClutterLayIn26> In; In.Reserve(Batch.Num());
			for (const FRDCl26sIn& X : Batch) In.Add(X.L);
			const int32 Before = C.Laid.Num();
			const double Lt = FPlatformTime::Seconds();
			const int32 Made = C.LayKind(K, In, 2, K.Max);
			Wk.LayMs += (FPlatformTime::Seconds() - Lt) * 1000.0;
			// (each record's input: a piece's record and a pile's own stand at their input's place; a pile's pieces come before its own record
			// and take its input. The inputs found by their place to the centimetre, the nearest only for what matches none)
			TMap<FIntPoint, int32> ByCell;
			auto CellOf = [](const FVector& Q) { return FIntPoint(FMath::RoundToInt(Q.X), FMath::RoundToInt(Q.Y)); };
			for (int32 J = 0; J < Batch.Num(); ++J) ByCell.Add(CellOf(Batch[J].L.Xf.GetLocation()), J);
			TArray<int32> Src; Src.Init(-1, C.Laid.Num() - Before);
			TArray<int32> PileOf; PileOf.Init(-1, C.Laid.Num() - Before);
			int32 Pending = 0;
			for (int32 I = Before; I < C.Laid.Num(); ++I)
			{
				const int32* Jp = ByCell.Find(CellOf(C.Laid[I].At));
				if (!Jp) continue;
				// (a pile's own record closes its pieces: they and it are one pile, measured by the piece nearest the wall (t26e))
				const bool bPileRec = C.Laid[I].Piece.ToString().StartsWith(TEXT("pile:"));
				for (int32 Q = Pending; Q <= I - Before; ++Q) { Src[Q] = *Jp; if (bPileRec) PileOf[Q] = I; }
				Pending = I - Before + 1;
			}
			for (int32 I = Before; I < C.Laid.Num(); ++I)
			{
				const FRDClutterLaid26& R = C.Laid[I];
				int32 Best = Src[I - Before];
				if (Best < 0)
				{
					float BestD = 1e9f;
					for (int32 J = 0; J < Batch.Num(); ++J) { const float Dd = FVector::DistSquared2D(Batch[J].L.Xf.GetLocation(), R.At); if (Dd < BestD) { BestD = Dd; Best = J; } }
				}
				FRDStreetLaid26 Ls; Ls.Laid = I; Ls.Bld = (bOwnBld && Best >= 0) ? Batch[Best].L.Bld : -1; Ls.Kind = K.Name; Ls.Pile = PileOf[I - Before];
				if (Best >= 0)
				{
					const FRDCl26sIn& X = Batch[Best];
					Ls.FaceDist = FVector::DotProduct(R.At - X.Line, X.Out) - X.Face;
					Ls.Gap = Ls.FaceDist + X.Back;
				}
				bool bRoad = false; RDCl26sRoadWhy(S, R.At, Best >= 0 ? Batch[Best].Out : FVector::ForwardVector, 0.f, bRoad);
				Ls.bRoad = bRoad;
				St.Laid.Add(Ls);
			}
			return Made;
		};
		// (a place for a kind off a front's place: turned, scaled, set off the face by the piece's own back; "" or why not)
		auto PlaceAt = [&](const FRDClutterKind26& K, const FRDCl26sRule& Ru, const FRDCl26sPt& P, FRDCl26sIn& X) -> FString
		{
			const double Pt0 = FPlatformTime::Seconds();
			ON_SCOPE_EXIT { Wk.PlaceMs += (FPlatformTime::Seconds() - Pt0) * 1000.0; };
			const uint32 Kh = RDCl26sKh(C, K.Name);
			const uint32 H = RDCl26sH(Kh ^ 0x7A11u, P.Hash);
			const float Jit = (RDCl26sU(H) - 0.5f) * 2.f * K.YawJitter;
			const float Sc = FMath::Lerp(K.Scale.X, K.Scale.Y, RDCl26sU(H ^ 0x51CAu));
			float PileR = 0.f;
			const FName Pc = RDCl26sForesee(C, G, K, P.Hash, PileR, &Wk.PileCan);
			const float R = PileR > 0.f ? PileR : K.Radius * Sc;
			float Dist, Back;
			if (PileR > 0.f) { Back = -PileR; Dist = K.WallOffset + PileR; }
			else
			{
				const FBox Bx = RDCl26sBox(G, Pc);
				if (!Bx.IsValid) return TEXT("no piece");
				Back = RDCl26sBackX(Bx, Jit, Sc);
				Dist = K.WallOffset - Back;
				if (K.bSolid && !K.bFlat) Dist = FMath::Max(Dist, R * 0.8f + 3.f);          // (LayKind's overlap box clear of the wall)
				X.Sc = Sc;
			}
			FVector At = P.At + P.Out * Dist;
			// (the footprint's reach: the pile's radius, or the larger of the kind's and the piece's box)
			const float Rr = PileR > 0.f ? PileR : FMath::Max(R, RDCl26sReach(G, Pc, Sc));
			FRotator Rot(0.f, RDCl26sYaw(P.Out) + Jit, 0.f);
			if (Ru.bLean && PileR <= 0.f)
			{
				// (a tool leaning on the wall: its foot out by its offset, its top 6 cm off the face)
				const FBox Bx = RDCl26sBox(G, Pc);
				const float Ht = FMath::Max((float)Bx.Max.Z * Sc, 30.f);
				Rot.Pitch = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan((Dist - 6.f) / Ht)), 6.f, 16.f);
				Rot.Yaw = RDCl26sYaw(P.Out);
			}
			// (how far it reaches out of the face: its place off the face and its radius)
			bool bRoad = false;
			FString Wy = RDCl26sRoadWhyAll(S, At, P.Out, Rr, Dist + Rr, bRoad);
			if (!Wy.IsEmpty()) return Wy;
			Wy = RDCl26sLaneWhy(Lanes, At, Rr, K.PathClear, K.bFlat);
			if (!Wy.IsEmpty()) return Wy;
			if (!K.bSolid && !K.bFlat && !K.bOnWall)
			{
				// (a thing that does not collide still stands clear of what does)
				const FVector Half(R * 0.7f, R * 0.7f, FMath::Max(R - 6.f, 5.f));
				if (W->OverlapAnyTestByObjectType(At + FVector(0, 0, Half.Z + 8.f), FQuat::Identity, Op, FCollisionShape::MakeBox(Half), Qp)) return TEXT("something stands there");
			}
			X.L.Xf = FTransform(Rot, At, FVector(Sc)); X.L.Hash = P.Hash; X.L.Zone = P.Zone; X.L.Bld = P.Bld; X.L.DWater = 1e5f;
			X.Line = P.Line; X.Out = P.Out; X.Face = P.Face; X.Back = Back;
			return FString();
		};

		bool bOut = false;
		for (; Wk.RuleI < (int32)UE_ARRAY_COUNT(RDCl26sRules); ++Wk.RuleI)
		{
			const FRDCl26sRule& Ru = RDCl26sRules[Wk.RuleI];
			const double Rt0 = FPlatformTime::Seconds();
			ON_SCOPE_EXIT { Wk.RuleMs.FindOrAdd(FName(Ru.Kind)) += (FPlatformTime::Seconds() - Rt0) * 1000.0; };
			const FRDClutterKind26* Kp = C.FindKind(FName(Ru.Kind));
			if (!Kp) { Refuse(FString::Printf(TEXT("%s: not in the table (975 level)"), Ru.Kind)); continue; }
			const FRDClutterKind26& K = *Kp;
			if (!C.KindHere(K)) continue;
			const uint32 Kh = RDCl26sKh(C, K.Name);
			const uint32 Mask = ARDClutter26::ZoneMask(K);
			TArray<FVector>& Taken = TakenByKind.FindOrAdd(K.Name);
			auto Pruned = [&](const FVector& At) { for (const FVector& T : Taken) if (FVector::DistSquared2D(T, At) < FMath::Square(K.Prune)) return true; return false; };

			if (Ru.Place == ERDCl26sPlace::Side || Ru.Place == ERDCl26sPlace::Corner || Ru.Place == ERDCl26sPlace::Board)
			{
				// (the places by building: a share of the buildings, a share of their places, the best first, at most PerBld)
				TArray<FRDCl26sIn>& Batch = Wk.Pending;
				for (; Wk.BldI < Wk.BldKeys.Num(); ++Wk.BldI)
				{
					if (Batch.Num() >= 48) { LayBatch(K, Batch, true); Batch.Reset(); }
					if (Over()) { bOut = true; break; }
					const int32 B = Wk.BldKeys[Wk.BldI];
					const TArray<int32>& KvValue = ByBld.FindChecked(B);
					const ARDSection::FTownBld& Bd = S->TownBlds[B];
					if (!(Ru.States & RDCl26sStateBit(Bd.State)) || !RDCl26sKindOf(K, Bd.Kind)) continue;
					const bool bHearth = Hearth[B] >= 0 || (!bAnyHearth && Bd.Kind == TK_Home && Bd.State == 0);
					if (Ru.bHearth && !bHearth) continue;
					const float Wm = RDCl26sWealthMul(Ru.Wealth, Wealth[B]);
					if (RDCl26sU(RDCl26sH(Kh ^ 0xB1D5u, Bd.Seed ^ (uint32)B)) >= FMath::Min(K.Density * Wm, 1.f)) continue;
					struct FCand { int32 I; float S; };
					TArray<FCand> Cand;
					for (const int32 I : KvValue)
					{
						const FRDCl26sPt& P = Pts[I];
						if (!(Mask & (1u << (uint32)P.Zone))) continue;
						if (Ru.Place == ERDCl26sPlace::Corner && !P.bCorner) continue;
						const bool bDoorSide = P.Zone == ERDClutterZone26::Doorway || P.Zone == ERDClutterZone26::Facade || (P.Zone == ERDClutterZone26::Alley && St.Fronts[P.Front].bDoorSide);
						if (Ru.bDoorOnly && !bDoorSide) continue;
						if (Ru.bNoDoor && bDoorSide) continue;
						float Ch = K.Threshold * (Ru.Place == ERDCl26sPlace::Board ? 1.f : Wm);
						if (K.DoorNear > 0.f && P.DDoor < K.DoorNear) Ch *= FMath::Lerp(K.DoorBoost, 1.f, FMath::Clamp(P.DDoor / K.DoorNear, 0.f, 1.f));
						const float U = RDCl26sU(RDCl26sH(Kh ^ 0x7001u, P.Hash));
						if (U < FMath::Min(Ch, 1.f)) Cand.Add({ I, U });
					}
					Cand.Sort([](const FCand& A, const FCand& Bc) { return A.S < Bc.S; });
					int32 Mine = 0;
					for (const FCand& Cd : Cand)
					{
						if (Mine >= FMath::Max(Ru.PerBld, 1)) break;
						const FRDCl26sPt& P = Pts[Cd.I];
						if (Pruned(P.At)) continue;
						FRDCl26sIn X;
						FString Wy;
						if (Ru.Place == ERDCl26sPlace::Board)
						{
							// (a board of tools hung on the wall at 70 cm, flat to the face)
							const FName Pc = K.Pieces.Num() > 0 ? K.Pieces[RDCl26sH(Kh ^ 0x91ECu, P.Hash) % (uint32)K.Pieces.Num()] : NAME_None;
							const FBox Bx = RDCl26sBox(G, Pc);
							if (!Bx.IsValid) { Refuse(TEXT("board: no piece")); continue; }
							const FVector At = P.At + P.Out * (K.WallOffset - Bx.Min.X) + FVector(0, 0, 70.f - Bx.Min.Z);
							Wy = RDCl26sLaneWhy(Lanes, At, 10.f, 0.f, true);
							if (Wy.IsEmpty()) { X.L.Xf = FTransform(FRotator(0.f, RDCl26sYaw(P.Out), 0.f), At, FVector::OneVector); X.L.Hash = P.Hash; X.L.Zone = P.Zone; X.L.Bld = B; X.Line = P.Line; X.Out = P.Out; X.Face = P.Face; X.Back = Bx.Min.X; }
						}
						else Wy = PlaceAt(K, Ru, P, X);
						if (!Wy.IsEmpty()) { Refuse(FString::Printf(TEXT("%s: %s"), Ru.Kind, *Wy)); continue; }
						Batch.Add(X); Taken.Add(P.At); ++Mine;
					}
				}
				if (bOut) break;
				LayBatch(K, Batch, true); Batch.Reset(); Wk.BldI = 0;
			}
			else if (Ru.Place == ERDCl26sPlace::Window)
			{
				// (under each window: its hole's measure (HolesOf18, in the window piece's frame: X out, Y along, Z up), the box's back on the
				// building's face, its top 3 cm under the sill, as wide as the opening; PR 5's guess (70 cm under the middle) where none is measured)
				TMap<int32, int32> Count;
				TArray<FRDCl26sIn> Batch;
				for (const ARDSection::FTownWin16& Wn : S->TownWindows16)
				{
					if (!S->TownBlds.IsValidIndex(Wn.Bld)) continue;
					const ARDSection::FTownBld& Bd = S->TownBlds[Wn.Bld];
					if (!(Ru.States & RDCl26sStateBit(Bd.State)) || !RDCl26sKindOf(K, Bd.Kind)) continue;
					const float Wm = RDCl26sWealthMul(Ru.Wealth, Wealth[Wn.Bld]);
					if (RDCl26sU(RDCl26sH(Kh ^ 0xB1D5u, Bd.Seed ^ (uint32)Wn.Bld)) >= FMath::Min(K.Density * Wm, 1.f)) continue;
					const uint32 Hh = RDCl26sH(C.TownSeed ^ 0x3126u, GetTypeHash(FIntVector(FMath::RoundToInt(Wn.At.X / 10.f), FMath::RoundToInt(Wn.At.Y / 10.f), FMath::RoundToInt(Wn.At.Z / 10.f))));
					if (RDCl26sU(RDCl26sH(Kh ^ 0x7001u, Hh)) >= FMath::Min(K.Threshold * Wm, 1.f)) continue;
					int32& Nw = Count.FindOrAdd(Wn.Bld);
					if (Nw >= Ru.PerBld) continue;
					const float* Fp = St.Faces.Find(Wn.Bld);
					const float Face = Fp ? *Fp : 30.f;
					TArray<FBox> Hs; G->HolesOf18(Wn.Piece, Hs);
					const int32 Was = Batch.Num();
					auto AddUnder = [&](float SillZ, float MidY, float Width, const FTransform& Frame)
					{
						// (the piece LayKind will draw at this hash: the box sized and set by its own measure)
						const uint32 Lh = HashCombine(Hh, GetTypeHash(FMath::RoundToInt(MidY)));
						const FName Pc = K.Pieces.Num() > 0 ? K.Pieces[RDCl26sH(Kh ^ 0x91ECu, Lh) % (uint32)K.Pieces.Num()] : NAME_None;
						const FBox Bx = RDCl26sBox(G, Pc);
						if (!Bx.IsValid) { Refuse(TEXT("window: no piece")); return; }
						const float Bw = FMath::Max((float)(Bx.Max.Y - Bx.Min.Y), 1.f);
						const float Sc = FMath::Clamp(Width * 1.05f / Bw, 0.6f, 1.4f);
						const FVector Local(Face + K.WallOffset - Bx.Min.X * Sc, MidY - (Bx.Min.Y + Bx.Max.Y) * 0.5f * Sc, SillZ - 3.f - Bx.Max.Z * Sc);
						FRDCl26sIn X;
						X.L.Xf = FTransform(Frame.GetRotation(), Frame.TransformPosition(Local), FVector(Sc));
						X.L.Hash = Lh; X.L.Zone = ERDClutterZone26::Window; X.L.Bld = Wn.Bld;
						X.Line = Frame.GetLocation(); X.Out = Wn.Out.GetSafeNormal2D(); X.Face = Face; X.Back = Bx.Min.X * Sc; X.Sc = Sc;
						Batch.Add(X);
					};
					const FTransform Frame(Wn.Xf.GetRotation(), Wn.Xf.GetLocation(), FVector::OneVector);
					if (Hs.Num() > 0) for (const FBox& H : Hs) AddUnder(H.Min.Z, (H.Min.Y + H.Max.Y) * 0.5f, H.Max.Y - H.Min.Y, Frame);
					else AddUnder(Frame.InverseTransformPosition(Wn.At).Z - 67.f, Frame.InverseTransformPosition(Wn.At).Y, 90.f, Frame);
					Nw += Batch.Num() > Was ? 1 : 0;          // (a window planned, whatever LayKind then keeps)
				}
				LayBatch(K, Batch, true);
			}
			else if (Ru.Place == ERDCl26sPlace::AlleyFill)
			{
				// (the alleys too narrow to walk: open tiles between two buildings a tile apart, off every street, lane and door's way, no crossing)
				const int32 Nn = S->GetTownTiles();
				TArray<FRDCl26sIn> Batch;
				for (int32 Y = 0; Y < Nn; ++Y)
					for (int32 X0 = 0; X0 < Nn; ++X0)
					{
						const FIntPoint T(X0, Y);
						const int32 I = Y * Nn + X0;
						if (S->TownRoadMask.IsValidIndex(I) && S->TownRoadMask[I] != 0) continue;
						if (S->BldAtTile24(T) >= 0) continue;
						const bool bX = S->BldAtTile24(T + FIntPoint(1, 0)) >= 0 && S->BldAtTile24(T - FIntPoint(1, 0)) >= 0;
						const bool bY = S->BldAtTile24(T + FIntPoint(0, 1)) >= 0 && S->BldAtTile24(T - FIntPoint(0, 1)) >= 0;
						if (!bX && !bY) continue;
						const FVector Cw = S->LocalToWorld(T);
						if (!S->Clutter26TileWhy(Cw, 0).IsEmpty()) continue;
						int32 Open = 0;
						for (int32 D = 0; D < 4; ++D) if (S->Clutter26TileWhy(S->LocalToWorld(T + RDCl26sDir4[D]), 0).IsEmpty()) ++Open;
						if (Open > 2) continue;
						FVector At(Cw.X, Cw.Y, S->CrowdGroundZ24(FVector2D(Cw.X, Cw.Y)));
						if (Pruned(At)) continue;
						const uint32 Hh = RDCl26sH(C.TownSeed ^ 0xA11Eu, GetTypeHash(T));
						if (RDCl26sU(RDCl26sH(Kh ^ 0x7001u, Hh)) >= K.Threshold) continue;
						float PileR = 0.f; const FName Pc = RDCl26sForesee(C, G, K, Hh, PileR, &Wk.PileCan);
						const float R = PileR > 0.f ? PileR : FMath::Max(K.Radius, RDCl26sReach(G, Pc, 1.f));
						const FString Wy = RDCl26sLaneWhy(Lanes, At, R + 100.f, K.PathClear, false);
						if (!Wy.IsEmpty()) { Refuse(FString::Printf(TEXT("%s: %s"), Ru.Kind, *Wy)); continue; }
						FRDCl26sIn Xi; Xi.L.Xf = FTransform(FRotator(0.f, bX ? 90.f : 0.f, 0.f), At, FVector::OneVector); Xi.L.Hash = Hh; Xi.L.Zone = ERDClutterZone26::Alley;
						Xi.L.Bld = S->BldAtTile24(bX ? T + FIntPoint(1, 0) : T + FIntPoint(0, 1));
						Xi.Line = At; Xi.Out = bX ? FVector(1, 0, 0) : FVector(0, 1, 0); Xi.Face = -M; Xi.Back = -R;
						Batch.Add(Xi); Taken.Add(At);
					}
				LayBatch(K, Batch, false);
			}
			else if (Ru.Place == ERDCl26sPlace::Stable)
			{
				// (round the stables: hay, a trough and buckets in a ring 3 to 6 m out)
				TArray<FRDCl26sIn> Batch;
				for (const ARDSection::FTownSpot& Sp : S->TownSpots)
				{
					if (Sp.Kind != TS_Stable) continue;
					for (int32 Ri = 0; Ri < 2; ++Ri)
						for (int32 A = 0; A < 8; ++A)
						{
							const float Ang = (A + 0.5f * Ri) * 45.f + Sp.Yaw;
							const FVector Dir = FRotator(0.f, Ang, 0.f).Vector();
							FVector At = Sp.At + Dir * (Ri == 0 ? 330.f : 520.f);
							At.Z = S->CrowdGroundZ24(FVector2D(At.X, At.Y));
							if (Pruned(At)) continue;
							const uint32 Hh = RDCl26sH(C.TownSeed ^ 0x57A8u, GetTypeHash(FIntPoint(FMath::RoundToInt(At.X / 10.f), FMath::RoundToInt(At.Y / 10.f))));
							if (RDCl26sU(RDCl26sH(Kh ^ 0x7001u, Hh)) >= K.Threshold) continue;
							float PileR = 0.f; const FName Pc = RDCl26sForesee(C, G, K, Hh, PileR, &Wk.PileCan);
							const FString Wy = RDCl26sLaneWhy(Lanes, At, PileR > 0.f ? PileR : FMath::Max(K.Radius, RDCl26sReach(G, Pc, 1.f)), K.PathClear, false);
							if (!Wy.IsEmpty()) { Refuse(FString::Printf(TEXT("%s: %s"), Ru.Kind, *Wy)); continue; }
							bool bRoad = false;
							if (!RDCl26sRoadWhy(S, At, Dir, 999.f, bRoad).IsEmpty() || bRoad) { Refuse(TEXT("StreetStable: a street")); continue; }
							FRDCl26sIn Xi; Xi.L.Xf = FTransform(FRotator(0.f, Ang + (RDCl26sU(Hh ^ 0x99u) - 0.5f) * 2.f * K.YawJitter, 0.f), At, FVector::OneVector);
							Xi.L.Hash = Hh; Xi.L.Zone = ERDClutterZone26::Ground; Xi.L.Bld = Sp.Bld; Xi.Line = At; Xi.Out = Dir; Xi.Face = 0.f;
							Batch.Add(Xi); Taken.Add(At);
						}
				}
				LayBatch(K, Batch, false);
			}
			else if (Ru.Place == ERDCl26sPlace::Sign)
			{
				// (a home with a cottage trade: the town's own hanging board (Town.Sign) where the trades' hang, 9 cm out of its wall's line, 140 cm
				// along from its door, 262 cm up, without words)
				const FName Sign(TEXT("Town.Sign"));
				if (!G->Piece(Sign)) { Refuse(TEXT("StreetSigns: no Town.Sign")); continue; }
				int32 Made = 0;
				for (int32 B = 0; B < Nb && (K.Max <= 0 || Made < K.Max); ++B)
				{
					const ARDSection::FTownBld& Bd = S->TownBlds[B];
					if (Bd.State != 0 || Bd.DoorSide < 0 || Bd.DoorSide > 3 || !RDCl26sKindOf(K, Bd.Kind)) continue;
					if (RDCl26sU(RDCl26sH(Kh ^ 0xB1D5u, Bd.Seed ^ (uint32)B)) >= K.Density) continue;
					const FVector Dv(RDCl26sDir4[Bd.DoorSide].X, RDCl26sDir4[Bd.DoorSide].Y, 0.f);
					const float Yaw0 = RDCl26sYaw(Dv);          // (TownBldYaw's: the building's +X its door's way out)
					const FVector Al = FRotator(0.f, Yaw0, 0.f).RotateVector(FVector(0, 1, 0));
					const FVector Door = S->LocalToWorld(Bd.DoorTile) + Dv * (M * 0.5f);
					const FVector At = Door + Dv * 9.f + Al * 140.f + FVector(0, 0, 262.f);
					FRDClutterLaid26 Rec; Rec.Kind = K.Name; Rec.Piece = Sign; Rec.At = At; Rec.Yaw = Yaw0; Rec.bSmall = true; Rec.Backend = 2; Rec.Zone = ERDClutterZone26::Facade;
					const int32 Before = C.Laid.Num();
					if (C.LayInstance(Sign, FTransform(FRotator(0.f, Yaw0, 0.f), At, FVector::OneVector), FVector4f(0.5f, 1.f, 0.3f, 0.f), Rec) < 0) { Refuse(TEXT("StreetSigns: refused")); continue; }
					FRDStreetLaid26 Ls; Ls.Laid = Before; Ls.Bld = B; Ls.Kind = K.Name; Ls.FaceDist = 9.f - (St.Faces.Contains(B) ? St.Faces[B] : 0.f);
					St.Laid.Add(Ls); ++Made;
				}
			}
			else if (Ru.Place == ERDCl26sPlace::Laundry)
			{
				// (lines between two houses' faces that look at each other across the street, 3.5 to 9 m, at 3.6 m, sagging 7 %, traced clear; list
				// 24's rope and cloths)
				const FName Rope(TEXT("Town.Clutter24.Rope"));
				TArray<FName> Cloths;
				static const TCHAR* const Colours[] = { TEXT("White"), TEXT("Beige"), TEXT("Grey"), TEXT("Blue"), TEXT("Red") };
				for (const TCHAR* Cl : Colours)
					if (G->Piece(FName(*FString::Printf(TEXT("Town.Clutter24.Cloth_%s"), Cl)))) Cloths.Add(FName(*FString::Printf(TEXT("Town.Clutter24.Cloth_%s"), Cl)));
				if (!G->Piece(Rope) || Cloths.Num() == 0) { Refuse(TEXT("StreetLaundry: no rope or cloths (list 24's)")); continue; }
				struct FAn { FVector P; FVector Out; int32 Bld; };
				TArray<FAn> An;
				for (const FRDStreetFront26& F : St.Fronts)
				{
					if (F.State != 0 || F.Storeys < 2 || !S->TownBlds.IsValidIndex(F.Bld) || !RDCl26sKindOf(K, F.Kind)) continue;
					const float L = FVector::Dist2D(F.A, F.B);
					for (float T = 150.f; T < L - 100.f; T += 300.f)
					{
						FVector P = FMath::Lerp(F.A, F.B, T / FMath::Max(L, 1.f)) + F.Out * 2.f;
						P.Z = S->CrowdGroundZ24(FVector2D(P.X, P.Y)) + 360.f;
						An.Add({ P, F.Out, F.Bld });
					}
				}
				const float Sag = 0.07f;
				int32 Made = 0;
				for (int32 Ai = 0; Ai < An.Num() && (K.Max <= 0 || Made < K.Max); ++Ai)
					for (int32 Bj = Ai + 1; Bj < An.Num() && (K.Max <= 0 || Made < K.Max); ++Bj)
					{
						const FAn &A = An[Ai], &B = An[Bj];
						if (A.Bld == B.Bld) continue;
						const float L = FVector::Dist2D(A.P, B.P);
						if (L < 350.f || L > 900.f) continue;
						const FVector Dab = (B.P - A.P).GetSafeNormal2D();
						if (FVector::DotProduct(Dab, A.Out) < 0.85f || FVector::DotProduct(-Dab, B.Out) < 0.85f) continue;
						const FVector Mp = (A.P + B.P) * 0.5f;
						if (S->TownSquare.Contains(S->WorldToLocal(Mp))) continue;          // (the square's lines are list 24's)
						const uint32 Hh = RDCl26sH(C.TownSeed ^ 0x1A0Du, HashCombine(GetTypeHash(FIntPoint(FMath::RoundToInt(A.P.X / 10.f), FMath::RoundToInt(A.P.Y / 10.f))), GetTypeHash(FIntPoint(FMath::RoundToInt(B.P.X / 10.f), FMath::RoundToInt(B.P.Y / 10.f)))));
						if (RDCl26sU(RDCl26sH(Kh ^ 0x7001u, Hh)) >= K.Threshold * RDCl26sWealthMul(Ru.Wealth, (Wealth[A.Bld] + Wealth[B.Bld]) * 0.5f)) continue;
						bool bBad = false;
						for (const FRDCl26sState::FLine& Ln : St.Lines)
						{
							const FVector2D P1(A.P), P2(B.P), Q1(Ln.A), Q2(Ln.B);
							auto Cross = [](const FVector2D& U, const FVector2D& V) { return U.X * V.Y - U.Y * V.X; };
							const float D1 = Cross(P2 - P1, Q1 - P1), D2 = Cross(P2 - P1, Q2 - P1), D3 = Cross(Q2 - Q1, P1 - Q1), D4 = Cross(Q2 - Q1, P2 - Q1);
							if (((D1 > 0) != (D2 > 0)) && ((D3 > 0) != (D4 > 0))) bBad = true;
							if (FVector::Dist2D(A.P, Ln.A) < 250.f || FVector::Dist2D(A.P, Ln.B) < 250.f || FVector::Dist2D(B.P, Ln.A) < 250.f || FVector::Dist2D(B.P, Ln.B) < 250.f) bBad = true;
						}
						if (bBad) { Refuse(TEXT("StreetLaundry: a line's way taken")); continue; }
						auto Pt = [&](float T) { return FMath::Lerp(A.P, B.P, T) - FVector(0, 0, Sag * L * 4.f * T * (1.f - T)); };
						FCollisionQueryParams Lq(SCENE_QUERY_STAT(RDStreets26Line), true, &C);
						const float Ta = 40.f / L, Tb = 1.f - 40.f / L;
						for (int32 J = 0; J < 4 && !bBad; ++J)
						{
							FHitResult Hr;
							if (W->LineTraceSingleByChannel(Hr, Pt(FMath::Lerp(Ta, Tb, J / 4.f)), Pt(FMath::Lerp(Ta, Tb, (J + 1) / 4.f)), ECC_Visibility, Lq)) bBad = true;
						}
						if (bBad) { Refuse(TEXT("StreetLaundry: a line meets something")); continue; }
						FRDCl26sState::FLine Ln; Ln.A = A.P; Ln.B = B.P;
						const int32 Segs = FMath::Max(4, FMath::CeilToInt(L / 120.f));
						for (int32 J = 0; J < Segs; ++J)
						{
							const FVector P0 = Pt((float)J / Segs), P1 = Pt((float)(J + 1) / Segs);
							FRDClutterLaid26 Rec; Rec.Kind = K.Name; Rec.Piece = Rope; Rec.At = P0; Rec.Yaw = (P1 - P0).Rotation().Yaw; Rec.bSmall = true; Rec.Backend = 2; Rec.Zone = ERDClutterZone26::Ground;
							const int32 Before = C.Laid.Num();
							if (C.LayInstance(Rope, FTransform((P1 - P0).Rotation(), P0, FVector(FVector::Dist(P0, P1) / 100.f, 1.f, 1.f)), FVector4f(0.3f, 1.f, 0.3f, 0.f), Rec) >= 0)
							{ FRDStreetLaid26 Ls; Ls.Laid = Before; Ls.Bld = A.Bld; Ls.Kind = K.Name; St.Laid.Add(Ls); }
						}
						const float LineYaw = RDCl26sYaw(B.P - A.P);
						uint32 Hc = Hh;
						float Tt = 60.f;
						while (Tt < L - 80.f)
						{
							Hc = RDCl26sH(Hc, 0xC10Du);
							const float Wd = FMath::Lerp(40.f, 95.f, RDCl26sU(Hc)), Ht = FMath::Lerp(50.f, 110.f, RDCl26sU(Hc ^ 0x11u));
							const float Md = Tt + Wd * 0.5f;
							if (Md > L - 60.f) break;
							const FName Cl = Cloths[RDCl26sH(Hc, 0xC1u) % (uint32)Cloths.Num()];
							const FVector At = Pt(Md / L) - FVector(0, 0, 1.f);
							FRDClutterLaid26 Rec; Rec.Kind = K.Name; Rec.Piece = Cl; Rec.At = At; Rec.Yaw = LineYaw; Rec.bSmall = true; Rec.Backend = 2; Rec.Zone = ERDClutterZone26::Ground;
							const int32 Before = C.Laid.Num();
							if (C.LayInstance(Cl, FTransform(FRotator(0.f, LineYaw, 0.f), At, FVector(Wd / 100.f, 1.f, Ht / 100.f)), FVector4f(RDCl26sU(Hc ^ 0x22u), 1.f, 0.2f, 0.f), Rec) >= 0)
							{ FRDStreetLaid26 Ls; Ls.Laid = Before; Ls.Bld = A.Bld; Ls.Kind = K.Name; St.Laid.Add(Ls); ++Ln.Cloths; }
							Tt += Wd + FMath::Lerp(15.f, 45.f, RDCl26sU(Hc ^ 0x33u));
						}
						St.Lines.Add(Ln); ++Made;
					}
			}
			else if (Ru.Place == ERDCl26sPlace::Top)
			{
				// (the mage city's reagent crates and goods' crates topped with jars, books and stones: on the top LayKind measured)
				int32 Made = 0;
				const int32 Nl = St.Laid.Num();
				for (int32 Li = 0; Li < Nl && (K.Max <= 0 || Made < K.Max); ++Li)
				{
					const FRDStreetLaid26 Ls0 = St.Laid[Li];
					if (!C.Laid.IsValidIndex(Ls0.Laid)) continue;
					const FRDClutterLaid26 R0 = C.Laid[Ls0.Laid];
					if (R0.Kind != FName(TEXT("StreetReagents")) && R0.Kind != FName(TEXT("StreetStoreCrates"))) continue;
					if (R0.Top < 25.f || R0.Piece.ToString().StartsWith(TEXT("pile:"))) continue;
					const uint32 Hh = RDCl26sH(Kh ^ 0x7091u, GetTypeHash(FIntPoint(FMath::RoundToInt(R0.At.X), FMath::RoundToInt(R0.At.Y))));
					if (RDCl26sU(Hh) >= K.Threshold || K.Pieces.Num() == 0) continue;
					const FName Pc = K.Pieces[RDCl26sH(Hh, 0x91ECu) % (uint32)K.Pieces.Num()];
					const FBox Bx = RDCl26sBox(G, Pc);
					if (!Bx.IsValid) continue;
					const float Sc = FMath::Lerp(K.Scale.X, K.Scale.Y, RDCl26sU(Hh ^ 0x51CAu));
					FVector At = R0.At + FVector(0, 0, R0.Top + 0.5f - Bx.Min.Z * Sc);
					// (the list of 2026-12-28, PR 3: an open crate's top is its rim; the jar hung in it, 23 cm over its goods: on what is under it, or none)
					if (const FRDPiece* Cp = RDRest34On() ? G->Piece(R0.Piece) : nullptr; Cp && Cp->Mesh && Cp->Size.Z > 1.f)
					{
						FRDRest34 On34; On34.Note(Cp->Mesh, Cp->Adjust, Cp->Size, FTransform(FRotator(0.f, R0.Yaw, 0.f), R0.At, FVector(R0.Top / Cp->Size.Z)));
						FTransform Ft(FRotator(0.f, R0.Yaw, 0.f), R0.At + FVector(0, 0, R0.Top));
						const int32 Got = On34.Set(Ft, FVector2D(Bx.GetSize().X * Sc, Bx.GetSize().Y * Sc), TEXT("a crate's goods"));
						if (Got == 2) continue;
						if (Got == 1) At = Ft.GetLocation() - FVector(0, 0, Bx.Min.Z * Sc);
					}
					FRDClutterLaid26 Rec; Rec.Kind = K.Name; Rec.Piece = Pc; Rec.At = At; Rec.Yaw = R0.Yaw + RDCl26sU(Hh ^ 0x77u) * 360.f; Rec.bSmall = true; Rec.Backend = 2; Rec.Zone = R0.Zone;
					Rec.Top = R0.Top + Bx.Max.Z * Sc;
					const int32 Before = C.Laid.Num();
					if (C.LayInstance(Pc, FTransform(FRotator(0.f, Rec.Yaw, 0.f), At, FVector(Sc)), FVector4f(RDCl26sU(Hh ^ 0x1u), 1.f, 0.2f, 0.f), Rec) < 0) continue;
					FRDStreetLaid26 Ls = Ls0; Ls.Laid = Before; Ls.Kind = K.Name; St.Laid.Add(Ls); ++Made;
				}
			}
			if (Over()) { ++Wk.RuleI; bOut = true; break; }
		}
		const double Slice = (FPlatformTime::Seconds() - T0) * 1000.0;
		St.Ms = FMath::Max(St.Ms, Slice); St.TotalMs += Slice; ++St.Slices;
		if (bOut) return false;
		Wk.bDone = true; St.bDone = true;
		TMap<FName, int32> ByKind; for (const FRDStreetLaid26& L : St.Laid) ByKind.FindOrAdd(L.Kind)++;
		FString Sm; for (const auto& Kv : ByKind) Sm += FString::Printf(TEXT(" %s=%d"), *Kv.Key.ToString(), Kv.Value);
		// (the phases' times: the plan, the places asked (PlaceAt), LayKind's, the six slowest kinds)
		Wk.RuleMs.ValueSort([](double A, double B) { return A > B; });
		FString Rm; int32 Nr = 0; for (const auto& Kv : Wk.RuleMs) { if (Nr++ >= 6) break; Rm += FString::Printf(TEXT(" %s=%.1f"), *Kv.Key.ToString(), Kv.Value); }
		UE_LOG(LogRDStreets26, Log, TEXT("RDSTREETS26 %s: %d buildings (%d left out), %d fronts, %d places, %d laid, %d lines, %.1f ms the longest slice of %d, %.1f ms in all (plan %.1f, places %.1f, LayKind %.1f; kinds%s):%s"),
			*C.TownName, St.Blds, St.Skipped, St.Fronts.Num(), Pts.Num(), St.Laid.Num(), St.Lines.Num(), St.Ms, St.Slices, St.TotalMs, St.PlanMs, Wk.PlaceMs, Wk.LayMs, *Rm, *Sm);
		(void)Nb; (void)M;
		return true;
	}

	void RDCl26sStreets(ARDClutter26& C)
	{
		ARDSection* S = C.Section.Get();
		ARDDungeonGenerator* G = C.Gen.Get();
		UWorld* W = C.GetWorld();
		// (the state's stale entries let go)
		for (auto It = RDCl26sStates().CreateIterator(); It; ++It) if (!It.Key().IsValid()) It.RemoveCurrent();
		for (auto It = RDCl26sWorks().CreateIterator(); It; ++It) if (!It.Key().IsValid()) It.RemoveCurrent();
		FRDCl26sState& St = RDCl26sStates().FindOrAdd(TWeakObjectPtr<const ARDClutter26>(&C));
		St = FRDCl26sState();
		FRDCl26sWork& Wk = RDCl26sWorks().FindOrAdd(TWeakObjectPtr<const ARDClutter26>(&C));
		Wk = FRDCl26sWork(); Wk.Gen = ++GRDCl26sGen;          // (a slice of an earlier laying still ticking stops at the new number)
		St.Town = C.TownName;
		if (!S || !G || !W || C.bModern || !RDStreets26On()) { St.bDone = true; return; }
		const double T0 = FPlatformTime::Seconds();
		const float M = S->TileSize24();
		FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDStreets26), false, &C);
		FCollisionObjectQueryParams Op; Op.AddObjectTypesToQuery(ECC_WorldStatic);

		FRDCl26sLanes Lanes;
		S->Clutter26Lanes(Lanes.A, Lanes.B, Lanes.H, Lanes.K);
		Lanes.BuildGrid();

		// ---- the buildings: their faces, wealth and hearths
		const int32 Nb = S->TownBlds.Num();
		TArray<FVector> Mid; Mid.SetNum(Nb);
		for (int32 B = 0; B < Nb; ++B) Mid[B] = (S->LocalToWorld(S->TownBlds[B].Min) + S->LocalToWorld(S->TownBlds[B].Max - FIntPoint(1, 1))) * 0.5f;
		const FVector Sq = S->TownSquare.Area() > 0 ? (S->LocalToWorld(S->TownSquare.Min) + S->LocalToWorld(S->TownSquare.Max - FIntPoint(1, 1))) * 0.5f : S->GetActorLocation();
		float DMax = 1.f; for (int32 B = 0; B < Nb; ++B) DMax = FMath::Max(DMax, (float)FVector::Dist2D(Mid[B], Sq));
		const float Bias = RDCl26sCityBias(C.TownName);
		TArray<float> Wealth; Wealth.SetNum(Nb);
		for (int32 B = 0; B < Nb; ++B)
		{
			int32 Near = 0, Ruin = 0;
			for (int32 O = 0; O < Nb; ++O) if (FVector::Dist2D(Mid[O], Mid[B]) < 2000.f) { ++Near; if (S->TownBlds[O].State != 0) ++Ruin; }
			Wealth[B] = FMath::Clamp(0.25f + 0.6f * (1.f - (float)FVector::Dist2D(Mid[B], Sq) / DMax) - 1.2f * (Near > 0 ? (float)Ruin / Near : 0.f) + Bias, 0.f, 1.f);
		}
		TArray<int32> Hearth; Hearth.Init(-1, Nb);
		bool bAnyHearth = false;
		for (int32 F = 0; F < S->FirePoints.Num(); ++F)
			if (S->FirePoints[F].Kind == 2) { bAnyHearth = true; const int32 B = S->TownBuildingAt(S->FirePoints[F].At); if (Hearth.IsValidIndex(B)) Hearth[B] = F; }

		// ---- the fronts and their places
		TArray<FRDCl26sPt> Pts;
		TArray<float> EndSkip; EndSkip.Init(60.f, Nb);
		for (int32 B = 0; B < Nb; ++B)
		{
			const ARDSection::FTownBld& Bd = S->TownBlds[B];
			// (the castle's walls are the dungeon's, the black tower and Heaven's research tower their own landmarks: nothing laid round them)
			if (Bd.Kind == TK_Castle || Bd.Kind == TK_Spire || Bd.Kind == TK_Research || Bd.Kind == TK_SkyTower || Bd.Kind == TK_Office || Bd.Kind == TK_Shop) { ++St.Skipped; continue; }
			++St.Blds;
			const bool bOwnShell = Bd.Kind == TK_Cathedral || Bd.Kind == TK_Foundry;
			float Face = bOwnShell ? -1.f : RDCl26sFace(G, Bd, EndSkip[B]);
			if (Face >= 0.f) St.Faces.Add(B, Face);
			const FIntPoint DoorOut = (Bd.DoorSide >= 0 && Bd.DoorSide < 4) ? RDCl26sDir4[Bd.DoorSide] : FIntPoint(9, 9);
			const FVector DoorMid = DoorOut.X != 9 ? S->LocalToWorld(Bd.DoorTile) + FVector(DoorOut.X, DoorOut.Y, 0.f) * (M * 0.5f) : FVector(1e9);
			for (int32 D = 0; D < 4; ++D)
			{
				const FIntPoint Dt = RDCl26sDir4[D];
				const FVector Dv(Dt.X, Dt.Y, 0.f), Along(-Dv.Y, Dv.X, 0.f);
				const bool bDoorSide = Dt == DoorOut;
				// (the side's tiles in order along +Along)
				TArray<FIntPoint> Side;
				if (Dt.X != 0) { const int32 X = Dt.X > 0 ? Bd.Max.X - 1 : Bd.Min.X; for (int32 Y = Bd.Min.Y; Y < Bd.Max.Y; ++Y) Side.Add(FIntPoint(X, Y)); }
				else { const int32 Y = Dt.Y > 0 ? Bd.Max.Y - 1 : Bd.Min.Y; for (int32 X = Bd.Min.X; X < Bd.Max.X; ++X) Side.Add(FIntPoint(X, Y)); }
				if (FVector::DotProduct(S->LocalToWorld(Side.Last()) - S->LocalToWorld(Side[0]), Along) < 0.f) Algo::Reverse(Side);
				int32 FrontAt = -1;
				for (int32 Ti = 0; Ti < Side.Num(); ++Ti)
				{
					const FIntPoint T = Side[Ti], O = T + Dt;
					const FVector Line = S->LocalToWorld(T) + Dv * (M * 0.5f);
					const FVector Oc = S->LocalToWorld(O);
					if (!S->Clutter26TileWhy(Oc, 0).IsEmpty() || S->BldAtTile24(O) >= 0) { FrontAt = -1; continue; }
					// (a building across the open tile: an alley)
					const bool bAlley = S->BldAtTile24(O + Dt) >= 0;
					if (FrontAt < 0)
					{
						FRDStreetFront26 F; F.Bld = B; F.Kind = Bd.Kind; F.State = Bd.State; F.Storeys = Bd.Storeys; F.Side = D; F.Out = Dv;
						F.bDoorSide = bDoorSide; F.Wealth = Wealth[B]; F.bAlley = bAlley;
						F.bHearth = Hearth[B] >= 0 || (!bAnyHearth && Bd.Kind == TK_Home && Bd.State == 0);
						if (Hearth[B] >= 0) F.HearthAt = S->FirePoints[Hearth[B]].At;
						F.Face = FMath::Max(Face, 0.f);
						F.A = Line - Along * (M * 0.5f);
						FrontAt = St.Fronts.Add(F);
					}
					FRDStreetFront26& F = St.Fronts[FrontAt];
					F.bAlley = F.bAlley || bAlley;
					for (int32 K = 0; K < 4; ++K)
					{
						const float Off = -M * 0.5f + M * (K + 0.5f) / 4.f;
						const FVector L = Line + Along * Off;
						// (the side's ends: the corner posts' reach)
						const float FromStart = Ti * M + Off + M * 0.5f, FromEnd = (Side.Num() - Ti) * M - (Off + M * 0.5f);
						if (FMath::Min(FromStart, FromEnd) < EndSkip[B]) continue;
						float Fc = Face;
						if (Fc < 0.f)
						{
							// (a shell of its own: its face traced from the open tile at knee height)
							FHitResult H;
							const float Gz = S->CrowdGroundZ24(FVector2D(L.X, L.Y));
							Fc = 40.f;
							if (W->LineTraceSingleByObjectType(H, FVector(L.X, L.Y, Gz + 60.f) + Dv * 250.f, FVector(L.X, L.Y, Gz + 60.f) - Dv * 100.f, Op, Qp))
								Fc = FMath::Clamp((float)FVector::DotProduct(H.ImpactPoint - FVector(L.X, L.Y, Gz + 60.f), Dv), -50.f, 200.f);
							F.Face = FMath::Max(F.Face, Fc);
						}
						FRDCl26sPt P;
						P.Line = L; P.Out = Dv; P.Face = Fc; P.Bld = B; P.Front = FrontAt;
						P.At = L + Dv * Fc; P.At.Z = S->CrowdGroundZ24(FVector2D(P.At.X, P.At.Y));
						P.DDoor = bDoorSide ? (float)FMath::Abs(FVector::DotProduct(L - DoorMid, Along)) : 1e5f;
						// (by the door: its own 140 cm kept clear either side, the doorway's band to 280 cm, the rest of its side the facade)
						if (bDoorSide && P.DDoor < 140.f) continue;
						P.Zone = bAlley ? ERDClutterZone26::Alley : bDoorSide ? (P.DDoor < 280.f ? ERDClutterZone26::Doorway : ERDClutterZone26::Facade) : ERDClutterZone26::WallFoot;
						P.bCorner = FMath::Min(FromStart, FromEnd) < EndSkip[B] + 75.f;
						P.Hash = RDCl26sH(C.TownSeed ^ 0x5726u, HashCombine(GetTypeHash(FIntPoint(FMath::RoundToInt(L.X / 10.f), FMath::RoundToInt(L.Y / 10.f))), (uint32)B));
						Pts.Add(P);
					}
					F.B = Line + Along * (M * 0.5f);
				}
			}
		}
		// (the fronts' ends on the measured face, at the ground)
		for (FRDStreetFront26& F : St.Fronts)
		{
			F.A += F.Out * F.Face; F.B += F.Out * F.Face;
			F.A.Z = S->CrowdGroundZ24(FVector2D(F.A.X, F.A.Y)); F.B.Z = S->CrowdGroundZ24(FVector2D(F.B.X, F.B.Y));
		}

		// (the work kept for the slices: the places, the lanes, the quarters, the places by building in a fixed order)
		Wk.Pts = MoveTemp(Pts); Wk.Lanes = MoveTemp(Lanes); Wk.Wealth = MoveTemp(Wealth); Wk.Hearth = MoveTemp(Hearth);
		Wk.bAnyHearth = bAnyHearth; Wk.Nb = Nb;
		for (int32 I = 0; I < Wk.Pts.Num(); ++I) Wk.ByBld.FindOrAdd(Wk.Pts[I].Bld).Add(I);
		Wk.ByBld.GetKeys(Wk.BldKeys); Wk.BldKeys.Sort();
		Wk.bDone = false;
		St.PlanMs = (FPlatformTime::Seconds() - T0) * 1000.0;
		// (the first slice now, its time counted from the plan's start; the rest a frame each)
		if (RDCl26sRun(C, T0)) return;
		const TWeakObjectPtr<ARDClutter26> Weak(&C);
		const uint32 Gn = Wk.Gen;
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak, Gn](float) -> bool
		{
			ARDClutter26* Cp = Weak.Get();
			if (!Cp) return false;
			const FRDCl26sWork* Wp = RDCl26sWorks().Find(TWeakObjectPtr<const ARDClutter26>(Cp));
			if (!Wp || Wp->Gen != Gn || Wp->bDone) return false;
			return !RDCl26sRun(*Cp, FPlatformTime::Seconds());
		}));
	}

	FRDClutterLayer26 GRDCl26sLayer(TEXT("streets"), 80, &RDCl26sStreets);

	const FRDCl26sState* RDCl26sFind(const ARDClutter26& C) { return RDCl26sStates().Find(TWeakObjectPtr<const ARDClutter26>(&C)); }
}

const TArray<FRDStreetFront26>& RDStreetFronts26(const ARDClutter26& C)
{
	static const TArray<FRDStreetFront26> None;
	const FRDCl26sState* St = RDCl26sFind(C);
	return St ? St->Fronts : None;
}

float RDStreetWallFace26(const ARDClutter26& C, int32 Bld)
{
	const FRDCl26sState* St = RDCl26sFind(C);
	const float* F = St ? St->Faces.Find(Bld) : nullptr;
	return F ? *F : -1.f;
}

const TArray<FRDStreetLaid26>& RDStreetLaid26(const ARDClutter26& C)
{
	static const TArray<FRDStreetLaid26> None;
	const FRDCl26sState* St = RDCl26sFind(C);
	return St ? St->Laid : None;
}

TArray<FString> URDStreets26Lib::GetStreets26Lines(ARDDungeonGenerator* Gen)
{
	TArray<FString> Out;
	const ARDClutter26* C = Gen ? Gen->Clutter26.Get() : nullptr;
	const FRDCl26sState* St = C ? RDCl26sFind(*C) : nullptr;
	const ARDSection* S = C ? C->Section.Get() : nullptr;
	Out.Add(FString::Printf(TEXT("state|%s|%d|%d|%d|%.2f|%d|%d|%d|%.2f|%d|%.2f"), C ? *C->TownName : TEXT(""), RDStreets26On() ? 1 : 0, St ? St->Fronts.Num() : 0, St ? St->Laid.Num() : 0,
		St ? St->Ms : 0.0, St ? St->Blds : 0, St ? St->Skipped : 0, (St && St->bDone) ? 1 : 0, St ? St->TotalMs : 0.0, St ? St->Slices : 0, St ? St->PlanMs : 0.0));
	if (!C || !St || !S) return Out;
	for (const FRDStreetFront26& F : St->Fronts)
		Out.Add(FString::Printf(TEXT("front|%d|%s|%d|%d|%.0f|%.0f|%.0f|%.0f|%.2f|%.2f|%.1f|%d|%d|%.2f|%d|%d"), F.Bld, *RDTownKindName(F.Kind), (int32)F.State, F.Side,
			F.A.X, F.A.Y, F.B.X, F.B.Y, F.Out.X, F.Out.Y, F.Face, F.bDoorSide ? 1 : 0, F.bHearth ? 1 : 0, F.Wealth, F.Storeys, F.bAlley ? 1 : 0));
	TMap<FName, int32> ByKind; TMap<FString, int32> ByBld;
	for (const FRDStreetLaid26& L : St->Laid)
	{
		if (!C->Laid.IsValidIndex(L.Laid) || C->Laid[L.Laid].Kind != L.Kind) continue;
		const FRDClutterLaid26& R = C->Laid[L.Laid];
		const FString Bk = S->TownBlds.IsValidIndex(L.Bld) ? RDTownKindName(S->TownBlds[L.Bld].Kind) : FString(TEXT("-"));
		Out.Add(FString::Printf(TEXT("inst|%s|%s|%d|%s|%s|%.0f|%.0f|%.0f|%.1f|%.1f|%d|%d|%.0f|%.0f|%d|%d"), *L.Kind.ToString(), *R.Piece.ToString(), L.Bld, *Bk,
			RDClutterZoneName26(R.Zone), R.At.X, R.At.Y, R.At.Z, L.FaceDist, L.Gap, L.bRoad ? 1 : 0, R.bSolid ? 1 : 0, R.R, R.Top, L.Laid, L.Pile));
		ByKind.FindOrAdd(L.Kind)++; ByBld.FindOrAdd(Bk)++;
	}
	for (const FRDCl26sState::FLine& Ln : St->Lines)
		Out.Add(FString::Printf(TEXT("line|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%d"), Ln.A.X, Ln.A.Y, Ln.A.Z, Ln.B.X, Ln.B.Y, Ln.B.Z, Ln.Cloths));
	for (const auto& Kv : St->Refused) Out.Add(FString::Printf(TEXT("refused|%s|%d"), *Kv.Key, Kv.Value));
	for (const auto& Kv : ByKind) Out.Add(FString::Printf(TEXT("count|%s|%d"), *Kv.Key.ToString(), Kv.Value));
	for (const auto& Kv : ByBld) Out.Add(FString::Printf(TEXT("bldcount|%s|%d"), *Kv.Key, Kv.Value));
	return Out;
}
