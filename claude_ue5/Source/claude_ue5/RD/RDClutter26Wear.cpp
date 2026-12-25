// The user's list of 2026-12-09, PR 9: wear and ambience in the medieval cities (RDClutter26Wear.h; docs/improvements26_plan.md).
//
// "Wear and use: Dirt, mud, puddles, broken planks, moss, ivy, footprints, stains. Ambience: Chimney smoke, dust, flies" (every city but Heaven,
// its streets and round its buildings).
//
// The layer reads the town (its doors, square, wells, stable, windows, the ground's heights, the walked lanes, PR 8's fronts with their measured
// faces, wealth and hearths) and lays, by hashes of the town's seed (list 24's rule):
//   - the ground: mud (the ground's B channel, M_IV_Ground26) and mud or puddle decals before every lived-in door (more on earth, in the poorer
//     quarters and in the wet), where a road comes into the square, round the wells, the fountain and the stable, in the ground's hollows (a tile
//     lower than its neighbours, or among the lowest of a sloping town); footprints, ruts and trodden dirt along the busiest ways (the lanes
//     nearest the line from the gate to the square, by length); middens (a dark midden decal, mud, flies) behind the poorer homes, the tavern and
//     the stable;
//   - the walls: damp along the foot of old, poor and shaded walls, stains under the windows and under the barrels the other layers laid, moss on
//     the north faces (the noon sun stands at -X: a face whose way out is +X is in shade all day) and on old walls, moss on the ground at their
//     foot, ivy (Castle of Eternal Mist's wall ivy) on the shaded and the old walls, never a burned one;
//   - broken planks by the burned, boarded and poorest houses;
//   - the air: a chimney stack (the Medieval Docks' segment and pots, as PR 6's warehouses) and its smoke over every lived-in building with a
//     hearth (a hearth's fire point inside it; a town with none: its lived-in homes), the smoke fuller by day and thinner at night (two effects,
//     one for each), none where a smoke already rises (PR 6's warehouses, the forge city's stacks); dust in the sunlit alleys, before the dusty
//     trades' doors and round the carts by day; flies over the middens.
// Decals through PR 5's AddDecal (drawn within 40 m; this layer's own share rd.WearDecals26 under the town's rd.ClutterDecals26), effects through
// AddFx (the nearest within 40 m, capped by rd.ClutterFx26), the ivy, planks and chimneys as instances (LayKind's rules and the Crowd line's
// share for the ivy and planks: they collide with nothing, and none is on a lane's core or a door's way), the ground painted in one pass over its
// vertices (PR 5's AddGroundPaint walks every vertex a call). The weather is read when the clutter is laid: rain then lays more puddles and wetter
// mud.
#include "RD/RDClutter26Wear.h"
bool RDSupports30On();          // (RDList30d.cpp: rd.Supports30)
#include "RD/RDClutter26.h"
#include "RD/RDClutter26Streets.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "RD/RDTypes.h"
#include "Components/DecalComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "ProceduralMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "CollisionQueryParams.h"
#include "WorldCollision.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDWear26, Log, All);

static TAutoConsoleVariable<int32> CVarRDWear26(TEXT("rd.Wear26"), 1,
	TEXT("The list of 2026-12-09, PR 9: wear and ambience in the medieval cities (the clutter's layer \"wear\": mud, puddles, footprints, ruts, stains, damp, "
	     "moss, ivy, broken planks, middens, chimney smoke, dust and flies); 0 none. Laid again by RebuildClutter26."),
	ECVF_Default);
static TAutoConsoleVariable<int32> CVarRDWearDecals26(TEXT("rd.WearDecals26"), 260,
	TEXT("The most decals the wear layer lays a town (its share of rd.ClutterDecals26; each drawn within 40 m only)."), ECVF_Default);

bool RDWear26On() { return CVarRDWear26.GetValueOnGameThread() != 0; }

namespace
{
	const FIntPoint RDCl26wDir4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };          // (FTownBld::DoorSide's order)

	// (PR 5's draws: the same functions, so the piece LayKind will draw is foreseen)
	inline float RDCl26wU(uint32 H) { return (float)((H * 2654435761u) >> 8) / 16777216.f; }
	inline uint32 RDCl26wH(uint32 A, uint32 B) { return HashCombine(A, B * 0x9E3779B9u + 0x26u); }
	inline float RDCl26wYaw(const FVector& V) { return FMath::RadiansToDegrees(FMath::Atan2(V.Y, V.X)); }
	inline uint32 RDCl26wPt(const FVector& P, uint32 Salt) { return HashCombine(Salt, GetTypeHash(FIntPoint(FMath::RoundToInt(P.X / 10.f), FMath::RoundToInt(P.Y / 10.f)))); }
	float RDCl26wSegDist(const FVector2D& P, const FVector2D& A, const FVector2D& B)
	{
		const FVector2D Ab = B - A; const double L2 = Ab.SizeSquared();
		const double T = L2 > 1e-4 ? FMath::Clamp(FVector2D::DotProduct(P - A, Ab) / L2, 0.0, 1.0) : 0.0;
		return (float)FVector2D::Distance(P, A + Ab * T);
	}
	/** the landmarks and the modern kinds: nothing of the layer's at their walls */
	bool RDCl26wSkipKind(uint8 Kind)
	{
		return Kind == TK_Castle || Kind == TK_Spire || Kind == TK_Research || Kind == TK_SkyTower || Kind == TK_Office || Kind == TK_Shop;
	}

	struct FRDCl26wDecal { FName Cat; int32 Index = -1; };
	struct FRDCl26wPaint { FName Cat; FVector At = FVector::ZeroVector; float R = 0.f, S = 0.f; };
	struct FRDCl26wFx { FName Cat; int32 Index = -1; int32 Bld = -1; };
	struct FRDCl26wSmoke { int32 Bld = -1; uint8 Kind = 0, State = 0, Hearth = 0; FVector At = FVector::ZeroVector; bool bTraced = false; };
	struct FRDCl26wHearth { int32 Bld = -1; uint8 Kind = 0; bool bSmoked = false; FString Why; };
	struct FRDCl26wDoor { int32 Bld = -1; FVector At = FVector::ZeroVector; float S = 0.f; };
	struct FRDCl26wInst { int32 Laid = -1; int32 Bld = -1; FName Kind; };

	/** the layer's state for one clutter (the tests') */
	struct FRDCl26wState
	{
		FString Town;
		bool bOn = false, bFromStreets = false;
		float Wet = 0.f;
		double Ms = 0.0;
		int32 Fronts = 0, CapRefused = 0, VertsPainted = 0, SkippedSmoked = 0;
		TArray<FRDCl26wDecal> Decals;
		TArray<FRDCl26wPaint> Paints;
		TArray<FRDCl26wFx> Fxs;
		TArray<FRDCl26wSmoke> Smokes;
		TArray<FRDCl26wHearth> Hearths;
		TArray<FRDCl26wDoor> Doors;
		TArray<FRDCl26wInst> Insts;
		TMap<FName, int32> Count;
		TMap<FString, int32> Refused;
	};
	TMap<TWeakObjectPtr<const ARDClutter26>, FRDCl26wState>& RDCl26wStates()
	{
		static TMap<TWeakObjectPtr<const ARDClutter26>, FRDCl26wState> States;
		return States;
	}
	const FRDCl26wState* RDCl26wFind(const ARDClutter26& C) { return RDCl26wStates().Find(TWeakObjectPtr<const ARDClutter26>(&C)); }

	/** a piece's box in its own frame (its Adjust applied), or an empty box */
	FBox RDCl26wBox(const ARDDungeonGenerator* G, FName Piece)
	{
		const FRDPiece* P = G ? G->Piece(Piece) : nullptr;
		if (!P || !P->Mesh) return FBox(ForceInit);
		return P->Mesh->GetBoundingBox().TransformBy(P->Adjust);
	}

	/** the town ground's procedural mesh (PR 5's AddGroundPaint finds it the same way) */
	UProceduralMeshComponent* RDCl26wGround(ARDClutter26& C, ARDSection* S)
	{
		if (UProceduralMeshComponent* G = C.GroundMesh.Get()) return G;
		if (!S) return nullptr;
		TArray<UProceduralMeshComponent*> Pm; S->GetComponents(Pm);
		for (UProceduralMeshComponent* Pc : Pm) if (Pc && Pc->GetName().StartsWith(TEXT("TownGround"))) { C.GroundMesh = Pc; return Pc; }
		return nullptr;
	}

	/** every circle of mud painted into the ground's B channel in one pass (the most of the circles over a vertex, max with what is there; PR 5's
	 *  soft edge; each vertex's B before kept in the clutter's Painted, so ClearAll puts it back); the vertices changed */
	int32 RDCl26wPaintAll(ARDClutter26& C, ARDSection* S, const TArray<FRDCl26wPaint>& Ps)
	{
		static IConsoleVariable* Gp = IConsoleManager::Get().FindConsoleVariable(TEXT("rd.GroundPaint26"));
		if (Ps.Num() == 0 || (Gp && Gp->GetInt() == 0)) return 0;
		UProceduralMeshComponent* Gm = RDCl26wGround(C, S);
		if (!Gm) return 0;
		const FTransform Ct = Gm->GetComponentTransform();
		const float Sc = FMath::Max((float)Ct.GetScale3D().X, 0.01f);
		const float Cell = 400.f / Sc;
		struct FCirc { FVector2D P; float R = 0.f, Str = 0.f; };
		TArray<FCirc> Cs; Cs.Reserve(Ps.Num());
		TMap<FIntPoint, TArray<int32>> Cells;
		for (const FRDCl26wPaint& P : Ps)
		{
			if (P.R <= 0.f || P.S <= 0.f) continue;
			const FVector L = Ct.InverseTransformPosition(P.At);
			FCirc Ci; Ci.P = FVector2D(L.X, L.Y); Ci.R = P.R / Sc; Ci.Str = FMath::Clamp(P.S, 0.f, 1.f);
			const int32 I = Cs.Add(Ci);
			const FIntPoint Lo(FMath::FloorToInt((Ci.P.X - Ci.R) / Cell), FMath::FloorToInt((Ci.P.Y - Ci.R) / Cell));
			const FIntPoint Hi(FMath::FloorToInt((Ci.P.X + Ci.R) / Cell), FMath::FloorToInt((Ci.P.Y + Ci.R) / Cell));
			for (int32 X = Lo.X; X <= Hi.X; ++X) for (int32 Y = Lo.Y; Y <= Hi.Y; ++Y) Cells.FindOrAdd(FIntPoint(X, Y)).Add(I);
		}
		int32 Base = 0, Nn = 0;
		for (int32 Si = 0; Si < Gm->GetNumSections(); ++Si)
		{
			FProcMeshSection* Sec = Gm->GetProcMeshSection(Si);
			if (!Sec) continue;
			for (int32 V = 0; V < Sec->ProcVertexBuffer.Num(); ++V)
			{
				FProcMeshVertex& Pv = Sec->ProcVertexBuffer[V];
				const TArray<int32>* In = Cells.Find(FIntPoint(FMath::FloorToInt(Pv.Position.X / Cell), FMath::FloorToInt(Pv.Position.Y / Cell)));
				if (!In) continue;
				float Best = 0.f;
				for (const int32 I : *In)
				{
					const FCirc& Ci = Cs[I];
					const float D = FVector2D::Distance(FVector2D(Pv.Position.X, Pv.Position.Y), Ci.P);
					if (D >= Ci.R) continue;
					Best = FMath::Max(Best, Ci.Str * FMath::SmoothStep(0.f, 1.f, FMath::Clamp((Ci.R - D) / (Ci.R * 0.5f), 0.f, 1.f)));
				}
				const uint8 Want = (uint8)FMath::Clamp(FMath::RoundToInt(Best * 255.f), 0, 255);
				if (Want <= Pv.Color.B) continue;
				if (!C.Painted.Contains(Base + V)) C.Painted.Add(Base + V, Pv.Color.B);
				Pv.Color.B = Want; ++Nn;
			}
			Base += Sec->ProcVertexBuffer.Num();
		}
		if (Nn > 0)
		{
			const ARDDungeonGenerator* G = C.Gen.Get();
			if (G && G->TownGroundMat26 && !C.GroundMatWas.IsValid())
			{
				C.GroundMatWas = Gm->GetMaterial(0);
				Gm->SetMaterial(0, G->TownGroundMud31());
			}
			Gm->MarkRenderStateDirty();
		}
		return Nn;
	}

	/** the walked lanes, read once a build: why a place is on one (a door's way: anything within its reach and 15 cm; a street's, lane's or
	 *  pier's core: within its reach or Clear) */
	struct FRDCl26wLanes { TArray<FVector> A, B; TArray<float> H; TArray<uint8> K; };
	FString RDCl26wLaneWhy(const FRDCl26wLanes& L, const FVector& At, float R, float Clear)
	{
		const FVector2D Q(At.X, At.Y);
		for (int32 I = 0; I < L.A.Num(); ++I)
		{
			const float D = RDCl26wSegDist(Q, FVector2D(L.A[I].X, L.A[I].Y), FVector2D(L.B[I].X, L.B[I].Y)) - L.H[I];
			if (L.K[I] == 2) { if (D < R + 15.f) return TEXT("a door's way"); continue; }
			if (D < FMath::Max(R, Clear)) return L.K[I] == 0 ? TEXT("a street's core") : L.K[I] == 1 ? TEXT("a lane's core") : TEXT("a walked way");
		}
		return FString();
	}

	// ================================================================================================ the layer
	void RDCl26wWear(ARDClutter26& C)
	{
		ARDSection* S = C.Section.Get();
		ARDDungeonGenerator* G = C.Gen.Get();
		UWorld* W = C.GetWorld();
		for (auto It = RDCl26wStates().CreateIterator(); It; ++It) if (!It.Key().IsValid()) It.RemoveCurrent();
		FRDCl26wState& St = RDCl26wStates().FindOrAdd(TWeakObjectPtr<const ARDClutter26>(&C));
		St = FRDCl26wState();
		St.Town = C.TownName;
		St.bOn = RDWear26On();
		if (!S || !G || !W || C.bModern || !St.bOn || S->TownBlds.Num() == 0) return;
		const double T0 = FPlatformTime::Seconds();
		const float M = S->TileSize24();
		const int32 Nn = S->GetTownTiles();
		const uint32 Seed0 = C.TownSeed ^ 0x9EA26u;
		auto Refuse = [&](const FString& Why) { St.Refused.FindOrAdd(Why)++; };
		auto Ground = [&](const FVector& P) { return S->CrowdGroundZ24(FVector2D(P.X, P.Y)); };
		auto OnGround = [&](FVector P) { P.Z = Ground(P); return P; };
		FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDWear26), false, &C);

		// (the weather when the clutter is laid: rain, or the rain's weathers)
		St.Wet = FMath::Clamp(FMath::Max(G->SkyRain, (G->GetWeather() == 4 || G->GetWeather() == 5) ? 1.f : 0.f), 0.f, 1.f);
		const float Wet = St.Wet;

		FRDCl26wLanes Lanes;
		S->Clutter26Lanes(Lanes.A, Lanes.B, Lanes.H, Lanes.K);

		// ---- the buildings: their hearths, the fronts (PR 8's, or the walls' runs on the open ground when the streets are off)
		const int32 Nb = S->TownBlds.Num();
		TArray<int32> HearthFp; HearthFp.Init(-1, Nb);
		bool bAnyHearth = false;
		for (int32 F = 0; F < S->FirePoints.Num(); ++F)
			if (S->FirePoints[F].Kind == 2) { bAnyHearth = true; const int32 B = S->TownBuildingAt(S->FirePoints[F].At); if (HearthFp.IsValidIndex(B) && HearthFp[B] < 0) HearthFp[B] = F; }
		auto HearthOf = [&](int32 B) -> uint8
		{
			if (HearthFp[B] >= 0) return 1;
			return (!bAnyHearth && S->TownBlds[B].Kind == TK_Home && S->TownBlds[B].State == 0) ? 2 : 0;
		};
		TArray<FRDStreetFront26> Fronts = RDStreetFronts26(C);
		St.bFromStreets = Fronts.Num() > 0;
		if (Fronts.Num() == 0)
		{
			for (int32 B = 0; B < Nb; ++B)
			{
				const ARDSection::FTownBld& Bd = S->TownBlds[B];
				if (RDCl26wSkipKind(Bd.Kind)) continue;
				const float Fw = RDStreetWallFace26(C, B);
				const float Face = Fw >= 0.f ? Fw : 30.f;
				const FIntPoint DoorOut = (Bd.DoorSide >= 0 && Bd.DoorSide < 4) ? RDCl26wDir4[Bd.DoorSide] : FIntPoint(9, 9);
				for (int32 D = 0; D < 4; ++D)
				{
					const FIntPoint Dt = RDCl26wDir4[D];
					const FVector Dv(Dt.X, Dt.Y, 0.f), Along(-Dv.Y, Dv.X, 0.f);
					TArray<FIntPoint> Side;
					if (Dt.X != 0) { const int32 X = Dt.X > 0 ? Bd.Max.X - 1 : Bd.Min.X; for (int32 Y = Bd.Min.Y; Y < Bd.Max.Y; ++Y) Side.Add(FIntPoint(X, Y)); }
					else { const int32 Y = Dt.Y > 0 ? Bd.Max.Y - 1 : Bd.Min.Y; for (int32 X = Bd.Min.X; X < Bd.Max.X; ++X) Side.Add(FIntPoint(X, Y)); }
					int32 Start = -1;
					for (int32 Ti = 0; Ti <= Side.Num(); ++Ti)
					{
						bool bOpen = false;
						if (Ti < Side.Num())
						{
							const FIntPoint O = Side[Ti] + Dt;
							bOpen = S->Clutter26TileWhy(S->LocalToWorld(O), 0).IsEmpty() && S->BldAtTile24(O) < 0;
						}
						if (bOpen && Start < 0) Start = Ti;
						if (!bOpen && Start >= 0)
						{
							const FVector L0 = S->LocalToWorld(Side[Start]) + Dv * (M * 0.5f + Face), L1 = S->LocalToWorld(Side[Ti - 1]) + Dv * (M * 0.5f + Face);
							const float Sg = FVector::DotProduct(L1 - L0, Along) < 0.f ? -1.f : 1.f;
							FRDStreetFront26 F; F.Bld = B; F.Kind = Bd.Kind; F.State = Bd.State; F.Storeys = Bd.Storeys; F.Side = D; F.Out = Dv; F.Face = Face;
							F.A = OnGround(L0 - Along * (Sg * M * 0.5f)); F.B = OnGround(L1 + Along * (Sg * M * 0.5f));
							F.bDoorSide = Dt == DoorOut; F.bHearth = HearthOf(B) > 0; F.Wealth = Bd.State != 0 ? 0.15f : 0.5f;
							F.bAlley = S->BldAtTile24(Side[Start] + Dt + Dt) >= 0;
							Fronts.Add(F);
							Start = -1;
						}
					}
				}
			}
		}
		St.Fronts = Fronts.Num();
		TArray<float> Wealth; Wealth.Init(0.5f, Nb);
		for (const FRDStreetFront26& F : Fronts) if (Wealth.IsValidIndex(F.Bld)) Wealth[F.Bld] = F.Wealth;

		// ---- what lays: decals (the layer's own share, then the town's cap), paint circles, effects
		const int32 WearCap = FMath::Max(0, CVarRDWearDecals26.GetValueOnGameThread());
		auto DecalSize = [&](FName Name, uint32 H) -> float
		{
			const FRDClutterDecal26* Dd = G->ClutterDecals26.FindByPredicate([&](const FRDClutterDecal26& X) { return X.Name == Name; });
			return Dd ? FMath::Lerp(Dd->Size.X, Dd->Size.Y, RDCl26wU(H)) : 0.f;
		};
		// (the decals left under the town's cap after the layers before this one, shared out: two fifths to the ground's kinds, a fifth each to
		// the ways', the stains' and the damp and moss. n26h's Graymourne had 127 left after the docks and the streets, and the ground's kinds,
		// laid first, took them all: no stain or moss)
		static IConsoleVariable* TownCapCv = IConsoleManager::Get().FindConsoleVariable(TEXT("rd.ClutterDecals26"));
		const int32 TownFree = FMath::Max(0, (TownCapCv ? TownCapCv->GetInt() : 400) - C.Decals.Num());
		const int32 Budget = FMath::Min(WearCap, TownFree);
		auto GroupOf = [](FName Cat) -> int32
		{
			const FString Cs = Cat.ToString();
			if (Cs == TEXT("ruts") || Cs == TEXT("footprints") || Cs == TEXT("dirt")) return 1;
			if (Cs == TEXT("window_stain") || Cs == TEXT("barrel_stain")) return 2;
			if (Cs == TEXT("damp") || Cs.StartsWith(TEXT("moss"))) return 3;
			return 0;
		};
		const int32 GroupCap[4] = { Budget - 3 * (Budget / 5), Budget / 5, Budget / 5, Budget / 5 };
		int32 GroupUsed[4] = { 0, 0, 0, 0 };
		St.Count.FindOrAdd(FName(TEXT("decal_budget"))) = Budget;
		auto Decal = [&](FName Cat, FName Name, const FVector& At, const FVector& Nrm, float Size, float Yaw) -> bool
		{
			if (Size <= 0.f) { Refuse(FString::Printf(TEXT("decal %s: not in the table (975 decals, level)"), *Name.ToString())); return false; }
			const int32 Grp = GroupOf(Cat);
			if (St.Decals.Num() >= WearCap || GroupUsed[Grp] >= GroupCap[Grp]) { ++St.CapRefused; return false; }
			const int32 I = C.AddDecal(Name, At, Nrm, Size, Yaw);
			if (I < 0) { ++St.CapRefused; return false; }
			++GroupUsed[Grp];
			FRDCl26wDecal D; D.Cat = Cat; D.Index = I; St.Decals.Add(D);
			St.Count.FindOrAdd(Cat)++;
			return true;
		};
		auto Paint = [&](FName Cat, const FVector& At, float R, float Str)
		{
			FRDCl26wPaint P; P.Cat = Cat; P.At = At; P.R = R; P.S = FMath::Clamp(Str, 0.f, 1.f); St.Paints.Add(P);
		};
		auto Fx = [&](FName Cat, FName Name, FName Fallback, const FVector& At, int32 Bld) -> bool
		{
			int32 I = C.AddFx(Name, At);
			if (I < 0 && !Fallback.IsNone()) I = C.AddFx(Fallback, At);
			if (I < 0) { Refuse(FString::Printf(TEXT("fx %s: no effect (975 fx, level)"), *Name.ToString())); return false; }
			FRDCl26wFx F; F.Cat = Cat; F.Index = I; F.Bld = Bld; St.Fxs.Add(F);
			return true;
		};
		// (an open ground tile's place: the town's own tiles, footprints, spots and doors (PR 5's Why, as a flat thing), "" it is one)
		auto Open = [&](const FVector& P, float R) { return C.Why(P, R, 1); };
		auto Mouth = [&](const FIntPoint& T) -> uint8
		{
			if (T.X < 0 || T.Y < 0 || T.X >= Nn || T.Y >= Nn) return 0;
			const int32 I = T.Y * Nn + T.X;
			return S->TownRoadMask.IsValidIndex(I) ? S->TownRoadMask[I] : 0;
		};
		const FName NPuddle(TEXT("Puddle")), NMud(TEXT("Mud")), NWet(TEXT("WetPatch")), NMoss(TEXT("Moss")), NStain(TEXT("WaterStain")), NFoot(TEXT("Footprints")),
			NRuts(TEXT("CartRuts")), NRuts2(TEXT("Ruts26")), NDirt(TEXT("DirtPath")), NDamp(TEXT("DampFoot26")), NMidden(TEXT("Midden26")), NErosion(TEXT("Erosion26"));

		// ---- 1. before the doors: mud, and now and then a puddle or a mud patch (more on earth, in the poorer quarters and in the wet)
		for (int32 B = 0; B < Nb; ++B)
		{
			const ARDSection::FTownBld& Bd = S->TownBlds[B];
			if (RDCl26wSkipKind(Bd.Kind) || Bd.State != 0 || Bd.DoorSide < 0 || Bd.DoorSide > 3) continue;
			const FIntPoint Od = RDCl26wDir4[Bd.DoorSide];
			const FVector Dv(Od.X, Od.Y, 0.f), Along(-Dv.Y, Dv.X, 0.f);
			const FVector Door = S->LocalToWorld(Bd.DoorTile) + Dv * (M * 0.5f);
			const FVector Before = OnGround(Door + Dv * 110.f);
			if (!S->Clutter26TileWhy(Before, 0).IsEmpty()) { Refuse(TEXT("door: not the open ground before it")); continue; }
			const uint8 Rd = Mouth(Bd.DoorTile + Od), Rd2 = Mouth(Bd.DoorTile + Od + Od);
			const float Wl = Wealth[B];
			const float Str = FMath::Clamp(0.42f + 0.35f * (1.f - Wl) + ((Rd >= 2 || Rd2 >= 2) ? 0.15f : 0.f) - (Rd == 1 ? 0.15f : 0.f) + 0.2f * Wet, 0.15f, 1.f);
			Paint(TEXT("door"), Before, 170.f, Str);
			FRDCl26wDoor Dr; Dr.Bld = B; Dr.At = Before; Dr.S = Str; St.Doors.Add(Dr);
			const uint32 H = RDCl26wH(Seed0 ^ 0xD00Bu, Bd.Seed ^ (uint32)B);
			if (RDCl26wU(H) < 0.3f + 0.25f * (1.f - Wl) + 0.3f * Wet)
			{
				const FName Nm = (Rd >= 2 || Wet > 0.3f || RDCl26wU(H ^ 0x11u) < 0.5f) ? NPuddle : NMud;
				const FVector At = OnGround(Before + Along * ((RDCl26wU(H ^ 0x22u) - 0.5f) * 140.f) + Dv * (RDCl26wU(H ^ 0x33u) * 60.f));
				Decal(TEXT("door"), Nm, At, FVector::UpVector, DecalSize(Nm, H ^ 0x44u) * (Rd >= 2 ? 1.1f : 0.85f), RDCl26wU(H ^ 0x55u) * 360.f);
			}
		}

		// ---- 2. where a road comes into the square: mud and a puddle (one a mouth: kept 4 m apart)
		{
			TArray<FVector> Mouths;
			const FIntRect& Sq = S->TownSquare;
			if (Sq.Area() > 0)
				for (int32 X = Sq.Min.X; X < Sq.Max.X; ++X)
					for (int32 Y = Sq.Min.Y; Y < Sq.Max.Y; ++Y)
					{
						const FIntPoint T(X, Y);
						for (int32 D = 0; D < 4; ++D)
						{
							const FIntPoint O = T + RDCl26wDir4[D];
							if (Sq.Contains(O) || Mouth(O) == 0) continue;
							const FVector P = OnGround(S->LocalToWorld(T) + FVector(RDCl26wDir4[D].X, RDCl26wDir4[D].Y, 0.f) * (M * 0.5f));
							if (!S->Clutter26TileWhy(P, 0).IsEmpty()) continue;
							bool bNear = false; for (const FVector& Q : Mouths) if (FVector::Dist2D(Q, P) < 400.f) { bNear = true; break; }
							if (bNear || Mouths.Num() >= 12) continue;
							Mouths.Add(P);
							const uint32 H = RDCl26wPt(P, Seed0 ^ 0x5Au);
							Paint(TEXT("square"), P, 220.f, 0.55f + 0.25f * Wet);
							if (RDCl26wU(H) < 0.6f + 0.3f * Wet)
							{
								const FName Nm = (Mouth(O) >= 2 || Wet > 0.3f) ? NPuddle : NMud;
								Decal(TEXT("square"), Nm, P, FVector::UpVector, DecalSize(Nm, H ^ 0x1u), RDCl26wU(H ^ 0x2u) * 360.f);
							}
						}
					}
		}

		// ---- 3. round the wells, the fountain and the stable: a ring of mud and puddles where the water is drawn and the horses stand
		for (const ARDSection::FTownSpot& Sp : S->TownSpots)
		{
			const bool bWell = Sp.Kind == TS_Well, bFount = Sp.Kind == TS_Fountain, bStable = Sp.Kind == TS_Stable;
			if (!bWell && !bFount && !bStable) continue;
			const float Rr = bFount ? 640.f : bWell ? 320.f : 380.f;
			int32 Made = 0;
			for (int32 A = 0; A < 8 && Made < 3; ++A)
			{
				const uint32 H = RDCl26wH(RDCl26wPt(Sp.At, Seed0 ^ 0x3E11u), (uint32)A);
				const FVector P = OnGround(Sp.At + FRotator(0.f, Sp.Yaw + A * 45.f + (RDCl26wU(H) - 0.5f) * 30.f, 0.f).Vector() * Rr);
				// (a walkable mark: the open ground's tile is all it needs; the well's own spot is where the mud belongs)
				if (!S->Clutter26TileWhy(P, 0).IsEmpty()) { Refuse(TEXT("water: no open ground")); continue; }
				if (RDCl26wU(H ^ 0x7u) > 0.55f) continue;
				Paint(bStable ? TEXT("stable") : TEXT("water"), P, 190.f, 0.6f + 0.25f * Wet);
				Decal(bStable ? TEXT("stable") : TEXT("water"), bStable ? NMud : NPuddle, P, FVector::UpVector, DecalSize(bStable ? NMud : NPuddle, H ^ 0x8u), RDCl26wU(H ^ 0x9u) * 360.f);
				++Made;
			}
		}

		// ---- 4. the hollows: an open tile lower than its open neighbours by 12 cm or more, and on a town that slopes by 1.5 m or more the lowest
		// 3 % of its open tiles; the deepest first, 9 m apart, more in the wet
		{
			TArray<float> Z; Z.Init(TNumericLimits<float>::Max(), Nn * Nn);
			TArray<float> All;
			for (int32 Y = 0; Y < Nn; ++Y)
				for (int32 X = 0; X < Nn; ++X)
				{
					const FVector Cw = S->LocalToWorld(FIntPoint(X, Y));
					if (!S->Clutter26TileWhy(Cw, 0).IsEmpty()) continue;
					Z[Y * Nn + X] = Ground(Cw); All.Add(Z[Y * Nn + X]);
				}
			All.Sort();
			const bool bSlope = All.Num() > 20 && All.Last() - All[0] > 150.f;
			const float Low = bSlope ? All[FMath::Max(0, All.Num() * 3 / 100)] : -TNumericLimits<float>::Max();
			struct FHol { FIntPoint T; float Dip; };
			TArray<FHol> Hs;
			for (int32 Y = 1; Y + 1 < Nn; ++Y)
				for (int32 X = 1; X + 1 < Nn; ++X)
				{
					const float Zc = Z[Y * Nn + X];
					if (Zc == TNumericLimits<float>::Max()) continue;
					float Sum = 0.f; int32 K = 0;
					for (int32 Dy = -1; Dy <= 1; ++Dy) for (int32 Dx = -1; Dx <= 1; ++Dx)
					{
						if (Dx == 0 && Dy == 0) continue;
						const float Zn = Z[(Y + Dy) * Nn + X + Dx];
						if (Zn != TNumericLimits<float>::Max()) { Sum += Zn; ++K; }
					}
					const float Dip = K >= 3 ? Sum / K - Zc : 0.f;
					if (Dip >= 12.f || (bSlope && Zc <= Low)) Hs.Add({ FIntPoint(X, Y), FMath::Max(Dip, bSlope ? (Low - Zc) + 1.f : 0.f) });
				}
			Hs.Sort([](const FHol& A, const FHol& Bh) { return A.Dip > Bh.Dip; });
			TArray<FVector> Taken;
			const int32 MaxH = 10 + FMath::RoundToInt(8.f * Wet);
			for (const FHol& Hh : Hs)
			{
				if (Taken.Num() >= MaxH) break;
				const FVector P = OnGround(S->LocalToWorld(Hh.T));
				bool bNear = false; for (const FVector& Q : Taken) if (FVector::Dist2D(Q, P) < 900.f) { bNear = true; break; }
				if (bNear) continue;
				Taken.Add(P);
				const uint32 H = RDCl26wPt(P, Seed0 ^ 0x401Eu);
				Paint(TEXT("hollow"), P, 210.f, 0.5f + 0.3f * Wet);
				if (Wet > 0.3f || Hh.Dip > 20.f || RDCl26wU(H) < 0.6f)
					Decal(TEXT("hollow"), NPuddle, P, FVector::UpVector, DecalSize(NPuddle, H ^ 0x1u) * (1.f + 0.3f * Wet), RDCl26wU(H ^ 0x2u) * 360.f);
				else Decal(TEXT("hollow"), NErosion, P, FVector::UpVector, DecalSize(NErosion, H ^ 0x3u), RDCl26wU(H ^ 0x4u) * 360.f);
			}
			St.Count.FindOrAdd(FName(TEXT("hollow_tiles"))) = Hs.Num();
		}

		// ---- 5. the middens: behind the poorer homes, the tavern and the stable, off every lane; a dark midden, mud, flies over it
		{
			TArray<FVector> Taken;
			auto Midden = [&](const FVector& P0, int32 Bld) -> bool
			{
				if (Taken.Num() >= 12) return false;
				const FVector P = OnGround(P0);
				for (const FVector& Q : Taken) if (FVector::Dist2D(Q, P) < 1500.f) return false;
				const FString Ow = Open(P, 30.f);
				if (!Ow.IsEmpty()) { Refuse(FString::Printf(TEXT("midden: %s"), *Ow.Left(30))); return false; }
				const FString Lw = RDCl26wLaneWhy(Lanes, P, 80.f, 120.f);
				if (!Lw.IsEmpty()) { Refuse(FString::Printf(TEXT("midden: %s"), *Lw)); return false; }
				const uint32 H = RDCl26wPt(P, Seed0 ^ 0x3D1Du);
				Taken.Add(P);
				Decal(TEXT("midden"), NMidden, P, FVector::UpVector, DecalSize(NMidden, H), RDCl26wU(H ^ 0x1u) * 360.f);
				Paint(TEXT("midden"), P, 150.f, 0.75f);
				Fx(TEXT("flies"), TEXT("FliesMidden26"), TEXT("Flies26"), P, Bld);
				return true;
			};
			for (const ARDSection::FTownSpot& Sp : S->TownSpots)
			{
				if (Sp.Kind != TS_Stable) continue;
				for (int32 A = 0; A < 4; ++A) if (Midden(Sp.At + FRotator(0.f, Sp.Yaw + 180.f + A * 90.f, 0.f).Vector() * 480.f, Sp.Bld)) break;
			}
			// (the fronts away from the door: the tavern's first, then the poorer homes')
			TArray<const FRDStreetFront26*> Cand;
			for (const FRDStreetFront26& F : Fronts)
			{
				if (F.bDoorSide || F.State != 0 || !S->TownBlds.IsValidIndex(F.Bld)) continue;
				if (F.Kind == TK_Tavern || (F.Kind == TK_Home && F.Wealth < 0.45f)) Cand.Add(&F);
			}
			Cand.Sort([&](const FRDStreetFront26& A, const FRDStreetFront26& Bf)
			{
				const float Sa = (A.Kind == TK_Tavern ? -1.f : 0.f) + A.Wealth, Sb = (Bf.Kind == TK_Tavern ? -1.f : 0.f) + Bf.Wealth;
				return Sa < Sb;
			});
			for (const FRDStreetFront26* F : Cand)
			{
				if (FVector::Dist2D(F->A, F->B) < 200.f) continue;
				Midden((F->A + F->B) * 0.5f + F->Out * 100.f, F->Bld);
			}
		}

		// ---- 6. the busiest ways: the streets and lanes nearest the line from the gate to the square, by length: ruts and footprints on earth,
		// trodden dirt and footprints on the cobbles, the ruts' mud
		{
			FVector SqMid = S->GetActorLocation();
			if (S->TownSquare.Area() > 0) SqMid = (S->LocalToWorld(S->TownSquare.Min) + S->LocalToWorld(S->TownSquare.Max - FIntPoint(1, 1))) * 0.5f;
			const FVector Gate = S->TownGate.IsNearlyZero() ? SqMid : S->TownGate;
			struct FSeg { int32 I; float Score; };
			TArray<FSeg> Segs;
			for (int32 I = 0; I < Lanes.A.Num(); ++I)
			{
				if (Lanes.K[I] > 1) continue;
				const float L = FVector::Dist2D(Lanes.A[I], Lanes.B[I]);
				if (L < 400.f) continue;
				const FVector Mid = (Lanes.A[I] + Lanes.B[I]) * 0.5f;
				const float D = RDCl26wSegDist(FVector2D(Mid.X, Mid.Y), FVector2D(Gate.X, Gate.Y), FVector2D(SqMid.X, SqMid.Y));
				Segs.Add({ I, L / (1.f + D / 1500.f) });
			}
			Segs.Sort([](const FSeg& A, const FSeg& Bs) { return A.Score > Bs.Score; });
			int32 Made = 0;
			for (int32 Si = 0; Si < Segs.Num() && Si < 10 && Made < 60; ++Si)
			{
				const int32 I = Segs[Si].I;
				const FVector A = Lanes.A[I], Bv = Lanes.B[I];
				const float L = FVector::Dist2D(A, Bv);
				const FVector Dir = (Bv - A).GetSafeNormal2D(), Side(-Dir.Y, Dir.X, 0.f);
				const float LaneYaw = RDCl26wYaw(Dir);
				for (float T = 300.f; T < L - 200.f && Made < 60; T += 650.f)
				{
					const uint32 H = RDCl26wPt(A + Dir * T, Seed0 ^ 0x7A5Eu);
					const FVector P0 = A + Dir * T;
					const FIntPoint Tl = S->WorldToLocal(P0);
					const uint8 Rd = Mouth(Tl);
					if (!S->Clutter26TileWhy(P0, 0).IsEmpty()) continue;
					if (Rd >= 2 || (Rd == 0 && Lanes.K[I] == 1))
					{
						// (earth: two ruts either side of the middle now and then, footprints between)
						const float Off = Lanes.H[I] * 0.35f;
						const FName Rn = RDCl26wU(H ^ 0x5u) < 0.5f ? NRuts : NRuts2;
						if (RDCl26wU(H) < 0.6f)
						{
							const FVector P = OnGround(P0 + Side * ((RDCl26wU(H ^ 0x1u) < 0.5f ? -1.f : 1.f) * Off));
							if (Decal(TEXT("ruts"), Rn, P, FVector::UpVector, DecalSize(Rn, H ^ 0x2u), 90.f - LaneYaw)) ++Made;
							Paint(TEXT("ruts"), P, 120.f, 0.3f + 0.25f * Wet);
						}
						if (RDCl26wU(H ^ 0x3u) < 0.5f && Decal(TEXT("footprints"), NFoot, OnGround(P0 + Dir * 200.f), FVector::UpVector, DecalSize(NFoot, H ^ 0x4u), 90.f - LaneYaw + (RDCl26wU(H ^ 0x6u) - 0.5f) * 20.f)) ++Made;
					}
					else if (Rd == 1 || Rd == 0)
					{
						// (cobbles: trodden dirt and a few footprints)
						if (RDCl26wU(H) < 0.45f && Decal(TEXT("dirt"), NDirt, OnGround(P0 + Side * ((RDCl26wU(H ^ 0x1u) - 0.5f) * Lanes.H[I])), FVector::UpVector, DecalSize(NDirt, H ^ 0x2u), 90.f - LaneYaw)) ++Made;
						if (RDCl26wU(H ^ 0x3u) < 0.25f && Decal(TEXT("footprints"), NFoot, OnGround(P0 + Dir * 220.f), FVector::UpVector, DecalSize(NFoot, H ^ 0x4u), 90.f - LaneYaw)) ++Made;
					}
				}
			}
		}

		// ---- 7. stains under the windows (the poorer the more) and under the barrels the other layers laid
		{
			int32 Made = 0;
			for (const ARDSection::FTownWin16& Wn : S->TownWindows16)
			{
				if (Made >= 40 || !S->TownBlds.IsValidIndex(Wn.Bld) || RDCl26wSkipKind(S->TownBlds[Wn.Bld].Kind)) continue;
				const uint32 H = RDCl26wH(Seed0 ^ 0x57A1u, GetTypeHash(FIntVector(FMath::RoundToInt(Wn.At.X / 10.f), FMath::RoundToInt(Wn.At.Y / 10.f), FMath::RoundToInt(Wn.At.Z / 10.f))));
				const float Wl = Wealth[Wn.Bld];
				if (RDCl26wU(H) >= 0.25f + 0.4f * (1.f - Wl) + (S->TownBlds[Wn.Bld].State != 0 ? 0.2f : 0.f)) continue;
				const FVector Out = Wn.Out.GetSafeNormal2D();
				const float Size = DecalSize(NStain, H ^ 0x1u);
				// (the window's middle is on its wall's line: the stain on the wall's measured face (PR 8's, else 30 cm), its top just under the sill
				// (67 cm under the middle, PR 5's guess))
				const float Fw = RDStreetWallFace26(C, Wn.Bld);
				const FVector At = Wn.At + Out * (Fw >= 0.f ? Fw : 30.f) - FVector(0, 0, 67.f + Size * 0.45f);
				if (At.Z < Ground(At) + Size * 0.3f) continue;
				if (Decal(TEXT("window_stain"), NStain, At, Out, Size, (RDCl26wU(H ^ 0x2u) - 0.5f) * 16.f)) ++Made;
			}
			Made = 0;
			for (int32 Li = 0; Li < C.Laid.Num() && Made < 20; ++Li)
			{
				const FRDClutterLaid26& L = C.Laid[Li];
				const FString Pc = L.Piece.ToString();
				if (!L.bSolid || !Pc.Contains(TEXT("Barrel")) || Pc.StartsWith(TEXT("pile:"))) continue;
				const uint32 H = RDCl26wPt(L.At, Seed0 ^ 0xBA22u);
				if (RDCl26wU(H) >= 0.5f) continue;
				const FVector Dir = FRotator(0.f, RDCl26wU(H ^ 0x1u) * 360.f, 0.f).Vector();
				const FVector At = OnGround(L.At + Dir * (FMath::Max(L.R, 30.f) * 0.5f));
				if (Decal(TEXT("barrel_stain"), NWet, At, FVector::UpVector, DecalSize(NWet, H ^ 0x2u) * 0.6f, RDCl26wU(H ^ 0x3u) * 360.f)) ++Made;
			}
		}

		// ---- 8. the walls: damp along the foot of the old, poor and shaded, moss on the shaded (north) faces and the old, moss on the ground at
		// a shaded foot, ivy (never on a burned wall), broken planks by the burned, boarded and poorest houses
		TArray<FRDClutterLayIn26> IvyIn, PlankIn;
		TArray<int32> IvyBld, PlankBld;
		const FRDClutterKind26* KIvy = C.FindKind(FName(TEXT("WearIvy")));
		const FRDClutterKind26* KPlank = C.FindKind(FName(TEXT("WearPlanks")));
		if (!KIvy) Refuse(TEXT("WearIvy: not in the table (975 level)"));
		if (!KPlank) Refuse(TEXT("WearPlanks: not in the table (975 level)"));
		const bool bIvy = KIvy && C.KindHere(*KIvy) && KIvy->Pieces.Num() > 0;
		const bool bPlank = KPlank && C.KindHere(*KPlank) && KPlank->Pieces.Num() > 0;
		{
			int32 CntDamp = 0, CntMossW = 0, CntMossG = 0;
			for (int32 Fi = 0; Fi < Fronts.Num(); ++Fi)
			{
				const FRDStreetFront26& F = Fronts[Fi];
				if (!S->TownBlds.IsValidIndex(F.Bld)) continue;
				const ARDSection::FTownBld& Bd = S->TownBlds[F.Bld];
				if (RDCl26wSkipKind(Bd.Kind)) continue;
				const float Len = FVector::Dist2D(F.A, F.B);
				if (Len < 100.f) continue;
				const FVector Al = (F.B - F.A).GetSafeNormal2D();
				// (the noon sun stands at -X (RDTownDay's azimuth 180 at noon): a face whose way out is +X is in shade all day, an alley too)
				const bool bShade = F.Out.X > 0.5f || F.bAlley;
				const bool bOld = F.Wealth < 0.4f || F.State != 0 || Bd.Style == 1 || Bd.Style == 4;
				FVector DoorMid(1e9f, 1e9f, 0.f);
				if (F.bDoorSide && Bd.DoorSide >= 0 && Bd.DoorSide < 4) DoorMid = S->LocalToWorld(Bd.DoorTile) + FVector(RDCl26wDir4[Bd.DoorSide].X, RDCl26wDir4[Bd.DoorSide].Y, 0.f) * (M * 0.5f);
				for (float T = 150.f; T < Len - 100.f; T += 300.f)
				{
					const FVector P = OnGround(F.A + Al * T);
					const float DDoor = F.bDoorSide ? FMath::Abs((float)FVector::DotProduct(P - DoorMid, Al)) : 1e5f;
					if (DDoor < 170.f) continue;
					const uint32 H = RDCl26wPt(P, Seed0 ^ 0xFA11u);
					if (CntDamp < 30 && RDCl26wU(H) < ((bOld || bShade) ? 0.35f : 0.08f))
					{
						const float Size = DecalSize(NDamp, H ^ 0x1u);
						if (Decal(TEXT("damp"), NDamp, P + F.Out * 1.f + FVector(0, 0, Size * 0.25f), F.Out, Size, (RDCl26wU(H ^ 0x2u) - 0.5f) * 6.f)) ++CntDamp;
					}
					const float MossCh = bShade ? 0.3f : bOld ? 0.15f : 0.f;
					if (CntMossW < 30 && RDCl26wU(H ^ 0x3u) < MossCh)
					{
						const FVector At = P + Al * ((RDCl26wU(H ^ 0x4u) - 0.5f) * 100.f) + F.Out * 1.f + FVector(0, 0, 25.f + RDCl26wU(H ^ 0x5u) * 70.f);
						if (Decal(TEXT("moss_wall"), NMoss, At, F.Out, DecalSize(NMoss, H ^ 0x6u), (RDCl26wU(H ^ 0x7u) - 0.5f) * 40.f)) ++CntMossW;
					}
					if (CntMossG < 12 && bShade && RDCl26wU(H ^ 0x8u) < 0.15f)
					{
						const FVector At = OnGround(P + F.Out * 50.f);
						if (Decal(TEXT("moss_ground"), NMoss, At, FVector::UpVector, DecalSize(NMoss, H ^ 0x9u) * 0.8f, RDCl26wU(H ^ 0xAu) * 360.f)) ++CntMossG;
					}
					// (ivy on the wall: the piece LayKind will draw foreseen, its back on the measured face, its width inside the run and off the door)
					const float IvyCh = F.State == 1 ? 0.f : (bShade && bOld) ? 0.3f : bShade ? 0.12f : bOld ? 0.1f : 0.f;
					if (bIvy && RDCl26wU(H ^ 0xBu) < IvyCh)
					{
						const uint32 Lh = H ^ 0x1717u;
						const uint32 Kh = HashCombine(C.TownSeed ^ 0x26C1u, GetTypeHash(KIvy->Name));
						const FName Pc = KIvy->Pieces[RDCl26wH(Kh ^ 0x91ECu, Lh) % (uint32)KIvy->Pieces.Num()];
						const FBox Bx = RDCl26wBox(G, Pc);
						if (!Bx.IsValid) { Refuse(TEXT("WearIvy: no piece")); continue; }
						const float Sc = FMath::Lerp(KIvy->Scale.X, KIvy->Scale.Y, RDCl26wU(RDCl26wH(Kh ^ 0x7A11u, Lh) ^ 0x51CAu));
						const float HalfW = FMath::Max(FMath::Abs((float)Bx.Min.Y), FMath::Abs((float)Bx.Max.Y)) * Sc;
						if (T < HalfW + 30.f || Len - T < HalfW + 30.f) { Refuse(TEXT("WearIvy: past the wall's end")); continue; }
						if (DDoor < 150.f + HalfW) { Refuse(TEXT("WearIvy: over the door")); continue; }
						if ((float)Bx.Max.Z * Sc > Bd.Storeys * 300.f) { Refuse(TEXT("WearIvy: taller than the wall")); continue; }
						const FVector At = P + F.Out * (KIvy->WallOffset - (float)Bx.Min.X * Sc);
						const FString Lw = RDCl26wLaneWhy(Lanes, At, KIvy->Radius * Sc, KIvy->PathClear);
						if (!Lw.IsEmpty()) { Refuse(FString::Printf(TEXT("WearIvy: %s"), *Lw)); continue; }
						FRDClutterLayIn26 Li; Li.Xf = FTransform(FRotator(0.f, RDCl26wYaw(F.Out), 0.f), At, FVector(Sc)); Li.Hash = Lh; Li.Zone = ERDClutterZone26::WallFoot; Li.Bld = F.Bld;
						IvyIn.Add(Li); IvyBld.Add(F.Bld);
					}
					// (broken planks lying by the burned, boarded and poorest houses, off the lanes and clear of what is laid)
					if (bPlank && (F.State != 0 || F.Wealth < 0.3f) && RDCl26wU(H ^ 0xCu) < 0.3f)
					{
						const uint32 Lh = H ^ 0x9A9Au;
						const float Sc = FMath::Lerp(KPlank->Scale.X, KPlank->Scale.Y, RDCl26wU(Lh ^ 0x1u));
						const float R = KPlank->Radius * Sc;
						const FVector At = OnGround(P + F.Out * (70.f + RDCl26wU(Lh ^ 0x2u) * 90.f) + Al * ((RDCl26wU(Lh ^ 0x3u) - 0.5f) * 120.f));
						if (!S->Clutter26TileWhy(At, 0).IsEmpty()) continue;
						const FString Lw = RDCl26wLaneWhy(Lanes, At, R, KPlank->PathClear);
						if (!Lw.IsEmpty()) { Refuse(FString::Printf(TEXT("WearPlanks: %s"), *Lw)); continue; }
						bool bNear = false;
						for (const FRDClutterLaid26& L : C.Laid) if (L.R > 0.f && FVector::Dist2D(L.At, At) < L.R + R + 10.f) { bNear = true; break; }
						if (bNear) { Refuse(TEXT("WearPlanks: under another thing")); continue; }
						FRDClutterLayIn26 Li; Li.Xf = FTransform(FRotator(0.f, RDCl26wU(Lh ^ 0x4u) * 360.f, 0.f), At, FVector(Sc)); Li.Hash = Lh; Li.Zone = ERDClutterZone26::WallFoot; Li.Bld = F.Bld;
						PlankIn.Add(Li); PlankBld.Add(F.Bld);
					}
				}
			}
		}
		// (laid through PR 5's LayKind: its hard rules and the Crowd line's share; which building each instance is)
		auto LayRec = [&](const FRDClutterKind26& K, const TArray<FRDClutterLayIn26>& In, const TArray<int32>& Blds) -> int32
		{
			if (In.Num() == 0) return 0;
			const int32 Before = C.Laid.Num();
			const int32 Made = C.LayKind(K, In, 2, K.Max);
			for (int32 I = Before; I < C.Laid.Num(); ++I)
			{
				int32 Best = -1; float BestD = 1e18f;
				for (int32 J = 0; J < In.Num(); ++J) { const float Dd = FVector::DistSquared2D(In[J].Xf.GetLocation(), C.Laid[I].At); if (Dd < BestD) { BestD = Dd; Best = J; } }
				FRDCl26wInst Ri; Ri.Laid = I; Ri.Bld = Best >= 0 ? Blds[Best] : -1; Ri.Kind = K.Name; St.Insts.Add(Ri);
			}
			St.Count.FindOrAdd(K.Name) += Made;
			return Made;
		};
		if (bIvy) LayRec(*KIvy, IvyIn, IvyBld);
		if (bPlank) LayRec(*KPlank, PlankIn, PlankBld);

		// ---- 9. chimney smoke over every lived-in building with a hearth (a stack on its ridge above the hearth, as PR 6's warehouses'), none
		// where a smoke already rises (PR 6's warehouses, the forge city's stacks)
		{
			TArray<FVector> Smoked;
			for (const ARDClutter26::FFx& Fe : C.Fxs) if (Fe.Effect.ToString().Contains(TEXT("Chimney"))) Smoked.Add(Fe.At);
			{
				TArray<UNiagaraComponent*> Nc; S->GetComponents(Nc);
				const TObjectPtr<UNiagaraSystem>* Sys1 = G->Effects.Find(FName(TEXT("ChimneySmoke")));
				const TObjectPtr<UNiagaraSystem>* Sys2 = G->Effects.Find(FName(TEXT("ChimneySmoke26")));
				for (UNiagaraComponent* Ncp : Nc)
				{
					if (!Ncp || !Ncp->GetAsset()) continue;
					if ((Sys1 && Ncp->GetAsset() == Sys1->Get()) || (Sys2 && Ncp->GetAsset() == Sys2->Get())) Smoked.Add(Ncp->GetComponentLocation());
				}
			}
			const FName Seg(TEXT("Town.Clutter26.WrChimney")), Pots(TEXT("Town.Clutter26.WrChimneyPots"));
			for (int32 B = 0; B < Nb; ++B)
			{
				const ARDSection::FTownBld& Bd = S->TownBlds[B];
				const uint8 Hearth = HearthOf(B);
				if (Hearth == 0) continue;
				FRDCl26wHearth Hr; Hr.Bld = B; Hr.Kind = Bd.Kind;
				FBox Box(ForceInit);
				Box += S->LocalToWorld(Bd.Min); Box += S->LocalToWorld(Bd.Max - FIntPoint(1, 1));
				const FVector Lo = Box.Min - FVector(M * 0.5f, M * 0.5f, 0.f), Hi = Box.Max + FVector(M * 0.5f, M * 0.5f, 0.f);
				bool bAlready = false;
				for (const FVector& Q : Smoked) if (Q.X > Lo.X - 100.f && Q.X < Hi.X + 100.f && Q.Y > Lo.Y - 100.f && Q.Y < Hi.Y + 100.f) { bAlready = true; break; }
				if (RDCl26wSkipKind(Bd.Kind)) Hr.Why = TEXT("a landmark");
				else if (Bd.State != 0) Hr.Why = TEXT("not lived in");
				else if (bAlready) { Hr.Why = TEXT("smoked already"); ++St.SkippedSmoked; }
				if (!Hr.Why.IsEmpty()) { St.Hearths.Add(Hr); continue; }
				// (the roof: the walls' top at 300 cm a storey, a gabled roof rising 45 degrees to its ridge along the long side (PR 6's measure),
				// or the roof itself where a trace down meets it there)
				// (the list of 2026-12-19, PR 6: the roof's own rule (RDTownPlan.cpp: the ridge along the building's Y when Ny >= Nx, its Y the
				// world's when its door is on an X side): a square house's ridge is along the world's Y with its door on an X side, and the stack
				// put on a ridge along X stood at the ridge's height over the slope, up to half the span in the air (velmorrath1.png))
				const bool bLongX = RDSupports30On()
					? ((Hi.X - Lo.X) > (Hi.Y - Lo.Y) + 1.0 || (FMath::Abs((Hi.X - Lo.X) - (Hi.Y - Lo.Y)) <= 1.0 && Bd.DoorSide >= 2))
					: (Hi.X - Lo.X) >= (Hi.Y - Lo.Y);
				const float HalfSpan = (float)(bLongX ? (Hi.Y - Lo.Y) : (Hi.X - Lo.X)) * 0.5f;
				const FVector Mid = (Lo + Hi) * 0.5f;
				const float Zw = Ground(Mid) + FMath::Max(Bd.Storeys, 1) * 300.f;
				const float Ridge = Zw + HalfSpan;
				const FVector Hp = HearthFp[B] >= 0 ? S->FirePoints[HearthFp[B]].At : Mid;
				const float Cx = bLongX ? FMath::Clamp((float)Hp.X, (float)Lo.X + 60.f, (float)Hi.X - 60.f) : (float)Mid.X;
				const float Cy = bLongX ? (float)Mid.Y : FMath::Clamp((float)Hp.Y, (float)Lo.Y + 60.f, (float)Hi.Y - 60.f);
				float RoofZ = Ridge; bool bTraced = false;
				FHitResult Th;
				if (W->LineTraceSingleByChannel(Th, FVector(Cx, Cy, Ridge + 600.f), FVector(Cx, Cy, Zw - 100.f), ECC_Visibility, Qp)
					&& Th.ImpactPoint.Z >= Zw - 30.f && Th.ImpactPoint.Z <= Ridge + 150.f)
				{
					RoofZ = (float)Th.ImpactPoint.Z; bTraced = true;
				}
				else RoofZ += S->RoofOff31(B, HalfSpan);          // (the list of 2026-12-24: a facing's roof has no collision: its own height)
				FVector Own31; const bool bOwn31 = S->StackOf31(B, Own31);          // (and a building whose dress has a stack smokes from it, no second one laid)
				float Top = RoofZ + 80.f;
				const FVector4f Data(0.3f, 0.85f, 0.6f, 0.f);
				if (bOwn31) Top = (float)Own31.Z;
				else if (const FRDPiece* Ps = G->Piece(Seg))
				{
					const FVector Base(Cx, Cy, RoofZ - 60.f);
					FRDClutterLaid26 Rec; Rec.Kind = TEXT("WearChimney"); Rec.Piece = Seg; Rec.At = Base; Rec.Top = (float)Ps->Size.Z; Rec.R = 0.f; Rec.bSolid = false; Rec.Backend = 2; Rec.Data = Data;
					if (C.LayInstance(Seg, FTransform(FRotator(0.f, bLongX ? 0.f : 90.f, 0.f), Base), Data, Rec) >= 0)
					{
						FRDCl26wInst Ri; Ri.Laid = C.Laid.Num() - 1; Ri.Bld = B; Ri.Kind = Rec.Kind; St.Insts.Add(Ri);
						Top = (float)(Base.Z + Ps->Size.Z);
						if (const FRDPiece* Pp = G->Piece(Pots))
						{
							Rec.Piece = Pots; Rec.At = FVector(Cx, Cy, Top); Rec.Top = (float)Pp->Size.Z;
							if (C.LayInstance(Pots, FTransform(FRotator::ZeroRotator, FVector(Cx, Cy, Top)), Data, Rec) >= 0)
							{
								FRDCl26wInst Rp; Rp.Laid = C.Laid.Num() - 1; Rp.Bld = B; Rp.Kind = Rec.Kind; St.Insts.Add(Rp);
								Top += (float)Pp->Size.Z;
							}
						}
						St.Count.FindOrAdd(FName(TEXT("chimney")))++;
					}
				}
				else Refuse(TEXT("chimney: no Town.Clutter26.WrChimney (975 kit): the smoke alone"));
				// (more by day, less at night: one effect for each, the generator's ChimneySmoke26 by day where 975 fx has not made the two)
				const FVector Sa31 = bOwn31 ? Own31 : FVector(Cx, Cy, Top);
				const bool bDayFx = Fx(TEXT("smoke"), TEXT("ChimneySmokeDay26"), TEXT("ChimneySmoke26"), Sa31, B);
				Fx(TEXT("smoke_night"), TEXT("ChimneySmokeNight26"), NAME_None, Sa31, B);
				Hr.bSmoked = bDayFx;
				if (!bDayFx) Hr.Why = TEXT("no smoke effect");
				St.Hearths.Add(Hr);
				if (bDayFx)
				{
					FRDCl26wSmoke Sm; Sm.Bld = B; Sm.Kind = Bd.Kind; Sm.State = Bd.State; Sm.Hearth = Hearth; Sm.At = Sa31; Sm.bTraced = bTraced;
					St.Smokes.Add(Sm);
				}
			}
		}

		// ---- 10. dust by day: in the sunlit alleys (a face out -X takes the noon sun), before the dusty trades' doors, round the carts
		{
			TArray<FVector> Taken;
			int32 NAlley = 0, NTrade = 0, NCart = 0;
			auto Dust = [&](const FVector& P0, int32 Bld, FName Cat) -> bool
			{
				const FVector P = OnGround(P0);
				for (const FVector& Q : Taken) if (FVector::Dist2D(Q, P) < 1000.f) return false;
				if (!S->Clutter26TileWhy(P, 0).IsEmpty()) return false;
				if (!Fx(Cat, TEXT("DustMotes26"), TEXT("Dust26"), P, Bld)) return false;
				Taken.Add(P);
				return true;
			};
			for (const FRDStreetFront26& F : Fronts)
				if (NAlley < 5 && F.bAlley && F.State == 0 && F.Out.X < -0.3f && FVector::Dist2D(F.A, F.B) > 250.f && Dust((F.A + F.B) * 0.5f + F.Out * 150.f, F.Bld, TEXT("dust_alley"))) ++NAlley;
			for (int32 B = 0; B < Nb && NTrade < 3; ++B)
			{
				const ARDSection::FTownBld& Bd = S->TownBlds[B];
				if (Bd.State != 0 || Bd.DoorSide < 0 || Bd.DoorSide > 3) continue;
				if (Bd.Kind != TK_Smithy && Bd.Kind != TK_Workshop && Bd.Kind != TK_Storehouse && Bd.Kind != TK_Warehouse && Bd.Kind != TK_Foundry) continue;
				const FVector Dv(RDCl26wDir4[Bd.DoorSide].X, RDCl26wDir4[Bd.DoorSide].Y, 0.f);
				if (Dust(S->LocalToWorld(Bd.DoorTile) + Dv * (M * 0.5f + 200.f), B, TEXT("dust_trade"))) ++NTrade;
			}
			for (int32 Li = 0; Li < C.Laid.Num() && NCart < 3; ++Li)
			{
				const FRDClutterLaid26& L = C.Laid[Li];
				if ((L.Kind != FName(TEXT("StreetCarts")) && L.Kind != FName(TEXT("StreetWagon"))) || L.Piece.ToString().StartsWith(TEXT("pile:"))) continue;
				if (Dust(L.At, -1, TEXT("dust_cart"))) ++NCart;
			}
		}

		// ---- 11. the ground painted at once
		St.VertsPainted = RDCl26wPaintAll(C, S, St.Paints);
		St.Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
		FString Sm;
		for (const auto& Kv : St.Count) Sm += FString::Printf(TEXT(" %s=%d"), *Kv.Key.ToString(), Kv.Value);
		UE_LOG(LogRDWear26, Log, TEXT("RDWEAR26 %s: wet %.2f, %d fronts (%s), %d decals (%d refused at the caps), %d mud circles (%d vertices), %d effects (%d smokes, %d smoked already), %d instances, %.1f ms:%s"),
			*C.TownName, St.Wet, St.Fronts, St.bFromStreets ? TEXT("the streets'") : TEXT("its own"), St.Decals.Num(), St.CapRefused, St.Paints.Num(), St.VertsPainted,
			St.Fxs.Num(), St.Smokes.Num(), St.SkippedSmoked, St.Insts.Num(), St.Ms, *Sm);
	}

	FRDClutterLayer26 GRDCl26wLayer(TEXT("wear"), 90, &RDCl26wWear);
}

// ================================================================================================ the tests' lines
TArray<FString> URDWear26Lib::GetWear26Lines(ARDDungeonGenerator* Gen)
{
	TArray<FString> Lines;
	const ARDClutter26* C = Gen ? Gen->Clutter26.Get() : nullptr;
	const FRDCl26wState* St = C ? RDCl26wFind(*C) : nullptr;
	int32 Fx = 0;
	if (St) Fx = St->Fxs.Num();
	Lines.Add(FString::Printf(TEXT("state|%s|%d|%.2f|%.2f|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d"), C ? *C->TownName : TEXT(""), RDWear26On() ? 1 : 0, St ? St->Wet : 0.f, St ? St->Ms : 0.0,
		St ? St->Fronts : 0, St && St->bFromStreets ? 1 : 0, St ? St->Decals.Num() : 0, St ? St->CapRefused : 0, St ? St->Paints.Num() : 0, St ? St->VertsPainted : 0, Fx,
		St ? St->Smokes.Num() : 0, St ? St->Hearths.Num() : 0, St ? St->SkippedSmoked : 0, St ? St->Insts.Num() : 0));
	if (!C || !St) return Lines;
	for (const FRDCl26wDecal& D : St->Decals)
	{
		if (!C->Decals.IsValidIndex(D.Index)) continue;
		const ARDClutter26::FDecal& Dc = C->Decals[D.Index];
		Lines.Add(FString::Printf(TEXT("decal|%s|%s|%.0f|%.0f|%.0f|%.2f|%.2f|%.2f|%.0f|%.0f|%d"), *D.Cat.ToString(), *Dc.Name.ToString(), Dc.At.X, Dc.At.Y, Dc.At.Z,
			Dc.Normal.X, Dc.Normal.Y, Dc.Normal.Z, Dc.Size, Dc.Depth, Dc.bShown ? 1 : 0));
	}
	for (const FRDCl26wPaint& P : St->Paints)
		Lines.Add(FString::Printf(TEXT("paint|%s|%.0f|%.0f|%.0f|%.2f"), *P.Cat.ToString(), P.At.X, P.At.Y, P.R, P.S));
	for (const FRDCl26wDoor& D : St->Doors)
		Lines.Add(FString::Printf(TEXT("door|%d|%.0f|%.0f|%.2f"), D.Bld, D.At.X, D.At.Y, D.S));
	for (const FRDCl26wFx& F : St->Fxs)
	{
		if (!C->Fxs.IsValidIndex(F.Index)) continue;
		const ARDClutter26::FFx& Fe = C->Fxs[F.Index];
		Lines.Add(FString::Printf(TEXT("fx|%s|%s|%.0f|%.0f|%.0f|%d|%d"), *F.Cat.ToString(), *Fe.Name.ToString(), Fe.At.X, Fe.At.Y, Fe.At.Z, F.Bld, Fe.bActive ? 1 : 0));
	}
	for (const FRDCl26wSmoke& Sm : St->Smokes)
		Lines.Add(FString::Printf(TEXT("smoke|%d|%s|%d|%d|%.0f|%.0f|%.0f|%d"), Sm.Bld, *RDTownKindName(Sm.Kind), (int32)Sm.State, (int32)Sm.Hearth, Sm.At.X, Sm.At.Y, Sm.At.Z, Sm.bTraced ? 1 : 0));
	for (const FRDCl26wHearth& Hh : St->Hearths)
		Lines.Add(FString::Printf(TEXT("hearth|%d|%s|%d|%s"), Hh.Bld, *RDTownKindName(Hh.Kind), Hh.bSmoked ? 1 : 0, *Hh.Why));
	for (const FRDCl26wInst& I : St->Insts)
	{
		if (!C->Laid.IsValidIndex(I.Laid) || C->Laid[I.Laid].Kind != I.Kind) continue;
		const FRDClutterLaid26& R = C->Laid[I.Laid];
		Lines.Add(FString::Printf(TEXT("inst|%s|%s|%.0f|%.0f|%.0f|%.0f|%d|%d"), *I.Kind.ToString(), *R.Piece.ToString(), R.At.X, R.At.Y, R.At.Z, R.R, R.bSolid ? 1 : 0, I.Bld));
	}
	for (const auto& Kv : St->Count) Lines.Add(FString::Printf(TEXT("count|%s|%d"), *Kv.Key.ToString(), Kv.Value));
	for (const auto& Kv : St->Refused) Lines.Add(FString::Printf(TEXT("refused|%s|%d"), *Kv.Key, Kv.Value));
	return Lines;
}

float URDWear26Lib::SampleGroundB26(ARDDungeonGenerator* Gen, FVector At, float Radius)
{
	ARDClutter26* C = Gen ? Gen->Clutter26.Get() : nullptr;
	ARDSection* S = C ? C->Section.Get() : (Gen ? Gen->GetSection(FIntPoint::ZeroValue) : nullptr);
	UProceduralMeshComponent* Gm = C ? RDCl26wGround(*C, S) : nullptr;
	if (!Gm && S)
	{
		TArray<UProceduralMeshComponent*> Pm; S->GetComponents(Pm);
		for (UProceduralMeshComponent* Pc : Pm) if (Pc && Pc->GetName().StartsWith(TEXT("TownGround"))) { Gm = Pc; break; }
	}
	if (!Gm) return -1.f;
	const FTransform Ct = Gm->GetComponentTransform();
	const FVector L = Ct.InverseTransformPosition(At);
	const float R = FMath::Max(Radius, 1.f) / FMath::Max((float)Ct.GetScale3D().X, 0.01f);
	float Best = -1.f;
	for (int32 Si = 0; Si < Gm->GetNumSections(); ++Si)
	{
		const FProcMeshSection* Sec = Gm->GetProcMeshSection(Si);
		if (!Sec) continue;
		for (const FProcMeshVertex& Pv : Sec->ProcVertexBuffer)
			if (FVector2D::Distance(FVector2D(Pv.Position.X, Pv.Position.Y), FVector2D(L.X, L.Y)) < R) Best = FMath::Max(Best, Pv.Color.B / 255.f);
	}
	return Best;
}
