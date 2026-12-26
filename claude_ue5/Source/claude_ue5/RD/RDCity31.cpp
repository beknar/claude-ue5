// The list of 2026-12-24 (docs/improvements31.txt: the cities' aesthetics), PR 6: one mechanism, by data, for Vel Morrath, Ashenreach,
// Graymourne and Kethrys Spire: the buildings' walls exchanged by name (CityFacing31), things put on them (CityDress31), set pieces in the
// town's free ground (CitySets31). Written by 984_cities31.py. Nothing here draws from the plan's own stream, so no home, no resident and no
// container moves; a set piece's tiles are blocked in the plan, before the plants, the crowd, the carts and the clutter are laid.
#include "RDCity31.h"
#include "RDSection.h"
#include "RDDungeonGenerator.h"
#include "RDTown.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDCity31, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarCity31(TEXT("rd.City31"), 15,
		TEXT("The list of 2026-12-24: the cities dressed after the user's pictures, a mask of towns: 1 Vel Morrath, 2 Ashenreach, 4 Graymourne, 8 Kethrys "
			"Spire (15: all four, the default); 0 the cities as before. Read as a town is built: leave it and come back"));
	TAutoConsoleVariable<float> CVarCityReach31(TEXT("rd.CityMove31M"), 90.f,
		TEXT("The list of 2026-12-24: the cities' moving parts (gears, pistons, ladles, floating stones) stand still farther than this from her, in metres (90)"));

	const FIntPoint C31Dir4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };

	float C31Share(uint32 Seed, uint32 Salt) { return (float)(HashCombine(GetTypeHash(Seed), GetTypeHash(Salt * 2654435761u)) % 100003u) / 100003.f; }

	bool C31Landmark(uint8 K) { return K == TK_Castle || K == TK_Cathedral || K == TK_Foundry || K == TK_Spire || K == TK_Research; }
}

// (PR 16: the first suspect of the cities' new looks' sparkle at night: MegaLights draws a few of a pixel's lights each frame by chance. These lights cast no
// shadow, so the renderer's own lighting draws each of them whole, every frame. Measured (n31z, n32b), it was not what sparkled: the haze behind the walls
// (rd.CityHazeNight31) and Lumen's rare bright rays (rd.NightRays31) were. Kept, its own gain not shown)
static TAutoConsoleVariable<int32> CVarDressLights31(TEXT("rd.DressLights31"), 1,
	TEXT("The list of 2026-12-24: the lights of the dressed cities' lanterns, lamps, furnaces and set pieces: drawn whole by the renderer's own lighting (1), through MegaLights as every light (2), none (0)"));

void ARDSection::CityLight31(UPointLightComponent* L)
{
	if (!L) return;
	CityLights31.Add(L); L->bAllowMegaLights = CVarDressLights31.GetValueOnGameThread() == 2 ? 1 : 0; L->MarkRenderStateDirty();
}

void ARDSection::TickCityLights31()
{
	const int32 Mode = FMath::Clamp(CVarDressLights31.GetValueOnGameThread(), 0, 2);
	if (Mode == CityLightsMode31) return;
	const bool bWasNone = CityLightsMode31 == 0; CityLightsMode31 = Mode;
	for (const TWeakObjectPtr<UPointLightComponent>& W : CityLights31)
		if (UPointLightComponent* L = W.Get())
		{
			L->bAllowMegaLights = Mode == 2 ? 1 : 0;
			// (hidden by the game's own flag: what is seen by distance and by day is the town's rule (RDList16d.cpp), on the visibility)
			if (Mode == 0 || bWasNone) L->SetHiddenInGame(Mode == 0);
			L->MarkRenderStateDirty();
		}
}

bool RDCity31On(int32 Plan) { return Plan >= 1 && Plan <= 4 && (CVarCity31.GetValueOnGameThread() & (1 << (Plan - 1))) != 0; }

FName RDCityFace31(const ARDDungeonGenerator* G, uint8 Kind, uint8 State, uint32 Seed, const TCHAR* Part, FName Was)
{
	if (!G || G->CityFacing31.Num() == 0 || State == 1 || !RDCity31On(G->TownPlan)) return Was;
	for (const FRDCityFacing31& F : G->CityFacing31)
	{
		if (F.Plan != G->TownPlan || F.Facings.Num() == 0 || (F.Kinds.Num() > 0 && !F.Kinds.Contains((int32)Kind))) continue;
		const int32 K = FMath::Min((int32)(C31Share(Seed, 31u) * F.Facings.Num()), F.Facings.Num() - 1);
		const FName Nm(*FString::Printf(TEXT("%s.%s"), *F.Facings[K].ToString(), Part));
		return G->Piece(Nm) ? Nm : Was;
	}
	return Was;
}

FName ARDSection::CityUp31(FName Piece, int32 Storey) const
{
	if (Storey <= 0 || !Generator || Generator->CityFacing31.Num() == 0 || !RDCity31On(Generator->TownPlan)) return Piece;
	const FName Up(*(Piece.ToString() + TEXT("Up")));
	return Generator->Piece(Up) ? Up : Piece;
}

// ================================================================================================ the buildings' dress
void ARDSection::CityDress31(int32 BI)
{
	const FTownBld& B = TownBlds[BI];
	if (!Generator || Generator->CityDress31.Num() == 0 || !RDCity31On(Generator->TownPlan) || B.State == 1 || C31Landmark(B.Kind)) return;
	const float M = Generator->TileSize, WH = 300.f;
	const int32 Nx = B.DoorSide < 2 ? B.Max.X - B.Min.X : B.Max.Y - B.Min.Y, Ny = B.DoorSide < 2 ? B.Max.Y - B.Min.Y : B.Max.X - B.Min.X;
	const float Hx = Nx * M * 0.5f, Hy = Ny * M * 0.5f, Yaw0 = TownBldYaw(B), Top = 2.f + B.Storeys * WH;
	const FVector Yw = FRotator(0, Yaw0, 0).RotateVector(FVector(0, 1, 0));
	const int32 DoorCell = B.DoorSide < 2 ? B.DoorTile.Y - B.Min.Y : B.DoorTile.X - B.Min.X;
	const int32 DoorK = (B.DoorSide < 2 ? Yw.Y : Yw.X) > 0.f ? DoorCell : Ny - 1 - DoorCell;
	const float DoorY = (DoorK + 0.5f) * M - Hy;
	float In_ = 0.f, Face = 0.f;
	WallDepth26(TownPiece(B, TEXT("Wall")), In_, Face);
	const bool bRidgeY = Ny >= Nx;
	// (a flat roof's "ridge" is the walls' top)
	const float HalfSpan = Generator->Piece(TownPiece(B, TEXT("FlatRoof"))) ? 0.f : (bRidgeY ? Hx : Hy), Ridge = Top + HalfSpan;
	const float RidgeYaw = Yaw0 + (bRidgeY ? 90.f : 0.f);          // (+X along the ridge)
	int32 DressIx = -1;
	for (const FRDCityDress31& D : Generator->CityDress31)
	{
		++DressIx;
		if (D.Plan != Generator->TownPlan || D.Pieces.Num() == 0 || (D.Kinds.Num() > 0 && !D.Kinds.Contains((int32)B.Kind))) continue;
		if ((B.State == 2 && !D.bBoarded) || B.Storeys < D.MinStoreys || C31Share(B.Seed, 101u + DressIx) >= D.Share) continue;
		const FName Nm = D.Pieces[FMath::Min((int32)(C31Share(B.Seed, 307u + DressIx) * D.Pieces.Num()), D.Pieces.Num() - 1)];
		const FRDPiece* P = Generator->Piece(Nm);
		if (!P) continue;
		const float Z = (D.bFromTop ? Top : 2.f) + D.Z;
		int32 Place = 0;
		// (P2: in the building's frame, cm; Yaw: the piece's front in the building's frame)
		auto Lay = [&](const FVector2D& P2, float ZAt, float Yaw, float Scale)
		{
			const FVector At = TownBldPoint(B, P2.X, P2.Y, ZAt);
			const FTransform T(FRotator(0, Yaw0 + Yaw, 0), At, FVector(Scale));
			if (!AddPiece(Nm, T, !D.bCollision)) return;
			FCityLaid31 L; L.Bld = BI; L.Piece = Nm; L.At = At; L.Yaw = Yaw0 + Yaw; L.Scale = Scale; L.How = D.At; CityLaid31.Add(L);
			if (D.Candelas > 0.f)
				if (UPointLightComponent* Li = AddLight(T.TransformPosition(D.LightAt), D.Color, D.Candelas, D.Radius, false, 0.12f))
				{ Li->SetAttenuationRadius(D.Radius); Li->MaxDrawDistance = 6000.f; Li->MaxDistanceFadeRange = 1200.f; CityLight31(Li); }
		};
		struct FSide { FVector2D Out; float Yaw, Half, Off; };
		const FSide Sides[4] = { { FVector2D(1, 0), 0.f, Hy, Hx }, { FVector2D(-1, 0), 180.f, Hy, Hx }, { FVector2D(0, 1), 90.f, Hx, Hy }, { FVector2D(0, -1), -90.f, Hx, Hy } };
		if (D.At == TEXT("front") || D.At == TEXT("walls"))
		{
			for (int32 Si = 0; Si < (D.At == TEXT("front") ? 1 : 4); ++Si)
			{
				const FSide& S = Sides[Si];
				const FVector2D Al(-S.Out.Y, S.Out.X);
				const int32 Bays = FMath::RoundToInt(2.f * S.Half / M);
				for (int32 K = 1; K < Bays; ++K, ++Place)
				{
					const float A = K * M - S.Half;
					// (the door's own bay: its sign hangs at its +Y side, 140 cm from its middle; nothing 1.9 m or nearer to the door's middle)
					if (Si == 0 && FMath::Abs(A * Al.Y - DoorY) < 190.f) continue;
					if (C31Share(B.Seed, 1009u + DressIx * 97u + Place) >= D.Fill) continue;
					Lay(S.Out * (S.Off + Face + D.Out) + Al * A, Z, S.Yaw, D.Scale);
				}
			}
		}
		else if (D.At == TEXT("cornice"))
		{
			for (const FSide& S : Sides)
			{
				const FVector2D Al(-S.Out.Y, S.Out.X);
				const int32 Bays = FMath::RoundToInt(2.f * S.Half / M);
				for (int32 K = 0; K < Bays; ++K)
				{
					const float A = (K + 0.5f) * M - S.Half;
					// (a plinth or a low band never across the door)
					if (&S == &Sides[0] && Z < 240.f && FMath::Abs(A * Al.Y - DoorY) < 100.f) continue;
					Lay(S.Out * (S.Off + Face + D.Out) + Al * A, Z, S.Yaw, D.Scale);
				}
			}
		}
		else if (D.At == TEXT("window"))
		{
			// (under each ground storey's window: Z the sill's height)
			const FTransform Bf(FRotator(0, Yaw0, 0), TownBldPoint(B, 0.f, 0.f, 0.f));
			for (const FTownWin16& Wn : TownWindows16)
			{
				if (Wn.Bld != BI) continue;
				const FVector L = Bf.InverseTransformPosition(Wn.Xf.GetLocation());
				if (L.Z > 100.f || C31Share(B.Seed, 1009u + DressIx * 97u + (Place++)) >= D.Fill) continue;
				const FVector2D O2 = FMath::Abs(FMath::Abs(L.X) - Hx) < 5.f ? FVector2D(FMath::Sign(L.X), 0) : FVector2D(0, FMath::Sign(L.Y));
				Lay(FVector2D(L) + O2 * (Face + D.Out), Z, O2.X > 0.5f ? 0.f : O2.X < -0.5f ? 180.f : O2.Y > 0.f ? 90.f : -90.f, D.Scale);
			}
		}
		else if (D.At == TEXT("door")) Lay(FVector2D(Hx + Face + D.Out, DoorY), Z, 0.f, D.Scale);
		else if (D.At == TEXT("doorsides"))
		{
			for (const float Sd : { -1.f, 1.f })
				if (FMath::Abs(DoorY + Sd * 165.f) < Hy) Lay(FVector2D(Hx + Face + D.Out, DoorY + Sd * 165.f), Z, 0.f, D.Scale);
		}
		else if (D.At == TEXT("corner"))
		{
			for (const float Sx : { -1.f, 1.f })
				for (const float Sy : { -1.f, 1.f }) Lay(FVector2D(Sx * (Hx + D.Out), Sy * (Hy + D.Out)), Z, Sx > 0 ? (Sy > 0 ? 45.f : -45.f) : (Sy > 0 ? 135.f : -135.f), D.Scale);
		}
		else if (D.At == TEXT("ridge")) Lay(FVector2D::ZeroVector, Ridge + D.Z, RidgeYaw - Yaw0, D.Scale);
		else if (D.At == TEXT("gable"))
		{
			const float HL = (bRidgeY ? Hy : Hx) + D.Out;
			for (const float Sd : { -1.f, 1.f }) Lay(bRidgeY ? FVector2D(0, Sd * HL) : FVector2D(Sd * HL, 0), Ridge + D.Z, RidgeYaw - Yaw0 + (Sd < 0 ? 180.f : 0.f), D.Scale);
		}
		else if (D.At == TEXT("eave"))
			Lay(FVector2D::ZeroVector, Top + D.Z, 0.f, D.FitWidth > 1.f ? D.FitShare * 2.f * FMath::Min(Hx, Hy) / D.FitWidth : D.Scale);
	}
}

// ================================================================================================ a facing's flat roof
void ARDSection::CityRoof31(int32 BI, float Top)
{
	const FTownBld& B = TownBlds[BI];
	const float M = Generator->TileSize, Yaw0 = TownBldYaw(B);
	const int32 Nx = B.DoorSide < 2 ? B.Max.X - B.Min.X : B.Max.Y - B.Min.Y, Ny = B.DoorSide < 2 ? B.Max.Y - B.Min.Y : B.Max.X - B.Min.X;
	const float Hx = Nx * M * 0.5f, Hy = Ny * M * 0.5f;
	const FName Rf = TownPiece(B, TEXT("FlatRoof")), Pa = TownPiece(B, TEXT("Parapet")), Pc_ = TownPiece(B, TEXT("ParapetCorner"));
	for (int32 I = 0; I < Nx; ++I)
		for (int32 J = 0; J < Ny; ++J) AddPieceAt(Rf, TownBldPoint(B, (I + 0.5f) * M - Hx, (J + 0.5f) * M - Hy, Top), Yaw0);
	struct FSide { FVector2D Out; float Yaw, Half, Off; };
	const FSide Sides[4] = { { FVector2D(1, 0), 0.f, Hy, Hx }, { FVector2D(-1, 0), 180.f, Hy, Hx }, { FVector2D(0, 1), 90.f, Hx, Hy }, { FVector2D(0, -1), -90.f, Hx, Hy } };
	if (Generator->Piece(Pa))
		for (const FSide& S : Sides)
		{
			const FVector2D Al(-S.Out.Y, S.Out.X);
			for (int32 K = 0; K < FMath::RoundToInt(2.f * S.Half / M); ++K)
			{
				const FVector2D P = S.Out * S.Off + Al * ((K + 0.5f) * M - S.Half);
				AddPieceAt(Pa, TownBldPoint(B, P.X, P.Y, Top), Yaw0 + S.Yaw);
			}
		}
	if (Generator->Piece(Pc_))
		for (const float Sx : { -1.f, 1.f }) for (const float Sy : { -1.f, 1.f }) AddPieceAt(Pc_, TownBldPoint(B, Sx * Hx, Sy * Hy, Top), Yaw0);
}

// ================================================================================================ the set pieces: planned
void ARDSection::PlanCity31()
{
	CitySets31Laid.Reset(); CityLaid31.Reset(); CityMovers31.Reset(); CityWhy31.Reset(); CitySkyGlow31 = -1.f; CityLights31.Reset(); CityLightsMode31 = -1;
	if (!Generator || Generator->CitySets31.Num() == 0 || !RDCity31On(Generator->TownPlan)) return;
	const double T0 = FPlatformTime::Seconds();
	const float M = Generator->TileSize;
	const int32 Side = N;
	const FVector Mid = Stall17Mid, Ua = Stall17Ua, Va = Stall17Va;
	// the tiles nothing may stand on: a road (the lane inside the wall too), a building, blocked, the square, a tile and more round every way
	// out of a building, round every spot and post
	TArray<uint8> Bad; Bad.Init(0, Side * Side);
	for (int32 X = 0; X < Side; ++X)
		for (int32 Y = 0; Y < Side; ++Y)
		{
			const FIntPoint T(X, Y); const int32 I = Idx(T);
			const FVector W = TileWorld(T);
			Bad[I] = Owner[I] != 1000 || Type[I] != 2 || Blocked[I] || TownRoadMask[I] != 0 || TownSquare.Contains(T) || TownHarbour.Contains(T) || !InsideTownBorder(FVector2D(W)) || TownBorderDist(FVector2D(W)) < 1.4f * M;
		}
	auto Mark = [&](const FVector& At, float R)
	{
		const FIntPoint A = WorldToLocal(At - FVector(R, R, 0)), C = WorldToLocal(At + FVector(R, R, 0));
		for (int32 X = A.X; X <= C.X; ++X) for (int32 Y = A.Y; Y <= C.Y; ++Y) if (In(FIntPoint(X, Y))) Bad[Idx(FIntPoint(X, Y))] = 1;
	};
	for (const FTownBld& B : TownBlds)
	{
		const FIntPoint O = B.DoorTile + C31Dir4[B.DoorSide];
		for (int32 K = 0; K < 3; ++K) Mark(TileWorld(O + C31Dir4[B.DoorSide] * K), 1.1f * M);
	}
	for (const FTownSpot& S : TownSpots) Mark(S.At, S.Kind == TS_Forge || S.Kind == TS_Anvil || S.Kind == TS_Mill || S.Kind == TS_Stable ? 700.f : S.Kind == TS_Graveyard ? 1400.f : S.Kind == TS_Lamp || S.Kind == TS_Grave ? 170.f : 380.f);
	for (const FTownPost& P : TownPosts) Mark(P.At, 160.f);
	if (TownGateOut.SizeSquared() > 0.1f) Mark(GateIn31(), 900.f);
	int32 Lm = -1;
	for (int32 I = 0; I < TownBlds.Num(); ++I) if (C31Landmark(TownBlds[I].Kind) || TownBlds[I].Kind == TK_SluiceHouse) { Lm = I; break; }
	const FVector LmMid = Lm >= 0 ? (TileWorld(TownBlds[Lm].Min) + TileWorld(TownBlds[Lm].Max - FIntPoint(1, 1))) * 0.5f : Mid;
	// how many ways out are reached from the square with the tiles blocked now
	auto Reached = [&]()
	{
		TArray<uint8> Seen; Seen.Init(0, Side * Side);
		TArray<FIntPoint> Q; const FIntPoint S0 = WorldToLocal(Mid - Ua * 900.f);
		auto Walk = [&](const FIntPoint& T) { return In(T) && Type[Idx(T)] == 2 && !Blocked[Idx(T)] && Owner[Idx(T)] == 1000; };
		FIntPoint S = S0;
		for (int32 R = 0; R < 12 && !Walk(S); ++R) for (int32 K = 0; K < 4 && !Walk(S); ++K) S = S0 + C31Dir4[K] * R;
		if (!Walk(S)) return -1;
		Q.Add(S); Seen[Idx(S)] = 1;
		for (int32 H = 0; H < Q.Num(); ++H) for (const FIntPoint& D : C31Dir4) { const FIntPoint T = Q[H] + D; if (Walk(T) && !Seen[Idx(T)]) { Seen[Idx(T)] = 1; Q.Add(T); } }
		int32 Out = 0;
		for (const FTownBld& B : TownBlds) { const FIntPoint O = B.DoorTile + C31Dir4[B.DoorSide]; Out += In(O) && Seen[Idx(O)]; }
		return Out;
	};
	const int32 Ways0 = Reached();
	// (no open tile by the square to walk from: what would cut a way cannot be told, and nothing is laid)
	if (Ways0 < 0) { UE_LOG(LogRDCity31, Warning, TEXT("RDCITY31 plan %d: no open ground by the square, no set pieces"), Generator->TownPlan); return; }
	TArray<int32> Sum; Sum.Init(0, (Side + 1) * (Side + 1));
	auto Resum = [&]() { for (int32 X = 0; X < Side; ++X) for (int32 Y = 0; Y < Side; ++Y) Sum[(X + 1) * (Side + 1) + Y + 1] = Sum[X * (Side + 1) + Y + 1] + Sum[(X + 1) * (Side + 1) + Y] - Sum[X * (Side + 1) + Y] + Bad[Idx(FIntPoint(X, Y))]; };
	auto Clear = [&](const FIntRect& R) { return R.Min.X >= 0 && R.Min.Y >= 0 && R.Max.X <= Side && R.Max.Y <= Side && Sum[R.Max.X * (Side + 1) + R.Max.Y] - Sum[R.Min.X * (Side + 1) + R.Max.Y] - Sum[R.Max.X * (Side + 1) + R.Min.Y] + Sum[R.Min.X * (Side + 1) + R.Min.Y] == 0; };
	Resum();
	for (int32 Si = 0; Si < Generator->CitySets31.Num(); ++Si)
	{
		const FRDCitySet31& D = Generator->CitySets31[Si];
		if (D.Plan != Generator->TownPlan || D.Pieces.Num() == 0) continue;
		FRandomStream Hr((int32)HashCombine((uint32)Seed, GetTypeHash(D.Id.ToString())));
		int32 Made = 0, Cut = 0;
		TArray<FVector> Own;
		if (D.Where == TEXT("over"))
		{
			// across a straight street: its two posts' tiles beside the street, clear; the piece stretched to the street's width
			struct FC { FVector At; float Yaw, W, Sc; FIntPoint A, B; };
			TArray<FC> Cs;
			for (const FIntRect& Rr : TownRoads)
			{
				const bool bX = Rr.Width() >= Rr.Height();
				const int32 L0 = bX ? Rr.Min.X : Rr.Min.Y, L1 = bX ? Rr.Max.X : Rr.Max.Y;
				if (L1 - L0 < 8) continue;
				for (int32 A = L0 + 3; A < L1 - 3; ++A)
				{
					const FIntPoint Pa = bX ? FIntPoint(A, Rr.Min.Y - 1) : FIntPoint(Rr.Min.X - 1, A), Pb = bX ? FIntPoint(A, Rr.Max.Y) : FIntPoint(Rr.Max.X, A);
					if (!In(Pa) || !In(Pb) || Bad[Idx(Pa)] || Bad[Idx(Pb)]) continue;
					FC C; C.A = Pa; C.B = Pb; C.At = (TileWorld(Pa) + TileWorld(Pb)) * 0.5f; C.Yaw = bX ? 0.f : 90.f; C.W = FVector::Dist2D(TileWorld(Pa), TileWorld(Pb));
					C.Sc = FMath::Abs(FVector::DotProduct(C.At - Mid, Va)) * 0.4f + FVector::Dist2D(C.At, Mid) * 0.2f + Hr.FRandRange(0.f, 1500.f);
					Cs.Add(C);
				}
			}
			Cs.Sort([](const FC& A, const FC& B) { return A.Sc < B.Sc; });
			int32 Asked = 0;
			for (const FC& C : Cs)
			{
				if (Made >= D.Count || Asked > 60) break;
				const float St = C.W / FMath::Max(100.f, (float)D.Size.Y);
				if (St < 0.7f || St > 1.45f) { ++Cut; continue; }
				bool bNear = false; for (const FVector& O : Own) bNear |= FVector::Dist2D(O, C.At) < D.Apart;
				if (bNear) continue;
				FCitySetLaid31 L; L.Spec = Si; L.Piece = D.Pieces[Made % D.Pieces.Num()]; L.At = C.At; L.Yaw = C.Yaw; L.Scale = FVector(1.f, St, 1.f); L.Tiles = FIntRect(C.A, C.A + FIntPoint(1, 1)); L.Tiles2 = FIntRect(C.B, C.B + FIntPoint(1, 1));
				Blocked[Idx(C.A)] = Blocked[Idx(C.B)] = 1; ++Asked;
				if (Reached() < Ways0) { Blocked[Idx(C.A)] = Blocked[Idx(C.B)] = 0; ++Cut; continue; }
				Bad[Idx(C.A)] = Bad[Idx(C.B)] = 1; CitySets31Laid.Add(L); Own.Add(C.At); ++Made;
			}
			Resum();
		}
		else
		{
			const int32 Td = FMath::Max(1, FMath::CeilToInt((D.Size.X - 20.f) / M)), Tw = FMath::Max(1, FMath::CeilToInt((D.Size.Y - 20.f) / M));
			struct FC { float Sc; FIntRect R; int32 Dir; };
			TArray<FC> Cs;
			for (int32 Dir = 0; Dir < 4; ++Dir)          // (its front's way)
			{
				const FIntPoint F = C31Dir4[Dir]; const int32 Wx = Dir < 2 ? Td : Tw, Wy = Dir < 2 ? Tw : Td;
				for (int32 X = 0; X + Wx <= Side; ++X)
					for (int32 Y = 0; Y + Wy <= Side; ++Y)
					{
						const FIntRect R(X, Y, X + Wx, Y + Wy);
						if (!Clear(R)) continue;
						const FVector C = (TileWorld(R.Min) + TileWorld(R.Max - FIntPoint(1, 1))) * 0.5f, Fr(F.X, F.Y, 0.f);
						const FVector Rel = C - Mid;
						const float U = FVector::DotProduct(Rel, Ua), V = FVector::DotProduct(Rel, Va), Dl = FVector::Dist2D(C, LmMid);
						float Sc = 0.f; FVector To = Mid - C;
						if (D.Where == TEXT("main")) { if (U > 0.f) continue; To = Va * (V > 0.f ? -1.f : 1.f); Sc = FMath::Abs(V); }
						else if (D.Where == TEXT("wall")) Sc = TownBorderDist(FVector2D(C)) * 1.4f;
						else if (D.Where == TEXT("behind")) { if (FVector::DotProduct(C - LmMid, Ua) < 0.f) continue; Sc = Dl + FMath::Abs(FVector::DotProduct(C - LmMid, Va)) * 0.6f; To = LmMid - C; }
						else if (D.Where == TEXT("flank")) { Sc = Dl; To = Mid - C; if (FMath::Abs(FVector::DotProduct(To, Ua)) > FMath::Abs(FVector::DotProduct(To, Va)) * 3.f) Sc += 600.f; }
						else if (D.Where == TEXT("quay")) { if (TownHarbour.Area() <= 0) continue; const FIntPoint Tc = WorldToLocal(C); const int32 Qx = FMath::Clamp(Tc.X, TownHarbour.Min.X, TownHarbour.Max.X - 1), Qy = FMath::Clamp(Tc.Y, TownHarbour.Min.Y, TownHarbour.Max.Y - 1); To = TileWorld(FIntPoint(Qx, Qy)) - C; Sc = To.Size2D(); }
						else if (D.Where == TEXT("open")) { const FIntRect Rb(R.Min - FIntPoint(2, 2), R.Max + FIntPoint(2, 2)); Sc = (Clear(Rb) ? 0.f : 4000.f) + Rel.Size2D() * 0.35f; }
						else Sc = Rel.Size2D();
						// (its front looks the way of what it stands by, and has a tile of open ground before it)
						Sc += 500.f * (1.f - FVector::DotProduct(To.GetSafeNormal2D(), Fr));
						const FIntPoint Ahead = WorldToLocal(C + Fr * ((Dir < 2 ? Wx : Wy) * 0.5f + 0.6f) * M);
						if (!In(Ahead) || Type[Idx(Ahead)] != 2 || Owner[Idx(Ahead)] != 1000) Sc += 2500.f;
						Sc += C31Share((uint32)(X * 4096 + Y), (uint32)Seed ^ (uint32)Si) * 350.f;
						Cs.Add({ Sc, R, Dir });
					}
			}
			Cs.Sort([](const FC& A, const FC& B) { return A.Sc < B.Sc; });
			int32 Tries = 0;
			for (const FC& C : Cs)
			{
				if (Made >= D.Count || Tries > 60) break;
				if (!Clear(C.R)) continue;
				const FVector At = (TileWorld(C.R.Min) + TileWorld(C.R.Max - FIntPoint(1, 1))) * 0.5f;
				bool bNear = false; for (const FVector& O : Own) bNear |= FVector::Dist2D(O, At) < D.Apart;
				if (bNear) continue;
				++Tries;
				auto Set = [&](uint8 V) { for (int32 X = C.R.Min.X; X < C.R.Max.X; ++X) for (int32 Y = C.R.Min.Y; Y < C.R.Max.Y; ++Y) Blocked[Idx(FIntPoint(X, Y))] = V; };
				Set(1);
				if (Reached() < Ways0) { Set(0); ++Cut; continue; }
				for (int32 X = C.R.Min.X - 1; X <= C.R.Max.X; ++X) for (int32 Y = C.R.Min.Y - 1; Y <= C.R.Max.Y; ++Y) if (In(FIntPoint(X, Y))) Bad[Idx(FIntPoint(X, Y))] = 1;
				Resum();
				FCitySetLaid31 L; L.Spec = Si; L.Piece = D.Pieces[Made % D.Pieces.Num()]; L.At = At; L.Yaw = FVector(C31Dir4[C.Dir].X, C31Dir4[C.Dir].Y, 0).Rotation().Yaw; L.Tiles = C.R;
				CitySets31Laid.Add(L); Own.Add(At); ++Made;
			}
			if (Made < D.Count) CityWhy31.Add(FString::Printf(TEXT("%s: %d of %d (%d x %d tiles, %d places clear, %d would cut a way)"), *D.Id.ToString(), Made, D.Count, Td, Tw, Cs.Num(), Cut));
		}
		if (D.Where == TEXT("over") && Made < D.Count) CityWhy31.Add(FString::Printf(TEXT("%s: %d of %d over the streets (%d refused)"), *D.Id.ToString(), Made, D.Count, Cut));
	}
	for (const FString& W : CityWhy31) UE_LOG(LogRDCity31, Log, TEXT("RDCITY31 short: %s"), *W);
	UE_LOG(LogRDCity31, Log, TEXT("RDCITY31 plan %d: %d set pieces, %d ways out reached of %d, %.0f ms"), Generator->TownPlan, CitySets31Laid.Num(), Ways0, TownBlds.Num(), (FPlatformTime::Seconds() - T0) * 1000.0);
}

// ================================================================================================ the set pieces: laid, moved
void ARDSection::LayCity31()
{
	const bool Lift0 = bTownLiftOn; bTownLiftOn = true; ON_SCOPE_EXIT { bTownLiftOn = Lift0; };
	const UWorld* W = GetWorld(); const bool bPlay = W && W->IsGameWorld();
	for (int32 Li = 0; Li < CitySets31Laid.Num(); ++Li)
	{
		const FCitySetLaid31& L = CitySets31Laid[Li];
		if (!Generator->CitySets31.IsValidIndex(L.Spec)) continue;
		const FRDCitySet31& D = Generator->CitySets31[L.Spec];
		const FTransform T(FRotator(0, L.Yaw, 0), L.At + FVector(0, 0, 2.f), L.Scale);
		AddPiece(L.Piece, T, !D.bCollision);
		const float Lz = TownLiftAt(FVector2D(L.At));
		for (const FRDCityPart31& P : D.Parts)
		{
			const FTransform At = P.Xf * T;
			if (!P.Motion.IsNone())
			{
				if (!bPlay || !bBuildInteractive) continue;
				const FRDPiece* Pc_ = Generator->Piece(P.Piece);
				if (!Pc_ || !Pc_->Mesh) continue;
				FCityMover31 Mv; Mv.Base = At; Mv.Base.AddToTranslation(FVector(0, 0, Lz)); Mv.Set = Li; Mv.Motion = P.Motion; Mv.Axis = P.Axis.GetSafeNormal(); Mv.Speed = P.Speed; Mv.Amp = P.Amp; Mv.Phase = C31Share((uint32)Li, 77u);          // (one phase a set: its spins by the time (TickCity31), so meshing gears stay meshed)
				USceneComponent* Pv = AddPivot(RootComponent, FTransform::Identity);
				Pv->SetWorldTransform(Mv.Base);
				UStaticMeshComponent* C = AddMesh(Pv, Pc_->Mesh, Pc_->Adjust, false);
				if (Pc_->Material) for (int32 K = 0; K < C->GetNumMaterials(); ++K) C->SetMaterial(K, Pc_->Material);
				C->SetVisibleInRayTracing(false); C->SetCachedMaxDrawDistance(20000.f);
				Mv.Pivot = Pv; CityMovers31.Add(Mv);
			}
			else if (!P.Piece.IsNone()) AddPiece(P.Piece, At, !D.bCollision);
			if (P.Candelas > 0.f)
				if (UPointLightComponent* Lt = AddLight(At.GetLocation() + FVector(0, 0, Lz), P.Color, P.Candelas, P.Radius, false, 0.1f)) { Lt->MaxDrawDistance = 9000.f; Lt->MaxDistanceFadeRange = 1500.f; CityLight31(Lt); }
			if (P.Fx && bPlay && bBuildInteractive)
			{
				UNiagaraComponent* Nc = NewObject<UNiagaraComponent>(this, NAME_None, RF_Transient);
				Nc->ComponentTags.Add(TEXT("RDInteractive")); Nc->SetAsset(P.Fx); Nc->bAutoActivate = false; Nc->SetupAttachment(RootComponent); Nc->RegisterComponent(); AddInstanceComponent(Nc);
				Nc->SetWorldTransform(FTransform(At.GetRotation(), At.GetLocation() + FVector(0, 0, Lz), At.GetScale3D())); Nc->SetCastShadow(false);
				FCityMover31 Mv; Mv.Fx = Nc; Mv.Base = Nc->GetComponentTransform(); Mv.Set = Li; Mv.Amp = P.FxReach; CityMovers31.Add(Mv);
			}
		}
	}
	// (the sky over the landmark: on its tower's axis, which stands over its second room, as RDMage.cpp's)
	const FRDCitySky31* Sky = bPlay && bBuildInteractive && RDCity31On(Generator->TownPlan) ? Generator->CitySky31.FindByPredicate([this](const FRDCitySky31& Q) { return Q.Plan == Generator->TownPlan; }) : nullptr;
	const int32 Lm = Sky ? TownBlds.IndexOfByPredicate([](const FTownBld& B) { return C31Landmark(B.Kind); }) : -1;
	if (Lm >= 0)
	{
		const FTownBld& B = TownBlds[Lm]; const int32 Rm = B.Rooms.Num() > 1 ? B.Rooms[1] : B.Rooms.Num() > 0 ? B.Rooms[0] : -1;
		const FIntPoint A = Rm >= 0 ? Rooms[Rm].Min : B.Min, C_ = Rm >= 0 ? Rooms[Rm].Max : B.Max;
		const FTransform T(FRotator::ZeroRotator, (TileWorld(A) + TileWorld(C_ - FIntPoint(1, 1))) * 0.5f);
		for (const FRDCityPart31& P : Sky->Parts)
		{
			const FRDPiece* Pc_ = Generator->Piece(P.Piece);
			if (!Pc_ || !Pc_->Mesh) continue;
			FCityMover31 Mv; Mv.bSky = true; Mv.Base = P.Xf * T; Mv.Motion = P.Motion; Mv.Axis = P.Axis.GetSafeNormal(); Mv.Speed = P.Speed; Mv.Amp = P.Amp;
			USceneComponent* Pv = AddPivot(RootComponent, FTransform::Identity); Pv->SetWorldTransform(Mv.Base);
			UStaticMeshComponent* C = AddMesh(Pv, Pc_->Mesh, Pc_->Adjust, false);
			C->SetCastShadow(false); C->SetVisibleInRayTracing(false); C->SetAffectDistanceFieldLighting(false); C->SetAffectDynamicIndirectLighting(false); C->SetReceivesDecals(false); C->bNeverDistanceCull = true; C->MarkRenderStateDirty();
			for (int32 K = 0; K < C->GetNumMaterials(); ++K) if (UMaterialInstanceDynamic* Md = C->CreateDynamicMaterialInstance(K)) Mv.Mids.Add(Md);
			Mv.Pivot = Pv; CityMovers31.Add(Mv);
		}
	}
}

void ARDSection::TickCity31(float Dt, float Now, const FVector& Her)
{
	const float Reach = FMath::Max(1.f, CVarCityReach31.GetValueOnGameThread()) * 100.f;
	// (the sky's light: full at night, a fifth of it at noon; set when it has moved a fiftieth)
	const float Glow = Generator ? FMath::Lerp(1.f, 0.2f, FMath::Clamp(Generator->DayLight, 0.f, 1.f)) : 1.f;
	const bool bGlow = FMath::Abs(Glow - CitySkyGlow31) > 0.02f;
	if (bGlow) CitySkyGlow31 = Glow;
	for (FCityMover31& M : CityMovers31)
	{
		const float D2 = FVector::DistSquared(M.Base.GetLocation(), Her);
		if (UNiagaraComponent* Nc = M.Fx.Get())
		{
			const bool bWant = D2 < FMath::Square(M.Amp);
			if (bWant != Nc->IsActive()) { if (bWant) Nc->Activate(true); else Nc->Deactivate(); }
			continue;
		}
		USceneComponent* C = M.Pivot.Get();
		if (M.bSky && bGlow) for (const TWeakObjectPtr<UMaterialInstanceDynamic>& Md : M.Mids) if (Md.IsValid()) Md->SetScalarParameterValue(TEXT("Light"), Glow);
		if (!C || (!M.bSky && D2 > Reach * Reach)) continue;
		FTransform T = M.Base;
		const float Turn = FMath::Frac(Now * M.Speed / 60.f + M.Phase);          // (a turn of the slow ones: 0 to 1)
		if (M.Motion == TEXT("spin")) T.SetRotation(T.GetRotation() * FQuat(M.Axis, FMath::DegreesToRadians(FMath::Fmod((Now + M.Phase * 60.f) * M.Speed, 360.f))));
		else if (M.Motion == TEXT("rock")) T.SetRotation(T.GetRotation() * FQuat(M.Axis, FMath::DegreesToRadians(M.Amp * FMath::Sin(Turn * 2.f * UE_PI))));
		else if (M.Motion == TEXT("slide")) T.AddToTranslation(T.GetRotation().RotateVector(M.Axis) * M.Amp * FMath::Sin(Turn * 2.f * UE_PI));
		else
		{
			// (the ladle's turn: tipped over a tenth of it, held, back; the stream while it is tipped more than half)
			const float Tip = FMath::SmoothStep(0.30f, 0.42f, Turn) * (1.f - FMath::SmoothStep(0.66f, 0.78f, Turn));
			if (M.Motion == TEXT("pour")) T.SetRotation(T.GetRotation() * FQuat(M.Axis, FMath::DegreesToRadians(M.Amp * Tip)));
			else if (M.Motion == TEXT("stream"))
			{
				const float Grow = FMath::SmoothStep(0.55f, 0.95f, Tip);
				if (C->IsVisible() != (Grow > 0.02f)) C->SetVisibility(Grow > 0.02f, true);
				T.SetScale3D(T.GetScale3D() * FVector(FMath::Max(0.05f, Grow), FMath::Max(0.05f, Grow), 1.f));
			}
		}
		C->SetWorldTransform(T);
	}
}

bool ARDSection::StackOf31(int32 BI, FVector& Top) const
{
	for (const FCityLaid31& L : CityLaid31)
	{
		if (L.Bld != BI) continue;
		const FString Nm = L.Piece.ToString();
		if (!Nm.Contains(TEXT("Chimney")) && !Nm.Contains(TEXT("Stack")) && !Nm.Contains(TEXT("StovePipe"))) continue;
		const FRDPiece* P = Generator ? Generator->Piece(L.Piece) : nullptr;
		Top = L.At + FVector(0, 0, P ? (float)P->Size.Z * L.Scale : 300.f);
		return true;
	}
	return false;
}

float ARDSection::RoofOff31(int32 BI, float HalfSpan) const
{
	const FTownBld& B = TownBlds[BI];
	if (!Generator || RDCityFace31(Generator, B.Kind, B.State, B.Seed, TEXT("Wall"), NAME_None).IsNone()) return 0.f;
	if (Generator->Piece(RDCityFace31(Generator, B.Kind, B.State, B.Seed, TEXT("FlatRoof"), NAME_None))) return -HalfSpan;
	const FRDPiece* Rf = Generator->Piece(RDCityFace31(Generator, B.Kind, B.State, B.Seed, TEXT("Roof"), NAME_None));
	return Rf && Rf->Mesh ? FMath::Max(0.f, (float)(Rf->Mesh->GetBoundingBox().Max.Z * Rf->Adjust.GetScale3D().Z + Rf->Adjust.GetLocation().Z) - Generator->TileSize) : 0.f;
}

FVector ARDSection::GateIn31() const { return TownGate + TownGateOut * -450.f; }

// ================================================================================================ the tests
TArray<FString> ARDSection::City31Lines() const
{
	TArray<FString> Out;
	const ARDSection* S = this; const ARDDungeonGenerator* G = Generator;
	if (!G) return Out;
	Out.Add(FString::Printf(TEXT("town|%d|%d|%d|%d|%d|%d"), G->TownPlan, CVarCity31.GetValueOnGameThread(), S->CitySets31Laid.Num(), S->CityLaid31.Num(), S->CityMovers31.Num(), S->NumLights));
	for (const FString& W : S->CityWhy31) Out.Add(TEXT("short|") + W);
	if (!PorchOut31.IsNearlyZero()) Out.Add(FString::Printf(TEXT("porch|%.0f|%.0f|%.0f|%.0f"), PorchAt31.X, PorchAt31.Y, PorchAt31.Z, PorchOut31.Rotation().Yaw));
	for (const ARDSection::FCitySetLaid31& L : S->CitySets31Laid)
	{
		const FRDCitySet31* D = G->CitySets31.IsValidIndex(L.Spec) ? &G->CitySets31[L.Spec] : nullptr;
		Out.Add(FString::Printf(TEXT("set|%s|%s|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.2f|%s"), D ? *D->Id.ToString() : TEXT("?"), *L.Piece.ToString(), L.At.X, L.At.Y, L.At.Z + S->TownLiftAt(FVector2D(L.At)), L.Yaw,
			D ? D->Size.X : 0.0, D ? D->Size.Y : 0.0, L.Scale.Y, D ? *D->Where.ToString() : TEXT("?")));
	}
	for (const ARDSection::FCityLaid31& L : S->CityLaid31)
		Out.Add(FString::Printf(TEXT("dress|%d|%s|%s|%.0f|%.0f|%.0f|%.0f|%.2f|%s"), L.Bld, *RDTownKindName(S->TownBlds[L.Bld].Kind), *L.Piece.ToString(), L.At.X, L.At.Y, L.At.Z, L.Yaw, L.Scale, *L.How.ToString()));
	// (what must not move with the switch: the buildings, their doors, the people's posts, the containers)
	for (int32 I = 0; I < S->TownBlds.Num(); ++I)
	{
		const ARDSection::FTownBld& B = S->TownBlds[I];
		Out.Add(FString::Printf(TEXT("bld|%d|%s|%d|%d|%d|%d|%d|%d|%d|%d|%d|%s"), I, *RDTownKindName(B.Kind), B.Min.X, B.Min.Y, B.Max.X, B.Max.Y, B.DoorTile.X, B.DoorTile.Y, B.DoorSide, B.State, B.Storeys, *S->TownPiece(B, TEXT("Wall")).ToString()));
	}
	for (const ARDSection::FTownPost& P : S->TownPosts) Out.Add(FString::Printf(TEXT("post|%d|%.0f|%.0f|%d"), (int32)P.Role, P.At.X, P.At.Y, P.Bld));
	for (const ARDSection::FMover& C : S->Containers) Out.Add(FString::Printf(TEXT("cont|%s|%.0f|%.0f|%.0f"), *FString(C.Kind), C.Center.X, C.Center.Y, C.Center.Z));
	return Out;
}

TArray<FString> ARDSection::CityMoverLines31() const
{
	TArray<FString> Out;
	for (const FCityMover31& M : CityMovers31)
	{
		if (const UNiagaraComponent* Nc = M.Fx.Get()) { Out.Add(FString::Printf(TEXT("%d|fx|%.0f|%.0f|%.0f|%d|0|0|%s"), M.Set, M.Base.GetLocation().X, M.Base.GetLocation().Y, M.Base.GetLocation().Z, Nc->IsActive() ? 1 : 0, *GetNameSafe(Nc->GetAsset()))); continue; }
		const USceneComponent* C = M.Pivot.Get();
		if (!C) { Out.Add(FString::Printf(TEXT("%d|gone"), M.Set)); continue; }
		const FRotator R = C->GetComponentRotation(); const FVector L = C->GetComponentLocation();
		Out.Add(FString::Printf(TEXT("%d|%s|%.1f|%.1f|%.1f|%.1f|%.1f|%.1f|%d"), M.Set, *M.Motion.ToString(), L.X, L.Y, L.Z, R.Roll, R.Pitch, R.Yaw, C->IsVisible() ? 1 : 0));
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetCity31Lines() const
{
	const ARDSection* S = bTown ? GetSection(FIntPoint::ZeroValue) : nullptr;
	return S ? S->City31Lines() : TArray<FString>();
}

TArray<FString> ARDDungeonGenerator::GetCityMovers31() const
{
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	return S ? S->CityMoverLines31() : TArray<FString>();
}

// ================================================================================================ PR 7: the cities' paving; Vel Morrath's cathedral
const FRDCityGround31* ARDDungeonGenerator::CityGroundOf31() const
{
	if (!bTown || !RDCity31On(TownPlan)) return nullptr;
	return CityGround31.FindByPredicate([this](const FRDCityGround31& G) { return G.Plan == TownPlan; });
}

bool ARDSection::CityQuay31(const FIntPoint& T) const
{
	const FRDCityGround31* G = Generator && TownHarbour.Area() > 0 ? Generator->CityGroundOf31() : nullptr;
	if (!G || G->Quay <= 0 || !In(T) || Type[Idx(T)] == 0 || TownHarbour.Contains(T)) return false;
	const FIntPoint E(G->Quay, G->Quay);
	return FIntRect(TownHarbour.Min - E, TownHarbour.Max + E).Contains(T);
}

UMaterialInterface* ARDDungeonGenerator::TownGroundMud31() const
{
	// (c31b: the clutter put list 26's ground over Vel Morrath's paving; the paving is made from that ground, its mud in the same channel)
	const FRDCityGround31* G = CityGroundOf31();
	return G && G->Material ? G->Material.Get() : TownGroundMat26.Get();
}

FName ARDSection::HolyPc31(const TCHAR* Part, const TCHAR* Was) const
{
	if (Generator && Generator->TownPlan == 1 && RDCity31On(1))
	{
		const FName Nm(*FString::Printf(TEXT("Holy31.%s"), Part));
		if (Generator->Piece(Nm)) return Nm;
	}
	return FName(Was);
}

void ARDSection::CathedralPorch31(const FVector& Edge, const FVector& Out, float T)
{
	// (its back on the outer stone's face, 25 cm out of the wall's line; a way 5 m wide through its middle at the street's height)
	PorchAt31 = PorchOut31 = FVector::ZeroVector;
	const FVector At = Edge + Out * (T + 25.f);
	// (AddPiece takes a piece the table lacks in silence: nobody is lifted onto steps that are not there)
	if (!Generator->Piece(TEXT("Holy31.C_Porch"))) return;
	if (!AddPiece(TEXT("Holy31.C_Porch"), FTransform(FRotator(0, Out.Rotation().Yaw, 0), At))) return;
	PorchAt31 = At; PorchOut31 = Out;
}

float ARDSection::PorchLift31(const FVector2D& P) const
{
	if (PorchOut31.IsNearlyZero()) return 0.f;
	const FVector2D O(PorchOut31), D = P - FVector2D(PorchAt31);
	const float X = FVector2D::DotProduct(D, O), Y = FMath::Abs(-O.Y * D.X + O.X * D.Y);
	// (blender_numpy/holy31.py's C_Porch: five steps of 15 cm, each 42 cm in from the one below at the front and 36 cm at the side)
	if (X < 0.f || X > 460.f || Y < 250.f || Y > 750.f) return 0.f;
	return 15.f * (1 + FMath::Min3(FMath::FloorToInt((460.f - X) / 42.f), FMath::FloorToInt((750.f - Y) / 36.f), 4));
}

bool ARDSection::CathedralTop31(int32 BI, float T)
{
	const FTownBld& B = TownBlds[BI];
	const FName Roof(TEXT("Holy31T.FlatRoof")), Para(TEXT("Holy31T.Parapet")), Corner(TEXT("Holy31T.ParapetCorner")), Front(TEXT("Holy31.C_Front")), Spire(TEXT("Holy31.C_Spire")), Dome(TEXT("Holy31.DomeLarge")), Small(TEXT("Holy31.DomeSmall"));
	for (const FName& Nm : { Roof, Para, Front, Spire, Dome }) if (!Generator->Piece(Nm)) return false;
	const float M = Generator->TileSize, Yaw0 = TownBldYaw(B);
	const FVector Fw = FRotator(0, Yaw0, 0).RotateVector(FVector(1, 0, 0));          // (out of the great door)
	auto Rect = [&](int32 K0, int32 K1)
	{
		FIntRect U(FIntPoint(MAX_int32, MAX_int32), FIntPoint(MIN_int32, MIN_int32));
		for (int32 K = K0; K <= K1; ++K) { const FRoom& Rm = Rooms[B.Rooms[K]]; U.Min = U.Min.ComponentMin(Rm.Min); U.Max = U.Max.ComponentMax(Rm.Max); }
		return U;
	};
	auto MidOf = [&](const FIntRect& U) { return (TileWorld(U.Min) + TileWorld(U.Max - FIntPoint(1, 1))) * 0.5f; };
	// (a flat roof over a rectangle and its walls' outer stone: tiles and balustrade stretched by the walls' thickness; none under the front's
	// gable, nor where a part of the cathedral as high or higher stands beside it)
	auto TopOf = [&](const FIntPoint& Q)
	{
		const int32 K = In(Q) ? B.Rooms.IndexOfByKey((int32)Owner[Idx(Q)]) : INDEX_NONE;
		return K == INDEX_NONE ? 0.f : K <= 2 ? 1500.f : K <= 4 ? 900.f : 2700.f;
	};
	auto Flat = [&](const FIntRect& U, float Top, bool bGable)
	{
		const FVector C = MidOf(U);
		const float Hx = U.Width() * M * 0.5f, Hy = U.Height() * M * 0.5f, Sx = (Hx + T) / Hx, Sy = (Hy + T) / Hy;
		for (int32 X = 0; X < U.Width(); ++X)
			for (int32 Y = 0; Y < U.Height(); ++Y) AddPiece(Roof, FTransform(FRotator::ZeroRotator, C + FVector(((X + 0.5f) * M - Hx) * Sx, ((Y + 0.5f) * M - Hy) * Sy, Top), FVector(Sx, Sy, 1.f)));
		for (const FIntPoint& D : C31Dir4)
		{
			const FVector O(D.X, D.Y, 0.f), Al(-O.Y, O.X, 0.f);
			if (bGable && FVector::DotProduct(Fw, O) > 0.7f) continue;
			const float Half = D.X ? Hy : Hx, Off = (D.X ? Hx : Hy) + T, St = D.X ? Sy : Sx;
			for (int32 K = 0; K < FMath::RoundToInt(2.f * Half / M); ++K)
			{
				const FIntPoint Q = D.X ? FIntPoint(D.X > 0 ? U.Max.X : U.Min.X - 1, U.Min.Y + K) : FIntPoint(U.Min.X + K, D.Y > 0 ? U.Max.Y : U.Min.Y - 1);
				if (TopOf(Q) >= Top - 5.f) continue;
				AddPiece(Para, FTransform(FRotator(0, O.Rotation().Yaw, 0), C + O * Off + Al * (((K + 0.5f) * M - Half) * St) + FVector(0, 0, Top), FVector(1.f, St, 1.f)));
			}
		}
	};
	const FIntRect Nave = Rect(0, 2), Choir = Rect(2, 2);
	const FVector Nc = MidOf(Nave);
	const float NaveW = FMath::Min(Nave.Width(), Nave.Height()) * M, NaveL = FMath::Max(Nave.Width(), Nave.Height()) * M;
	Flat(Nave, 1502.f, true);
	// (the front's gable with the rose window, on the outer stone's line, made 33 m wide)
	AddPiece(Front, FTransform(FRotator(0, Yaw0, 0), Nc + Fw * (NaveL * 0.5f + T) + FVector(0, 0, 1502.f), FVector(1.f, NaveW / 3300.f, 1.f)), true);
	// (the great dome over the choir's end of the nave, made as wide as its piece)
	const FRDPiece* Dp = Generator->Piece(Dome); const FRDPiece* Sp = Generator->Piece(Small); const FRDPiece* Tp = Generator->Piece(Spire);
	AddPieceAt(Dome, MidOf(Choir) + Fw * (3.f * M) + FVector(0, 0, 1502.f), Yaw0, 0.74f * NaveW / FMath::Max(100.f, (float)Dp->Size.Y), true);
	for (int32 K = 3; K <= 4; ++K)
	{
		const FIntRect A = Rect(K, K);
		const FVector Ac = MidOf(A);
		Flat(A, 902.f, false);
		const float L = FMath::Max(A.Width(), A.Height()) * M;
		if (Sp) for (int32 I = 0; I < 3; ++I) AddPieceAt(Small, Ac + Fw * ((I - 1) * L * 0.31f) + FVector(0, 0, 902.f), Yaw0, 660.f / FMath::Max(100.f, (float)Sp->Size.Y), true);
	}
	for (int32 K = 5; K <= 6; ++K)
	{
		const FIntRect A = Rect(K, K);
		const FVector Tc = MidOf(A);
		const float Wd = FMath::Min(A.Width(), A.Height()) * M + 2.f * T;
		for (int32 X = 0; X < A.Width(); ++X) for (int32 Y = 0; Y < A.Height(); ++Y) AddPiece(Roof, FTransform(FRotator::ZeroRotator, TileWorld(A.Min + FIntPoint(X, Y)) + FVector(0, 0, 2702.f)));
		AddPieceAt(Spire, Tc + FVector(0, 0, 2702.f), Yaw0, (Wd + 40.f) / FMath::Max(100.f, (float)Tp->Size.Y), true);
		AddPiece(TEXT("Holy31.C_Drape"), FTransform(FRotator(0, Yaw0, 0), Tc + Fw * (A.Width() == A.Height() ? Wd * 0.5f : (FMath::Abs(Fw.X) > 0.5f ? A.Width() : A.Height()) * M * 0.5f + T) + FVector(0, 0, 2660.f)), true);
	}
	UE_LOG(LogRDCity31, Log, TEXT("RDCITY31 the cathedral's top: the nave %.0f x %.0f cm, the porch %s"), NaveL, NaveW, PorchOut31.IsNearlyZero() ? TEXT("none") : TEXT("laid"));
	return true;
}
