// The user's list of 2026-12-14 (docs/improvements28.txt; the plan docs/improvements28_plan.md), PR 7: decals in the wilds. "Decals for
// wheel tracks and worn gate areas", "for leaf piles and dirt paths", "for wetness, moss, and water stains", "for worn paths and animal
// tracks". The kinds are data (SourceArt/wilderness/layers28.json's "decals", written by 977 decals onto the generator's WildDecals28): a
// material, a size, a density (a hectare, or a 100 m of a line), a placement and the biomes. The placements:
//   road        along a dirt road's line (the minor roads and tracks: FRDWildWorld::RoadsIn's minor ones), on its bed off the cobbles
//   road_edge   along a major road's shoulders, OffsetM out on one side
//   gate        where a farmstead's own way leaves its yard (its minor road's first point; with none, Param m before it along its yaw)
//   trees       under a canopy or in a grove (Sample's Canopy or the world's Grove at least Param)
//   water       dry ground with water within Param m (and none within Param2)
//   hollow      a hollow of the ground (RDWildCurve28 over Param2 m at least Param m deep)
//   field_edge  a field's headland (its field weight under Param, open ground within 4 m)
//   trail       within Param m of PR 5's trails (RDWildTrailDist28: none until PR 5 is merged)
//   any         anywhere its biomes are
// Every place is a pure function of the world's seed and the kind's name: the ground is cut into 32 m cells, each cell's candidates are
// hashed by the cell, the kind's name and their number (a line's by its road, segment and slot, kept by the cell its point falls in), and
// tested against the world's model only (its samples, the drawn ground's own 2 m triangles for the height and the normal, the places,
// structures, points of interest, scenery and farmsteads round it). So the same marks lie at the same places at every visit. The cells
// are worked out on the thread pool (a few at a time, cached while she is within 110 m of them) and the decals laid on the game thread:
// the nearest within rd.WildDecals28Reach (60 m) of her, rd.WildDecals28Max (160) at most, from a pool of decal components (one let go is
// hidden and laid again elsewhere). Each is laid on its chunk's own ground: a line along its normal meets the chunk's ground collision
// (rd.WildDecals28Surface), its box turned to the ground's normal, its depth what the ground under it needs (0.6 to 2.5 m), not in a
// loaded town's section or a house's room, and faded by its size on the screen (UDecalComponent's FadeScreenSize, set from the view's
// field of view and width so that it is gone at rd.WildDecals28FadeM). Only the ground takes them: the wilds' instanced plants and rocks
// are made not to (RDWildGame.cpp, RDList28a.cpp), and every other primitive of the chunks near her and of the characters near her is
// swept to bReceivesDecals false once a second. rd.WildDecals28 0: none.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDList34h.h"
#include "RD/RDWild.h"
#include "RD/RDWildChunkData.h"
#include "RD/RDLava31.h"
#include "RD/RDSection.h"
#include "Components/DecalComponent.h"
#include "Components/SkinnedMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/Crc.h"
#include "Misc/ScopeLock.h"
#include "Async/Async.h"
#include "Async/ParallelFor.h"
#include "UObject/UObjectHash.h"
#include "UObject/UObjectIterator.h"
#include "MaterialShared.h"
#include "RHIGlobals.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList28e, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDWildDecals28(TEXT("rd.WildDecals28"), 1, TEXT("The list of 2026-12-14, PR 7: decals on the wilds' ground round her (wheel tracks, worn ground, leaves, dirt paths, animal tracks, moss, water stains, wet patches) (1), or none (0)"));
	TAutoConsoleVariable<int32> CVarRDWildDecals28Max(TEXT("rd.WildDecals28Max"), 160, TEXT("The most wild decals laid at once (the nearest)"));
	TAutoConsoleVariable<float> CVarRDWildDecals28Reach(TEXT("rd.WildDecals28Reach"), 60.f, TEXT("How far from her the wild decals are laid (m)"));
	TAutoConsoleVariable<float> CVarRDWildDecals28FadeM(TEXT("rd.WildDecals28FadeM"), 60.f, TEXT("Where a wild decal is faded out by its size on the screen (m; it fades from two thirds of it)"));
	TAutoConsoleVariable<FString> CVarRDWildDecals28Only(TEXT("rd.WildDecals28Only"), TEXT(""), TEXT("Tests: only this kind of wild decal laid (its name; empty, * or all: every kind)"));
	TAutoConsoleVariable<float> CVarRDWildDecals28Density(TEXT("rd.WildDecals28Density"), 1.f, TEXT("Tests: the wild decals' candidates multiplied (the cap's test); the cells worked out again"));
	TAutoConsoleVariable<int32> CVarRDWildDecals28Surface(TEXT("rd.WildDecals28Surface"), 1, TEXT("A wild decal laid only where a line along its normal meets its chunk's ground collision, moved onto it (1); at the drawn ground's height as worked out (0)"));
	TAutoConsoleVariable<int32> CVarRDWildDecals28Receivers(TEXT("rd.WildDecals28Receivers"), 1, TEXT("The near chunks' primitives but the ground, and the characters near her, made not to take decals once a second (1), or left (0)"));

	enum class ERDL28eAt : uint8 { Any, Road, RoadEdge, Gate, Trees, Water, Hollow, FieldEdge, Trail, Marsh29 };

	ERDL28eAt RDL28eAtOf(const FString& S)
	{
		const FString L = S.TrimStartAndEnd().ToLower();
		if (L == TEXT("road")) return ERDL28eAt::Road;
		if (L == TEXT("road_edge")) return ERDL28eAt::RoadEdge;
		if (L == TEXT("gate")) return ERDL28eAt::Gate;
		if (L == TEXT("trees")) return ERDL28eAt::Trees;
		if (L == TEXT("water")) return ERDL28eAt::Water;
		if (L == TEXT("hollow")) return ERDL28eAt::Hollow;
		if (L == TEXT("field_edge")) return ERDL28eAt::FieldEdge;
		if (L == TEXT("trail")) return ERDL28eAt::Trail;
		if (L == TEXT("marsh")) return ERDL28eAt::Marsh29;          // (the list of 2026-12-17, PR 11: the marshes' wet ground, RDList29j.cpp)
		return ERDL28eAt::Any;
	}

	constexpr double RDL28eCellM = 32.0;
	constexpr double RDL28eKeepM = 110.0;          // (a cell whose middle is farther than this from her is dropped from the cache)
	constexpr int32 RDL28eJobCells = 4;
	constexpr int32 RDL28eMaxJobs = 3;

	/** a kind as the workers read it (no object: copied from FRDWildDecal28 on the game thread) */
	struct FRDL28eKind
	{
		FName Name; uint32 Salt = 0; ERDL28eAt At = ERDL28eAt::Any;
		TSet<int32> Biomes; bool bAllBiomes = true; bool bMaterial = false;
		float PerHa = 10.f, PerLine = 3.f, SizeMin = 1.5f, SizeMax = 3.f, Aspect = 1.f, Depth = 0.6f, SlopeMax = 30.f, Offset = 0.f, YawJitter = 8.f;
		float Param = 0.f, Param2 = 0.f, NoiseScale = 0.f;
	};

	/** a decal's place: its kind, its key (the same at every visit), its middle (m) and height (cm), the ground's normal, its long way (Y),
	 *  its size across and its depth (m) */
	struct FRDL28eSpot
	{
		int32 Kind = 0; uint64 Key = 0; FVector2D At = FVector2D::ZeroVector; float Z = 0.f; FVector N = FVector::UpVector;
		FVector2D Dir = FVector2D(1.0, 0.0); float Size = 1.f; float Depth = 0.6f;
	};

	/** what one version of the kinds is worked out from */
	struct FRDL28eShared
	{
		TArray<FRDL28eKind> Kinds; uint32 Seed = 0; int32 Version = 0; float Mul = 1.f;
		bool bMarsh29 = false;          // (the list of 2026-12-17, PR 11: the world's marsh pools as the version was made (the test's SetMarsh29World))
		int32 Pools34 = 0;          // (the list of 2026-12-28, PR 15: the steppes' pools shown as the version was made: none on their water)
		bool bLavaLook31 = false;          // (the list of 2026-12-24, PR 4: rd.LavaLook31 as the version was made: none within 3 m of the lava)
		bool bTrails = true;          // (rd.Trails28 as the version was made: with it 0 no trail is drawn and none takes a decal (PR #268's review))
		/** a farmstead's id -> its own minor road (its first point the yard's gate) */
		TMap<int32, int32> FarmRoad;
	};

	float RDL28eU(uint32 H) { return (H & 0xFFFFFF) / 16777216.f; }
	uint32 RDL28eH(int32 A, int32 B, uint32 S) { return FRDWildWorld::Hash(A, B, S); }

	/** the drawn ground's height (m) at a point: the chunks' 2 m grid of samples (from the world's origin: the chunks' corners are on it),
	 *  each square two triangles split from its (+X, -Y) corner to its (-X, +Y) one as RDWildComputeChunk winds them */
	struct FRDL28eGround
	{
		const FRDWildWorld& W;
		TMap<FIntPoint, float> H;
		explicit FRDL28eGround(const FRDWildWorld& InW) : W(InW) {}
		float Node(int32 I, int32 J)
		{
			const FIntPoint K(I, J);
			if (const float* F = H.Find(K)) return *F;
			FRDWSample S; W.Sample(I * 2.0, J * 2.0, S, true); RDPool34Apply(W, I * 2.0, J * 2.0, S);
			H.Add(K, S.H);
			return S.H;
		}
		float At(double X, double Y)
		{
			const int32 I = FMath::FloorToInt(X / 2.0), J = FMath::FloorToInt(Y / 2.0);
			const float Fx = (float)(X / 2.0 - I), Fy = (float)(Y / 2.0 - J);
			const float A = Node(I, J), B = Node(I + 1, J), C = Node(I, J + 1), E = Node(I + 1, J + 1);
			if (Fx + Fy <= 1.f) return A + Fx * (B - A) + Fy * (C - A);
			return E + (1.f - Fx) * (C - E) + (1.f - Fy) * (B - E);
		}
	};

	/** a place, structure, point of interest, scenery or farmstead's middle and how far round it no decal lies (m) */
	struct FRDL28eKeepOff { FVector2D At; float R = 0.f; bool bFarm = false; };

	void RDL28eKeepOffs(const FRDWildWorld& W, const FBox2D& B, TArray<FRDL28eKeepOff>& Out)
	{
		const double M = 80.0;
		TArray<FRDWildPlace> Ps;
		{
			const FIntPoint A = W.PlaceCellOf(B.Min.X - M, B.Min.Y - M), Z = W.PlaceCellOf(B.Max.X + M, B.Max.Y + M);
			for (int32 I = A.X; I <= Z.X; ++I) for (int32 J = A.Y; J <= Z.Y; ++J) W.PlacesIn(FIntPoint(I, J), Ps);
		}
		{
			const FIntPoint A = W.SiteCellOf(B.Min.X - M, B.Min.Y - M), Z = W.SiteCellOf(B.Max.X + M, B.Max.Y + M);
			for (int32 I = A.X; I <= Z.X; ++I) for (int32 J = A.Y; J <= Z.Y; ++J) W.SitesIn(FIntPoint(I, J), Ps);
		}
		{
			const FIntPoint A = W.PoiCellOf(B.Min.X - M, B.Min.Y - M), Z = W.PoiCellOf(B.Max.X + M, B.Max.Y + M);
			for (int32 I = A.X; I <= Z.X; ++I) for (int32 J = A.Y; J <= Z.Y; ++J) W.PoisIn(FIntPoint(I, J), Ps);
		}
		{
			const FIntPoint A = W.SceneryCellOf(B.Min.X - M, B.Min.Y - M), Z = W.SceneryCellOf(B.Max.X + M, B.Max.Y + M);
			for (int32 I = A.X; I <= Z.X; ++I) for (int32 J = A.Y; J <= Z.Y; ++J) W.SceneryIn(FIntPoint(I, J), Ps);
		}
		W.FarmsteadsIn(B.Min.X - M, B.Min.Y - M, B.Max.X + M, B.Max.Y + M, Ps);
		Ps.Append(W.QuestPlaces);
		for (const FRDWildPlace& P : Ps)
		{
			float R = 16.f; bool bFarm = false;
			if (P.Kind == TEXT("town") || P.Kind == TEXT("city")) continue;          // (a loaded town's section is refused where she is)
			if (P.Poi >= 0) R = 6.f;
			else if (P.Site >= 0 || P.Kind == TEXT("site")) R = 30.f;
			else if (P.Scenery >= 0 || P.Kind == TEXT("scenery")) R = 12.f;
			else if (P.Kind == TEXT("farmstead")) { R = 24.f; bFarm = true; }
			else if (P.Kind == TEXT("village")) R = 75.f;
			const FBox2D Bx(B.Min - FVector2D(R, R), B.Max + FVector2D(R, R));
			if (!Bx.IsInside(P.At)) continue;
			Out.Add({ P.At, R, bFarm });
		}
	}

	/** the ground under a decal fitted: its height (cm) and normal from the drawn triangles, its depth by how far the ground strays from
	 *  that plane under it; false where it strays more than 0.9 m (a bank, a ditch's edge) */
	bool RDL28eFit(const FRDWildWorld& W, FRDL28eGround& G, const FRDL28eKind& K, FRDL28eSpot& S, float& OutSlope)
	{
		const double Hl = FMath::Max(0.5, 0.5 * S.Size * FMath::Max(1.f, K.Aspect));
		const double X = S.At.X, Y = S.At.Y;
		const float Hc = G.At(X, Y);
		const float Dx = (G.At(X + Hl, Y) - G.At(X - Hl, Y)) / (float)(2.0 * Hl), Dy = (G.At(X, Y + Hl) - G.At(X, Y - Hl)) / (float)(2.0 * Hl);
		const FVector N = FVector(-Dx, -Dy, 1.f).GetSafeNormal();
		OutSlope = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp((float)N.Z, -1.f, 1.f)));
		float Dev = 0.f;
		const double Hd = Hl * 0.7;
		const double Off[8][2] = { { Hl, 0 }, { -Hl, 0 }, { 0, Hl }, { 0, -Hl }, { Hd, Hd }, { Hd, -Hd }, { -Hd, Hd }, { -Hd, -Hd } };
		for (const auto& O : Off) Dev = FMath::Max(Dev, FMath::Abs(G.At(X + O[0], Y + O[1]) - (Hc + Dx * (float)O[0] + Dy * (float)O[1])) * (float)N.Z);
		if (Dev > 0.9f) return false;
		S.Z = W.ToZ(Hc); S.N = N;
		S.Depth = FMath::Clamp(FMath::Max(K.Depth, 2.f * Dev + 0.3f), FMath::Max(0.2f, K.Depth), 2.5f);
		return true;
	}

	/** a cell's places of every kind (Only >= 0: that kind only) */
	void RDL28eCell(const FRDWildWorld& W, const FRDL28eShared& Sh, FIntPoint Cell, int32 Only, TArray<FRDL28eSpot>& Out)
	{
		const double X0 = Cell.X * RDL28eCellM, Y0 = Cell.Y * RDL28eCellM;
		const FBox2D Box(FVector2D(X0, Y0), FVector2D(X0 + RDL28eCellM, Y0 + RDL28eCellM));
		auto InCell = [&](const FVector2D& P) { return P.X >= X0 && P.X < X0 + RDL28eCellM && P.Y >= Y0 && P.Y < Y0 + RDL28eCellM; };
		FRDL28eGround G(W);
		TArray<FRDL28eKeepOff> Keep; bool bKeep = false;
		TArray<int32> Roads[2]; bool bRoads[2] = { false, false };
		struct FCand { FVector2D P; FVector2D Dir; uint32 Id; };
		TArray<FCand> Cands;
		for (int32 Ki = 0; Ki < Sh.Kinds.Num(); ++Ki)
		{
			if (Only >= 0 && Ki != Only) continue;
			const FRDL28eKind& K = Sh.Kinds[Ki];
			const uint32 S0 = Sh.Seed ^ K.Salt;
			Cands.Reset();
			const bool bLine = K.At == ERDL28eAt::Road || K.At == ERDL28eAt::RoadEdge;
			if (bLine)
			{
				// ---- along the roads: a slot every 100 / PerLine m of each segment, jittered in it, kept by the cell its point falls in
				const int32 Ri0 = K.At == ERDL28eAt::Road ? 0 : 1;
				if (!bRoads[Ri0])
				{
					bRoads[Ri0] = true;
					// (the widest margin of every kind of this placement: the list is shared by them (PR #268's review))
					double Mg = 8.0;
					for (const FRDL28eKind& K2 : Sh.Kinds)
						if ((K2.At == ERDL28eAt::Road ? 0 : (K2.At == ERDL28eAt::RoadEdge ? 1 : -1)) == Ri0) Mg = FMath::Max(Mg, FMath::Abs((double)K2.Offset) + 2.0);
					W.RoadsIn(FBox2D(Box.Min - FVector2D(Mg, Mg), Box.Max + FVector2D(Mg, Mg)), K.At == ERDL28eAt::Road, Roads[Ri0]);
					Roads[Ri0].Sort(); for (int32 I = Roads[Ri0].Num() - 1; I > 0; --I) if (Roads[Ri0][I] == Roads[Ri0][I - 1]) Roads[Ri0].RemoveAt(I);
				}
				const double Sp = 100.0 / FMath::Max(0.01, (double)K.PerLine * Sh.Mul);
				const double Mg = FMath::Abs(K.Offset) + 2.0;
				for (const int32 Ri : Roads[Ri0])
				{
					if (!W.Roads.IsValidIndex(Ri)) continue;
					const FRDWildWorld::FRoad& R = W.Roads[Ri];
					if (K.At == ERDL28eAt::Road && !(R.bMinor || R.bTrack)) continue;
					if (K.At == ERDL28eAt::RoadEdge && (R.bMinor || R.bTrack)) continue;
					for (int32 Sg = 0; Sg + 1 < R.P.Num(); ++Sg)
					{
						const FVector2D A = R.P[Sg], B = R.P[Sg + 1];
						const FBox2D Sb(FVector2D(FMath::Min(A.X, B.X) - Mg, FMath::Min(A.Y, B.Y) - Mg), FVector2D(FMath::Max(A.X, B.X) + Mg, FMath::Max(A.Y, B.Y) + Mg));
						if (!Sb.Intersect(Box)) continue;
						const double L = FVector2D::Distance(A, B);
						if (L < 0.1) continue;
						const FVector2D D = (B - A) / L, Side(-D.Y, D.X);
						const int32 Nk = FMath::CeilToInt(L / Sp);
						for (int32 Kk = 0; Kk < Nk; ++Kk)
						{
							const uint32 Id = RDL28eH(Ri, (Sg << 10) ^ Kk, S0);
							const double T = (Kk + 0.1 + 0.8 * RDL28eU(Id)) * Sp;
							if (T > L) continue;
							const float U2 = RDL28eU(Id ^ 0x2C1B3C6Du);
							const double Off = K.At == ERDL28eAt::Road ? (U2 * 2.f - 1.f) * K.Offset : (U2 < 0.5f ? -1.f : 1.f) * K.Offset;
							const FVector2D P = A + D * T + Side * Off;
							if (!InCell(P)) continue;
							// (the major roads are merged where they ran together (MergeMajorRoads): a later road's points moved onto an earlier
							// road's line, both keeping a line there. A slot whose road point lies within 1 m of an earlier road of this
							// placement is that road's, as the signs take it (PR #268's review: the shoulders' decals twice as dense))
							if (K.At == ERDL28eAt::RoadEdge)
							{
								const FVector2D Base = A + D * T;
								bool bEarlier = false;
								for (const int32 Rj : Roads[Ri0])
								{
									if (Rj >= Ri || !W.Roads.IsValidIndex(Rj)) continue;
									const FRDWildWorld::FRoad& Rr = W.Roads[Rj];
									if (Rr.bMinor || Rr.bTrack) continue;
									for (int32 Sj = 0; Sj + 1 < Rr.P.Num() && !bEarlier; ++Sj)
									{
										const FVector2D Ea = Rr.P[Sj], Eb = Rr.P[Sj + 1], Ed = Eb - Ea;
										const double Ll = Ed.SizeSquared();
										const double Tq = Ll > 1e-6 ? FMath::Clamp(FVector2D::DotProduct(Base - Ea, Ed) / Ll, 0.0, 1.0) : 0.0;
										if (FVector2D::DistSquared(Base, Ea + Ed * Tq) < 1.0) bEarlier = true;
									}
									if (bEarlier) break;
								}
								if (bEarlier) continue;
							}
							const float Turn = FMath::DegreesToRadians((RDL28eU(Id ^ 0x77u) * 2.f - 1.f) * K.YawJitter);
							const FVector2D Dr(D.X * FMath::Cos(Turn) - D.Y * FMath::Sin(Turn), D.X * FMath::Sin(Turn) + D.Y * FMath::Cos(Turn));
							Cands.Add({ P, Dr, Id });
						}
					}
				}
			}
			else if (K.At == ERDL28eAt::Gate)
			{
				// ---- a farmstead's gate: where its own way leaves its yard (the way's first point), its decals spread round it and out along it
				const double Mg = FMath::Max(K.Param, 14.f) + FMath::Abs(K.Offset) + 12.0;
				TArray<FRDWildPlace> Farms;
				W.FarmsteadsIn(Box.Min.X - Mg, Box.Min.Y - Mg, Box.Max.X + Mg, Box.Max.Y + Mg, Farms);
				const int32 Nn = FMath::Max(1, FMath::RoundToInt(K.PerLine * Sh.Mul));
				for (const FRDWildPlace& F : Farms)
				{
					FVector2D Gp, Dr;
					const int32* Rp = Sh.FarmRoad.Find(F.Id);
					if (Rp && W.Roads.IsValidIndex(*Rp) && W.Roads[*Rp].P.Num() >= 2 && FVector2D::Distance(W.Roads[*Rp].P[0], F.At) < 60.0)
					{
						Gp = W.Roads[*Rp].P[0]; Dr = (W.Roads[*Rp].P[1] - Gp).GetSafeNormal();
					}
					else
					{
						Dr = FVector2D(FMath::Cos(FMath::DegreesToRadians(F.Yaw)), FMath::Sin(FMath::DegreesToRadians(F.Yaw)));
						Gp = F.At + Dr * (K.Param > 0.f ? K.Param : 14.0);
					}
					if (Dr.IsNearlyZero()) Dr = FVector2D(1.0, 0.0);
					const FVector2D Side(-Dr.Y, Dr.X);
					for (int32 J = 0; J < Nn; ++J)
					{
						const uint32 Id = RDL28eH(F.Id, J, S0);
						const FVector2D P = Gp + Dr * (RDL28eU(Id) * 7.0 - 1.5) + Side * ((RDL28eU(Id ^ 0x2C1B3C6Du) * 2.f - 1.f) * K.Offset);
						if (!InCell(P)) continue;
						const float Turn = FMath::DegreesToRadians((RDL28eU(Id ^ 0x77u) * 2.f - 1.f) * K.YawJitter);
						Cands.Add({ P, FVector2D(Dr.X * FMath::Cos(Turn) - Dr.Y * FMath::Sin(Turn), Dr.X * FMath::Sin(Turn) + Dr.Y * FMath::Cos(Turn)), Id });
					}
				}
			}
			else
			{
				// ---- an area kind: PerHa a hectare, its points hashed in the cell
				const double Nf = (double)K.PerHa * Sh.Mul * RDL28eCellM * RDL28eCellM / 10000.0;
				const int32 Nb = FMath::FloorToInt(Nf) + (RDL28eU(RDL28eH(Cell.X, Cell.Y, S0 ^ 0x13579BDFu)) < (float)(Nf - FMath::FloorToDouble(Nf)) ? 1 : 0);
				for (int32 I = 0; I < Nb; ++I)
				{
					const uint32 Id = RDL28eH(Cell.X * 131 + I, Cell.Y, S0 ^ (uint32)(I * 0x9E3779B1u));
					const FVector2D P(X0 + RDL28eU(Id) * RDL28eCellM, Y0 + RDL28eU(Id ^ 0x5BD1E995u) * RDL28eCellM);
					const float An = RDL28eU(Id ^ 0x77u) * 2.f * PI;
					Cands.Add({ P, FVector2D(FMath::Cos(An), FMath::Sin(An)), Id });
				}
			}
			// ---- each candidate tested on the world's model
			for (const FCand& Cd : Cands)
			{
				const double X = Cd.P.X, Y = Cd.P.Y;
				if (K.NoiseScale > 0.f)
				{
					const float Nz = FRDWildWorld::Perlin(X / K.NoiseScale, Y / K.NoiseScale, S0 ^ 0x51u);
					if (RDL28eU(Cd.Id ^ 0x3A5u) >= FMath::Clamp(0.5f + 1.5f * Nz, 0.f, 1.f)) continue;
				}
				FRDWSample S; W.Sample(X, Y, S, true);
				if (!K.bAllBiomes && !K.Biomes.Contains(S.Biome)) continue;
				if (S.Water > -1e8f || S.Lava > 0.05f || S.Snow > 0.6f || S.Terrace > 0.02f) continue;
				if (Sh.bLavaLook31 && RDWildLavaEdgeAt31(W, X, Y) < 3.f) continue;
				if (Sh.Pools34 != 0 && RDPool34Wet(W, X, Y)) continue;
				if (!bLine && K.At != ERDL28eAt::Gate && S.Road > 0.05f) continue;
				if (K.At != ERDL28eAt::FieldEdge && !bLine && S.Field > 0.3f) continue;
				if (K.At != ERDL28eAt::Gate && S.FarmKind == 4) continue;
				if (K.At == ERDL28eAt::Road && (S.Road < 0.3f || S.Cobble > 0.3f)) continue;
				bool bOk = true;
				switch (K.At)
				{
				case ERDL28eAt::Trees: bOk = S.Canopy >= K.Param || W.Grove(X, Y) >= K.Param; break;
				case ERDL28eAt::Water:
				{
					bool bNear = false, bTooNear = false;
					const float Far = FMath::Max(1.f, K.Param), Near = FMath::Max(0.f, K.Param2);
					for (int32 Ri = 0; Ri < 2 && !bNear; ++Ri)
					{
						const float R = Ri == 0 ? FMath::Max(Near + 0.5f, Far * 0.5f) : Far;
						for (int32 Ai = 0; Ai < 8 && !bNear; ++Ai)
						{
							FRDWSample Q; W.Sample(X + R * FMath::Cos(Ai * PI / 4.f), Y + R * FMath::Sin(Ai * PI / 4.f), Q, false);
							bNear = Q.Water > -1e8f;
						}
					}
					if (bNear && Near > 0.f)
						for (int32 Ai = 0; Ai < 8 && !bTooNear; ++Ai)
						{
							FRDWSample Q; W.Sample(X + Near * FMath::Cos(Ai * PI / 4.f), Y + Near * FMath::Sin(Ai * PI / 4.f), Q, false);
							bTooNear = Q.Water > -1e8f;
						}
					bOk = bNear && !bTooNear;
					break;
				}
				case ERDL28eAt::Hollow: bOk = RDWildCurve28(W, X, Y, K.Param2 > 0.f ? K.Param2 : 6.f) >= K.Param; break;
				case ERDL28eAt::FieldEdge:
				{
					bOk = S.Field >= 0.02f && S.Field <= (K.Param > 0.f ? K.Param : 0.35f) && (S.FarmKind == 1 || S.FarmKind == 2);
					if (bOk)
					{
						bool bOpen = false;
						const double Rr[4][2] = { { 4, 0 }, { -4, 0 }, { 0, 4 }, { 0, -4 } };
						for (const auto& O : Rr) { FRDWSample Q; W.Sample(X + O[0], Y + O[1], Q, false); if (Q.Field < 0.05f) { bOpen = true; break; } }
						bOk = bOpen;
					}
					break;
				}
				case ERDL28eAt::Trail: bOk = Sh.bTrails && RDWildTrailDist28(W, X, Y, K.Param + 1.f) <= FMath::Max(0.5f, K.Param); break;
				case ERDL28eAt::Marsh29: bOk = S.Marsh29 >= FMath::Max(0.05f, K.Param); break;          // (the list of 2026-12-17, PR 11: 0 where the world has no new pools)
				default: break;
				}
				if (!bOk) continue;
				if (!bKeep) { bKeep = true; RDL28eKeepOffs(W, Box, Keep); }
				bool bClear = true;
				for (const FRDL28eKeepOff& O : Keep)
				{
					if (O.bFarm && K.At == ERDL28eAt::Gate) continue;
					if (FVector2D::DistSquared(O.At, Cd.P) < (double)O.R * O.R) { bClear = false; break; }
				}
				if (!bClear) continue;
				FRDL28eSpot Sp;
				Sp.Kind = Ki; Sp.At = Cd.P; Sp.Dir = Cd.Dir.GetSafeNormal();
				Sp.Size = FMath::Lerp(K.SizeMin, FMath::Max(K.SizeMin, K.SizeMax), RDL28eU(Cd.Id ^ 0x5Au));
				Sp.Key = ((uint64)(uint32)(Cell.X * 73856093 ^ Cell.Y * 19349663) << 32) | (uint64)(Cd.Id ^ K.Salt);
				float Slope = 0.f;
				if (!RDL28eFit(W, G, K, Sp, Slope) || Slope > K.SlopeMax) continue;
				Out.Add(Sp);
			}
		}
	}
}

/** the decals' state: the kinds' version, the cells' cache, the workers' results, the pool's slots */
struct FRDWDecals28
{
	FCriticalSection Lock;
	TSharedPtr<const FRDL28eShared, ESPMode::ThreadSafe> Sh;
	struct FArrived { int32 Version = 0; FIntPoint Cell; TArray<FRDL28eSpot> Spots; double Ms = 0.0; };
	TArray<FArrived> Arrived;          // (behind the lock)
	int32 InFlight = 0;                // (behind the lock)
	TMap<FIntPoint, TArray<FRDL28eSpot>> Cache;
	TSet<FIntPoint> Asked;
	struct FSlot { uint64 Key = 0; bool bUsed = false; FRDL28eSpot Spot; };
	TArray<FSlot> Slots;               // (one a pool's decal)
	TMap<uint64, int32> ByKey;
	TMap<uint64, uint8> Refused;       // (1 a town's section, 2 a house's room, 3 its surface too far off)
	int32 Wanted = 0, RefTown = 0, RefClear = 0, RefSurface = 0, Waiting = 0, ReceiversOff = 0, CellsDone = 0, Only = -1;
	double CellMsMax = 0.0, NextAt = 0.0, NextSweep = 0.0;
	FVector2D LastAt = FVector2D(1e12, 1e12);
	float FovK = 0.f;
	int32 VersionSeq = 0;          // (each kinds' version a new number: a worker's cell of an older one is dropped)
};

namespace
{
	TSharedPtr<const FRDL28eShared, ESPMode::ThreadSafe> RDL28eBuild(const TArray<FRDWildDecal28>& Defs, const FRDWildWorld& W, float Mul, int32 Version, bool bTrails)
	{
		TSharedPtr<FRDL28eShared, ESPMode::ThreadSafe> S = MakeShared<FRDL28eShared, ESPMode::ThreadSafe>();
		S->Seed = W.Seed; S->Version = Version; S->Mul = FMath::Max(0.01f, Mul); S->bTrails = bTrails; S->bMarsh29 = W.bMarsh29; S->bLavaLook31 = RDLavaLook31Switch() != 0; S->Pools34 = RDPools34Shown();
		for (const FRDWildDecal28& D : Defs)
		{
			FRDL28eKind K;
			K.Name = D.Name; K.Salt = FCrc::StrCrc32(*D.Name.ToString().ToLower()); K.At = RDL28eAtOf(D.At);
			K.bAllBiomes = D.Biomes.Num() == 0; K.bMaterial = D.Material != nullptr;
			for (const FString& B : D.Biomes)
			{
				if (const int32* I = W.BiomeIndex.Find(B)) K.Biomes.Add(*I);
				else UE_LOG(LogRDList28e, Warning, TEXT("RDDECALS28 the kind %s names no biome '%s'"), *D.Name.ToString(), *B);
			}
			K.PerHa = D.PerHa; K.PerLine = D.PerLine; K.SizeMin = FMath::Max(0.1f, D.SizeMinM); K.SizeMax = FMath::Max(K.SizeMin, D.SizeMaxM);
			K.Aspect = FMath::Max(0.1f, D.Aspect); K.Depth = FMath::Clamp(D.DepthM, 0.2f, 2.5f); K.SlopeMax = D.SlopeMaxDeg; K.Offset = D.OffsetM;
			K.YawJitter = D.YawJitterDeg; K.Param = D.Param; K.Param2 = D.Param2; K.NoiseScale = D.NoiseScaleM;
			S->Kinds.Add(K);
		}
		for (int32 Ri = 0; Ri < W.Roads.Num(); ++Ri)
			if (W.Roads[Ri].DestKind == TEXT("farmstead") && W.Roads[Ri].P.Num() >= 2) S->FarmRoad.Add(W.Roads[Ri].DestId, Ri);
		return S;
	}

	int32 RDL28eOnly(const FRDL28eShared& Sh)
	{
		const FString O = CVarRDWildDecals28Only.GetValueOnGameThread().TrimStartAndEnd();
		if (O.IsEmpty() || O == TEXT("*") || O.Equals(TEXT("all"), ESearchCase::IgnoreCase)) return -1;          // (a console can set no empty string)
		for (int32 I = 0; I < Sh.Kinds.Num(); ++I) if (Sh.Kinds[I].Name.ToString().Equals(O, ESearchCase::IgnoreCase)) return I;
		return -2;          // (a name no kind has: none laid)
	}
}

void ARDDungeonGenerator::ReleaseWildDecals28()
{
	if (!WildDecals28State.IsValid()) return;
	FRDWDecals28& St = *WildDecals28State;
	for (int32 I = 0; I < St.Slots.Num(); ++I)
	{
		St.Slots[I].bUsed = false; St.Slots[I].Key = 0;
		if (WildDecalPool28.IsValidIndex(I) && WildDecalPool28[I]) WildDecalPool28[I]->SetVisibility(false);
	}
	St.ByKey.Reset();
}

int32 ARDDungeonGenerator::RefreshWildDecals28()
{
	ReleaseWildDecals28();
	if (WildDecals28State.IsValid())
	{
		FRDWDecals28& St = *WildDecals28State;
		St.Cache.Reset(); St.Asked.Reset(); St.Refused.Reset(); St.Sh.Reset(); St.NextAt = 0.0;
		FScopeLock L(&St.Lock); St.Arrived.Reset();
	}
	return WildDecals28.Num();
}

void ARDDungeonGenerator::TickWildDecals28(float Dt, const FVector2D& AtM)
{
	UWorld* World = GetWorld();
	if (!World || !Wild.IsValid() || !Wild->bReady) return;
	const bool bOn = CVarRDWildDecals28.GetValueOnGameThread() != 0 && WildDecals28.Num() > 0 && !bInTownWalls;
	if (!bOn)
	{
		if (WildDecals28State.IsValid() && WildDecals28State->ByKey.Num() > 0) ReleaseWildDecals28();
		return;
	}
	if (!WildDecals28State.IsValid()) WildDecals28State = MakeShared<FRDWDecals28, ESPMode::ThreadSafe>();
	FRDWDecals28& St = *WildDecals28State;
	// ---- the kinds' version: made again when the world's seed or the test's density changed (the cells worked out again)
	const float Mul = FMath::Max(0.01f, CVarRDWildDecals28Density.GetValueOnGameThread());
	const bool bTrails = RDWildTrails28Switch() != 0;
	if (!St.Sh.IsValid() || St.Sh->Seed != Wild->Seed || !FMath::IsNearlyEqual(St.Sh->Mul, Mul) || St.Sh->Kinds.Num() != WildDecals28.Num() || St.Sh->bTrails != bTrails || St.Sh->bMarsh29 != Wild->bMarsh29 || St.Sh->bLavaLook31 != (RDLavaLook31Switch() != 0) || St.Sh->Pools34 != RDPools34Shown())
	{
		const int32 V = ++St.VersionSeq;
		ReleaseWildDecals28();
		St.Cache.Reset(); St.Asked.Reset(); St.Refused.Reset();
		St.Sh = RDL28eBuild(WildDecals28, *Wild, Mul, V, bTrails);
		UE_LOG(LogRDList28e, Log, TEXT("RDDECALS28 kinds version %d: %d kinds, seed %u, density x%.2f"), V, St.Sh->Kinds.Num(), St.Sh->Seed, Mul);
	}
	const int32 Ver = St.Sh->Version;
	// ---- the workers' cells taken in
	{
		FScopeLock L(&St.Lock);
		for (FRDWDecals28::FArrived& A : St.Arrived)
		{
			if (A.Version != Ver) continue;
			St.CellMsMax = FMath::Max(St.CellMsMax, A.Ms); ++St.CellsDone;
			St.Cache.Add(A.Cell, MoveTemp(A.Spots));
		}
		St.Arrived.Reset();
	}
	const double Now = World->GetRealTimeSeconds();
	const bool bMoved = FVector2D::DistSquared(AtM, St.LastAt) > 4.0;
	const int32 OnlyNow = RDL28eOnly(*St.Sh);
	if (!bMoved && Now < St.NextAt && OnlyNow == St.Only) return;
	St.NextAt = Now + 0.25; St.LastAt = AtM;
	if (OnlyNow != St.Only) { St.Only = OnlyNow; ReleaseWildDecals28(); }
	const float Reach = FMath::Clamp(CVarRDWildDecals28Reach.GetValueOnGameThread(), 5.f, 200.f);
	const int32 Cap = FMath::Clamp(CVarRDWildDecals28Max.GetValueOnGameThread(), 0, 2000);
	// ---- the cells within the reach asked of the workers (the nearest first), those far dropped
	{
		const int32 I0 = FMath::FloorToInt((AtM.X - Reach) / RDL28eCellM), I1 = FMath::FloorToInt((AtM.X + Reach) / RDL28eCellM);
		const int32 J0 = FMath::FloorToInt((AtM.Y - Reach) / RDL28eCellM), J1 = FMath::FloorToInt((AtM.Y + Reach) / RDL28eCellM);
		TArray<TPair<double, FIntPoint>> Need;
		for (int32 I = I0; I <= I1; ++I)
			for (int32 J = J0; J <= J1; ++J)
			{
				const FIntPoint C(I, J);
				if (St.Cache.Contains(C) || St.Asked.Contains(C)) continue;
				const double Cx = FMath::Clamp(AtM.X, I * RDL28eCellM, (I + 1) * RDL28eCellM), Cy = FMath::Clamp(AtM.Y, J * RDL28eCellM, (J + 1) * RDL28eCellM);
				const double D2 = FMath::Square(Cx - AtM.X) + FMath::Square(Cy - AtM.Y);
				if (D2 > (double)Reach * Reach) continue;
				Need.Add(TPair<double, FIntPoint>(D2, C));
			}
		Need.Sort([](const TPair<double, FIntPoint>& A, const TPair<double, FIntPoint>& B) { return A.Key < B.Key; });
		int32 Ni = 0;
		while (Ni < Need.Num())
		{
			{
				FScopeLock L(&St.Lock);
				if (St.InFlight >= RDL28eMaxJobs) break;
				++St.InFlight;
			}
			TArray<FIntPoint> Cells;
			for (; Ni < Need.Num() && Cells.Num() < RDL28eJobCells; ++Ni) { Cells.Add(Need[Ni].Value); St.Asked.Add(Need[Ni].Value); }
			TWeakPtr<FRDWDecals28, ESPMode::ThreadSafe> Ws = WildDecals28State;
			TSharedPtr<FRDWildWorld, ESPMode::ThreadSafe> Wp = Wild;
			TSharedPtr<const FRDL28eShared, ESPMode::ThreadSafe> Shp = St.Sh;
			Async(EAsyncExecution::ThreadPool, [Ws, Wp, Shp, Cells]()
			{
				for (const FIntPoint& C : Cells)
				{
					if (!Ws.IsValid()) return;
					const double T0 = FPlatformTime::Seconds();
					FRDWDecals28::FArrived A; A.Version = Shp->Version; A.Cell = C;
					RDL28eCell(*Wp, *Shp, C, -1, A.Spots);
					A.Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
					if (TSharedPtr<FRDWDecals28, ESPMode::ThreadSafe> S = Ws.Pin()) { FScopeLock L(&S->Lock); S->Arrived.Add(MoveTemp(A)); }
				}
				if (TSharedPtr<FRDWDecals28, ESPMode::ThreadSafe> S = Ws.Pin()) { FScopeLock L(&S->Lock); --S->InFlight; }
			});
		}
		for (auto It = St.Cache.CreateIterator(); It; ++It)
		{
			const double Cx = (It->Key.X + 0.5) * RDL28eCellM, Cy = (It->Key.Y + 0.5) * RDL28eCellM;
			if (FMath::Square(Cx - AtM.X) + FMath::Square(Cy - AtM.Y) <= RDL28eKeepM * RDL28eKeepM) continue;
			for (const FRDL28eSpot& S : It->Value) St.Refused.Remove(S.Key);
			St.Asked.Remove(It->Key); It.RemoveCurrent();
		}
	}
	// ---- the nearest within the reach chosen (those laid held 6 m longer, so none flickers at the edge), the cap's nearest kept
	TArray<TPair<double, const FRDL28eSpot*>> Want;
	const ARDSection* TownW = GetSection(FIntPoint::ZeroValue);
	const FVector TownC = GridOrigin;
	const double TownHalfW = SectionTiles * TileSize * 0.5 + 1000.0;
	St.RefTown = 0;
	{
		const double R1 = Reach + 6.0;
		const int32 I0 = FMath::FloorToInt((AtM.X - R1) / RDL28eCellM), I1 = FMath::FloorToInt((AtM.X + R1) / RDL28eCellM);
		const int32 J0 = FMath::FloorToInt((AtM.Y - R1) / RDL28eCellM), J1 = FMath::FloorToInt((AtM.Y + R1) / RDL28eCellM);
		for (int32 I = I0; I <= I1; ++I)
			for (int32 J = J0; J <= J1; ++J)
			{
				const TArray<FRDL28eSpot>* Cs = St.Cache.Find(FIntPoint(I, J));
				if (!Cs) continue;
				for (const FRDL28eSpot& S : *Cs)
				{
					if (St.Only != -1 && S.Kind != St.Only) continue;
					if (!WildDecals28.IsValidIndex(S.Kind) || !WildDecals28[S.Kind].Material || St.Refused.Contains(S.Key)) continue;
					// (a loaded town's square takes none, those laid before it loaded too: the town can come after the decals (a teleport
					// beside it, a respawn), and a refusal kept would outlast the town (PR #268's review))
					if (TownW && FMath::Abs(S.At.X * 100.0 - TownC.X) < TownHalfW && FMath::Abs(S.At.Y * 100.0 - TownC.Y) < TownHalfW) { ++St.RefTown; continue; }
					const bool bLaid = St.ByKey.Contains(S.Key);
					const double D = FVector2D::Distance(S.At, AtM) - (bLaid ? 6.0 : 0.0);
					if (D > Reach) continue;
					Want.Add(TPair<double, const FRDL28eSpot*>(D, &S));
				}
			}
	}
	St.Wanted = Want.Num();
	Want.Sort([](const TPair<double, const FRDL28eSpot*>& A, const TPair<double, const FRDL28eSpot*>& B) { return A.Key < B.Key; });
	if (Want.Num() > Cap) Want.SetNum(Cap);
	TSet<uint64> Keep; Keep.Reserve(Want.Num());
	for (const auto& Wd : Want) Keep.Add(Wd.Value->Key);
	for (int32 I = 0; I < St.Slots.Num(); ++I)
	{
		FRDWDecals28::FSlot& Sl = St.Slots[I];
		if (!Sl.bUsed || Keep.Contains(Sl.Key)) continue;
		St.ByKey.Remove(Sl.Key); Sl.bUsed = false; Sl.Key = 0;
		if (WildDecalPool28.IsValidIndex(I) && WildDecalPool28[I]) WildDecalPool28[I]->SetVisibility(false);
	}
	// ---- the view's fade factor (UDecalComponent's fade: gone where its radius over its distance is FadeScreenSize x 2 tan(fov / 2) /
	// width x 600, DecalRenderingShared.cpp): each decal's FadeScreenSize set so that it is gone at rd.WildDecals28FadeM in this view
	{
		float Fov = 90.f; FVector2D Vs(1920.0, 1080.0);
		if (const APlayerCameraManager* Cm = UGameplayStatics::GetPlayerCameraManager(this, 0)) Fov = Cm->GetFOVAngle();
		if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(Vs);
		float Sp = 1.f;
		if (IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"))) { const float P = Cv->GetFloat(); if (P > 1.f && P < 100.f) Sp = P / 100.f; }
		const float K = 2.f * FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(Fov, 10.f, 170.f) * 0.5f)) / FMath::Max(64.f, (float)Vs.X * Sp) * 600.f;
		if (!FMath::IsNearlyEqual(K, St.FovK, St.FovK * 0.02f))
		{
			St.FovK = K;
			for (int32 I = 0; I < St.Slots.Num(); ++I)
				if (St.Slots[I].bUsed && WildDecalPool28.IsValidIndex(I) && WildDecalPool28[I])
				{
					UDecalComponent* Dc = WildDecalPool28[I];
					Dc->SetFadeScreenSize(Dc->DecalSize.GetMax() / FMath::Max(100.f, CVarRDWildDecals28FadeM.GetValueOnGameThread() * 100.f * K));
				}
		}
	}
	const float FadeCm = FMath::Max(100.f, CVarRDWildDecals28FadeM.GetValueOnGameThread() * 100.f);
	// ---- the new ones laid, each from a free slot (the pool grows to the cap)
	const ARDSection* Town = GetSection(FIntPoint::ZeroValue);
	const double TownHalf = SectionTiles * TileSize * 0.5 + 1000.0;
	St.Waiting = 0;
	TSet<const ARDWildChunk*> FarmPending;
	for (const auto& Fq : WildFarmQueue) if (const ARDWildChunk* Fc = Fq.Key.Get()) FarmPending.Add(Fc);
	int32 Free = 0;
	for (const auto& Wd : Want)
	{
		const FRDL28eSpot& S = *Wd.Value;
		if (St.ByKey.Contains(S.Key)) continue;
		const FVector P(S.At.X * 100.0, S.At.Y * 100.0, S.Z);
		if (Town && FMath::Abs(P.X - GridOrigin.X) < TownHalf && FMath::Abs(P.Y - GridOrigin.Y) < TownHalf) { ++St.RefTown; continue; }
		const FIntPoint Ck(FMath::FloorToInt(S.At.X / WildChunkM), FMath::FloorToInt(S.At.Y / WildChunkM));
		ARDWildChunk* C = WildChunks.FindRef(Ck);
		if (!C || C->bMaking || C->DrawEvery16 != 1) { ++St.Waiting; continue; }
		// (a farmstead is laid from its queue one a frame after its chunk is made: its floors' clears come then, and a decal laid
		// before them would be refused on the next visit (PR #268's review))
		if (FarmPending.Contains(C)) { ++St.Waiting; continue; }
		// (a house's room or a farm building's floor: its clears, in the chunk's frame)
		const FVector Lc = C->GetActorTransform().InverseTransformPosition(P);
		// (a farmstead's gate stands by its yard's buildings: padded by its own size every gate decal was refused (d28b: 4 of 4). Only the
		// ground takes decals (the sweep), so a gate's edge over a floor draws nothing there: refused only with its middle on a floor)
		const float Pad = RDL28eAtOf(WildDecals28[S.Kind].At) == ERDL28eAt::Gate ? 0.f : S.Size * 50.f * FMath::Max(1.f, WildDecals28[S.Kind].Aspect);
		if (C->Clears.ContainsByPredicate([&](const ARDWildChunk::FClear& Cl) { return Cl.Contains(Lc, Pad); })) { St.Refused.Add(S.Key, 2); ++St.RefClear; continue; }
		FVector On = P;
		if (CVarRDWildDecals28Surface.GetValueOnGameThread() != 0 && C->GroundCollision && C->bCollisionOn)
		{
			const float Hd = S.Depth * 50.f;
			FHitResult Hit;
			FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDL28eDecal), true);
			if (!C->GroundCollision->LineTraceComponent(Hit, P + S.N * (Hd + 60.f), P - S.N * (Hd + 60.f), Qp)) { ++St.Waiting; continue; }
			const float Off = FVector::DotProduct(Hit.ImpactPoint - P, S.N);
			if (FMath::Abs(Off) > Hd + 20.f) { St.Refused.Add(S.Key, 3); ++St.RefSurface; continue; }
			On = P + S.N * Off;
		}
		const FRDWildDecal28& Def = WildDecals28[S.Kind];
		const FVector Half(S.Depth * 50.f, S.Size * 50.f * FMath::Max(0.1f, Def.Aspect), S.Size * 50.f);
		if (!RDLaySane23(On, Half)) { St.Refused.Add(S.Key, 3); ++St.RefSurface; continue; }
		// (a free slot, or a new decal while the pool is under the cap)
		while (Free < St.Slots.Num() && St.Slots[Free].bUsed) ++Free;
		if (Free >= St.Slots.Num())
		{
			if (St.Slots.Num() >= Cap) break;
			UDecalComponent* Dn = NewObject<UDecalComponent>(this, NAME_None, RF_Transient);
			if (USceneComponent* Root = GetRootComponent()) Dn->SetupAttachment(Root);
			Dn->SetUsingAbsoluteLocation(true); Dn->SetUsingAbsoluteRotation(true); Dn->SetUsingAbsoluteScale(true);
			Dn->SortOrder = 28;
			Dn->ComponentTags.Add(FName(TEXT("RDWildDecal28")));
			Dn->SetVisibility(false);
			Dn->RegisterComponent();
			WildDecalPool28.Add(Dn);
			St.Slots.AddDefaulted();
		}
		UDecalComponent* Dc = WildDecalPool28[Free];
		FRDWDecals28::FSlot& Sl = St.Slots[Free];
		if (!Dc) continue;
		Dc->SetDecalMaterial(Def.Material);
		Dc->DecalSize = Half;
		const FVector Yd = FVector(S.Dir.X, S.Dir.Y, 0.0);
		Dc->SetWorldLocationAndRotation(On, FRotationMatrix::MakeFromXY(-S.N, Yd.IsNearlyZero() ? FVector::ForwardVector : Yd).ToQuat());
		Dc->SetFadeScreenSize(Half.GetMax() / (FadeCm * FMath::Max(1e-4f, St.FovK)));
		Dc->SetVisibility(true);
		Dc->MarkRenderStateDirty();
		Sl.bUsed = true; Sl.Key = S.Key; Sl.Spot = S; Sl.Spot.Z = On.Z;
		Sl.Spot.At = FVector2D(On.X / 100.0, On.Y / 100.0);
		St.ByKey.Add(S.Key, Free);
	}
	// ---- only the ground takes them: the near chunks' other primitives and the characters near her made not to (once a second)
	if (CVarRDWildDecals28Receivers.GetValueOnGameThread() != 0 && Now >= St.NextSweep)
	{
		St.NextSweep = Now + 1.0;
		auto Sweep = [&St](AActor* A)
		{
			if (!A) return;
			TInlineComponentArray<UPrimitiveComponent*> Ps(A);
			for (UPrimitiveComponent* Pc : Ps)
				if (Pc && Pc->bReceivesDecals && !Pc->IsA<UProceduralMeshComponent>()) { Pc->SetReceivesDecals(false); ++St.ReceiversOff; }
		};
		const double Cm = WildChunkM, R = Reach + 10.0;
		for (auto& Kv : WildChunks)
		{
			ARDWildChunk* C = Kv.Value;
			if (!C) continue;
			const double X0 = Kv.Key.X * Cm, Y0 = Kv.Key.Y * Cm;
			const double Ex = FMath::Max3(X0 - AtM.X, 0.0, AtM.X - (X0 + Cm)), Ey = FMath::Max3(Y0 - AtM.Y, 0.0, AtM.Y - (Y0 + Cm));
			// (a farm's or a ruin's parts can stand past their chunk's square: chunks within 70 m more (PR #268's review))
			if (Ex * Ex + Ey * Ey > FMath::Square(R + 70.0)) continue;
			Sweep(C);
			for (AActor* Pa : C->Props) Sweep(Pa);
		}
		// (the road signs' own actors, and the generator's own primitives near her (the waystones and crossroads posts, the landmarks
		// and lookouts): the review found them taking the shoulders' decals. Not the procedural meshes (the ground, the trails' ribbons,
		// the far land), nor what stands in a loaded town's square (list 26's decals are the town's))
		for (const auto& Sa : WildSignActors14)
		{
			AActor* A = Sa.Value.Get();
			if (!A) continue;
			const FVector L = A->GetActorLocation();
			if (FMath::Square(L.X / 100.0 - AtM.X) + FMath::Square(L.Y / 100.0 - AtM.Y) <= R * R) Sweep(A);
		}
		{
			const ARDSection* Tw = GetSection(FIntPoint::ZeroValue);
			const double Th = SectionTiles * TileSize * 0.5 + 1000.0;
			TInlineComponentArray<UPrimitiveComponent*> Ps(this);
			for (UPrimitiveComponent* Pc : Ps)
			{
				if (!Pc || !Pc->bReceivesDecals || !Pc->IsRegistered() || Pc->IsA<UProceduralMeshComponent>()) continue;
				const FBox Bx = Pc->Bounds.GetBox();
				// (the sky domes and anything over 2 km across are no thing on the ground: their render state made again on a 400 km box
				// is the suspect of two runs that ended on Lumen's mesh cards' OBB assertion (d28g, d28i))
				if (!Bx.IsValid || Bx.GetSize().GetMax() > 200000.0) continue;
				const double Dx = FMath::Max3(Bx.Min.X / 100.0 - AtM.X, 0.0, AtM.X - Bx.Max.X / 100.0), Dy = FMath::Max3(Bx.Min.Y / 100.0 - AtM.Y, 0.0, AtM.Y - Bx.Max.Y / 100.0);
				if (Dx * Dx + Dy * Dy > R * R) continue;
				const FVector Bc = Bx.GetCenter();
				if (Tw && FMath::Abs(Bc.X - GridOrigin.X) < Th && FMath::Abs(Bc.Y - GridOrigin.Y) < Th) continue;
				Pc->SetReceivesDecals(false); ++St.ReceiversOff;
			}
		}
		TArray<UObject*> Sk;
		GetObjectsOfClass(USkinnedMeshComponent::StaticClass(), Sk, true, RF_ClassDefaultObject, EInternalObjectFlags::Garbage);
		TSet<AActor*> Done;
		for (UObject* O : Sk)
		{
			const USkinnedMeshComponent* M = Cast<USkinnedMeshComponent>(O);
			AActor* A = M ? M->GetOwner() : nullptr;
			if (!A || A->GetWorld() != World || Done.Contains(A)) continue;
			const FVector L = A->GetActorLocation();
			if (FMath::Square(L.X / 100.0 - AtM.X) + FMath::Square(L.Y / 100.0 - AtM.Y) > FMath::Square(Reach + 20.0)) continue;
			Done.Add(A); Sweep(A);
			TArray<AActor*> Att; A->GetAttachedActors(Att, false, true);
			for (AActor* B : Att) Sweep(B);
		}
	}
}

FString ARDDungeonGenerator::GetWildDecals28Info() const
{
	const FRDWDecals28* St = WildDecals28State.Get();
	int32 Laid = 0, Cached = 0, InFlight = 0, Ver = 0, Only = -1;
	if (St)
	{
		for (const FRDWDecals28::FSlot& S : St->Slots) Laid += S.bUsed ? 1 : 0;
		Cached = St->Cache.Num(); Ver = St->Sh.IsValid() ? St->Sh->Version : 0; Only = St->Only;
		FScopeLock L(&const_cast<FRDWDecals28*>(St)->Lock); InFlight = St->InFlight;
	}
	return FString::Printf(TEXT("%d|%d|%d|%d|%.0f|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%.2f|%d|%d"), CVarRDWildDecals28.GetValueOnGameThread(), WildDecals28.Num(), Laid,
		CVarRDWildDecals28Max.GetValueOnGameThread(), CVarRDWildDecals28Reach.GetValueOnGameThread(), WildDecalPool28.Num(), Cached, InFlight, Only,
		St ? St->Wanted : 0, St ? St->RefTown : 0, St ? St->RefClear : 0, St ? St->RefSurface : 0, St ? St->Waiting : 0, St ? St->ReceiversOff : 0,
		St ? St->CellMsMax : 0.0, St ? St->CellsDone : 0, Ver);
}

TArray<FString> ARDDungeonGenerator::GetWildDecals28Kinds() const
{
	TArray<FString> Out;
	for (const FRDWildDecal28& D : WildDecals28)
	{
		const UMaterial* Base = D.Material ? D.Material->GetMaterial() : nullptr;
		Out.Add(FString::Printf(TEXT("%s|%s|%s|%d|%s"), *D.Name.ToString(), *D.At, D.Material ? *D.Material->GetPathName() : TEXT("-"),
			Base && Base->MaterialDomain == MD_DeferredDecal ? 1 : 0, *FString::Join(D.Biomes, TEXT(","))));
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetWildDecals28Lines(float MaxM) const
{
	TArray<FString> Out;
	const FRDWDecals28* St = WildDecals28State.Get();
	const APawn* Pw = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!St || !Pw) return Out;
	const FVector Her = Pw->GetActorLocation();
	for (int32 I = 0; I < St->Slots.Num(); ++I)
	{
		const FRDWDecals28::FSlot& S = St->Slots[I];
		const UDecalComponent* Dc = WildDecalPool28.IsValidIndex(I) ? WildDecalPool28[I].Get() : nullptr;
		if (!S.bUsed || !Dc) continue;
		const FVector P = Dc->GetComponentLocation();
		if (FVector::Dist2D(P, Her) > MaxM * 100.f) continue;
		const FVector N = -Dc->GetForwardVector(), Y = Dc->GetRightVector();
		Out.Add(FString::Printf(TEXT("%s|%.1f|%.1f|%.1f|%.4f|%.4f|%.4f|%.1f|%.1f|%.1f|%.2f|%llu|%d|%.6f|%s"),
			WildDecals28.IsValidIndex(S.Spot.Kind) ? *WildDecals28[S.Spot.Kind].Name.ToString() : TEXT("?"), P.X, P.Y, P.Z, N.X, N.Y, N.Z,
			Dc->DecalSize.Z * 2.f, Dc->DecalSize.Y * 2.f, Dc->DecalSize.X * 2.f, FMath::RadiansToDegrees(FMath::Atan2(Y.Y, Y.X)), S.Key,
			Dc->IsVisible() ? 1 : 0, Dc->FadeScreenSize, Dc->GetDecalMaterial() ? *Dc->GetDecalMaterial()->GetPathName() : TEXT("-")));
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::FindWildDecals28(const FString& Kind, float Xm, float Ym, float RadiusM, int32 MaxN)
{
	TArray<FString> Out;
	if (!Wild.IsValid() || !Wild->bReady) return Out;
	TSharedPtr<const FRDL28eShared, ESPMode::ThreadSafe> Sh = WildDecals28State.IsValid() && WildDecals28State->Sh.IsValid() ? WildDecals28State->Sh
		: RDL28eBuild(WildDecals28, *Wild, FMath::Max(0.01f, CVarRDWildDecals28Density.GetValueOnGameThread()), 0, RDWildTrails28Switch() != 0);
	int32 Ki = -1;
	for (int32 I = 0; I < Sh->Kinds.Num(); ++I) if (Sh->Kinds[I].Name.ToString().Equals(Kind, ESearchCase::IgnoreCase)) Ki = I;
	if (Ki < 0) return Out;
	const double R = FMath::Clamp((double)RadiusM, 1.0, 400.0);
	const int32 I0 = FMath::FloorToInt((Xm - R) / RDL28eCellM), I1 = FMath::FloorToInt((Xm + R) / RDL28eCellM);
	const int32 J0 = FMath::FloorToInt((Ym - R) / RDL28eCellM), J1 = FMath::FloorToInt((Ym + R) / RDL28eCellM);
	TArray<FIntPoint> Cells;
	for (int32 I = I0; I <= I1; ++I) for (int32 J = J0; J <= J1; ++J) Cells.Add(FIntPoint(I, J));
	TArray<TArray<FRDL28eSpot>> Per; Per.SetNum(Cells.Num());
	const FRDWildWorld& W = *Wild;
	ParallelFor(Cells.Num(), [&](int32 K) { RDL28eCell(W, *Sh, Cells[K], Ki, Per[K]); });
	TArray<TPair<double, FRDL28eSpot>> All;
	for (const TArray<FRDL28eSpot>& P : Per)
		for (const FRDL28eSpot& S : P)
		{
			const double D = FVector2D::Distance(S.At, FVector2D(Xm, Ym));
			if (D <= R) All.Add(TPair<double, FRDL28eSpot>(D, S));
		}
	All.Sort([](const TPair<double, FRDL28eSpot>& A, const TPair<double, FRDL28eSpot>& B) { return A.Key < B.Key; });
	for (int32 I = 0; I < All.Num() && I < FMath::Max(1, MaxN); ++I)
		Out.Add(FString::Printf(TEXT("%.2f|%.2f|%.1f|%.2f|%.1f|%llu"), All[I].Value.At.X, All[I].Value.At.Y, All[I].Value.Z, All[I].Value.Size, All[I].Key, All[I].Value.Key));
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetWildDecals28Takers() const
{
	TArray<FString> Out;
	const FRDWDecals28* St = WildDecals28State.Get();
	UWorld* World = GetWorld();
	if (!St || !World) return Out;
	TArray<FBox> Boxes;
	for (int32 I = 0; I < St->Slots.Num(); ++I)
		if (St->Slots[I].bUsed && WildDecalPool28.IsValidIndex(I) && WildDecalPool28[I] && WildDecalPool28[I]->IsVisible())
			Boxes.Add(WildDecalPool28[I]->Bounds.GetBox());
	if (Boxes.Num() == 0) return Out;
	FBox All(ForceInit); for (const FBox& B : Boxes) All += B;
	for (TObjectIterator<UPrimitiveComponent> It; It; ++It)
	{
		const UPrimitiveComponent* Pc = *It;
		if (!Pc || Pc->GetWorld() != World || !Pc->IsRegistered() || !Pc->bReceivesDecals || !Pc->IsVisible() || Pc->IsA<UProceduralMeshComponent>()) continue;
		if (Pc->HasAnyFlags(RF_ClassDefaultObject)) continue;
		const FBox Bx = Pc->Bounds.GetBox();
		if (!Bx.IsValid || !Bx.Intersect(All)) continue;
		// (a sky's or a volume's bounds round the world meet every box: a primitive over 2 km across is no thing on the ground)
		if (Bx.GetSize().GetMax() > 200000.0) continue;
		bool bMeet = false;
		for (const FBox& B : Boxes) if (Bx.Intersect(B)) { bMeet = true; break; }
		if (!bMeet) continue;
		const AActor* A = Pc->GetOwner();
		Out.Add(FString::Printf(TEXT("%s|%s|%s"), A ? *A->GetName() : TEXT("-"), *Pc->GetName(), *Pc->GetClass()->GetName()));
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetWildDecals28MatErrors() const
{
	TArray<FString> Out;
	for (const FRDWildDecal28& D : WildDecals28)
	{
		const UMaterialInterface* M = D.Material;
		if (!M) { Out.Add(FString::Printf(TEXT("%s|-|-1|no material"), *D.Name.ToString())); continue; }
		// (by the shader platform: the feature level overload is final on UMaterialInterface and gives NULL (d28h))
		const FMaterialResource* Rs = M->GetMaterialResource(GMaxRHIShaderPlatform);
		int32 Ne = -1; FString First;
#if WITH_EDITOR
		if (Rs) { const TArray<FString>& E = Rs->GetCompileErrors(); Ne = E.Num(); if (Ne > 0) First = E[0].Left(160); }
#endif
		bool bDone = Rs != nullptr;          // (a cooked game's materials are compiled; IsCompilationFinished is the editor's)
#if WITH_EDITOR
		bDone = Rs && Rs->IsCompilationFinished();
#endif
		Out.Add(FString::Printf(TEXT("%s|%s|%d|%d|%s"), *D.Name.ToString(), *M->GetName(), Ne, bDone ? 1 : 0, *First));
	}
	return Out;
}

FString ARDDungeonGenerator::GetWildDecals28Receivers(float MaxM) const
{
	const APawn* Pw = UGameplayStatics::GetPlayerPawn(this, 0);
	UWorld* World = GetWorld();
	if (!Pw || !World) return TEXT("0|0|0|0|");
	const FVector2D At(Pw->GetActorLocation().X / 100.0, Pw->GetActorLocation().Y / 100.0);
	int32 Np = 0, Nr = 0, Cp = 0, Cr = 0;
	TArray<FString> Names;
	auto Count = [&](const AActor* A, int32& N, int32& R, bool bChunk)
	{
		if (!A) return;
		TInlineComponentArray<UPrimitiveComponent*> Ps(A);
		for (const UPrimitiveComponent* Pc : Ps)
		{
			if (!Pc || !Pc->IsRegistered() || Pc->IsA<UDecalComponent>()) continue;
			if (bChunk && Pc->IsA<UProceduralMeshComponent>()) continue;
			++N;
			if (Pc->bReceivesDecals && Pc->IsVisible()) { ++R; if (Names.Num() < 8) Names.Add(FString::Printf(TEXT("%s.%s"), *A->GetName(), *Pc->GetName())); }
		}
	};
	const double Cm = WildChunkM;
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!C) continue;
		const double X0 = Kv.Key.X * Cm, Y0 = Kv.Key.Y * Cm;
		const double Ex = FMath::Max3(X0 - At.X, 0.0, At.X - (X0 + Cm)), Ey = FMath::Max3(Y0 - At.Y, 0.0, At.Y - (Y0 + Cm));
		if (Ex * Ex + Ey * Ey > (double)MaxM * MaxM) continue;
		Count(C, Np, Nr, true);
	}
	TArray<UObject*> Sk;
	GetObjectsOfClass(USkinnedMeshComponent::StaticClass(), Sk, true, RF_ClassDefaultObject, EInternalObjectFlags::Garbage);
	TSet<const AActor*> Done;
	for (UObject* O : Sk)
	{
		const USkinnedMeshComponent* M = Cast<USkinnedMeshComponent>(O);
		const AActor* A = M ? M->GetOwner() : nullptr;
		if (!A || A->GetWorld() != World || Done.Contains(A)) continue;
		const FVector L = A->GetActorLocation();
		if (FMath::Square(L.X / 100.0 - At.X) + FMath::Square(L.Y / 100.0 - At.Y) > FMath::Square((double)MaxM)) continue;
		Done.Add(A); Count(A, Cp, Cr, false);
	}
	return FString::Printf(TEXT("%d|%d|%d|%d|%s"), Np, Nr, Cp, Cr, *FString::Join(Names, TEXT(",")));
}
