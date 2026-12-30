// The wilderness's chunks (RDWild.h): what a worker thread computes for one (the ground's vertices, its water, the plants
// and rocks scattered by the biomes' tables, the places in it) and how the game thread makes the actor from it.
#include "RD/RDWild.h"
#include "RD/RDWildChunkData.h"
#include "RD/RDLava31.h"
#include "RD/RDList34h.h"
#include "ProceduralMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

ARDWildChunk::ARDWildChunk()
{
	PrimaryActorTick.bCanEverTick = false;
	Ground = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Ground"));
	RootComponent = Ground;
	Ground->bUseAsyncCooking = true;
	Ground->SetCollisionProfileName(TEXT("BlockAll"));
	Ground->SetCastShadow(true);
	WaterMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Water"));
	WaterMesh->SetupAttachment(Ground);
	WaterMesh->bUseAsyncCooking = true;
	WaterMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WaterMesh->SetCastShadow(false);
}

void ARDWildChunk::Destroyed()
{
	for (AActor* A : Props) if (IsValid(A)) A->Destroy();
	Props.Reset();
	Super::Destroyed();
}

namespace
{
	FORCEINLINE float RDWCSmooth(float A, float B, float X) { const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return T * T * (3.f - 2.f * T); }
}

FRDWGroundVertex RDWildGroundVertex(const FRDWSample& Q, const FVector& Nr, const FLinearColor& Forest, float ForestShare, const FRDWGroundLayers28* Layers28)
{
	FRDWGroundVertex G;
	G.Slope = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp((float)Nr.Z, 0.f, 1.f)));
	// rock where it is steep, snow sliding off the steepest
	const float Rk = FMath::Max(Q.Rock, RDWCSmooth(31.f, 46.f, G.Slope)) * (Q.WaterKind ? 0.3f : 1.f);
	const float Sn = Q.Snow * (1.f - RDWCSmooth(38.f, 58.f, G.Slope));
	FLinearColor C = Q.Color;
	if (ForestShare > 0.f && Q.WaterKind == 0) C = FMath::Lerp(C, Forest, FMath::Clamp(Q.Canopy * ForestShare, 0.f, 1.f));
	if (Rk > Q.Rock && Q.WaterKind == 0) C = FMath::Lerp(C, Q.RockColor, (Rk - Q.Rock) * 0.85f);
	if (Sn < Q.Snow && Q.WaterKind == 0) C = FMath::Lerp(C, Q.RockColor, (Q.Snow - Sn) * 0.7f);
	// (the list of 2026-12-14's PR 6: the new layers, each on the negative side of an old layer's channel and giving way to it where it is
	// 0.3 or more (the rock's slopes keep no litter, the snow no moss, the mud's hollows no tilled soil); their hue in the vertex colour
	// (the ground material's textures give the detail as brightness against their own average, the hue is the world's: a forest floor's
	// brown, a damp moss's dark green), the tilled soil's the field's own soil already)
	float Lt = 0.f, Wt = 0.f, Tl = 0.f;
	if (Layers28)
	{
		Lt = FMath::Clamp(Layers28->Litter, 0.f, 1.f) * (1.f - RDWCSmooth(0.f, 0.3f, Rk));
		Wt = FMath::Clamp(Layers28->Wet, 0.f, 1.f) * (1.f - RDWCSmooth(0.f, 0.3f, Sn));
		Tl = FMath::Clamp(Layers28->Tilled, 0.f, 1.f) * (1.f - RDWCSmooth(0.f, 0.3f, Q.Mud));
		if (Q.WaterKind == 0)
		{
			C = FMath::Lerp(C, FLinearColor(0.115f, 0.068f, 0.030f), Lt * 0.5f);
			C = FMath::Lerp(C, FLinearColor(0.045f, 0.062f, 0.024f), Wt * 0.45f);
		}
	}
	C.A = Q.Lava;
	G.C = C;
	// (UV0, which the ground material no longer reads for its detail (the world position does): the list of 2026-11-07's
	// field rows, their way (0-1 of half a turn) and their crop (/ 8); UV3's V their weight)
	// (the crop / 16: thirteen crops since the list of 2026-11-08b (887's ground material reads floor(v x 16)))
	G.UV0 = FVector2D(Q.FieldAng / PI, Q.FieldCrop >= 0 ? (Q.FieldCrop + 0.5) / double(FRDWildWorld::MaxCrops) : 0.0);
	// (the list of 2026-12-14's PR 6: the rows' way and crop times the field's weight (UV3's V), the crop negative to say so, the material
	// dividing both by the weight it reads: within a triangle the way and crop it reads are its field vertices' own (a vertex off every
	// field gives none), where interpolating the plain values toward a vertex off the field read the crops between them (a band of other
	// crops along every field's edge) and turned the rows. A copy of a neighbour's (r6c) left 210 triangles of 2269: a vertex between two
	// fields touches both)
	if (Layers28)
	{
		const float Fw = Q.Cobble > 0.01f ? 0.f : (Q.FieldCrop >= 0 ? Q.Field * (1.f - Q.Road) : 0.f);
		G.UV0 = Fw > 0.f ? FVector2D(G.UV0.X * Fw, -G.UV0.Y * Fw) : FVector2D(0.0, 0.0);
	}
	// (one side of a channel a vertex: the stronger of the old layer and the new one, the other 0 there (PR #267's review: their
	// difference had taken a taiga bank's snow of 0.25 to 0.18 and a wet farm's mud to nothing); across a triangle the channel still
	// passes through 0 between them)
	auto Side28 = [](float Old, float New) { return New > Old ? -New : Old; };
	G.UV1 = Layers28 ? FVector2D(Side28(Rk, Lt), Side28(Sn, Wt)) : FVector2D(Rk, Sn);          // (887's ground material: the rock max(U, 0), the litter max(-U, 0); the snow max(V, 0), the wet max(-V, 0))
	// (the list of 2026-11-04: "the road outside brokenspire is visible on the map, but it is indistinguishable and not
	// visible in the wilderness": it was 80 % of the mud layer, 3 m wide, on a 2 m grid. It has a layer of its own now: a
	// trodden earth road, darker in its wheel ruts)
	G.UV2 = FVector2D(Q.Sand, Layers28 ? Side28(Q.Mud, Tl) : Q.Mud);          // (the mud max(V, 0), the tilled soil max(-V, 0))
	// (the fourteenth phase: a major road's cobbles as UV3's V below 0: a field never lies on a road (its weight there is 0), and the
	// procedural mesh has four UV channels, all taken; 887's ground material reads max(V, 0) the field, max(-V, 0) the cobbles)
	G.UV3 = FVector2D(Q.Road, Q.Cobble > 0.01f ? -Q.Cobble : (Q.FieldCrop >= 0 ? Q.Field * (1.f - Q.Road) : 0.f));
	// (the list of 2026-12-14's PR 6, PR #267's review: with the rows' way and crop divided by the field's weight, a cobble vertex's
	// -Cobble in the same channel lowered the weight a field's pixel read beside a major road, and the crop and way came out too large
	// (another crop, or none). With the layers the cobbles go to the sand's channel's negative side (the sand 0 where they lie: a paved
	// road shows no sand) and UV3's V is the field's weight alone; 887's ground material reads the cobbles from both)
	if (Layers28 && Q.Cobble > 0.01f)
	{
		G.UV2.X = -Q.Cobble;
		G.UV3.Y = 0.0;
	}
	return G;
}

// (the list of 2026-11-22's third phase: the drawn ground of every DrawEvery-th vertex of the 2 m grid, its edges' skirts)
void RDWildDrawGround16(FRDWChunkData& D, int32 Nv)
{
	const int32 Ev = FMath::Clamp(D.DrawEvery, 1, 8);
	TArray<int32> Ix;
	for (int32 I = 0; I < Nv; I += Ev) Ix.Add(I);
	if (Ix.Last() != Nv - 1) Ix.Add(Nv - 1);
	const int32 M = Ix.Num();
	TArray<FVector> V, N; TArray<FVector2D> U0, U1, U2, U3; TArray<FLinearColor> C; TArray<FProcMeshTangent> Tg; TArray<int32> T;
	const int32 Sk = 4 * M;          // (the skirt's vertices: each of the four edges' M again)
	V.Reserve(M * M + Sk); N.Reserve(M * M + Sk); U0.Reserve(M * M + Sk); U1.Reserve(M * M + Sk); U2.Reserve(M * M + Sk); U3.Reserve(M * M + Sk); C.Reserve(M * M + Sk); Tg.Reserve(M * M + Sk);
	auto Copy = [&](int32 K, const FVector& At)
	{
		V.Add(At); N.Add(D.N[K]); U0.Add(D.UV0[K]); U1.Add(D.UV1[K]); U2.Add(D.UV2[K]); U3.Add(D.UV3[K]); C.Add(D.C[K]); Tg.Add(D.Tan[K]);
	};
	for (int32 A = 0; A < M; ++A) for (int32 B = 0; B < M; ++B) { const int32 K = Ix[A] * Nv + Ix[B]; Copy(K, D.V[K]); }
	T.Reserve((M - 1) * (M - 1) * 6 + Sk * 6);
	for (int32 A = 0; A + 1 < M; ++A)
		for (int32 B = 0; B + 1 < M; ++B)
		{
			const int32 P0 = A * M + B, P1 = (A + 1) * M + B, P2 = A * M + B + 1, P3 = (A + 1) * M + B + 1;
			T.Add(P0); T.Add(P2); T.Add(P1);
			T.Add(P1); T.Add(P2); T.Add(P3);
		}
	// (the skirt: each border vertex again 5 m lower, a strip from the edge down, facing out of the chunk: where a coarser neighbour's
	// straight edge leaves a sliver open, the sliver shows this skirt (or the neighbour's), not the sky under the world)
	constexpr float RDSkirtCm = 500.f;
	auto Tri = [&](int32 P0, int32 P1, int32 P2, const FVector& Out)
	{
		// (UE's procedural mesh draws a triangle's front where cross(V1 - V0, V2 - V0) points away from the viewer: its front is -cross)
		const FVector Fr = -FVector::CrossProduct(V[P1] - V[P0], V[P2] - V[P0]);
		if (FVector::DotProduct(Fr, Out) >= 0.f) { T.Add(P0); T.Add(P1); T.Add(P2); } else { T.Add(P0); T.Add(P2); T.Add(P1); }
	};
	auto Edge = [&](TFunctionRef<int32(int32)> Grid, const FVector& Out)
	{
		const int32 Base = V.Num();
		for (int32 E = 0; E < M; ++E)
		{
			// (copied out first: an array's own element added to it is read after a reallocation moved it)
			const int32 G = Grid(E);
			const FVector Top = V[G], Nn = N[G]; const FVector2D A0 = U0[G], A1 = U1[G], A2 = U2[G], A3 = U3[G]; const FLinearColor Cc = C[G]; const FProcMeshTangent Tt = Tg[G];
			V.Add(Top - FVector(0, 0, RDSkirtCm)); N.Add(Nn); U0.Add(A0); U1.Add(A1); U2.Add(A2); U3.Add(A3); C.Add(Cc); Tg.Add(Tt);
		}
		for (int32 E = 0; E + 1 < M; ++E)
		{
			const int32 A0 = Grid(E), A1 = Grid(E + 1), B0 = Base + E, B1 = Base + E + 1;
			Tri(A0, B0, A1, Out); Tri(A1, B0, B1, Out);
		}
	};
	Edge([&](int32 E) { return 0 * M + E; }, FVector(-1, 0, 0));
	Edge([&](int32 E) { return (M - 1) * M + E; }, FVector(1, 0, 0));
	Edge([&](int32 E) { return E * M + 0; }, FVector(0, -1, 0));
	Edge([&](int32 E) { return E * M + (M - 1); }, FVector(0, 1, 0));
	D.V = MoveTemp(V); D.N = MoveTemp(N); D.UV0 = MoveTemp(U0); D.UV1 = MoveTemp(U1); D.UV2 = MoveTemp(U2); D.UV3 = MoveTemp(U3); D.C = MoveTemp(C); D.Tan = MoveTemp(Tg); D.T = MoveTemp(T);
	D.Slope.Empty();
}

void RDWildComputeChunk(const FRDWildWorld& W, FRDWChunkData& D)
{
	const double T0 = FPlatformTime::Seconds();
	const double Cm = D.ChunkM, St = D.StepM;
	const int32 Nv = FMath::RoundToInt(Cm / St) + 1, Nb = Nv + 2;
	const double X0 = D.Coord.X * Cm, Y0 = D.Coord.Y * Cm;
	D.Nv = Nv;
	// ---- the samples (with a border of one for the normals)
	TArray<FRDWSample> S; S.SetNum(Nb * Nb);
	for (int32 I = 0; I < Nb; ++I)
		for (int32 J = 0; J < Nb; ++J)
			W.Sample(X0 + (I - 1) * St, Y0 + (J - 1) * St, S[I * Nb + J], true);
	// (the list of 2026-12-28, PR 15 (RDList34h.cpp): the dinosaur steppes' pools, a late layer on the samples: all below reads them)
	D.PoolsNear34 = RDPools34ForJob(W, D);
	if (const FRDWPoolsNear34* Pn34 = D.PoolsNear34.Get())
		for (int32 I = 0; I < Nb; ++I)
			for (int32 J = 0; J < Nb; ++J)
				RDPool34Lay(Pn34, X0 + (I - 1) * St, Y0 + (J - 1) * St, S[I * Nb + J]);
	// (a loaded town's section: the ground there is the town's own, drawn over this one: sink it under, rising to the town's
	// z 0 at the section's edge)
	TArray<float> Z; Z.SetNum(Nb * Nb);
	// (the list of 2026-12-17's PR 6 (RDList29e.cpp, Edge29Rim): the land's own heights, for the normals outside the hole and on its rim)
	TArray<float> Zl;
	if (D.bTownHole && D.Edge29Rim != 0) Zl.SetNum(Nb * Nb);
	for (int32 I = 0; I < Nb; ++I)
		for (int32 J = 0; J < Nb; ++J)
		{
			float Zc = W.ToZ(S[I * Nb + J].H);
			if (Zl.Num()) Zl[I * Nb + J] = Zc;
			if (D.bTownHole)
			{
				const double X = X0 + (I - 1) * St, Y = Y0 + (J - 1) * St;
				const double Ex = D.TownHalfM - FMath::Abs(X - D.TownAt.X), Ey = D.TownHalfM - FMath::Abs(Y - D.TownAt.Y);
				const double In = FMath::Min(Ex, Ey);
				// (3 m under: the town's own ground has hollows since the list of 2026-11-04 (1.4 m at most))
				// (never above the land's own: the port's sea runs on under its harbour's mouth, the list of 2026-11-11)
				if (In >= 0.0) Zc = FMath::Min(Zc, FMath::Lerp(0.f, -300.f, RDWCSmooth(0.f, 3.f, (float)In)));
			}
			Z[I * Nb + J] = Zc;
		}
	auto Zat = [&](int32 I, int32 J) { return Z[(I + 1) * Nb + (J + 1)]; };
	// (a vertex outside the hole or on its rim: its normal from the land's own heights, not the sunk ones of its neighbours inside)
	auto RimOut29 = [&](int32 I, int32 J)
	{
		if (!Zl.Num()) return false;
		const double X = X0 + I * St, Y = Y0 + J * St;
		return FMath::Min(D.TownHalfM - FMath::Abs(X - D.TownAt.X), D.TownHalfM - FMath::Abs(Y - D.TownAt.Y)) <= 1e-3;
	};
	auto ZNat = [&](int32 I, int32 J, bool bLand) { return bLand ? Zl[(I + 1) * Nb + (J + 1)] : Z[(I + 1) * Nb + (J + 1)]; };
	auto Sat = [&](int32 I, int32 J) -> const FRDWSample& { return S[(I + 1) * Nb + (J + 1)]; };
	// ---- the ground's mesh
	D.V.SetNumUninitialized(Nv * Nv); D.N.SetNumUninitialized(Nv * Nv); D.C.SetNumUninitialized(Nv * Nv);
	D.UV0.SetNumUninitialized(Nv * Nv); D.UV1.SetNumUninitialized(Nv * Nv); D.UV2.SetNumUninitialized(Nv * Nv); D.UV3.SetNumUninitialized(Nv * Nv);
	D.Slope.SetNumUninitialized(Nv * Nv); D.Tan.SetNumUninitialized(Nv * Nv);
	const double U0 = (X0 - W.Xs) / 4.0, V0 = (Y0 - W.Yw) / 4.0;      // (the detail textures: one repeat every 4 m, from the continent's corner)
	// (the list of 2026-12-14's PR 6: the ground's new layers at every vertex, from the world's functions, when the job was stamped so)
	TArray<FRDWGroundLayers28> Ly28;
	if (D.Ground28 != 0) RDWildGround28Chunk(W, D, S, Ly28);
	for (int32 I = 0; I < Nv; ++I)
		for (int32 J = 0; J < Nv; ++J)
		{
			const int32 K = I * Nv + J;
			const FRDWSample& Q = Sat(I, J);
			const float Zc = Zat(I, J);
			D.V[K] = FVector(I * St * 100.0, J * St * 100.0, Zc);
			const bool bLand = RimOut29(I, J);
			const float Dx = (ZNat(I + 1, J, bLand) - ZNat(I - 1, J, bLand)) / (float)(2.0 * St * 100.0), Dy = (ZNat(I, J + 1, bLand) - ZNat(I, J - 1, bLand)) / (float)(2.0 * St * 100.0);
			const FVector Nr = FVector(-Dx, -Dy, 1.f).GetSafeNormal();
			D.N[K] = Nr;
			// (the detail textures' U runs along X: the tangent is X made square to the normal)
			D.Tan[K] = FProcMeshTangent((FVector(1, 0, 0) - Nr * Nr.X).GetSafeNormal(), false);
			const FRDWGroundVertex G = RDWildGroundVertex(Q, Nr, FLinearColor::Black, 0.f, Ly28.Num() == Nv * Nv ? &Ly28[K] : nullptr);
			D.Slope[K] = G.Slope;
			D.C[K] = G.C;
			D.UV0[K] = G.UV0; D.UV1[K] = G.UV1; D.UV2[K] = G.UV2; D.UV3[K] = G.UV3;
		}
	if (D.LavaLook31 != 0) RDWildLava31Ground(W, D, Nv, X0, Y0, St);          // (the list of 2026-12-24, PR 4: the lava near it found, its banks black)
	D.T.Reserve((Nv - 1) * (Nv - 1) * 6);
	for (int32 I = 0; I + 1 < Nv; ++I)
		for (int32 J = 0; J + 1 < Nv; ++J)
		{
			const int32 A = I * Nv + J, B = (I + 1) * Nv + J, C = I * Nv + J + 1, E = (I + 1) * Nv + J + 1;
			// (UE's procedural mesh faces up when cross(V1 - V0, V2 - V0) points down: wound accordingly)
			D.T.Add(A); D.T.Add(C); D.T.Add(B);
			D.T.Add(B); D.T.Add(C); D.T.Add(E);
		}
	// ---- the list of 2026-11-22's third phase: the collision (the whole 2 m grid) kept apart, and the drawn ground made of every
	// DrawEvery-th vertex (the border's last always: every grid has vertices on the chunk's edges), a skirt hung under its edges where
	// neighbours of two steps meet; the plants and the rest read the 2 m grid as before (FineN, FineSlope)
	if (D.bCollision) { D.CV = D.V; D.CT = D.T; }
	const TArray<FVector> FineN = D.N;
	const TArray<float> FineSlope = D.Slope;
	// (the list of 2026-12-14's PR 14 (RDList28l.cpp): the 2 m grid's colours, for the marked plants' roots after the scatter)
	TArray<FLinearColor> FineC28;
	if (D.Blend28 != 0) FineC28 = D.C;
	RDWildDrawGround16(D, Nv);
	if (D.bGroundOnly) { D.Ms = (FPlatformTime::Seconds() - T0) * 1000.0; return; }
	// ---- water: a surface over every quad under water (fresh, sea, hot spring), lava over the lava; a floor to wade on
	// under deep water and a barrier where the sea is deep
	for (int32 I = 0; I + 1 < Nv; ++I)
		for (int32 J = 0; J + 1 < Nv; ++J)
		{
			const FRDWSample* Qs[4] = { &Sat(I, J), &Sat(I + 1, J), &Sat(I, J + 1), &Sat(I + 1, J + 1) };
			int32 Kind = 0; float Lv = -1e9f; float Deep = 0.f;
			for (const FRDWSample* Q : Qs) if (Q->WaterKind) { Kind = Q->WaterKind; Lv = FMath::Max(Lv, Q->Water); Deep = FMath::Max(Deep, Q->Water - Q->H); }
			// (the list of 2026-12-17, PR 13a: the sheet's share, the lava rivers left to their ribbons (RDList29l.cpp); Lava itself before)
			const float LavaQ = FMath::Max(FMath::Max(Qs[0]->Sheet29(), Qs[1]->Sheet29()), FMath::Max(Qs[2]->Sheet29(), Qs[3]->Sheet29()));
			if (!Kind && (LavaQ < 0.45f || D.LavaLook31 != 0)) continue;          // (the list of 2026-12-24, PR 4: the look's surface is RDList31c.cpp's)
			// (none in a loaded town's section: the port's harbour has its own water there at the same height (the list of 2026-11-11))
			if (D.bTownHole)
			{
				const double Qx = X0 + (I + 0.5) * St, Qy = Y0 + (J + 0.5) * St;
				if (FMath::Abs(Qx - D.TownAt.X) < D.TownHalfM && FMath::Abs(Qy - D.TownAt.Y) < D.TownHalfM) continue;
			}
			const int32 Sec = !Kind ? 3 : (Kind == 1 ? 1 : (Kind == 6 ? 2 : 0));
			FRDWChunkData::FWater& Wt = D.Water[Sec];
			const int32 Base = Wt.V.Num();
			const int32 Ij[4][2] = { { I, J }, { I + 1, J }, { I, J + 1 }, { I + 1, J + 1 } };
			for (int32 Q = 0; Q < 4; ++Q)
			{
				const FRDWSample& Sq = *Qs[Q];
				const float Hv = Kind ? (Sq.WaterKind ? Sq.Water : Lv) : Sq.H;
				const float Zw = Kind ? W.ToZ(Hv) + (Kind == 1 ? 0.f : 2.f) : Zat(Ij[Q][0], Ij[Q][1]) + 6.f;
				Wt.V.Add(FVector(Ij[Q][0] * St * 100.0, Ij[Q][1] * St * 100.0, Zw));
				Wt.UV.Add(FVector2D(U0 / 4.0 + Ij[Q][0] * St / 16.0, V0 / 4.0 + Ij[Q][1] * St / 16.0));
				Wt.C.Add(FLinearColor(FMath::Clamp((Sq.Water - Sq.H) / 8.f, 0.f, 1.f), Sq.Lava, 0.f, 1.f));
			}
			Wt.T.Add(Base); Wt.T.Add(Base + 2); Wt.T.Add(Base + 1);
			Wt.T.Add(Base + 1); Wt.T.Add(Base + 2); Wt.T.Add(Base + 3);
			if (Kind && Deep > 0.9f)
			{
				// (she wades no deeper than 90 cm; since 2026-11-12 deeper water's floor follows its depth down to 145 cm under the
				// face, where she swims (RDSwim.cpp: her feet 120 cm under it), each corner by its own depth so the floor has no
				// step where wading turns to swimming. The deep sea's sheet 3 m over the water (Deep > 8 m) is gone: it held
				// nothing (she would have walked off the floor's edge onto the sea bed); the sea is swum)
				const int32 Bb = D.Block.Num();
				for (int32 Q = 0; Q < 4; ++Q)
				{
					const FRDWSample& Sq = *Qs[Q];
					const float Dq = Sq.WaterKind ? Sq.Water - Sq.H : 0.f;
					D.Block.Add(FVector(Ij[Q][0] * St * 100.0, Ij[Q][1] * St * 100.0, W.ToZ(Lv) - 100.f * FMath::Clamp(Dq, 0.9f, FRDWildWorld::SwimFloorWildCm / 100.f)));
				}
				D.BlockT.Add(Bb); D.BlockT.Add(Bb + 2); D.BlockT.Add(Bb + 1);
				D.BlockT.Add(Bb + 1); D.BlockT.Add(Bb + 2); D.BlockT.Add(Bb + 3);
			}
		}
	// ---- the near-water mask (within ~10 m of water, for reeds), by dilation over the vertices
	TArray<uint8> Wet; Wet.SetNumZeroed(Nv * Nv);
	for (int32 K = 0; K < Nv * Nv; ++K) if (Sat(K / Nv, K % Nv).WaterKind) Wet[K] = 1;
	for (int32 Pass = 0; Pass < 5; ++Pass)
	{
		TArray<uint8> Nw = Wet;
		for (int32 I = 1; I + 1 < Nv; ++I)
			for (int32 J = 1; J + 1 < Nv; ++J)
				if (!Wet[I * Nv + J] && (Wet[(I - 1) * Nv + J] || Wet[(I + 1) * Nv + J] || Wet[I * Nv + J - 1] || Wet[I * Nv + J + 1])) Nw[I * Nv + J] = (uint8)(Pass + 2);
		Wet = MoveTemp(Nw);
	}
	// ---- the plants and rocks: each biome present scatters its table's kinds on a jittered grid, kept where it is that
	// biome (its blend weight), its forest is close (the canopy), the ground not too steep, not under water or on a road
	TMap<int32, int32> Present;
	for (int32 K = 0; K < Nv * Nv; K += 7) { const FRDWSample& Q = Sat(K / Nv, K % Nv); Present.FindOrAdd(Q.Biome)++; if (Q.W1 < 0.9f) Present.FindOrAdd(Q.Biome2)++; }
	auto Nearest = [&](double Lx, double Ly, int32& I, int32& J) { I = FMath::Clamp(FMath::RoundToInt(Lx / St), 0, Nv - 1); J = FMath::Clamp(FMath::RoundToInt(Ly / St), 0, Nv - 1); };
	// (the list of 2026-11-14's third phase: the scenery's clearings (L=clear, a square r metres round a point, turned with its place)
	// keep the plants out wherever they reach, across the chunks' edges (PR #67's review: the chunk that laid one took out its own alone))
	TArray<FVector4> Clears;          // (x, y, half size, yaw)
	{
		TArray<FRDWildPlace> Sc;
		const FIntPoint N0 = W.SceneryCellOf(X0, Y0) - FIntPoint(1, 1), N1 = W.SceneryCellOf(X0 + Cm, Y0 + Cm) + FIntPoint(1, 1);
		for (int32 Ci = N0.X; Ci <= N1.X; ++Ci) for (int32 Cj = N0.Y; Cj <= N1.Y; ++Cj) W.SceneryIn(FIntPoint(Ci, Cj), Sc);
		for (const FRDWildPlace& P : Sc)
		{
			if (!W.SceneryKinds.IsValidIndex(P.Scenery)) continue;
			for (const FString& Ln : W.SceneryKinds[P.Scenery].Parts)
			{
				if (!Ln.StartsWith(TEXT("L=clear"))) continue;
				float Rr = 15.f, Ox = 0.f, Oy = 0.f;
				TArray<FString> ClParts; Ln.ParseIntoArray(ClParts, TEXT(";"), true);
				for (const FString& ClPart : ClParts)
				{
					FString ClKey, ClVal; if (!ClPart.Split(TEXT("="), &ClKey, &ClVal)) continue;
					if (ClKey == TEXT("r")) Rr = FCString::Atof(*ClVal); else if (ClKey == TEXT("x")) Ox = FCString::Atof(*ClVal); else if (ClKey == TEXT("y")) Oy = FCString::Atof(*ClVal);
				}
				const float Yr = FMath::DegreesToRadians(P.Yaw);
				Clears.Add(FVector4(P.At.X + Ox * FMath::Cos(Yr) - Oy * FMath::Sin(Yr), P.At.Y + Ox * FMath::Sin(Yr) + Oy * FMath::Cos(Yr), Rr, Yr));
			}
		}
	}
	auto InClear = [&](double Wx, double Wy)
	{
		for (const FVector4& Cl : Clears)
		{
			const double Cdx = Wx - Cl.X, Cdy = Wy - Cl.Y;
			if (FMath::Abs(Cdx) > Cl.Z * 1.5 || FMath::Abs(Cdy) > Cl.Z * 1.5) continue;
			const double Cu = Cdx * FMath::Cos(Cl.W) + Cdy * FMath::Sin(Cl.W), Cv = -Cdx * FMath::Sin(Cl.W) + Cdy * FMath::Cos(Cl.W);
			if (FMath::Abs(Cu) < Cl.Z && FMath::Abs(Cv) < Cl.Z) return true;
		}
		return false;
	};
	// (the list of 2026-12-14's PR 3 (RDList28a.cpp): the neighbourhood rules' state for this job, made when its table has one)
	TUniquePtr<FRDWScatter28> N28;
	if (D.Layers28 != 0 && D.Rules28.IsValid() && D.Rules28->Neigh > 0)
	{
		TArray<int32> Pr; Present.GetKeys(Pr);
		N28 = MakeUnique<FRDWScatter28>(W, D, S, Clears, Pr);
	}
	// (the list of 2026-12-14's PR 5 (RDList28c.cpp): a trail's own keep-off for every plant whose entry has no path rule of its own (a
	// neighbouring biome's heather, bearberry or fern blended over a forest path stood on it): grass and flowers off its bed and 0.15 m,
	// bushes 0.8 m, trees, logs and rocks 1.2 m, each thinning over a soft band past that (1.2, 1.5 and 1.0 m), the woody ones out of its
	// clearings too; nothing where no trail reaches the chunk, nor with rd.Trails28 0 as the job was asked: the wilds then as before)
	TArray<FVector4> Tr28Segs; TArray<double> Tr28Half; TArray<FVector> Tr28Clear;
	// (PR 11, PR #272's review: and as far as the forests' longest debris keeps off a trail: a log rooted by the edge lay across one past it)
	const double Tr28Mg = 4.0 + (D.Rules28.IsValid() ? (double)D.Rules28->MaxDebrisKeepM : 0.0);
	if (D.Trails28 != 0) RDWildTrailSegs28(W, FBox2D(FVector2D(X0 - Tr28Mg, Y0 - Tr28Mg), FVector2D(X0 + Cm + Tr28Mg, Y0 + Cm + Tr28Mg)), Tr28Segs, Tr28Half, Tr28Clear);
	// (the distance from the nearest trail's edge, CapM when none is nearer; 0 inside a clearing for the woody ones)
	auto Trail28Edge = [&](double Px, double Py, double CapM, bool bWoody) -> double
	{
		const FVector2D Pt(Px, Py);
		double Best = CapM;
		if (bWoody) for (const FVector& Cl : Tr28Clear) if (FVector2D::Distance(Pt, FVector2D(Cl.X, Cl.Y)) < Cl.Z) return 0.0;
		for (int32 K = 0; K < Tr28Segs.Num(); ++K)
		{
			const FVector4& Sg = Tr28Segs[K];
			const double Rr = Tr28Half[K] + Best;
			if (Px < FMath::Min(Sg.X, Sg.Z) - Rr || Px > FMath::Max(Sg.X, Sg.Z) + Rr || Py < FMath::Min(Sg.Y, Sg.W) - Rr || Py > FMath::Max(Sg.Y, Sg.W) + Rr) continue;
			const FVector2D A(Sg.X, Sg.Y), Bv(Sg.Z, Sg.W), Ab = Bv - A;
			const double L2 = Ab.SizeSquared();
			const double Tt = L2 > 1e-9 ? FMath::Clamp(FVector2D::DotProduct(Pt - A, Ab) / L2, 0.0, 1.0) : 0.0;
			Best = FMath::Min(Best, FMath::Max(0.0, FVector2D::Distance(Pt, A + Ab * Tt) - Tr28Half[K]));
		}
		return Best;
	};
	// (the list of 2026-12-14's PR 10 (RDList28h.cpp): the landmarks' sites within the widest landmark rule's reach of the chunk, when the job's
	// table has one)
	TArray<FVector2D> Lm28;
	if (D.Layers28 != 0 && D.Rules28.IsValid() && D.Rules28->Landmark > 0)
	{
		const double Mr = D.Rules28->MaxLandmarkM + 1.0;
		W.LandmarksIn28(FBox2D(FVector2D(X0 - Mr, Y0 - Mr), FVector2D(X0 + Cm + Mr, Y0 + Cm + Mr)), Lm28);
	}
	// (the list of 2026-12-14's PR 15 (RDList28m.cpp): with rd.WildPcg28 1 as the job was asked, what the scatter reads kept for the
	// chunk's PCG graphs; the entries they cover are passed by below)
	if (D.Pcg28 != 0 && D.Pcg28Cover.IsValid() && D.Pcg28Cover->Covered > 0)
		RDWildPcg28Field(W, D, S, Z, Nb, FineN, FineSlope, Wet, Clears, Tr28Segs, Tr28Half, Tr28Clear, Lm28, Present);
	for (const auto& Kv : Present)
	{
		const int32 Bi = Kv.Key;
		if (!W.Biomes.IsValidIndex(Bi)) continue;
		const FRDWildBiome& B = W.Biomes[Bi];
		for (int32 Fi = 0; Fi < B.Foliage.Num(); ++Fi)
		{
			const FRDWildFoliage& F = B.Foliage[Fi];
			// (the list of 2026-12-14's PR 2 (RDList28a.cpp): with rd.WildLayers28 on as the job was asked, the entry's own salt (its biome, mesh
			// and which of that mesh's entries) instead of its index, and its rules; off, nothing below differs from before)
			const FRDWLayers28::FEntry* L28 = (D.Layers28 != 0 && D.Rules28.IsValid() && D.Rules28->By.IsValidIndex(Bi) && D.Rules28->By[Bi].IsValidIndex(Fi)) ? &D.Rules28->By[Bi][Fi] : nullptr;
			// (PR 10, RDList28h.cpp: an entry appended for rd.Grass28 or rd.Meadows28 is laid only with its switch and the rules on)
			if (F.bGateOnly28 && (!L28 || L28->bOff)) continue;
			if (F.bSavannahOnly28 && D.Savannah28 == 0) continue;   // (the list of 2026-12-14's PR 12, RDList28j.cpp: laid only with rd.Savannah28)
			if (!RDWildJungle28Lays(F, D.Jungle28)) continue;       // (the list of 2026-12-14's PR 13: the jungle's dressing or PR 4's stand-ins, by rd.Jungle28 as the job was asked)
			if (!RDWildLava29Lays(F, D.Lava29)) continue;           // (the list of 2026-12-17's PR 13b: the burned land's, by rd.Lava29 as the job was asked)
			if (!RDWildSteppes34Lays(F, D.Steppes34)) continue;     // (the list of 2026-12-28, PR 15: the lush steppes', by rd.Steppes34 as the job was asked)
			// (PR 11 (RDList28i.cpp): the table's density, the entry's own but in the forests' table (rd.Forests28 1), where 977 forests'
			// entries (their own 0) take theirs)
			const float Dn28 = L28 ? L28->Density : F.Density;
			if (Dn28 <= 0.f || F.Crop >= 0) continue;          // (a field crop goes in its rows: below)
			if (RDWildPcg28Covers(D, Bi, Fi) && D.Pcg28Field.IsValid()) { ++D.Pcg28Skipped; continue; }          // (PR 15: laid by its kind's PCG graph, RDList28m.cpp)
			double Sp; int32 Ng; RDWildCells28(Cm, Dn28, D.Layers28 != 0, Sp, Ng);
			FRDWChunkData::FInst Ins; Ins.Biome = Bi; Ins.Foliage = Fi; Ins.bNear = F.bNearOnly;
			const bool bTree = F.Kind == TEXT("tree");
			const bool bCrop = F.Kind == TEXT("crop");
			const FRDWildLayer28* R28 = L28 && L28->bAny ? &L28->L : nullptr;
			FRDWChunkData::FInst Far28; Far28.Biome = Bi; Far28.Foliage = Fi; Far28.bNear = F.bNearOnly; Far28.bFar28 = true;
			if (R28) { Ins.Cull28 = FMath::Max(0.f, R28->CullM) * 100.f; Far28.Cull28 = FMath::Clamp(R28->FarCullM, 0.f, 40.f) * 100.f; }
			const bool bFar28 = R28 && Far28.Cull28 > 0.f && R28->FarShare > 0.f;
			// (PR 5: the trails' keep-off for an entry with no path rule of its own (one with PR 3's takes the trails in its rule's
			// distance); its distance, soft band and whether it is woody, by its kind)
			const bool bTr28 = (Tr28Segs.Num() > 0 || Tr28Clear.Num() > 0) && !(R28 && R28->bUsePaths);
			const bool bTr28Woody = bTree || F.Kind == TEXT("bush") || F.Kind == TEXT("log");
			const bool bTr28Big = bTree || F.Kind == TEXT("log") || F.Kind == TEXT("rock");
			// (PR 11: debris (the forests' table only) kept off by its whole length besides: a fallen tree's point 1.2 m off a path lay across it)
			const double Tr28Keep = (bTr28Big ? 1.2 : F.Kind == TEXT("bush") ? 0.8 : 0.15)
				+ (L28 && L28->bDebris ? L28->DebrisReach / 100.0 * F.ScaleMax * (R28 && R28->bUseScale ? FMath::Max(1.f, R28->ScaleMulMax) : 1.f) : 0.0);
			const double Tr28Soft = bTr28Big ? 1.0 : F.Kind == TEXT("bush") ? 1.5 : 1.2;
			// (PR 3: an entry with a neighbourhood rule decided over the chunk and a margin round it, as each chunk decides its own)
			TArray<FRDWScatter28Own> Own28;
			const bool bN28 = N28.IsValid() && L28 && L28->bNeigh && N28->Own(Bi, Fi, Own28);
			for (int32 Gi = 0; Gi < Ng; ++Gi)
				for (int32 Gj = 0; Gj < Ng; ++Gj)
				{
					const int32 Wx = D.Coord.X * Ng + Gi, Wy = D.Coord.Y * Ng + Gj;
					const uint32 Hs = L28 ? L28->Salt : (uint32)(Bi * 131 + Fi * 7919);
					const double Lx = (Gi + FRDWildWorld::Rand01(Wx, Wy, Hs + 1u)) * Sp, Ly = (Gj + FRDWildWorld::Rand01(Wx, Wy, Hs + 2u)) * Sp;
					int32 I, J; Nearest(Lx, Ly, I, J);
					const FRDWSample& Q = Sat(I, J);
					FRDWLayer28Eval E28;
					if (bN28)
					{
						if (!Own28.IsValidIndex(Gi * Ng + Gj) || !Own28[Gi * Ng + Gj].bKeep) continue;
						E28 = Own28[Gi * Ng + Gj].E;
					}
					else
					{
						float Wb = Q.Biome == Bi ? Q.W1 : (Q.Biome2 == Bi ? 1.f - Q.W1 : 0.f);
						if (Wb <= 0.f) continue;
						// (a forest's trees follow its canopy; an open biome's few trees stand anywhere: its canopy is 0, and the
						// factor took every one of them, the savannah's acacias too)
						if (bTree && B.Canopy > 0.05f) Wb *= FMath::Clamp(Q.Canopy / B.Canopy, 0.f, 1.2f);
						if (F.Clump > 0.f) Wb *= RDWCSmooth(-0.1f, 0.35f, FRDWildWorld::Fbm(X0 + Lx, Y0 + Ly, 1.0 / 60.0, 2, Hs + 3u)) * F.Clump + (1.f - F.Clump);
						// (the list of 2026-11-11: a meadow's trees in clusters and strips, its clearings bare)
						if (F.Grove > 0.f) Wb *= FMath::Lerp(1.f, W.Grove(X0 + Lx, Y0 + Ly), FMath::Clamp(F.Grove, 0.f, 1.f));
						if (Q.Road > 0.15f || Q.Terrace > 0.f || (Q.Snow > 0.85f && !bTree && F.Kind != TEXT("rock") && F.Kind != TEXT("ice"))) continue;
						if (Clears.Num() > 0 && InClear(X0 + Lx, Y0 + Ly)) continue;
						if (bCrop ? Q.Field < 0.5f : (Q.Field > 0.3f && F.Kind != TEXT("rock"))) continue;
						// (a farmstead's yard: its grass only (its house, barn and paddock stand there))
						if (Q.FarmKind == 4 && F.Kind != TEXT("grass") && F.Kind != TEXT("flower")) continue;
						if (F.bWade34) { if (!RDSteppes34Wades(Q, Wet[I * Nv + J] != 0)) continue; }          // (the list of 2026-12-28, PR 15: reeds in the shallows)
						else if (F.NearWater < 0.f) { if (!Q.WaterKind || Q.WaterKind == 1) continue; }
						else if (Q.WaterKind) continue;
						else if (F.NearWater > 0.f && !Wet[I * Nv + J]) continue;
						// (PR 15 of 2026-12-28: a steppe's plant of the land only where its whole quad is dry: its nearest corner may be, and it a metre into a stream)
						if ((F.Steppes34 != 0 || D.PoolsNear34.IsValid()) && !F.bWade34 && F.NearWater >= 0.f)
						{
							const int32 Iq = FMath::Clamp(FMath::FloorToInt(Lx / St), 0, Nv - 2), Jq = FMath::Clamp(FMath::FloorToInt(Ly / St), 0, Nv - 2);
							if (Sat(Iq, Jq).WaterKind || Sat(Iq + 1, Jq).WaterKind || Sat(Iq, Jq + 1).WaterKind || Sat(Iq + 1, Jq + 1).WaterKind) continue;
						}
						if (FineSlope[I * Nv + J] > F.SlopeMax) continue;
						if (D.bTownHole && FMath::Abs(X0 + Lx - D.TownAt.X) < D.TownHalfM + 6.0 && FMath::Abs(Y0 + Ly - D.TownAt.Y) < D.TownHalfM + 6.0) continue;
						// (the list of 2026-12-14: the entry's rules at the point, the ground's height from its quad's corners (as the plant's own
						// below) and the slope SlopeMax reads; a rule only takes away)
						if (R28)
						{
							const int32 Ia = FMath::Clamp(FMath::FloorToInt(Lx / St), 0, Nv - 2), Ja = FMath::Clamp(FMath::FloorToInt(Ly / St), 0, Nv - 2);
							const float Ax = (float)(Lx / St - Ia), Ay = (float)(Ly / St - Ja);
							const float Za = FMath::Lerp(FMath::Lerp(Zat(Ia, Ja), Zat(Ia + 1, Ja), Ax), FMath::Lerp(Zat(Ia, Ja + 1), Zat(Ia + 1, Ja + 1), Ax), Ay);
							E28 = RDWildLayer28Eval(*R28, L28->Field, X0 + Lx, Y0 + Ly, W.FromZ(Za), FineSlope[I * Nv + J]);
							Wb *= E28.Keep;
							if (Wb <= 0.f) continue;
						}
						// (PR 11 (RDList28i.cpp): the forests' clearings, the noise's lows and the forest paths' meeting places; as
						// FRDWScatter28's Decide takes them)
						if (L28 && L28->bOpen)
						{
							Wb *= RDWildForest28Keep(*L28, RDWildForestOpen28(W, X0 + Lx, Y0 + Ly, Tr28Clear));
							if (Wb <= 0.f) continue;
						}
						// (the list of 2026-12-28, PR 15: the woods, the open side and the shores; none on an outcrop's rock)
						if (F.Steppes34 != 0 || D.PoolsNear34.IsValid())
						{
							Wb *= RDSteppes34Share(F, W, X0 + Lx, Y0 + Ly, D.PoolsNear34.Get());
							if (Wb <= 0.f) continue;
						}
						if (FRDWildWorld::Rand01(Wx, Wy, Hs + 4u) > Wb) continue;
					}
					// (PR 10: near the landmarks, a draw of the point's own after its other rules, whichever way they were decided)
					if (R28 && R28->bUseLandmark && FRDWildWorld::Rand01(Wx, Wy, Hs + 0x2810u) > RDWildLandmark28Factor(*R28, Lm28, X0 + Lx, Y0 + Ly)) continue;
					if (RDWildJungle28Thinned(F, D.Jungle28Density, Wx, Wy, Hs)) continue;          // (PR 13: rd.Jungle28Density, the dressing's cost measured)
					if (RDWildLava29Thinned(F, D.Lava29, Wx, Wy, Hs)) continue;          // (the list of 2026-12-17's PR 13b: the volcanoes' green plants thinned)
					if (RDWildSteppes34Thinned(F, D.Steppes34Density, Wx, Wy, Hs)) continue;          // (the list of 2026-12-28, PR 15: rd.Steppes34Density, their cost measured)
					if (D.Lava31.IsValid() && RDWildLava31Off(W, D.Lava31.Get(), F, X0 + Lx, Y0 + Ly, Wx, Wy, Hs)) continue;          // (the list of 2026-12-24, PR 4: none on the lava)
					if (bTr28)
					{
						// (none within its distance of the edge, thinning to none taken past the soft band: a draw of the point's own)
						const double Ed = Trail28Edge(X0 + Lx, Y0 + Ly, Tr28Keep + Tr28Soft, bTr28Woody);
						if (Ed < Tr28Keep) continue;
						if (Ed < Tr28Keep + Tr28Soft && FRDWildWorld::Rand01(Wx, Wy, Hs + 28u) > RDWCSmooth((float)Tr28Keep, (float)(Tr28Keep + Tr28Soft), (float)Ed)) continue;
					}
					// (its height: the ground's, from the quad's corners)
					const int32 I0 = FMath::Clamp(FMath::FloorToInt(Lx / St), 0, Nv - 2), J0 = FMath::Clamp(FMath::FloorToInt(Ly / St), 0, Nv - 2);
					const float Fx = (float)(Lx / St - I0), Fy = (float)(Ly / St - J0);
					float Zc = FMath::Lerp(FMath::Lerp(Zat(I0, J0), Zat(I0 + 1, J0), Fx), FMath::Lerp(Zat(I0, J0 + 1), Zat(I0 + 1, J0 + 1), Fx), Fy);
					// (the list of 2026-11-27: on the drawn triangle, split from (i+1, j) to (i, j+1) as the ground mesh is wound)
					if (RDScrub18On())
						Zc = Fx + Fy <= 1.f ? Zat(I0, J0) + (Zat(I0 + 1, J0) - Zat(I0, J0)) * Fx + (Zat(I0, J0 + 1) - Zat(I0, J0)) * Fy
							: Zat(I0 + 1, J0 + 1) + (Zat(I0, J0 + 1) - Zat(I0 + 1, J0 + 1)) * (1.f - Fx) + (Zat(I0 + 1, J0) - Zat(I0 + 1, J0 + 1)) * (1.f - Fy);
					if (F.NearWater < 0.f) Zc = W.ToZ(Q.Water) + 3.f;
					float Sc = FMath::Lerp(F.ScaleMin, F.ScaleMax, FRDWildWorld::Rand01(Wx, Wy, Hs + 5u));
					if (R28) Sc *= E28.Scale;          // (the list of 2026-12-14: patches of tall and short)
					const float Yaw = FRDWildWorld::Rand01(Wx, Wy, Hs + 6u) * 360.f;
					FQuat Rq = FQuat(FVector::UpVector, FMath::DegreesToRadians(Yaw));
					// (PR 10: on a rise, leaning down the prevailing wind by the curve rule's share of a full rise)
					if (R28 && R28->bUseCurve && R28->CurveLeanDeg > 0.f && E28.Rise > 0.f) Rq = RDWildLean28(W, R28->CurveLeanDeg * E28.Rise) * Rq;
					if (F.bAlign || RDScrub18Align(F)) Rq = FQuat::FindBetweenNormals(FVector::UpVector, FineN[I * Nv + J]) * Rq;
					FVector Loc(Lx * 100.0, Ly * 100.0, Zc - F.Sink * Sc - RDScrub18ExtraSink(F, Sc, FineN[I * Nv + J]));
					// (PR 11 (RDList28i.cpp): debris lying along the slope: on the drawn triangle's normal, its long axis along the contour
					// (a log at rest across the fall line), its box's bottom on the ground along that normal)
					if (L28 && L28->bDebris && F.NearWater >= 0.f)
					{
						FVector Nt = FineN[I * Nv + J];
						if (RDScrub18On())
						{
							const float Sc100 = (float)(St * 100.0);
							const float Gx = Fx + Fy <= 1.f ? (Zat(I0 + 1, J0) - Zat(I0, J0)) / Sc100 : (Zat(I0 + 1, J0 + 1) - Zat(I0, J0 + 1)) / Sc100;
							const float Gy = Fx + Fy <= 1.f ? (Zat(I0, J0 + 1) - Zat(I0, J0)) / Sc100 : (Zat(I0 + 1, J0 + 1) - Zat(I0 + 1, J0)) / Sc100;
							Nt = FVector(-Gx, -Gy, 1.f).GetSafeNormal();
						}
						const double Hn = FVector2D(Nt.X, Nt.Y).Size();
						float Yd = Hn > 0.02 ? FMath::RadiansToDegrees(FMath::Atan2((float)Nt.Y, (float)Nt.X)) + 90.f : Yaw;
						Yd += L28->DebrisYaw + (FRDWildWorld::Rand01(Wx, Wy, Hs + 0x28E1u) * 2.f - 1.f) * L28->DebrisJitter;
						if (FRDWildWorld::Rand01(Wx, Wy, Hs + 0x28E2u) < 0.5f) Yd += 180.f;
						Rq = FQuat::FindBetweenNormals(FVector::UpVector, Nt) * FQuat(FVector::UpVector, FMath::DegreesToRadians(Yd));
						Loc = FVector(Lx * 100.0, Ly * 100.0, Zc) - Nt * (double)(L28->DebrisSink * Sc);
					}
					// (the list of 2026-12-24's PR 3 (RDList31b.cpp): a volcanic biome's low plant held to the drawn ground, or not laid)
					if (D.Clump31 != 0 && !RDWildClump31(F, Sc, Z, Nb, St, Rq, Loc)) continue;
					const FTransform Xf(Rq, Loc, FVector(Sc));
					// (the list of 2026-12-14: a far form's share on its own component, culled farther; the colour's shift beside each)
					FRDWChunkData::FInst& To = bFar28 && FRDWildWorld::Rand01(Wx, Wy, Hs + 8u) < R28->FarShare ? Far28 : Ins;
					To.X.Add(Xf);
					if (R28 && R28->bUseColor) To.Tint28.Add(E28.Tint);
				}
			if (Ins.X.Num() > 0) D.Inst.Add(MoveTemp(Ins));
			if (Far28.X.Num() > 0) D.Inst.Add(MoveTemp(Far28));
		}
	}
	// ---- the list of 2026-12-14's PR 10 (RDList28h.cpp): the groups of rd.Grass28 and rd.Meadows28 (outcrops, lone trees, clusters, a
	// meadow's rock-and-bush groups) whose site is in the chunk, by the world's functions alone
	if (D.Layers28 != 0 && D.Rules28.IsValid() && D.Rules28->Groups.Num() > 0) RDWildGroups28Chunk(W, D);
	// ---- the list of 2026-11-07: "the farm terrain should have regular lines of crops, like corn, cabbages, potatoes,
	// pumpkins": each field in the chunk planted in rows along its own way, RowM apart, a plant every StepM along a row (the
	// crop's kinds mixed by their Density), on the world's grid of rows so that a field goes on across the chunks' edges; a
	// plant where the field is whole (Field 0.5 or more: its hedgerow left bare), off roads, water and steep ground
	// (the list of 2026-12-14's PR 9 (RDList28g.cpp): with rd.Farms28 1 as the job was asked, each crop laid by its layout (rows with a
	// noise and gaps, broadcast, patches), thinning toward its field's edge, and the edges' weeds, wildflowers and tall grass; 0, the rows
	// below as before)
	if (D.Farms28 != 0 && D.FarmRules28.IsValid() && D.FarmRules28->Crops.Num() > 0 && W.Biomes.IsValidIndex(W.FarmsBiome) && W.Biomes[W.FarmsBiome].Crops.Num() > 0)
	{
		const FRDWFarmCtx28 Fx{ S, Z, FineSlope, Nv, Nb, St, X0, Y0, Cm, Trail28Edge, InClear };
		RDWildFarms28Chunk(W, D, Fx);
	}
	else if (W.Biomes.IsValidIndex(W.FarmsBiome) && W.Biomes[W.FarmsBiome].Crops.Num() > 0)
	{
		const int32 Bi = W.FarmsBiome;
		const FRDWildBiome& B = W.Biomes[Bi];
		struct FFieldIn { int32 Crop = -1; float Ang = 0.f; uint8 Stage = 0; FBox2D Box = FBox2D(ForceInit); };
		TMap<FIntPoint, FFieldIn> Fields;
		for (int32 I = 0; I < Nv; ++I)
			for (int32 J = 0; J < Nv; ++J)
			{
				const FRDWSample& Q = Sat(I, J);
				if (Q.FieldCrop < 0 || Q.Field < 0.3f) continue;
				FFieldIn& Fd = Fields.FindOrAdd(Q.FieldCell);
				Fd.Crop = Q.FieldCrop; Fd.Ang = Q.FieldAng; Fd.Stage = Q.FieldStage; Fd.Box += FVector2D(I * St, J * St);
			}
		TMap<int32, FRDWChunkData::FInst> ByKind, ByKindFar28;
		for (const auto& Kv : Fields)
		{
			const FFieldIn& Fd = Kv.Value;
			if (!B.Crops.IsValidIndex(Fd.Crop)) continue;
			TArray<int32> Kinds; float Wsum = 0.f;
			for (int32 Fi = 0; Fi < B.Foliage.Num(); ++Fi) if (B.Foliage[Fi].Crop == Fd.Crop && B.Foliage[Fi].Density > 0.f) { Kinds.Add(Fi); Wsum += B.Foliage[Fi].Density; }
			if (Kinds.Num() == 0) continue;
			const float RowM = FMath::Max(0.3f, B.Crops[Fd.Crop].RowM);
			float StepM = 1e9f; for (const int32 Fi : Kinds) StepM = FMath::Min(StepM, FMath::Max(0.25f, B.Foliage[Fi].StepM));
			const FVector2D Dir(FMath::Cos(Fd.Ang), FMath::Sin(Fd.Ang)), Acr(-Dir.Y, Dir.X);
			// (the field's part in the chunk, 2 m out, in its rows' frame (world metres: the grid of rows is the world's))
			const FBox2D Bx(Fd.Box.Min - FVector2D(St), Fd.Box.Max + FVector2D(St));
			float Umin = 1e30f, Umax = -1e30f, Vmin = 1e30f, Vmax = -1e30f;
			for (int32 Cc = 0; Cc < 4; ++Cc)
			{
				const FVector2D P(X0 + ((Cc & 1) ? Bx.Max.X : Bx.Min.X), Y0 + ((Cc & 2) ? Bx.Max.Y : Bx.Min.Y));
				const float U = (float)FVector2D::DotProduct(P, Dir), V = (float)FVector2D::DotProduct(P, Acr);
				Umin = FMath::Min(Umin, U); Umax = FMath::Max(Umax, U); Vmin = FMath::Min(Vmin, V); Vmax = FMath::Max(Vmax, V);
			}
			const uint32 Hs = HashCombine(GetTypeHash(Kv.Key), 0xC809u);
			for (int32 Rn = FMath::FloorToInt(Vmin / RowM); Rn <= FMath::CeilToInt(Vmax / RowM); ++Rn)
				for (int32 Sn = FMath::FloorToInt(Umin / StepM); Sn <= FMath::CeilToInt(Umax / StepM); ++Sn)
				{
					// (a row's plants a little off their marks; now and then one missing)
					const float J1 = FRDWildWorld::Rand01(Rn, Sn, Hs + 1u), J2 = FRDWildWorld::Rand01(Rn, Sn, Hs + 2u), J3 = FRDWildWorld::Rand01(Rn, Sn, Hs + 3u);
					if (J3 < 0.04f) continue;
					const double U = (Sn + 0.5 + (J1 - 0.5) * 0.3) * StepM, V = (Rn + 0.5 + (J2 - 0.5) * 0.12) * RowM;
					const double Wx = Dir.X * U + Acr.X * V, Wy = Dir.Y * U + Acr.Y * V;
					const double Lx = Wx - X0, Ly = Wy - Y0;
					if (Lx < 0.0 || Ly < 0.0 || Lx >= Cm || Ly >= Cm) continue;
					int32 I, J; Nearest(Lx, Ly, I, J);
					const FRDWSample& Q = Sat(I, J);
					if (Q.FieldCell != Kv.Key || Q.Field < 0.5f || Q.Road > 0.1f || Q.WaterKind || Q.Terrace > 0.f) continue;
					// (the list of 2026-11-08b: the strips divided by their furrows: none sown within 0.8 m of a strip's edge, from
					// the plant's own place (the samples are 2 m apart))
					if (Q.StripW > 0.f)
					{
						const double Vs = Wx * Acr.X + Wy * Acr.Y + Q.StripOff;
						const double Fs = Vs / Q.StripW - FMath::FloorToDouble(Vs / Q.StripW);
						if (FMath::Min(Fs, 1.0 - Fs) * Q.StripW < 0.8) continue;
					}
					if (FineSlope[I * Nv + J] > 22.f) continue;
					if (D.bTownHole && FMath::Abs(Wx - D.TownAt.X) < D.TownHalfM + 6.0 && FMath::Abs(Wy - D.TownAt.Y) < D.TownHalfM + 6.0) continue;
					// (its kind: the crop's kinds by their Density; one kind a step, the same each time it is made)
					float Pick = FRDWildWorld::Rand01(Rn, Sn, Hs + 4u) * Wsum; int32 Fi = Kinds.Last();
					for (const int32 Ki : Kinds) { if (Pick < B.Foliage[Ki].Density) { Fi = Ki; break; } Pick -= B.Foliage[Ki].Density; }
					const FRDWildFoliage& F = B.Foliage[Fi];
					// (a kind planted sparser than the crop's finest step leaves its other steps empty)
					if (F.StepM > StepM * 1.01f && FRDWildWorld::Rand01(Rn, Sn, Hs + 5u) > StepM / F.StepM) continue;
					const int32 I0 = FMath::Clamp(FMath::FloorToInt(Lx / St), 0, Nv - 2), J0 = FMath::Clamp(FMath::FloorToInt(Ly / St), 0, Nv - 2);
					const float Fx = (float)(Lx / St - I0), Fy = (float)(Ly / St - J0);
					const float Zc = FMath::Lerp(FMath::Lerp(Zat(I0, J0), Zat(I0 + 1, J0), Fx), FMath::Lerp(Zat(I0, J0 + 1), Zat(I0 + 1, J0 + 1), Fx), Fy);
					// (the list of 2026-12-14: a crop entry's rules too (its rows' own hash is the field's, kept); PR 9 lays the crops by layout)
					const FRDWLayers28::FEntry* L28 = (D.Layers28 != 0 && D.Rules28.IsValid() && D.Rules28->By.IsValidIndex(Bi) && D.Rules28->By[Bi].IsValidIndex(Fi)) ? &D.Rules28->By[Bi][Fi] : nullptr;
					const FRDWildLayer28* R28 = L28 && L28->bAny ? &L28->L : nullptr;
					FRDWLayer28Eval E28;
					if (R28)
					{
						E28 = RDWildLayer28Eval(*R28, L28->Field, Wx, Wy, W.FromZ(Zc), FineSlope[I * Nv + J]);
						if (FRDWildWorld::Rand01(Rn, Sn, Hs + 9u) >= E28.Keep) continue;
					}
					float Sc = FMath::Lerp(F.ScaleMin, F.ScaleMax, FRDWildWorld::Rand01(Rn, Sn, Hs + 6u)) * (Fd.Stage == 1 ? 0.35f : 1.f);          // (a sprouting field's plants a third of a ripe one's, the list of 2026-11-14)
					if (R28) Sc *= E28.Scale;
					const float Yaw = FRDWildWorld::Rand01(Rn, Sn, Hs + 7u) * 360.f;
					const bool bFarC = R28 && R28->FarCullM > 0.f && R28->FarShare > 0.f && FRDWildWorld::Rand01(Rn, Sn, Hs + 8u) < R28->FarShare;
					FRDWChunkData::FInst& Ins = (bFarC ? ByKindFar28 : ByKind).FindOrAdd(Fi);
					Ins.Biome = Bi; Ins.Foliage = Fi; Ins.bNear = F.bNearOnly;
					if (R28) { Ins.bFar28 = bFarC; Ins.Cull28 = bFarC ? FMath::Clamp(R28->FarCullM, 0.f, 40.f) * 100.f : FMath::Max(0.f, R28->CullM) * 100.f; }
					Ins.X.Add(FTransform(FQuat(FVector::UpVector, FMath::DegreesToRadians(Yaw)), FVector(Lx * 100.0, Ly * 100.0, Zc - F.Sink * Sc), FVector(Sc)));
					if (R28 && R28->bUseColor) Ins.Tint28.Add(E28.Tint);
				}
		}
		for (auto& Kv : ByKind) if (Kv.Value.X.Num() > 0) D.Inst.Add(MoveTemp(Kv.Value));
		for (auto& Kv : ByKindFar28) if (Kv.Value.X.Num() > 0) D.Inst.Add(MoveTemp(Kv.Value));
	}
	// ---- the places whose middle is in it
	{
		TArray<FRDWildPlace> Ps;
		const FIntPoint C0 = W.PlaceCellOf(X0, Y0), C1 = W.PlaceCellOf(X0 + Cm, Y0 + Cm);
		for (int32 Ci = C0.X; Ci <= C1.X; ++Ci) for (int32 Cj = C0.Y; Cj <= C1.Y; ++Cj) W.PlacesIn(FIntPoint(Ci, Cj), Ps);
		for (const FRDWildPlace& P : Ps) if (P.At.X >= X0 && P.At.X < X0 + Cm && P.At.Y >= Y0 && P.At.Y < Y0 + Cm && P.Town < 0) D.Places.Add(P);
		// (the list of 2026-11-08b: "on the farm terrain, there should also be farm houses, barns, fenced in animals, and farm
		// families": a farmstead in each croft field's yard, laid as a place is)
		// (none by a town: FarmAt makes a croft field within 450 m of one pasture)
		W.FarmsteadsIn(X0, Y0, X0 + Cm, Y0 + Cm, D.Places);
		// (the seventh phase: the small points of interest whose point is in it)
		TArray<FRDWildPlace> Pois;
		const FIntPoint Q0 = W.PoiCellOf(X0, Y0), Q1 = W.PoiCellOf(X0 + Cm, Y0 + Cm);
		for (int32 Ci = Q0.X; Ci <= Q1.X; ++Ci) for (int32 Cj = Q0.Y; Cj <= Q1.Y; ++Cj) W.PoisIn(FIntPoint(Ci, Cj), Pois);
		for (const FRDWildPlace& P : Pois) if (P.At.X >= X0 && P.At.X < X0 + Cm && P.At.Y >= Y0 && P.At.Y < Y0 + Cm && !(D.Pools34 != 0 && RDPool34Drowns(W, P.At))) D.Places.Add(P);
		// (the list of 2026-11-12: the structures whose point is in it)
		TArray<FRDWildPlace> Sites;
		// (and the cells round them: a water kind is moved to its shore, out of its own cell by up to 1.3 km)
		const FIntPoint S0 = W.SiteCellOf(X0, Y0) - FIntPoint(1, 1), S1 = W.SiteCellOf(X0 + Cm, Y0 + Cm) + FIntPoint(1, 1);
		for (int32 Ci = S0.X; Ci <= S1.X; ++Ci) for (int32 Cj = S0.Y; Cj <= S1.Y; ++Cj) W.SitesIn(FIntPoint(Ci, Cj), Sites);
		for (const FRDWildPlace& P : Sites) if (P.At.X >= X0 && P.At.X < X0 + Cm && P.At.Y >= Y0 && P.At.Y < Y0 + Cm) D.Places.Add(P);
		// (the list of 2026-11-20's tenth phase: the regions' lookouts whose point is in it)
		W.LookoutsIn(X0, Y0, X0 + Cm, Y0 + Cm, D.Places);
		// (the list of 2026-11-14: the biomes' scenery whose point is in it, from the cells round it too (one by water stands on its
		// shore, up to 400 m from its cell))
		TArray<FRDWildPlace> Scen;
		const FIntPoint N0 = W.SceneryCellOf(X0, Y0) - FIntPoint(1, 1), N1 = W.SceneryCellOf(X0 + Cm, Y0 + Cm) + FIntPoint(1, 1);
		for (int32 Ci = N0.X; Ci <= N1.X; ++Ci) for (int32 Cj = N0.Y; Cj <= N1.Y; ++Cj) W.SceneryIn(FIntPoint(Ci, Cj), Scen);
		for (const FRDWildPlace& P : Scen) if (P.At.X >= X0 && P.At.X < X0 + Cm && P.At.Y >= Y0 && P.At.Y < Y0 + Cm) D.Places.Add(P);
	}
	// (the list of 2026-12-14, round r12a: no instance laid with a scale near 0 or a transform not finite (the renderer's InverseFast
	// asserted 16 to 243 times a run once the savannahs' and jungles' entries were in, and one run ended): such an instance is dropped
	// with its tint, and its biome, entry and scale logged, so the entry that made it is named)
	for (FRDWChunkData::FInst& In : D.Inst)
	{
		const bool bTint = In.Tint28.Num() == In.X.Num();
		if (!bTint && In.Tint28.Num() > 0) In.Tint28.Reset();          // (PR #273's review: never left a different length)
		int32 Bad = 0; FVector BadS = FVector::ZeroVector;
		for (int32 I = In.X.Num() - 1; I >= 0; --I)
		{
			const FTransform& Tx = In.X[I];
			const FVector Sc28 = Tx.GetScale3D();
			if (Tx.IsValid() && !Tx.ContainsNaN() && Sc28.GetAbsMin() > 1e-3 && FMath::Abs(Tx.GetRotation().Size() - 1.0) < 1e-3) continue;
			if (Bad++ == 0) BadS = Sc28;
			In.X.RemoveAt(I, 1, EAllowShrinking::No);
			if (bTint) In.Tint28.RemoveAt(I, 1, EAllowShrinking::No);
		}
		if (Bad > 0)
			UE_LOG(LogTemp, Warning, TEXT("RDWILDSANE28 chunk (%d, %d): %d instances of biome %d entry %d dropped (scale %s)"), D.Coord.X, D.Coord.Y, Bad, In.Biome, In.Foliage, *BadS.ToString());
	}
	D.Inst.RemoveAll([](const FRDWChunkData::FInst& In) { return In.X.Num() == 0; });
	// ---- the list of 2026-12-14's PR 14 (RDList28l.cpp): every marked entry's instances (whatever laid them) given the ground's colour at
	// their root, on the drawn triangle under it
	if (D.Blend28 != 0 && FineC28.Num() == Nv * Nv) RDWildBlend28Chunk(W, D, FineC28);
	D.Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
}
