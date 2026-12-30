// The user's list of 2026-12-14 (docs/improvements28.txt; the plan docs/improvements28_plan.md), PR 6: the ground's new layers. Three
// layers join the wilds' ground material's rock, snow, sand, mud, road and cobbles: leaf litter under the forests' and the jungles' canopy,
// wet soil and moss in the jungles and on the banks of fresh water, tilled soil on a field's ground between its rows and on a fallow
// field. Their weights are computed on the chunk's worker from the world's functions (the canopy, the field's stage and crop, the distance
// to the nearest fresh water on a 4 m lattice that reaches past the chunk's edge, the jungles' share of the blend) and carried by
// RDWildGroundVertex.
//
// The encoding: the procedural mesh has a colour (8 bits a channel, its alpha the lava's glow) and four UV channels, all taken; its tangent
// is not free (the ground material's normal is in tangent space). Each new layer is the negative side of a channel an old layer holds on its
// positive side, as the major roads' cobbles already are UV3's V below 0: the litter UV1's U (the rock's), the wet UV1's V (the snow's), the
// tilled UV2's V (the mud's); 887's ground material reads max(x, 0) the old layer and max(-x, 0) the new one. A new layer gives way to the old
// one where that is 0.3 or more (litter on no rock face, moss under no snow, tilled soil in no mud hollow), so the two never stand at one
// vertex and a channel crossing between them passes through 0: across a triangle each weight interpolates from its value to 0 as the
// other's rises, never through another layer's value (a field's crop, packed in UV0's V as a number, does exactly that at a field's edge).
// The UVs are half floats on the GPU: a sign and a weight of 0 to 1 keep 3 decimal digits. With every new weight 0 the vertex is the same
// to the bit as before the list (rd.Ground28 0, the far land and the landforms, which give no layers).
//
// The fields' rows: a vertex just outside a field (its weight 0) kept UV0 (0, 0), so a triangle across a field's edge interpolated the
// crop's number from the field's down to 0 and the rows drew every crop below it in a band along the edge (a field of crop 9 drew crops 8
// to 0 in its last metres). With the switch each vertex's way and crop are times its field weight, the crop negative to say so, and the
// material divides them by the weight it reads (RDWildGroundVertex): within a triangle the way and crop are its field vertices' own, a
// vertex off every field adding nothing. Where two fields of other crops meet within one triangle (a coarse chunk's 8 m) the band is
// between them and stays.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDWildChunkData.h"
#include "RD/RDList34h.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"

namespace
{
	TAutoConsoleVariable<int32> CVarRDGround28(TEXT("rd.Ground28"), 1, TEXT("The wilds' ground's new layers (leaf litter, wet soil and moss, tilled soil) and the field rows' crop carried to a field's edge (1), or the ground as before the list of 2026-12-14 (0); chunks asked after the change"));

	/** the fresh water's lattice (m) and how far a bank is looked for */
	constexpr double RDL28dLatM = 4.0;
	constexpr float RDL28dFreshMaxM = 10.f;
	/** a bank: wet to BankNearM from the water, dry from BankFarM */
	constexpr float RDL28dBankNearM = 2.5f, RDL28dBankFarM = 9.f;

	float RDL28dSmooth(float A, float B, float X) { const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return T * T * (3.f - 2.f * T); }

	bool RDL28dIsFresh(int32 Kind) { return Kind >= 2 && Kind <= 5; }          // (a lake, a river, a pond, a marsh pool: not the sea, nor a hot spring)

	/** the fresh water on a 4 m lattice of the world's nodes (Lx * 4, Ly * 4 m), asked lazily: a node from samples already taken (Own, -1 when
	 *  it has none) or the world's own sample (the same at that node whichever chunk asks: no seam at a chunk's edge) */
	struct FRDL28dFresh
	{
		const FRDWildWorld& W;
		TFunction<int32(int32, int32)> Own;
		int32 Lx0 = 0, Ly0 = 0, Nx = 0, Ny = 0;
		TArray<uint8> V;               // 0 not asked, 1 dry, 2 fresh water
		TMap<FIntPoint, uint8> Far;
		int32 Samples = 0;
		const FRDWPoolsNear34* Near34 = nullptr;          // (the list of 2026-12-28, PR 15: the steppes' pools near a chunk's job; none: those shown now)

		FRDL28dFresh(const FRDWildWorld& InW, double X0, double Y0, double X1, double Y1, TFunction<int32(int32, int32)> InOwn)
			: W(InW), Own(MoveTemp(InOwn))
		{
			const double M = RDL28dFreshMaxM + RDL28dLatM;
			Lx0 = FMath::FloorToInt((X0 - M) / RDL28dLatM); Ly0 = FMath::FloorToInt((Y0 - M) / RDL28dLatM);
			Nx = FMath::FloorToInt((X1 + M) / RDL28dLatM) - Lx0 + 1; Ny = FMath::FloorToInt((Y1 + M) / RDL28dLatM) - Ly0 + 1;
			V.SetNumZeroed(FMath::Max(0, Nx) * FMath::Max(0, Ny));
		}

		bool Wet(int32 Lx, int32 Ly)
		{
			const int32 I = Lx - Lx0, J = Ly - Ly0;
			uint8* P = (I >= 0 && J >= 0 && I < Nx && J < Ny) ? &V[I * Ny + J] : &Far.FindOrAdd(FIntPoint(Lx, Ly));
			if (*P == 0)
			{
				int32 K = Own ? Own(Lx, Ly) : -1;
				if (K < 0) { FRDWSample Q; W.Sample(Lx * RDL28dLatM, Ly * RDL28dLatM, Q, true); if (Own) RDPool34Lay(Near34, Lx * RDL28dLatM, Ly * RDL28dLatM, Q); else RDPool34Apply(W, Lx * RDL28dLatM, Ly * RDL28dLatM, Q); K = Q.WaterKind; ++Samples; }
				*P = RDL28dIsFresh(K) ? 2 : 1;
			}
			return *P == 2;
		}

		/** the distance (m) to the nearest fresh water node, RDL28dFreshMaxM when none is nearer */
		float Dist(double X, double Y)
		{
			const int32 Cx = FMath::RoundToInt(X / RDL28dLatM), Cy = FMath::RoundToInt(Y / RDL28dLatM);
			double Best = RDL28dFreshMaxM;
			const int32 Rn = FMath::CeilToInt(RDL28dFreshMaxM / RDL28dLatM) + 1;
			for (int32 C = 0; C <= Rn; ++C)
			{
				// (the point is within half a step of its ring 0 node each way: every node of ring C is at least C - 0.5 steps from it)
				if ((C - 0.5) * RDL28dLatM > Best) break;
				for (int32 Dx = -C; Dx <= C; ++Dx)
					for (int32 Dy = -C; Dy <= C; ++Dy)
					{
						if (FMath::Max(FMath::Abs(Dx), FMath::Abs(Dy)) != C) continue;
						if (!Wet(Cx + Dx, Cy + Dy)) continue;
						Best = FMath::Min(Best, FMath::Sqrt(FMath::Square((Cx + Dx) * RDL28dLatM - X) + FMath::Square((Cy + Dy) * RDL28dLatM - Y)));
					}
			}
			return (float)Best;
		}
	};

	/** a grid point's four neighbours */
	const int32 RDL28dFour[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };

	/** a layer's weight (0 litter, 1 wet, 2 tilled) */
	float RDL28dPick(const FRDWGroundLayers28& L, int32 Layer) { return Layer == 0 ? L.Litter : (Layer == 1 ? L.Wet : L.Tilled); }
}

int32 RDWildGround28Switch() { return CVarRDGround28.GetValueOnAnyThread(); }

FRDWGroundLayers28 RDWildGround28Weights(const FRDWildWorld& W, const FRDWSample& Q, double X, double Y, float FreshM)
{
	FRDWGroundLayers28 L;
	// (the world's canopy is cut to 0 where a road or a field reaches 0.2 (Sample): the layers that follow it are eased out before that)
	const float RoadOff = 1.f - RDL28dSmooth(0.f, 0.2f, Q.Road);
	const float FieldOff = 1.f - RDL28dSmooth(0.f, 0.2f, Q.Field);
	// ---- leaf litter: under the canopy (the five forests' and the jungles'), in patches, thinning toward the water's edge
	if (Q.Canopy > 0.f && Q.WaterKind == 0)
	{
		const float N = FMath::Clamp(0.5f + 0.5f * FRDWildWorld::Fbm(X, Y, 1.0 / 19.0, 2, W.Seed + 2801u), 0.f, 1.f);
		L.Litter = RDL28dSmooth(0.25f, 0.65f, Q.Canopy) * FMath::Lerp(0.6f, 1.f, N) * RoadOff * FieldOff * (1.f - Q.Sand) * RDL28dSmooth(1.f, 4.f, FreshM);
	}
	// ---- wet soil and moss: the banks of fresh water, and the jungles' floor in large patches
	const float Bank = 1.f - RDL28dSmooth(RDL28dBankNearM, RDL28dBankFarM, FreshM);
	float Jg = 0.f;
	if (Q.Jungle28 > 0.35f)
	{
		const float N = FMath::Clamp(0.5f + 0.5f * FRDWildWorld::Fbm(X, Y, 1.0 / 31.0, 3, W.Seed + 2802u), 0.f, 1.f);
		Jg = RDL28dSmooth(0.35f, 0.8f, Q.Jungle28) * FMath::Lerp(0.35f, 1.f, RDL28dSmooth(0.3f, 0.7f, N));
	}
	Jg = FMath::Max(Jg, Q.Marsh29);          // (the list of 2026-12-17, PR 11: the marshes' wet spots and pools' rims, RDList29j.cpp)
	L.Wet = FMath::Max(Bank * 0.95f, Jg) * RoadOff * (1.f - FMath::Clamp(Q.Cobble, 0.f, 1.f)) * (1.f - Q.Lava) * (1.f - 0.7f * Q.Sand);
	// ---- tilled soil: a field's ground (its rows' soil share is the material's), a fallow field's; not a burned one
	if (Q.Field > 0.f && Q.FieldStage != 3 && (Q.FieldCrop >= 0 || Q.FieldStage == 2))
		L.Tilled = FMath::Clamp(Q.Field, 0.f, 1.f) * (1.f - FMath::Clamp(Q.Road, 0.f, 1.f)) * (Q.FieldStage == 2 ? 0.8f : 1.f);
	L.Litter = FMath::Clamp(L.Litter, 0.f, 1.f); L.Wet = FMath::Clamp(L.Wet, 0.f, 1.f); L.Tilled = FMath::Clamp(L.Tilled, 0.f, 1.f);
	return L;
}

void RDWildGround28Chunk(const FRDWildWorld& W, FRDWChunkData& D, const TArray<FRDWSample>& S, TArray<FRDWGroundLayers28>& Out)
{
	const double T0 = FPlatformTime::Seconds();
	const int32 Nv = D.Nv, Nb = Nv + 2;
	const double St = D.StepM, X0 = D.Coord.X * D.ChunkM, Y0 = D.Coord.Y * D.ChunkM;
	Out.Reset();
	if (Nv <= 0 || St <= 0.0 || S.Num() < Nb * Nb) return;
	// (a lattice node that is one of the chunk's own 2 m vertices (or its border's) takes its sample)
	auto Own = [&S, Nb, Nv, St, X0, Y0](int32 Lx, int32 Ly) -> int32
	{
		const double Fi = (Lx * RDL28dLatM - X0) / St, Fj = (Ly * RDL28dLatM - Y0) / St;
		const int32 I = FMath::RoundToInt(Fi), J = FMath::RoundToInt(Fj);
		if (FMath::Abs(Fi - I) > 1e-4 || FMath::Abs(Fj - J) > 1e-4 || I < -1 || J < -1 || I > Nv || J > Nv) return -1;
		return S[(I + 1) * Nb + (J + 1)].WaterKind;
	};
	FRDL28dFresh F(W, X0, Y0, X0 + (Nv - 1) * St, Y0 + (Nv - 1) * St, Own);
	F.Near34 = D.PoolsNear34.Get();
	Out.SetNum(Nv * Nv);
	for (int32 I = 0; I < Nv; ++I)
		for (int32 J = 0; J < Nv; ++J)
		{
			const double X = X0 + I * St, Y = Y0 + J * St;
			Out[I * Nv + J] = RDWildGround28Weights(W, S[(I + 1) * Nb + (J + 1)], X, Y, F.Dist(X, Y));
			if (D.Steppes34 != 0) Out[I * Nv + J].Litter = FMath::Max(Out[I * Nv + J].Litter, RDSteppes34Litter(W, S[(I + 1) * Nb + (J + 1)], X, Y, F.Near34));          // (the list of 2026-12-28, PR 15: under the steppes' woods)
		}
	D.Ground28Samples = F.Samples;
	D.Ground28Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
}

void ARDDungeonGenerator::StampWildGround28(FRDWChunkData& D)
{
	D.Ground28 = RDWildGround28Switch();
	D.LavaLook31 = WildLavaLookOn31() ? 1 : 0;          // (the list of 2026-12-24, PR 4: every job comes by here, a ground's alone too)
	StampSteppes34(D);                                  // (the list of 2026-12-28, PR 15, RDList34h.cpp: the steppes' pools and plants)
}

FRDWGroundLayers28 RDWildGround28At(const FRDWildWorld& W, const FRDWSample& Q, double X, double Y)
{
	// (PR 14's test: as GetWildGround28At, the lattice's nodes the world's own samples: the same at a node whichever chunk asks)
	FRDL28dFresh F(W, X, Y, X, Y, nullptr);
	return RDWildGround28Weights(W, Q, X, Y, F.Dist(X, Y));
}

FString ARDDungeonGenerator::GetWildGround28At(float Xm, float Ym) const
{
	if (!Wild.IsValid() || !IsWildReady()) return TEXT("-1");
	const FRDWildWorld& W = *Wild;
	FRDWSample Q; W.Sample(Xm, Ym, Q, true);
	RDPool34Apply(W, Xm, Ym, Q);
	FRDL28dFresh F(W, Xm, Ym, Xm, Ym, nullptr);
	const float Fm = F.Dist(Xm, Ym);
	const FRDWGroundLayers28 L = RDWildGround28Weights(W, Q, Xm, Ym, Fm);
	return FString::Printf(TEXT("%d|%.4f|%.4f|%.4f|%.2f|%.4f|%.4f|%.4f|%d|%d|%d"), RDWildGround28Switch(), L.Litter, L.Wet, L.Tilled, Fm, Q.Jungle28, Q.Canopy, Q.Field,
		(int32)Q.FieldStage, Q.FieldCrop, Q.WaterKind);
}

namespace
{
	FString RDL28dFindNear(const FRDWildWorld& W, int32 Layer, double Xm, double Ym, double RadiusM, bool bOnOnly = false, FString* Why = nullptr);

	/** the coarse pass: Gm apart, the plain samples, no water distance, out to Far; the cells at MinOn or more (with one at OffMax or less
	 *  within 3 cells when OffMax >= 0), the nearest first, a few cells apart */
	TArray<FVector2D> RDL28dCoarse(const FRDWildWorld& W, int32 Layer, double Xm, double Ym, float MinOn, float OffMax, int32 Most, int32& Found,
		double Gm = 12.0, double Far = 1500.0)
	{
		const int32 N = FMath::CeilToInt(Far / Gm), Side = 2 * N + 1;
		TArray<float> Cv; Cv.SetNumUninitialized(Side * Side);
		for (int32 I = 0; I < Side; ++I)
			for (int32 J = 0; J < Side; ++J)
			{
				const double X = Xm + (I - N) * Gm, Y = Ym + (J - N) * Gm;
				FRDWSample Q; W.Sample(X, Y, Q, false);
				Cv[I * Side + J] = Q.WaterKind != 0 ? -1.f : RDL28dPick(RDWildGround28Weights(W, Q, X, Y, 99.f), Layer);
			}
		TArray<FIntPoint> Cand;
		for (int32 I = 3; I < Side - 3; ++I)
			for (int32 J = 3; J < Side - 3; ++J)
			{
				if (Cv[I * Side + J] < MinOn) continue;
				bool bOff = OffMax < 0.f;
				for (int32 Di = -3; Di <= 3 && !bOff; ++Di)
					for (int32 Dj = -3; Dj <= 3 && !bOff; ++Dj)
					{
						const float V = Cv[(I + Di) * Side + J + Dj];
						bOff = V >= 0.f && V <= OffMax;
					}
				if (bOff) Cand.Add(FIntPoint(I, J));
			}
		Found = Cand.Num();
		Cand.Sort([N](const FIntPoint& A, const FIntPoint& B) { return FMath::Square(A.X - N) + FMath::Square(A.Y - N) < FMath::Square(B.X - N) + FMath::Square(B.Y - N); });
		TArray<FIntPoint> Kept; TArray<FVector2D> Out;
		for (const FIntPoint& C : Cand)
		{
			if (Kept.Num() >= Most) break;
			bool bNear = false;
			for (const FIntPoint& P : Kept) bNear = bNear || (FMath::Abs(P.X - C.X) <= 6 && FMath::Abs(P.Y - C.Y) <= 6);
			if (bNear) continue;
			Kept.Add(C); Out.Add(FVector2D(Xm + (C.X - N) * Gm, Ym + (C.Y - N) * Gm));
		}
		return Out;
	}
}

FString ARDDungeonGenerator::FindWildGround28On(int32 Layer, float Xm, float Ym) const
{
	if (!Wild.IsValid() || !IsWildReady()) return TEXT("0|0|0");
	return RDWildGround28FindOn(*Wild, FMath::Clamp(Layer, 0, 2), Xm, Ym);
}

FString ARDDungeonGenerator::FindWildGround28(int32 Layer, float Xm, float Ym, float RadiusM) const
{
	if (!Wild.IsValid() || !IsWildReady()) return TEXT("0|0|0");
	return RDWildGround28Find(*Wild, FMath::Clamp(Layer, 0, 2), Xm, Ym, RadiusM);
}

FString RDWildGround28FindOn(const FRDWildWorld& W, int32 Layer, double Xm, double Ym)
{
	const FString Near = RDL28dFindNear(W, Layer, Xm, Ym, 120.0, true);
	if (Near.StartsWith(TEXT("1|"))) return Near;
	int32 Found = 0;
	// (out to 6 km: rd.GoToBiome's jungle point lies where the jungles' share is 0, its most 0.76 3.7 km on (the probe's -Ground28Find))
	for (const FVector2D& C : RDL28dCoarse(W, Layer, Xm, Ym, 0.75f, -1.f, 8, Found, 20.0, 6000.0))
	{
		const FString S = RDL28dFindNear(W, Layer, C.X, C.Y, 60.0, true);
		if (S.StartsWith(TEXT("1|"))) return S;
	}
	return Near + FString::Printf(TEXT("|coarse %d"), Found);
}

FString RDWildGround28Find(const FRDWildWorld& W, int32 Layer, double Xm, double Ym, double RadiusM)
{
	const FString Near = RDL28dFindNear(W, Layer, Xm, Ym, RadiusM);
	if (Near.StartsWith(TEXT("1|"))) return Near;
	// (r6c: across a biome's blend the canopy and the jungles' share change over hundreds of metres, and a layer that follows them never
	// falls from 0.6 to 0.05 within 30 m: its edges are a road's, a field's or the water's. A coarse pass out to 1.5 km finds where the
	// layer is high with none 36 m off, the nearest first, and the near search runs there)
	int32 Found = 0;
	for (const FVector2D& C : RDL28dCoarse(W, Layer, Xm, Ym, 0.7f, 0.03f, 8, Found))
	{
		const FString S = RDL28dFindNear(W, Layer, C.X, C.Y, 80.0);
		if (S.StartsWith(TEXT("1|"))) return S;
	}
	return Near + FString::Printf(TEXT("|coarse %d"), Found);
}

void RDWildGround28FindProbe(const FRDWildWorld& W, int32 Layer, double Xm, double Ym, double RadiusM, FString& Out)
{
	const double T0 = FPlatformTime::Seconds();
	Out += FString::Printf(TEXT("find|%d|%.0f|%.0f|%s|%.1f s\n"), Layer, Xm, Ym, *RDWildGround28Find(W, Layer, Xm, Ym, RadiusM), FPlatformTime::Seconds() - T0);
	const double T1 = FPlatformTime::Seconds();
	Out += FString::Printf(TEXT("findon|%d|%s|%.1f s\n"), Layer, *RDWildGround28FindOn(W, Layer, Xm, Ym), FPlatformTime::Seconds() - T1);
	FString Why; RDL28dFindNear(W, Layer, Xm, Ym, RadiusM, false, &Why);
	Out += FString::Printf(TEXT("near|%s\n"), *Why);
	int32 Found = 0;
	for (const FVector2D& C : RDL28dCoarse(W, Layer, Xm, Ym, 0.7f, 0.03f, 4, Found))
	{
		FString Wc; RDL28dFindNear(W, Layer, C.X, C.Y, 80.0, false, &Wc);
		Out += FString::Printf(TEXT("coarse|%.0f|%.0f|%s\n"), C.X, C.Y, *Wc);
	}
	// (the jungles' share round the point, 6 km each way at 100 m: its most and where, and how much of it is over 0.35, 0.6, 0.8)
	float Most = 0.f; FVector2D At(0, 0); int32 Over[3] = { 0, 0, 0 }, Cells = 0;
	for (double X = Xm - 6000.0; X <= Xm + 6000.0; X += 100.0)
		for (double Y = Ym - 6000.0; Y <= Ym + 6000.0; Y += 100.0)
		{
			FRDWSample Q; W.Sample(X, Y, Q, false); ++Cells;
			if (Q.Jungle28 > Most) { Most = Q.Jungle28; At = FVector2D(X, Y); }
			Over[0] += Q.Jungle28 > 0.35f; Over[1] += Q.Jungle28 > 0.6f; Over[2] += Q.Jungle28 > 0.8f;
		}
	Out += FString::Printf(TEXT("jungle|most %.3f at %.0f,%.0f|over .35 %d .6 %d .8 %d of %d\n"), Most, At.X, At.Y, Over[0], Over[1], Over[2], Cells);
}

namespace
{
FString RDL28dFindNear(const FRDWildWorld& W, int32 Layer, double Xm, double Ym, double RadiusM, bool bOnOnly, FString* Why)
{
	const double R = FMath::Clamp(RadiusM, 20.0, 800.0);
	const int32 N = FMath::CeilToInt(R / RDL28dLatM), Side = 2 * N + 1;
	const int32 Lc = FMath::RoundToInt(Xm / RDL28dLatM), Mc = FMath::RoundToInt(Ym / RDL28dLatM);
	// (every node's sample first, on the fresh water's own lattice: the water's search takes them)
	TArray<FRDWSample> Qs; Qs.SetNum(Side * Side);
	for (int32 I = 0; I < Side; ++I)
		for (int32 J = 0; J < Side; ++J)
			W.Sample((Lc - N + I) * RDL28dLatM, (Mc - N + J) * RDL28dLatM, Qs[I * Side + J], true);
	auto Own = [&Qs, Side, N, Lc, Mc](int32 Lx, int32 Ly) -> int32
	{
		const int32 I = Lx - Lc + N, J = Ly - Mc + N;
		return (I >= 0 && J >= 0 && I < Side && J < Side) ? Qs[I * Side + J].WaterKind : -1;
	};
	FRDL28dFresh F(W, (Lc - N) * RDL28dLatM, (Mc - N) * RDL28dLatM, (Lc + N) * RDL28dLatM, (Mc + N) * RDL28dLatM, Own);
	TArray<float> Wv; Wv.SetNum(Side * Side);
	float Most = 0.f;
	for (int32 I = 0; I < Side; ++I)
		for (int32 J = 0; J < Side; ++J)
		{
			const double X = (Lc - N + I) * RDL28dLatM, Y = (Mc - N + J) * RDL28dLatM;
			Wv[I * Side + J] = RDL28dPick(RDWildGround28Weights(W, Qs[I * Side + J], X, Y, F.Dist(X, Y)), Layer);
			Most = FMath::Max(Most, Wv[I * Side + J]);
		}
	// (a fair place for a picture: dry, gentle (under 20 degrees to each 4 m neighbour on land: a bank's drop into its water is no rock
	// face), no snow or old layer over it (a biome's own share of mud is the forests' 0.1 and the jungles' 0.2, under the 0.3 a new layer
	// gives way at: r6d refused every forest's and jungle's point at 0.1); a point off the layer may be a road's (the road is drawn over every new layer alike: r6c
	// found a forest's litter and a jungle's moss edged by nothing else within reach))
	auto Fair = [&](int32 I, int32 J, bool bOff) -> bool
	{
		if (I < 1 || J < 1 || I >= Side - 1 || J >= Side - 1) return false;
		const FRDWSample& Q = Qs[I * Side + J];
		if (Q.WaterKind != 0 || Q.Rock > 0.1f || Q.Snow > 0.1f || Q.Mud > 0.25f || Q.Lava > 0.f || (!bOff && Q.Road > 0.05f)) return false;
		for (const int32* O : RDL28dFour)
		{
			const FRDWSample& Qn = Qs[(I + O[0]) * Side + J + O[1]];
			if (Qn.WaterKind == 0 && FMath::Abs(Qn.H - Q.H) > RDL28dLatM * 0.364f) return false;          // (tan 20 degrees)
		}
		return true;
	};
	// (its four neighbours within the bounds, all of them off the layer, three of them on it: a lake's wet bank is 5 m wide, and the
	// neighbour 4 m inland of a point on it is not (r6c found none with four))
	auto Ring = [&](int32 I, int32 J, float Lo, float Hi, int32 Need) -> bool
	{
		int32 In = 0;
		for (const int32* O : RDL28dFour)
		{
			const float V = Wv[(I + O[0]) * Side + J + O[1]];
			if (V >= Lo && V <= Hi) ++In;
		}
		return In >= Need;
	};
	// (the on points nearest the asked point first; for each the nearest off point 8 to 30 m from it)
	TArray<FIntPoint> On;
	for (int32 I = 1; I < Side - 1; ++I)
		for (int32 J = 1; J < Side - 1; ++J)
			if (Wv[I * Side + J] >= 0.6f && Ring(I, J, 0.5f, 1.f, 3) && Fair(I, J, false)) On.Add(FIntPoint(I, J));
	On.Sort([N](const FIntPoint& A, const FIntPoint& B) { return FMath::Square(A.X - N) + FMath::Square(A.Y - N) < FMath::Square(B.X - N) + FMath::Square(B.Y - N); });
	if (bOnOnly)
	{
		// (a point well on it: all four neighbours on)
		for (const FIntPoint& P : On)
			if (Ring(P.X, P.Y, 0.5f, 1.f, 4))
				return FString::Printf(TEXT("1|%.1f|%.1f|%.4f"), (Lc - N + P.X) * RDL28dLatM, (Mc - N + P.Y) * RDL28dLatM, Wv[P.X * Side + P.Y]);
		return FString::Printf(TEXT("0|%d|%.4f|on %d"), Side * Side, Most, On.Num());
	}
	const int32 Reach = FMath::CeilToInt(30.0 / RDL28dLatM);
	// (a point off it with all four neighbours off first; failing that, two: a forest's litter is edged by roads and tracks under 8 m
	// wide, and every point off it near the forest's start failed a ring of four (268 of 270, the probe's -Ground28Find). The ring is the
	// answer's last field: a point of two lies beside the layer (r6f: 5 of its 13 vertices within 4 m carried some), and the test judges
	// it nearer its middle)
	for (const int32 Need : { 4, 2 })
		for (const FIntPoint& P : On)
		{
			double BestD = 1e9; FIntPoint Bo(-1, -1);
			for (int32 Di = -Reach; Di <= Reach; ++Di)
				for (int32 Dj = -Reach; Dj <= Reach; ++Dj)
				{
					const double Dm = FMath::Sqrt((double)(Di * Di + Dj * Dj)) * RDL28dLatM;
					if (Dm < 8.0 || Dm > 30.0 || Dm >= BestD) continue;
					const int32 I = P.X + Di, J = P.Y + Dj;
					if (I < 1 || J < 1 || I >= Side - 1 || J >= Side - 1) continue;
					if (Wv[I * Side + J] > 0.05f || !Ring(I, J, 0.f, 0.1f, Need) || !Fair(I, J, true)) continue;
					BestD = Dm; Bo = FIntPoint(I, J);
				}
			if (Bo.X < 0) continue;
			return FString::Printf(TEXT("1|%.1f|%.1f|%.1f|%.1f|%.4f|%.4f|%d|%d"), (Lc - N + P.X) * RDL28dLatM, (Mc - N + P.Y) * RDL28dLatM, (Lc - N + Bo.X) * RDL28dLatM, (Mc - N + Bo.Y) * RDL28dLatM,
				Wv[P.X * Side + P.Y], Wv[Bo.X * Side + Bo.Y], Side * Side, Need);
		}
	if (Why)
	{
		// (why the points off it were refused: the counts of the cells 0.05 or less, then each test's refusals in turn)
		int32 Off = 0, RingNo = 0, Bounds = 0, Water = 0, Rock = 0, Snow = 0, Mud = 0, Lava = 0, Slope = 0, Ok = 0;
		for (int32 I = 0; I < Side; ++I)
			for (int32 J = 0; J < Side; ++J)
			{
				if (Wv[I * Side + J] > 0.05f) continue;
				++Off;
				if (I < 1 || J < 1 || I >= Side - 1 || J >= Side - 1) { ++Bounds; continue; }
				const FRDWSample& Q = Qs[I * Side + J];
				if (Q.WaterKind != 0) { ++Water; continue; }
				if (!Ring(I, J, 0.f, 0.1f, 2)) { ++RingNo; continue; }
				if (Q.Rock > 0.1f) { ++Rock; continue; }
				if (Q.Snow > 0.1f) { ++Snow; continue; }
				if (Q.Mud > 0.25f) { ++Mud; continue; }
				if (Q.Lava > 0.f) { ++Lava; continue; }
				if (!Fair(I, J, true)) { ++Slope; continue; }
				++Ok;
			}
		*Why = FString::Printf(TEXT("cells %d most %.3f on %d | off %d: bounds %d water %d ring %d rock %d snow %d mud %d lava %d slope %d fair %d"),
			Side * Side, Most, On.Num(), Off, Bounds, Water, RingNo, Rock, Snow, Mud, Lava, Slope, Ok);
	}
	return FString::Printf(TEXT("0|%d|%.4f|on %d"), Side * Side, Most, On.Num());
}
}

FString ARDDungeonGenerator::GetWildGround28Mesh(float MaxM) const
{
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!P) return TEXT("0");
	const FVector2D At(P->GetActorLocation().X, P->GetActorLocation().Y);
	const double R2 = FMath::Square((double)MaxM * 100.0);
	int32 Chunks = 0, Verts = 0, Lv = 0, Wv = 0, Tv = 0, Rv = 0, Sv = 0, Mv = 0, Edge = 0, Band = 0, Between = 0, Cob3 = 0, Cob2 = 0, CobField = 0;
	float MostL = 0.f, MostW = 0.f, MostT = 0.f;
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C) || C->bMaking || !C->Ground) continue;
		UProceduralMeshComponent* Gm = C->Ground.Get();
		const FProcMeshSection* Sec = Gm->GetProcMeshSection(0);
		if (!Sec || Sec->ProcVertexBuffer.Num() == 0) continue;
		const FTransform Gt = Gm->GetComponentTransform();
		const TArray<FProcMeshVertex>& Vb = Sec->ProcVertexBuffer;
		TArray<uint8> Near; Near.SetNumZeroed(Vb.Num());
		bool bAny = false;
		for (int32 K = 0; K < Vb.Num(); ++K)
		{
			const FVector Wp = Gt.TransformPosition(Vb[K].Position);
			if (FVector2D::DistSquared(FVector2D(Wp.X, Wp.Y), At) > R2) continue;
			Near[K] = 1; bAny = true; ++Verts;
			const FProcMeshVertex& V = Vb[K];
			const float Li = FMath::Max(-(float)V.UV1.X, 0.f), We = FMath::Max(-(float)V.UV1.Y, 0.f), Ti = FMath::Max(-(float)V.UV2.Y, 0.f);
			if (Li >= 0.05f) ++Lv;
			if (We >= 0.05f) ++Wv;
			if (Ti >= 0.05f) ++Tv;
			// (the old layers a new one gives way to wholly: 0.3 or more of rock, snow or mud)
			if (V.UV1.X >= 0.3) ++Rv;
			if (V.UV1.Y >= 0.3) ++Sv;
			if (V.UV2.Y >= 0.3) ++Mv;
			MostL = FMath::Max(MostL, Li); MostW = FMath::Max(MostW, We); MostT = FMath::Max(MostT, Ti);
		}
		if (!bAny) continue;
		++Chunks;
		// (PR #267's review: the cobbles' channel, every vertex of the chunk: UV3's V below 0 with rd.Ground28 0, UV2's U with 1)
		for (const FProcMeshVertex& V : Vb) { if (V.UV3.Y < -0.01) ++Cob3; if (V.UV2.X < -0.01) ++Cob2; }
		const TArray<uint32>& Ib = Sec->ProcIndexBuffer;
		for (int32 T = 0; T + 2 < Ib.Num(); T += 3)
		{
			const int32 Ks[3] = { (int32)Ib[T], (int32)Ib[T + 1], (int32)Ib[T + 2] };
			if (!Vb.IsValidIndex(Ks[0]) || !Vb.IsValidIndex(Ks[1]) || !Vb.IsValidIndex(Ks[2]) || !Near[Ks[0]]) continue;
			// (the weight interpolated as the GPU does, then max(, 0) as 887's material: a cobble vertex's -Cobble in UV3's V lowers it
			// across the triangle (PR #267's review))
			float Wt[3], Wr[3], Vv[3]; int32 Crops[3]; int32 Nw = 0;
			TArray<int32, TInlineAllocator<3>> Set;
			for (int32 Q = 0; Q < 3; ++Q)
			{
				Wr[Q] = (float)Vb[Ks[Q]].UV3.Y; Wt[Q] = FMath::Max(Wr[Q], 0.f); Vv[Q] = (float)Vb[Ks[Q]].UV0.Y;
				// (as 887's material: a negative V is the crop times the field's weight (rd.Ground28 1))
				Crops[Q] = FMath::FloorToInt((Vv[Q] < 0.f ? -Vv[Q] / FMath::Max(Wt[Q], 1e-4f) : Vv[Q]) * (float)FRDWildWorld::MaxCrops);
				if (Wt[Q] > 0.001f) { ++Nw; Set.AddUnique(Crops[Q]); }
			}
			if (Nw == 0) continue;
			if (Wr[0] < -0.01f || Wr[1] < -0.01f || Wr[2] < -0.01f) ++CobField;
			if (Nw == 3 && Set.Num() == 1) continue;          // (inside one field: one crop throughout)
			++Edge;
			// (the points where the material draws the rows (the weight over 0.001): the crop it reads there, by fifths along the triangle)
			bool bBad = false;
			for (int32 A = 0; A <= 5 && !bBad; ++A)
				for (int32 B = 0; A + B <= 5 && !bBad; ++B)
				{
					const float Ba = A / 5.f, Bb = B / 5.f, Bc = 1.f - Ba - Bb;
					const float Wp = FMath::Max(Ba * Wr[0] + Bb * Wr[1] + Bc * Wr[2], 0.f);
					if (Wp <= 0.001f) continue;
					const float Vp = Ba * Vv[0] + Bb * Vv[1] + Bc * Vv[2];
					const int32 Kp = FMath::FloorToInt((Vp < 0.f ? -Vp / FMath::Max(Wp, 1e-4f) : Vp) * (float)FRDWildWorld::MaxCrops);
					if (!Set.Contains(Kp)) bBad = true;
				}
			if (bBad) { if (Set.Num() > 1) ++Between; else ++Band; }
		}
	}
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d|%d|%.4f|%.4f|%.4f|%d|%d|%d|%d|%d|%d"), Chunks, Verts, Lv, Wv, Tv, Edge, Band, Between, MostL, MostW, MostT, Rv, Sv, Mv,
		Cob3, Cob2, CobField);
}
