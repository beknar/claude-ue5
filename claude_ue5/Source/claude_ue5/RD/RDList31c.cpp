// The list of 2026-12-24, PR 4: the lava's look (rd.LavaLook31; pipeline/unreal/lava31.py makes its materials; 888 lava31).
//   Before: the pools and the cones' gullies were whole 2 m quads of one flat orange (the sheet, RDWildChunk.cpp), the rivers a ribbon with
//   cross bands (RDList29l.cpp), the ground round them glowed pale by its vertices' alpha for tens of metres, and plants, rocks and wheel
//   tracks lay on it. Now, with the switch on, all three kinds are one surface:
//   - WHERE the lava lies is one pure function of the world (RDWildLavaEdge31: the distance to its edge in metres, negative inside), from the
//     same rivers, pools and gullies as before, with a noisy outline. The world's height, the walked ground, what burns and the saves are not
//     touched: they ask list 29's functions still.
//   - THE SURFACE is cut on a worker out of the chunk's drawn triangles, whatever step the chunk is drawn at (rd.WildLod): each drawn cell near
//     the lava is divided along its own diagonal and its triangles clipped where the edge's distance is 0, so it lies on the drawn ground
//     (no float, no sink) and its outline has no 2 m steps. The bank's crust goes on past the edge as a second, masked section.
//   - Vertex data: UV0 the metres along and across the flow within an 8 m block, UV1 the block (a procedural mesh keeps half floats: whole
//     metres from a river's head would step), UV2 the edge's distance and the flow's speed, UV3 the flow's way in that frame, colour: R the
//     slope, G the kind / 4, B a slow noise, A the bank's share.
//   - THE GROUND round it is black basalt out to 12 to 25 m (the 2 m grid's own colours and layers, no material changed), with no glow.
//   - Nothing grows on it: the three scatters and the decals ask the same function; no other plant's draw is changed.
//   - Rocks along its banks near her, and thin smoke at three places near her.
//   rd.LavaLook31 0 is the lava as before; changed in play, the chunks are dropped and those round her made again where she stands, once no
//   job is in flight (TryFlipLava31, as the marshes' flip). rd.Lava29 0 in play hides the surfaces with the rest of list 29's lava.
//   rd.GoToLava [river|pool|gully]: she is put down by the nearest, facing it.
#include "RD/RDLava31.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDWildChunkData.h"
#include "RD/RDCombat.h"
#include "RD/RDProcMesh21.h"
#include "RD/RDSection.h"          // (RDLaySane23)
#include "ProceduralMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/DecalComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Async/Async.h"
#include "Containers/Queue.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList31c, Log, All);

static TAutoConsoleVariable<int32> CVarRDLavaLook31(TEXT("rd.LavaLook31"), 1,
	TEXT("The list of 2026-12-24, PR 4: the lava's look: 1 (the default) a crusted, flowing surface cut along a smooth edge, black basalt round it, nothing growing on it; 0 as before. Changed in play the chunks round her are made again"));
static TAutoConsoleVariable<float> CVarRDLavaLook31RockM(TEXT("rd.LavaLook31RockM"), 160.f,
	TEXT("How far from her (m) the lava's banks have their rocks (0: none)"));
static TAutoConsoleVariable<int32> CVarRDLavaLook31Smoke(TEXT("rd.LavaLook31Smoke"), 3,
	TEXT("How many places by the lava within 45 m of her smoke at a time (0: none)"));

int32 RDLavaLook31Switch() { return CVarRDLavaLook31.GetValueOnAnyThread(); }

namespace
{
	constexpr float RDL31cBankMax = 27.f;          // (m; past it the bank is nowhere: RDWildLavaBank31's 25 m and its noise)
	constexpr double RDL31cBlockM = 8.0;
	constexpr double RDL31cGatherM = 48.0;         // (what lies farther than this from a box does not count in it)
	constexpr int32 RDL31cInFlight = 2;

	FORCEINLINE float RDL31cSmooth(float A, float B, float X) { const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return T * T * (3.f - 2.f * T); }
	/** smoothstep's inverse, 0-1 */
	FORCEINLINE float RDL31cInvSmooth(float Y) { return 0.5f - FMath::Sin(FMath::Asin(1.f - 2.f * FMath::Clamp(Y, 0.f, 1.f)) / 3.f); }
	/** the smaller of two distances, the corner where they meet rounded over K metres */
	FORCEINLINE float RDL31cSMin(float A, float B, float K)
	{
		const float H = FMath::Max(K - FMath::Abs(A - B), 0.f) / K;
		return FMath::Min(A, B) - H * H * K * 0.25f;
	}
	FORCEINLINE double RDL31cSegDist(const FVector2D& P, const FVector2D& A, const FVector2D& B, double& T)
	{
		const FVector2D D = B - A; const double L2 = D.SizeSquared();
		T = L2 > 1e-9 ? FMath::Clamp(FVector2D::DotProduct(P - A, D) / L2, 0.0, 1.0) : 0.0;
		return FVector2D::Distance(P, A + D * T);
	}

	/** a volcano's gullies (FRDWildWorld::Sample's own rule: the ridged noise over 0.90 to 0.96, times the cone's share K, drawn from 0.45
	 *  up): the noise's value where that share is reached, less the noise here, over the noise's gradient, is the edge's distance */
	float RDL31cGully(const FRDWildWorld& W, double X, double Y, FVector2D* OutSite)
	{
		const uint32 S = W.Seed + 82u;
		const double Fq = 1.0 / 520.0;
		const float R0 = FRDWildWorld::Ridged(X, Y, Fq, 2, S);
		if (R0 < 0.76f) return 99.f;
		int32 Bi[4]; float Bw[4]; FVector2D Si[4];
		const int32 N = W.Blend(X, Y, Bi, Bw, Si);
		float K = 0.f, Best = 0.f;
		for (int32 Q = 0; Q < N; ++Q)
		{
			if (!W.Biomes.IsValidIndex(Bi[Q]) || W.Biomes[Bi[Q]].Shape != ERDWShape::Volcano) continue;
			const float R = (float)FVector2D::Distance(FVector2D(X, Y), Si[Q]);
			// (the summit's 0.3 comes in over 40 m, not at once: at once it cut the lava along an arc)
			const float Kq = Bw[Q] * (1.f - RDL31cSmooth(2500.f, 5200.f, R)) * FMath::Lerp(0.3f, 1.f, RDL31cSmooth(690.f, 730.f, R));
			K += Kq;
			if (Kq > Best) { Best = Kq; if (OutSite) *OutSite = Si[Q]; }
		}
		if (K <= 0.451f) return 99.f;
		for (const FRDWildTown& Tw : W.Towns) if (Tw.EaseM > 1150.f) K *= RDL31cSmooth(2500.f, 3500.f, (float)FVector2D::Distance(FVector2D(X, Y), Tw.Site));
		if (K <= 0.451f) return 99.f;
		const float Rs = 0.90f + 0.06f * RDL31cInvSmooth(0.45f / K);
		// (five taps 1.5 m apart: their mean rounds the noise's creases, their differences are its gradient; on a crest the gradient is none)
		constexpr double T = 1.5;
		const float Xp = FRDWildWorld::Ridged(X + T, Y, Fq, 2, S), Xm = FRDWildWorld::Ridged(X - T, Y, Fq, 2, S);
		const float Yp = FRDWildWorld::Ridged(X, Y + T, Fq, 2, S), Ym = FRDWildWorld::Ridged(X, Y - T, Fq, 2, S);
		const float Mean = (R0 * 2.f + Xp + Xm + Yp + Ym) / 6.f;
		const float Gx = (Xp - Xm) / (float)(2.0 * T), Gy = (Yp - Ym) / (float)(2.0 * T);
		const float G = FMath::Max(FMath::Sqrt(Gx * Gx + Gy * Gy), 0.0028f);
		return FMath::Clamp((Rs - Mean) / G, -14.f, 99.f);
	}
}

// ================================================================================================ where the lava lies
TSharedPtr<const FRDWLavaNear31, ESPMode::ThreadSafe> RDWildLavaNear31(const FRDWildWorld& W, double X0, double Y0, double X1, double Y1)
{
	TSharedPtr<FRDWLavaNear31, ESPMode::ThreadSafe> N = MakeShared<FRDWLavaNear31, ESPMode::ThreadSafe>();
	const FBox2D Box(FVector2D(X0, Y0), FVector2D(X1, Y1));
	const FVector2D Mid = Box.GetCenter(); const double Rad = Box.GetExtent().Size();
	if (W.bLava29 && (W.LavaRivers29.Num() > 0 || W.LavaPools29.Num() > 0))
	{
		const double G = RDL31cGatherM + 30.0;
		TSet<uint32> Seen; TSet<int32> SeenP;
		TArray<uint32> Found; TArray<int32> FoundP;
		for (int32 I = FMath::FloorToInt((X0 - G) / W.HashM); I <= FMath::FloorToInt((X1 + G) / W.HashM); ++I)
			for (int32 J = FMath::FloorToInt((Y0 - G) / W.HashM); J <= FMath::FloorToInt((Y1 + G) / W.HashM); ++J)
			{
				Found.Reset(); W.LavaSegHash29.MultiFind(FIntPoint(I, J), Found);
				for (const uint32 Id : Found)
				{
					bool bIn = false; Seen.Add(Id, &bIn);
					if (bIn) continue;
					const int32 Ri = (int32)(Id >> 16), Sg = (int32)(Id & 0xFFFFu);
					if (!W.LavaRivers29.IsValidIndex(Ri)) continue;
					const FRDWildWorld::FLavaRiver29& Rv = W.LavaRivers29[Ri];
					if (!Rv.P.IsValidIndex(Sg + 1)) continue;
					FRDWLavaNear31::FSeg S;
					S.A = Rv.P[Sg]; S.B = Rv.P[Sg + 1]; S.Ha = 0.5f * Rv.W[Sg]; S.Hb = 0.5f * Rv.W[Sg + 1];
					S.L0 = Rv.L[Sg]; S.L1 = Rv.L[Sg + 1]; S.Len = Rv.L.Last(); S.River = Ri; S.bToPool = Rv.Pool >= 0;
					double T; const double D = RDL31cSegDist(Mid, S.A, S.B, T);
					if (D > Rad + RDL31cGatherM + FMath::Max(S.Ha, S.Hb)) continue;
					N->Segs.Add(S);
				}
				FoundP.Reset(); W.LavaPoolHash29.MultiFind(FIntPoint(I, J), FoundP);
				for (const int32 Pi : FoundP)
				{
					bool bIn = false; SeenP.Add(Pi, &bIn);
					if (bIn || !W.LavaPools29.IsValidIndex(Pi)) continue;
					if (FVector2D::Distance(Mid, W.LavaPools29[Pi].C) > Rad + RDL31cGatherM + W.LavaPools29[Pi].R * 1.2) continue;
					N->Pools.Add(Pi);
				}
			}
		// (one order whatever cell each was found from: two boxes' answers at a point are the same to the last bit)
		N->Segs.Sort([](const FRDWLavaNear31::FSeg& A, const FRDWLavaNear31::FSeg& B) { return A.River != B.River ? A.River < B.River : A.L0 < B.L0; });
		N->Pools.Sort();
	}
	// (a volcano's cone: its gullies end 5.2 km from its middle; its share changes over kilometres)
	for (int32 I = 0; I <= 2 && !N->bGully; ++I)
		for (int32 J = 0; J <= 2 && !N->bGully; ++J)
		{
			int32 Bi[4]; float Bw[4]; FVector2D Si[4];
			const double Px = FMath::Lerp(X0, X1, I * 0.5), Py = FMath::Lerp(Y0, Y1, J * 0.5);
			const int32 Nb = W.Blend(Px, Py, Bi, Bw, Si);
			for (int32 Q = 0; Q < Nb; ++Q)
				if (Bw[Q] > 0.3f && W.Biomes.IsValidIndex(Bi[Q]) && W.Biomes[Bi[Q]].Shape == ERDWShape::Volcano && FVector2D::Distance(FVector2D(Px, Py), Si[Q]) < 5200.0 + Rad) N->bGully = true;
		}
	if (N->Segs.Num() == 0 && N->Pools.Num() == 0 && !N->bGully) return nullptr;
	return N;
}

float RDWildLavaEdge31(const FRDWildWorld& W, const FRDWLavaNear31* Near, double X, double Y, FRDWLavaAt31* Out)
{
	if (Out) *Out = FRDWLavaAt31();
	if (!Near) return 99.f;
	const FVector2D P(X, Y);
	// ---- the rivers: off the middle less the half width, tapered to a round head (8 m) and, where it meets no pool, foot (10 m)
	float Er = 99.f; int32 Bs = -1;
	auto SegE = [&P](const FRDWLavaNear31::FSeg& S, double& T, double& D) -> float
	{
		D = RDL31cSegDist(P, S.A, S.B, T);
		const float Al = FMath::Lerp(S.L0, S.L1, (float)T);
		const float Ta = RDL31cSmooth(0.f, 8.f, Al) * (S.bToPool ? 1.f : RDL31cSmooth(0.f, 10.f, S.Len - Al));
		return (float)D - FMath::Lerp(S.Ha, S.Hb, (float)T) * FMath::Sqrt(Ta);
	};
	for (int32 I = 0; I < Near->Segs.Num(); ++I)
	{
		double T, D; const float E = SegE(Near->Segs[I], T, D);
		if (E < Er) { Er = E; Bs = I; }
	}
	// ---- the pools
	float Ep = 99.f; int32 Bp = -1;
	for (const int32 I : Near->Pools)
	{
		const FRDWildWorld::FLavaPool29& Pl = W.LavaPools29[I];
		const float D = (float)FVector2D::Distance(P, Pl.C);
		if (D > Pl.R * 1.3f + 60.f) continue;
		const float E = D - W.LavaPoolR29(Pl, X, Y);
		if (E < Ep) { Ep = E; Bp = I; }
	}
	// ---- the gullies
	FVector2D Site = P;
	const float Eg = Near->bGully ? RDL31cGully(W, X, Y, &Site) : 99.f;
	float E = RDL31cSMin(RDL31cSMin(Er, Ep, 2.f), Eg, 2.f);
	if (E > 45.f) return 99.f;
	// (the outline's own noise: 60 cm over 7 m and 15 cm over 2.6 m: uneven, with no corner sharper than a crust's)
	E += 0.60f * FRDWildWorld::Perlin(X / 7.0, Y / 7.0, W.Seed + 0x31A1u) + 0.15f * FRDWildWorld::Perlin(X / 2.6, Y / 2.6, W.Seed + 0x31A2u);
	if (!Out) return E;
	Out->Edge = E;
	if (Er <= Ep && Er <= Eg && Bs >= 0)
	{
		// (along and across from every segment of that river nearly as near, weighed: at a bend they turn over 3 m, not on a line)
		const int32 Ri = Near->Segs[Bs].River;
		double Sw = 0.0, Al = 0.0, Ac = 0.0; FVector2D Dir(0.0, 0.0);
		for (const FRDWLavaNear31::FSeg& S : Near->Segs)
		{
			if (S.River != Ri) continue;
			double T, D; const float Es = SegE(S, T, D);
			const double Wt = FMath::Square(FMath::Max(0.0, 1.0 - (double)(Es - Er) / 3.0));
			if (Wt <= 0.0) continue;
			const FVector2D Dr = (S.B - S.A).GetSafeNormal();
			const FVector2D Rel = P - S.A;
			Sw += Wt; Al += Wt * FMath::Lerp((double)S.L0, (double)S.L1, T);
			Ac += Wt * (FVector2D::CrossProduct(Dr, Rel) >= 0.0 ? D : -D); Dir += Dr * Wt;
		}
		Out->Kind = 1; Out->River = Ri; Out->Along = Al / FMath::Max(Sw, 1e-9); Out->Across = Ac / FMath::Max(Sw, 1e-9);
		Out->Flow = Dir.IsNearlyZero() ? FVector2D(1.0, 0.0) : Dir.GetSafeNormal(); Out->Speed = 0.9f;
	}
	else if (Ep <= Eg && Bp >= 0)
	{
		// (a pool drifts slowly one way, its own: turning round its middle, the cracks' rule drew them as rays out of it (w31b))
		const FVector2D C = W.LavaPools29[Bp].C; double Si = 0.0, Co = 1.0;
		FMath::SinCos(&Si, &Co, UE_DOUBLE_TWO_PI * FMath::Frac(FMath::Abs(C.X * 0.0137 + C.Y * 0.0291)));
		Out->Kind = 2; Out->Flow = FVector2D(Co, Si); Out->Speed = 0.22f;
	}
	else if (Eg < 99.f)
	{
		const FVector2D R = P - Site;
		Out->Kind = 3; Out->Flow = R.Size() > 1.0 ? R.GetSafeNormal() : FVector2D(1.0, 0.0); Out->Speed = 0.6f;          // (down the cone, away from its middle)
	}
	return E;
}

float RDWildLavaEdgeAt31(const FRDWildWorld& W, double X, double Y, FRDWLavaAt31* Out)
{
	const TSharedPtr<const FRDWLavaNear31, ESPMode::ThreadSafe> N = RDWildLavaNear31(W, X - 1.0, Y - 1.0, X + 1.0, Y + 1.0);
	return RDWildLavaEdge31(W, N.Get(), X, Y, Out);
}

float RDWildLavaBank31(const FRDWildWorld& W, double X, double Y, float Edge)
{
	if (Edge >= RDL31cBankMax) return 0.f;
	if (Edge <= 0.f) return 1.f;
	const float R = 12.f + 13.f * FMath::Clamp(0.5f + 0.7f * FRDWildWorld::Perlin(X / 38.0, Y / 38.0, W.Seed + 0x31B1u), 0.f, 1.f);
	const float E = Edge + 2.2f * FRDWildWorld::Perlin(X / 6.0, Y / 6.0, W.Seed + 0x31B2u);
	return 1.f - RDL31cSmooth(0.5f * R, R, E);
}

void RDWildLava31Ground(const FRDWildWorld& W, FRDWChunkData& D, int32 Nv, double X0, double Y0, double St)
{
	// (the neighbourhood scatter asks up to 64 m past the chunk)
	const double Sz = (Nv - 1) * St;
	D.Lava31 = RDWildLavaNear31(W, X0 - 70.0, Y0 - 70.0, X0 + Sz + 70.0, Y0 + Sz + 70.0);
	if (!D.Lava31.IsValid() || D.C.Num() < Nv * Nv) return;
	const FLinearColor Basalt(0.036f, 0.033f, 0.032f);
	for (int32 I = 0; I < Nv; ++I)
		for (int32 J = 0; J < Nv; ++J)
		{
			const int32 K = I * Nv + J;
			const double X = X0 + I * St, Y = Y0 + J * St;
			const float E = RDWildLavaEdge31(W, D.Lava31.Get(), X, Y);
			const float Glow = FMath::Clamp(D.C[K].A, 0.f, 1.f);
			D.C[K].A = 0.f;          // (the glow is the surface's own now: the ground's, on 2 m vertices, was the pale lens far away)
			// (where the world's share is under what is drawn its red tint goes too)
			float B = FMath::Max(RDWildLavaBank31(W, X, Y, E), FMath::Min(1.f, Glow * 1.6f));
			B *= 1.f - FMath::Clamp((float)D.UV3[K].X, 0.f, 1.f);
			if (B <= 0.f) continue;
			// (uneven, so the black is a rock's and not a hole's: a third lighter in patches)
			const float V = 1.f + 0.35f * FRDWildWorld::Perlin(X / 5.0, Y / 5.0, W.Seed + 0x31B3u);
			const FLinearColor Cb(Basalt.R * V, Basalt.G * V, Basalt.B * V);
			D.C[K].R = FMath::Lerp(D.C[K].R, Cb.R, 0.95f * B); D.C[K].G = FMath::Lerp(D.C[K].G, Cb.G, 0.95f * B); D.C[K].B = FMath::Lerp(D.C[K].B, Cb.B, 0.95f * B);
			// (the layers: the rock's detail up, its negative side's leaf litter off; snow, wet, mud and tilled off; sand off, a road's cobbles kept)
			D.UV1[K].X = FMath::Lerp(D.UV1[K].X, 0.9, (double)B); D.UV1[K].Y *= 1.0 - B;
			if (D.UV2[K].X > 0.0) D.UV2[K].X *= 1.0 - B;
			D.UV2[K].Y *= 1.0 - B;
		}
}

bool RDWildLava31Off(const FRDWildWorld& W, const FRDWLavaNear31* Near, const FRDWildFoliage& F, double X, double Y, int32 Wx, int32 Wy, uint32 Hs)
{
	if (!Near) return false;
	const float E = RDWildLavaEdge31(W, Near, X, Y);
	if (E >= RDL31cBankMax) return false;
	const bool bRock = F.Kind == TEXT("rock");
	if (E < (bRock ? 0.3f : F.Kind == TEXT("tree") || F.Kind == TEXT("log") || F.Kind == TEXT("bush") ? 1.6f : 0.8f)) return true;
	return !bRock && FRDWildWorld::Rand01(Wx, Wy, Hs + 0x31C1u) < RDWildLavaBank31(W, X, Y, E);
}

// ================================================================================================ the surface
namespace
{
	/** a chunk's drawn ground, copied from its mesh (every Ev-th vertex, the border's last always), and its height and normal between */
	struct FRDL31cGrid
	{
		TArray<int32> Ix; int32 M = 0, Ev = 1; double StCm = 200.0;
		TArray<float> Z, Road; TArray<FVector3f> N;
		bool Fill(const FProcMeshSection* S, int32 Nv, int32 InEv, double InStCm)
		{
			if (!S) return false;
			Ev = FMath::Max(1, InEv); StCm = InStCm; Ix.Reset();
			for (int32 I = 0; I < Nv; I += Ev) Ix.Add(I);
			if (Ix.Last() != Nv - 1) Ix.Add(Nv - 1);
			M = Ix.Num();
			const int32 Mm = M * M;
			if (S->ProcVertexBuffer.Num() < Mm) return false;
			Z.SetNumUninitialized(Mm); Road.SetNumUninitialized(Mm); N.SetNumUninitialized(Mm);
			for (int32 I = 0; I < Mm; ++I)
			{
				const FProcMeshVertex& V = S->ProcVertexBuffer[I];
				Z[I] = (float)V.Position.Z; Road[I] = FMath::Clamp((float)V.UV3.X, 0.f, 1.f); N[I] = FVector3f(V.Normal);
			}
			return true;
		}
		double Cm(int32 A) const { return Ix[A] * StCm; }
		/** a value of the four corners at a cell's (Fx, Fy), on its two drawn triangles (split from (1, 0) to (0, 1), RDWildChunk.cpp) */
		template <typename T> T In(const TArray<T>& V, int32 A, int32 B, float Fx, float Fy) const
		{
			const T Va = V[A * M + B], Vb = V[(A + 1) * M + B], Vc = V[A * M + B + 1], Ve = V[(A + 1) * M + B + 1];
			if (Fx + Fy <= 1.f) return Va + (Vb - Va) * Fx + (Vc - Va) * Fy;
			return Ve + (Vc - Ve) * (1.f - Fx) + (Vb - Ve) * (1.f - Fy);
		}
		void CellAt(double Lx, double Ly, int32& A, int32& B, float& Fx, float& Fy) const
		{
			const double Cs = Ev * StCm;
			A = FMath::Clamp(FMath::FloorToInt32(Lx / Cs), 0, M - 2); B = FMath::Clamp(FMath::FloorToInt32(Ly / Cs), 0, M - 2);
			Fx = (float)FMath::Clamp((Lx - Cm(A)) / (Cm(A + 1) - Cm(A)), 0.0, 1.0); Fy = (float)FMath::Clamp((Ly - Cm(B)) / (Cm(B + 1) - Cm(B)), 0.0, 1.0);
		}
		float ZAt(double Lx, double Ly) const { int32 A, B; float Fx, Fy; CellAt(Lx, Ly, A, B, Fx, Fy); return In(Z, A, B, Fx, Fy); }
	};

	struct FRDL31cSec
	{
		TArray<FVector> V; TArray<int32> T; TArray<FVector> Nr; TArray<FVector2D> U0, U1, U2, U3; TArray<FLinearColor> C; TArray<FProcMeshTangent> Tn;
		TMap<uint64, int32> Key;
	};
	struct FRDL31cRock { FVector At; FRotator Rot; float SizeM = 0.5f; float Pick = 0.f; };
	struct FRDL31cJob
	{
		FIntPoint Coord = FIntPoint::ZeroValue; uint64 Key = 0;
		FVector Org = FVector::ZeroVector; double X0 = 0.0, Y0 = 0.0;
		FRDL31cGrid G;
		TSharedPtr<const FRDWLavaNear31, ESPMode::ThreadSafe> Near;
		FRDL31cSec S[2];          // (0 the lava, 1 its bank)
		TArray<FRDL31cRock> Rocks;
		int32 Bad = 0; double Ms = 0.0;
	};

	struct FRDL31cNode
	{
		FVector P; FVector N; double X = 0.0, Y = 0.0; float Bank = 0.f, Hz = 0.f; FRDWLavaAt31 A;
	};
	/** a corner of a clipped triangle: node P, or the point F of the way from node P to node Q */
	struct FRDL31cPt { int32 P = 0, Q = -1; float F = 0.f; };

	/** the surface of one chunk (a worker) */
	struct FRDL31cBuild
	{
		const FRDWildWorld& W; FRDL31cJob& J;
		int32 Sub = 4;
		TArray<FRDL31cNode> Nodes; TArray<uint32> NodeId; TMap<uint32, int32> NodeOf;
		FRDL31cBuild(const FRDWildWorld& InW, FRDL31cJob& InJ) : W(InW), J(InJ) {}

		int32 Node(int32 A, int32 B, int32 Sx, int32 Sy)
		{
			// (one number for a node whichever cell asks: a cell's far side is its neighbour's near one)
			const uint32 Gi = (uint32)(A * Sub + Sx), Gj = (uint32)(B * Sub + Sy), Id = Gi | (Gj << 10);
			if (const int32* I = NodeOf.Find(Id)) return *I;
			const FRDL31cGrid& G = J.G;
			const float Fx = Sx / (float)Sub, Fy = Sy / (float)Sub;
			FRDL31cNode N;
			const double Lx = FMath::Lerp(G.Cm(A), G.Cm(A + 1), (double)Fx), Ly = FMath::Lerp(G.Cm(B), G.Cm(B + 1), (double)Fy);
			N.X = J.X0 + Lx / 100.0; N.Y = J.Y0 + Ly / 100.0;
			N.P = FVector(Lx, Ly, G.In(G.Z, A, B, Fx, Fy));
			N.N = FVector(G.In(G.N, A, B, Fx, Fy)).GetSafeNormal(1e-8, FVector::UpVector);
			RDWildLavaEdge31(W, J.Near.Get(), N.X, N.Y, &N.A);
			// (a road's bed is kept out of the lava, as the world's share is)
			N.A.Edge = FMath::Max(N.A.Edge, (G.In(G.Road, A, B, Fx, Fy) - 0.05f) * 25.f);
			N.Bank = RDWildLavaBank31(W, N.X, N.Y, N.A.Edge);
			N.Hz = FMath::Clamp(0.5f + 0.7f * FRDWildWorld::Perlin(N.X / 37.0, N.Y / 37.0, W.Seed + 0x31A5u), 0.f, 1.f);
			const int32 I = Nodes.Add(N); NodeId.Add(Id); NodeOf.Add(Id, I);
			return I;
		}

		void Poly(int32 Sc, const FRDL31cPt* Pt, int32 Np)
		{
			// (the frame its coordinates are in: a river's along and across where every corner is of one river, the world's own elsewhere and on the bank)
			int32 River = -1;
			if (Sc == 0)
			{
				River = Nodes[Pt[0].P].A.Kind == 1 ? Nodes[Pt[0].P].A.River : -1;
				for (int32 I = 0; I < Np && River >= 0; ++I)
				{
					const FRDWLavaAt31& A = Nodes[Pt[I].P].A;
					if (A.Kind != 1 || A.River != River) River = -1;
					if (River >= 0 && Pt[I].Q >= 0) { const FRDWLavaAt31& B = Nodes[Pt[I].Q].A; if (B.Kind != 1 || B.River != River) River = -1; }
				}
			}
			auto Q2 = [River](const FRDL31cNode& N) { return River >= 0 ? FVector2D(N.A.Along, N.A.Across) : FVector2D(N.X, N.Y); };
			FVector2D Uv[8], Mean(0.0, 0.0);
			for (int32 I = 0; I < Np; ++I)
			{
				Uv[I] = Q2(Nodes[Pt[I].P]);
				if (Pt[I].Q >= 0) Uv[I] = FMath::Lerp(Uv[I], Q2(Nodes[Pt[I].Q]), (double)Pt[I].F);
				Mean += Uv[I] / Np;
			}
			const int64 Bu = FMath::FloorToInt64(Mean.X / RDL31cBlockM), Bv = FMath::FloorToInt64(Mean.Y / RDL31cBlockM);
			// (a river's blocks counted from its head and its middle; the world's within 2048 blocks, 16 km: a half float's whole numbers)
			const double Mu = River >= 0 ? (double)Bu : (double)(((Bu % 2048) + 2048) % 2048), Mv = River >= 0 ? (double)Bv : (double)(((Bv % 2048) + 2048) % 2048);
			FRDL31cSec& S = J.S[Sc];
			int32 Id[8];
			for (int32 I = 0; I < Np; ++I)
			{
				const FRDL31cNode& A = Nodes[Pt[I].P];
				const uint32 Ia = NodeId[Pt[I].P];
				uint64 K;
				{
					uint32 Gi = Ia & 1023u, Gj = Ia >> 10, Ty = 0;
					if (Pt[I].Q >= 0)
					{
						const uint32 Ib = NodeId[Pt[I].Q]; const uint32 Hi = Ib & 1023u, Hj = Ib >> 10;
						Ty = (Gi != Hi ? 1u : 0u) | (Gj != Hj ? 2u : 0u);
						Gi = FMath::Min(Gi, Hi); Gj = FMath::Min(Gj, Hj);
					}
					K = (uint64)Gi | ((uint64)Gj << 10) | ((uint64)Ty << 20) | ((uint64)(Bu & 2047) << 22) | ((uint64)(Bv & 2047) << 33) | ((uint64)((River + 1) & 0xFFFF) << 44);
				}
				if (const int32* Had = S.Key.Find(K)) { Id[I] = *Had; continue; }
				const FRDL31cNode& B = Pt[I].Q >= 0 ? Nodes[Pt[I].Q] : A;
				const float F = Pt[I].Q >= 0 ? Pt[I].F : 0.f;
				const float E = Pt[I].Q >= 0 ? 0.f : A.A.Edge;          // (a cut point is on the edge)
				FVector P = FMath::Lerp(A.P, B.P, (double)F);
				const FVector N = FMath::Lerp(A.N, B.N, (double)F).GetSafeNormal(1e-8, FVector::UpVector);
				// (clear of the drawn ground: 2 cm at the finest step, more where the ground is drawn coarser and seen from farther; the lava
				// 7 cm over its rim a metre in, the bank a low levee of up to 9 cm against it)
				float Lift = 2.f * J.G.Ev;
				if (Sc == 0) Lift += 7.f * RDL31cSmooth(0.f, 1.2f, -E);
				else Lift += 9.f * RDL31cSmooth(0.f, 0.45f, E) * (1.f - RDL31cSmooth(0.7f, 1.4f, E)) * FMath::Lerp(A.Hz, B.Hz, F);
				P.Z += Lift;
				FVector2D Fl = FMath::Lerp(A.A.Flow, B.A.Flow, (double)F);
				Fl = Fl.IsNearlyZero() ? FVector2D(1.0, 0.0) : Fl.GetSafeNormal();
				const FVector2D Tx = River >= 0 ? Fl : FVector2D(1.0, 0.0);
				const FVector T3(Tx.X, Tx.Y, 0.0);
				Id[I] = S.V.Num(); S.Key.Add(K, Id[I]);
				if (P.ContainsNaN() || N.ContainsNaN() || Uv[I].ContainsNaN()) ++J.Bad;
				S.V.Add(P); S.Nr.Add(N);
				S.U0.Add(Uv[I] - FVector2D((double)Bu, (double)Bv) * RDL31cBlockM);
				S.U1.Add(FVector2D(Mu, Mv));
				S.U2.Add(FVector2D(FMath::Clamp(E, -30.f, 30.f), FMath::Lerp(A.A.Speed, B.A.Speed, F)));
				S.U3.Add(River >= 0 ? FVector2D(1.0, 0.0) : Fl);
				S.C.Add(FLinearColor(FMath::Clamp((1.f - (float)N.Z) * 2.f, 0.f, 1.f), A.A.Kind / 4.f, FMath::Lerp(A.Hz, B.Hz, F), FMath::Lerp(A.Bank, B.Bank, F)));
				S.Tn.Add(FProcMeshTangent((T3 - N * FVector::DotProduct(T3, N)).GetSafeNormal(1e-8, FVector::ForwardVector), false));
			}
			for (int32 I = 1; I + 1 < Np; ++I)
				if (Id[0] != Id[I] && Id[I] != Id[I + 1] && Id[0] != Id[I + 1]) { S.T.Add(Id[0]); S.T.Add(Id[I]); S.T.Add(Id[I + 1]); }
		}

		/** the part of a triangle on one side of the edge (Sg 1 the lava's, -1 the bank's) */
		void Clip(int32 Sc, const int32 Tr[3], float Sg)
		{
			FRDL31cPt Out[8]; int32 N = 0;
			for (int32 I = 0; I < 3; ++I)
			{
				const int32 A = Tr[I], B = Tr[(I + 1) % 3];
				const float Ea = Nodes[A].A.Edge * Sg, Eb = Nodes[B].A.Edge * Sg;
				if (Ea <= 0.f) { Out[N].P = A; Out[N].Q = -1; Out[N].F = 0.f; ++N; }
				if ((Ea < 0.f && Eb > 0.f) || (Ea > 0.f && Eb < 0.f))
				{
					// (from the lower node whichever triangle asks: the two sides' cut points are one)
					const bool bAb = NodeId[A] < NodeId[B];
					const float Ep = bAb ? Ea : Eb, Eq = bAb ? Eb : Ea;
					Out[N].P = bAb ? A : B; Out[N].Q = bAb ? B : A; Out[N].F = Ep / (Ep - Eq); ++N;
				}
			}
			if (N >= 3) Poly(Sc, Out, N);
		}

		void Run()
		{
			const double T0 = FPlatformTime::Seconds();
			const FRDL31cGrid& G = J.G;
			const int32 M = G.M;
			TArray<float> E; E.SetNumUninitialized(M * M);
			for (int32 A = 0; A < M; ++A) for (int32 B = 0; B < M; ++B) E[A * M + B] = RDWildLavaEdge31(W, J.Near.Get(), J.X0 + G.Cm(A) / 100.0, J.Y0 + G.Cm(B) / 100.0);
			const float Diag = (float)(G.Ev * G.StCm / 100.0 * 1.4142);
			const bool bBank = G.Ev <= 2;          // (farther the ground's own black is all that is seen of it)
			const float Fine = 1.5f + 0.75f * Diag;
			for (int32 A = 0; A + 1 < M; ++A)
				for (int32 B = 0; B + 1 < M; ++B)
				{
					const float Mn = FMath::Min(FMath::Min(E[A * M + B], E[(A + 1) * M + B]), FMath::Min(E[A * M + B + 1], E[(A + 1) * M + B + 1]));
					if (Mn < Fine)
					{
						for (int32 Sx = 0; Sx < Sub; ++Sx)
							for (int32 Sy = 0; Sy < Sub; ++Sy)
							{
								const int32 Na = Node(A, B, Sx, Sy), Nb = Node(A, B, Sx + 1, Sy), Nc = Node(A, B, Sx, Sy + 1), Ne = Node(A, B, Sx + 1, Sy + 1);
								// (wound as the ground's triangles are, along the same diagonal)
								const int32 T1[3] = { Na, Nc, Nb }, T2[3] = { Nb, Nc, Ne };
								for (const int32* T : { T1, T2 })
								{
									const float E0 = Nodes[T[0]].A.Edge, E1 = Nodes[T[1]].A.Edge, E2 = Nodes[T[2]].A.Edge;
									if (FMath::Min3(E0, E1, E2) < 0.f) Clip(0, T, 1.f);
									if (bBank && FMath::Max3(E0, E1, E2) > 0.f && FMath::Max3(Nodes[T[0]].Bank, Nodes[T[1]].Bank, Nodes[T[2]].Bank) > 0.f) Clip(1, T, -1.f);
								}
							}
					}
					else if (bBank && Mn < RDL31cBankMax)
					{
						const int32 Na = Node(A, B, 0, 0), Nb = Node(A, B, Sub, 0), Nc = Node(A, B, 0, Sub), Ne = Node(A, B, Sub, Sub);
						const int32 T1[3] = { Na, Nc, Nb }, T2[3] = { Nb, Nc, Ne };
						for (const int32* T : { T1, T2 })
							if (FMath::Max3(Nodes[T[0]].Bank, Nodes[T[1]].Bank, Nodes[T[2]].Bank) > 0.f) Clip(1, T, -1.f);
					}
				}
			Rocks();
			for (FRDL31cSec& S : J.S) S.Key.Empty();
			J.Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
		}

		/** the banks' rocks: a world lattice of 1.6 m, a broken ridge 0.6 to 2.4 m off the edge and strewn ones out to 14 m */
		void Rocks()
		{
			constexpr double Cl = 1.6;
			const double Sz = J.G.Cm(J.G.M - 1) / 100.0;
			const uint32 Sd = W.Seed + 0x31D0u;
			for (int32 I = FMath::FloorToInt(J.X0 / Cl); I * Cl < J.X0 + Sz; ++I)
				for (int32 Jj = FMath::FloorToInt(J.Y0 / Cl); Jj * Cl < J.Y0 + Sz; ++Jj)
				{
					const float R = FRDWildWorld::Rand01(I, Jj, Sd);
					if (R > 0.62f) continue;
					const double X = (I + FRDWildWorld::Rand01(I, Jj, Sd + 1u)) * Cl, Y = (Jj + FRDWildWorld::Rand01(I, Jj, Sd + 2u)) * Cl;
					if (X < J.X0 || Y < J.Y0 || X >= J.X0 + Sz || Y >= J.Y0 + Sz) continue;
					const float E = RDWildLavaEdge31(W, J.Near.Get(), X, Y);
					if (E < 0.35f || E > 14.f) continue;
					// (the ridge broken by a noise along the bank)
					const float Rg = E < 2.4f ? FMath::Clamp(0.30f + 0.9f * FRDWildWorld::Perlin(X / 11.0, Y / 11.0, W.Seed + 0x31D8u), 0.f, 0.62f) : 0.11f * (1.f - E / 14.f);
					if (R > Rg) continue;
					const double Lx = (X - J.X0) * 100.0, Ly = (Y - J.Y0) * 100.0;
					int32 A, B; float Fx, Fy; J.G.CellAt(Lx, Ly, A, B, Fx, Fy);
					if (J.G.In(J.G.Road, A, B, Fx, Fy) > 0.1f) continue;
					FRDL31cRock Rk;
					const float Rs = FRDWildWorld::Rand01(I, Jj, Sd + 3u);
					Rk.SizeM = E < 2.4f ? FMath::Lerp(0.45f, 1.15f, Rs * Rs) : FMath::Lerp(0.3f, 1.5f, Rs * Rs * Rs);
					Rk.At = FVector(Lx, Ly, J.G.In(J.G.Z, A, B, Fx, Fy) - Rk.SizeM * 14.f);
					Rk.Rot = FRotator((FRDWildWorld::Rand01(I, Jj, Sd + 4u) - 0.5f) * 30.f, FRDWildWorld::Rand01(I, Jj, Sd + 5u) * 360.f, (FRDWildWorld::Rand01(I, Jj, Sd + 6u) - 0.5f) * 30.f);
					Rk.Pick = FRDWildWorld::Rand01(I, Jj, Sd + 7u);
					J.Rocks.Add(Rk);
				}
		}
	};

	/** what the chunk's drawn ground is now (made again at another step: another number); 0 never */
	uint64 RDL31cKey(const ARDWildChunk* C)
	{
		const FProcMeshSection* S = C && C->Ground ? C->Ground->GetProcMeshSection(0) : nullptr;
		uint64 K = (uint64)(uint32)C->Ticket16;
		K = K * 1000003ull ^ (uint64)(uint32)C->DrawEvery16;
		K = K * 1000003ull ^ (uint64)(S ? S->ProcVertexBuffer.Num() : 0);
		K = K * 1000003ull ^ (uint64)(UPTRINT)(S ? S->ProcVertexBuffer.GetData() : nullptr);
		return K == 0 ? 1 : K;
	}
}

struct FRDLavaRt31
{
	struct FRec
	{
		TWeakObjectPtr<UProceduralMeshComponent> Comp;
		uint64 Key = 0, Want = 0; bool bPending = false; int32 Tris = 0, BankTris = 0;
		FVector Org = FVector::ZeroVector; TArray<FRDL31cRock> Rocks; TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> RockComps;
	};
	TMap<FIntPoint, FRec> Recs;
	TMap<FIntPoint, TSharedPtr<const FRDWLavaNear31, ESPMode::ThreadSafe>> Near;          // (each chunk's, asked once; null: none)
	uint32 NearSeed = 0;
	TArray<TWeakObjectPtr<UProceduralMeshComponent>> Free;
	TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> FreeRocks;
	TQueue<TSharedPtr<FRDL31cJob, ESPMode::ThreadSafe>, EQueueMode::Mpsc> Done;
	int32 InFlight = 0; float Timer = 0.f, FxTimer = 0.f;
	int32 Jobs = 0, Refused = 0; double SumMs = 0.0, MaxMs = 0.0;
	int32 State = -1;          // (how the chunks were made: -1 not yet known, 0 as before, 1 the look)
	int32 Flips = 0;
	struct FSmoke { TWeakObjectPtr<UNiagaraComponent> Comp; uint32 Spot = 0; bool bOn = false; };
	TArray<FSmoke> Smoke; bool bAskedCompile = false;

	void DropRocks(FRec& Rc)
	{
		for (TWeakObjectPtr<UInstancedStaticMeshComponent>& Wc : Rc.RockComps) if (UInstancedStaticMeshComponent* I = Wc.Get()) { I->ClearInstances(); I->SetVisibility(false); FreeRocks.Add(I); }
		Rc.RockComps.Reset();
	}
	void Release(FRec& Rc)
	{
		if (UProceduralMeshComponent* P = Rc.Comp.Get()) { P->ClearAllMeshSections(); P->SetVisibility(false); Free.Add(P); }
		Rc.Comp = nullptr; Rc.Tris = Rc.BankTris = 0; DropRocks(Rc); Rc.Rocks.Reset();
	}
};

bool ARDDungeonGenerator::WildLavaLookOn31() const
{
	// (a world made with rd.Lava29 0 keeps its gullies' old sheet)
	return RDLavaLook31Switch() != 0 && LavaMaterial31 != nullptr && Wild.IsValid() && Wild->bLava29;
}

void ARDDungeonGenerator::ReleaseWildLavaLook31()
{
	if (!LavaRt31.IsValid()) return;
	for (auto& Kv : LavaRt31->Recs) LavaRt31->Release(Kv.Value);
	LavaRt31->Recs.Reset();
	for (FRDLavaRt31::FSmoke& S : LavaRt31->Smoke) { if (UNiagaraComponent* N = S.Comp.Get()) { N->Deactivate(); N->SetVisibility(false); } S.bOn = false; S.Spot = 0; }
}

bool ARDDungeonGenerator::TryFlipLava31()
{
	if (!Wild.IsValid() || !Wild->bReady) return true;
	if (!LavaRt31.IsValid()) LavaRt31 = MakeShared<FRDLavaRt31, ESPMode::ThreadSafe>();
	FRDLavaRt31& R = *LavaRt31;
	const int32 On = WildLavaLookOn31() ? 1 : 0;
	if (R.State < 0) R.State = On;
	bLavaFlipWaits31 = R.State != On;
	if (R.State == On) return true;
	// (the chunks asked before the change would be half one way: none asked until the last job in flight is back, as the marshes' flip)
	for (const FIntPoint& Ck : WildInFlight) WildStale.Add(Ck);
	if (WildInFlight.Num() > 0 || WildRegridInFlight16 > 0) return false;
	R.State = On; ++R.Flips; bLavaFlipWaits31 = false;
	const int32 Dropped = WildChunks.Num();
	WildDropAll();
	if (APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0); Her && !IsInTownWalls(Her->GetActorLocation()))
		WildPutHer(Her->GetActorLocation().X / 100.0, Her->GetActorLocation().Y / 100.0);
	UE_LOG(LogRDList31c, Log, TEXT("RDLAVA31 the lava's look %s: %d chunks dropped and those round her made again"), On ? TEXT("on") : TEXT("off"), Dropped);
	return true;
}

void ARDDungeonGenerator::TickWildLavaLook31(float Dt, const FVector2D& Her)
{
	if (!LavaRt31.IsValid()) LavaRt31 = MakeShared<FRDLavaRt31, ESPMode::ThreadSafe>();
	FRDLavaRt31& R = *LavaRt31;
	const bool bOn = WildLavaLookOn31() && RDLava29Switch() != 0 && !bInTownWalls && Wild->bReady && R.State != 0;
	// ---- the built surfaces laid: one a tick
	{
		TSharedPtr<FRDL31cJob, ESPMode::ThreadSafe> J;
		while (R.Done.Dequeue(J))
		{
			R.InFlight = FMath::Max(0, R.InFlight - 1);
			R.Timer = 0.f;          // (the next asked at once: 64 chunks of a cone at two a quarter second were 8 s)
			FRDLavaRt31::FRec* Rc = R.Recs.Find(J->Coord);
			if (!Rc) continue;
			Rc->bPending = false;
			if (!bOn || Rc->Want != J->Key) continue;
			const TObjectPtr<ARDWildChunk>* Cp = WildChunks.Find(J->Coord);
			const ARDWildChunk* Cc = Cp ? Cp->Get() : nullptr;
			if (!IsValid(Cc) || Cc->bMaking) continue;
			++R.Jobs; R.SumMs += J->Ms; R.MaxMs = FMath::Max(R.MaxMs, J->Ms);
			Rc->Key = J->Key;
			if (J->Bad > 0 || !RDLaySane23(J->Org, FVector::OneVector))
			{
				if (R.Refused++ == 0) UE_LOG(LogRDList31c, Warning, TEXT("RDLAVA31 refused the surface of chunk (%d, %d): %d of %d vertices not finite"), J->Coord.X, J->Coord.Y, J->Bad, J->S[0].V.Num() + J->S[1].V.Num());
				R.Release(*Rc); break;
			}
			if (J->S[0].T.Num() == 0 && J->S[1].T.Num() == 0) { R.Release(*Rc); break; }
			UProceduralMeshComponent* P = Rc->Comp.Get();
			while (!P && R.Free.Num() > 0) P = R.Free.Pop().Get();
			if (!P)
			{
				P = RDNewProcMesh21(this);
				P->SetUsingAbsoluteLocation(true); P->SetUsingAbsoluteRotation(true); P->SetUsingAbsoluteScale(true);
				P->SetCollisionEnabled(ECollisionEnabled::NoCollision); P->SetCollisionProfileName(TEXT("NoCollision"));
				P->SetCastShadow(false); P->SetCanEverAffectNavigation(false); P->bUseAsyncCooking = true;
				P->SetReceivesDecals(false);          // (no wheel track on the lava or its crust, whoever lays it)
				P->SetMobility(EComponentMobility::Movable);
				P->RegisterComponent();
				LavaMeshes31.Add(P);
			}
			P->SetWorldLocationAndRotation(J->Org, FRotator::ZeroRotator);
			for (int32 I = 0; I < 2; ++I)
			{
				FRDL31cSec& S = J->S[I];
				if (S.T.Num() == 0) { P->ClearMeshSection(I); continue; }
				P->CreateMeshSection_LinearColor(I, S.V, S.T, S.Nr, S.U0, S.U1, S.U2, S.U3, S.C, S.Tn, false);
				if (UMaterialInterface* Mi = I == 0 ? LavaMaterial31.Get() : LavaBankMaterial31.Get()) P->SetMaterial(I, Mi);
				P->SetMeshSectionVisible(I, I == 0 || LavaBankMaterial31 != nullptr);
			}
			P->SetVisibility(true);
			Rc->Comp = P; Rc->Tris = J->S[0].T.Num() / 3; Rc->BankTris = J->S[1].T.Num() / 3;
			R.DropRocks(*Rc); Rc->Org = J->Org; Rc->Rocks = MoveTemp(J->Rocks);
			break;
		}
	}
	if (!bOn)
	{
		if (R.Recs.Num() > 0) ReleaseWildLavaLook31();
		return;
	}
	const FRDWildWorld& W = *Wild;
	if (R.NearSeed != W.Seed) { R.NearSeed = W.Seed; R.Near.Reset(); }
	// ---- a job for each chunk with lava whose drawn ground is not the one its surface lies on, nearest first (four times a second)
	R.Timer -= Dt;
	if (R.Timer <= 0.f)
	{
		R.Timer = 0.25f;
		for (auto It = R.Recs.CreateIterator(); It; ++It)
		{
			const TObjectPtr<ARDWildChunk>* Cp = WildChunks.Find(It->Key);
			const ARDWildChunk* C = Cp ? Cp->Get() : nullptr;
			if (!IsValid(C) || C->bMaking) { R.Release(It->Value); It.RemoveCurrent(); }
		}
		if (R.Near.Num() > 1500) R.Near.Reset();
		TArray<TPair<double, ARDWildChunk*>> Want;
		for (auto& Kv : WildChunks)
		{
			ARDWildChunk* C = Kv.Value;
			if (!IsValid(C) || C->bMaking || !C->Ground) continue;
			const TSharedPtr<const FRDWLavaNear31, ESPMode::ThreadSafe>* Np = R.Near.Find(Kv.Key);
			if (!Np)
			{
				const double X0 = Kv.Key.X * (double)WildChunkM, Y0 = Kv.Key.Y * (double)WildChunkM;
				Np = &R.Near.Add(Kv.Key, RDWildLavaNear31(W, X0, Y0, X0 + WildChunkM, Y0 + WildChunkM));
			}
			if (Np->IsValid()) Want.Add(TPair<double, ARDWildChunk*>(WildChunkNearM16(Kv.Key, Her), C));
		}
		Want.Sort([](const TPair<double, ARDWildChunk*>& A, const TPair<double, ARDWildChunk*>& B) { return A.Key < B.Key; });
		const int32 Nv = FMath::RoundToInt(WildChunkM / WildStepM) + 1;
		const double RockM = CVarRDLavaLook31RockM.GetValueOnGameThread();
		for (const TPair<double, ARDWildChunk*>& Wc : Want)
		{
			ARDWildChunk* C = Wc.Value;
			FRDLavaRt31::FRec& Rc = R.Recs.FindOrAdd(C->Coord);
			// ---- its rocks near her
			if (Rc.RockComps.Num() > 0 && Wc.Key > RockM + 30.0) R.DropRocks(Rc);
			else if (Rc.RockComps.Num() == 0 && Rc.Rocks.Num() > 0 && Wc.Key < RockM && LavaRocks31.Num() > 0)
			{
				const int32 Nm = LavaRocks31.Num();
				TArray<TArray<FTransform>> Tf; Tf.SetNum(Nm);
				for (const FRDL31cRock& Rk : Rc.Rocks)
				{
					const int32 Mi = FMath::Clamp((int32)(Rk.Pick * Nm), 0, Nm - 1);
					const UStaticMesh* Ms = LavaRocks31[Mi];
					if (!Ms) continue;
					// (its longest side the size asked; stood on its own underside)
					const FBox Bx = Ms->GetBoundingBox();
					const float Sc = Rk.SizeM * 100.f / FMath::Max(1.f, (float)Bx.GetSize().GetMax());
					const FVector At = Rc.Org + Rk.At - Rk.Rot.RotateVector(FVector(Bx.GetCenter().X, Bx.GetCenter().Y, Bx.Min.Z) * Sc);
					if (RDLaySane23(At, FVector(Sc))) Tf[Mi].Add(FTransform(Rk.Rot, At, FVector(Sc)));
				}
				for (int32 Mi = 0; Mi < Nm; ++Mi)
				{
					if (Tf[Mi].Num() == 0) continue;
					UInstancedStaticMeshComponent* I = nullptr;
					while (!I && R.FreeRocks.Num() > 0) I = R.FreeRocks.Pop().Get();
					if (!I)
					{
						I = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, RF_Transient);
						I->SetUsingAbsoluteLocation(true); I->SetUsingAbsoluteRotation(true); I->SetUsingAbsoluteScale(true);
						I->SetMobility(EComponentMobility::Movable);
						I->SetCollisionEnabled(ECollisionEnabled::NoCollision); I->SetCollisionProfileName(TEXT("NoCollision")); I->SetCanEverAffectNavigation(false);
						I->RegisterComponent();
						LavaRockComps31.Add(I);
					}
					I->SetWorldLocationAndRotation(Rc.Org, FRotator::ZeroRotator);
					I->SetStaticMesh(LavaRocks31[Mi]);
					I->SetVisibility(true);
					I->AddInstances(Tf[Mi], false, true);
					Rc.RockComps.Add(I);
				}
			}
			const uint64 K = RDL31cKey(C);
			Rc.Want = K;
			if (Rc.Key == K || Rc.bPending || R.InFlight >= RDL31cInFlight) continue;
			TSharedPtr<FRDL31cJob, ESPMode::ThreadSafe> J = MakeShared<FRDL31cJob, ESPMode::ThreadSafe>();
			if (!J->G.Fill(C->Ground->GetProcMeshSection(0), Nv, C->DrawEvery16, WildStepM * 100.0)) continue;
			J->Coord = C->Coord; J->Key = K; J->Org = C->GetActorLocation();
			J->X0 = J->Org.X / 100.0; J->Y0 = J->Org.Y / 100.0;
			J->Near = R.Near.FindRef(C->Coord);
			Rc.bPending = true; ++R.InFlight;
			TSharedPtr<FRDWildWorld, ESPMode::ThreadSafe> Wp = Wild;
			TSharedPtr<FRDLavaRt31, ESPMode::ThreadSafe> Rt = LavaRt31;
			Async(EAsyncExecution::ThreadPool, [Wp, Rt, J]() { FRDL31cBuild B(*Wp, *J); B.Run(); Rt->Done.Enqueue(J); });
		}
	}
	// ---- the smoke (twice a second): at the nearest spots of a 14 m lattice whose point is by the edge, within 45 m of her
	R.FxTimer -= Dt;
	if (R.FxTimer <= 0.f)
	{
		R.FxTimer = 0.5f;
		const int32 Cap = LavaSmoke31System ? FMath::Clamp(CVarRDLavaLook31Smoke.GetValueOnGameThread(), 0, 8) : 0;
#if WITH_EDITOR
		if (LavaSmoke31System && !R.bAskedCompile) { R.bAskedCompile = true; LavaSmoke31System->RequestCompile(false); }
#endif
		struct FSpot { double D; uint32 Id; FVector At; };
		TArray<FSpot> Sp;
		if (Cap > 0)
		{
			constexpr double Cl = 14.0, Rm = 45.0;
			for (int32 I = FMath::FloorToInt((Her.X - Rm) / Cl); I <= FMath::FloorToInt((Her.X + Rm) / Cl); ++I)
				for (int32 Jj = FMath::FloorToInt((Her.Y - Rm) / Cl); Jj <= FMath::FloorToInt((Her.Y + Rm) / Cl); ++Jj)
				{
					const uint32 Sd = W.Seed + 0x31E0u;
					const FVector2D P((I + FRDWildWorld::Rand01(I, Jj, Sd)) * Cl, (Jj + FRDWildWorld::Rand01(I, Jj, Sd + 1u)) * Cl);
					const double D = FVector2D::Distance(P, Her);
					if (D > Rm || D < 4.0) continue;
					const FIntPoint Ck(FMath::FloorToInt32(P.X / WildChunkM), FMath::FloorToInt32(P.Y / WildChunkM));
					const TSharedPtr<const FRDWLavaNear31, ESPMode::ThreadSafe> Np = R.Near.FindRef(Ck);
					if (!Np.IsValid()) continue;
					const float E = RDWildLavaEdge31(W, Np.Get(), P.X, P.Y);
					if (E < -3.f || E > 4.f) continue;
					const FVector At(P.X * 100.0, P.Y * 100.0, W.ToZ(W.Height(P.X, P.Y)) + 5.0);
					Sp.Add({ D, HashCombine(GetTypeHash(I), GetTypeHash(Jj)) | 1u, At });
				}
			Sp.Sort([](const FSpot& A, const FSpot& B) { return A.D < B.D; });
			if (Sp.Num() > Cap) Sp.SetNum(Cap);
		}
		for (FRDLavaRt31::FSmoke& S : R.Smoke)
			if (S.bOn && !Sp.ContainsByPredicate([&S](const FSpot& Q) { return Q.Id == S.Spot; })) { if (UNiagaraComponent* N = S.Comp.Get()) N->Deactivate(); S.bOn = false; S.Spot = 0; }
		for (const FSpot& Q : Sp)
		{
			if (R.Smoke.ContainsByPredicate([&Q](const FRDLavaRt31::FSmoke& S) { return S.bOn && S.Spot == Q.Id; })) continue;
			FRDLavaRt31::FSmoke* S = R.Smoke.FindByPredicate([](const FRDLavaRt31::FSmoke& Sm) { return !Sm.bOn; });
			if (!S) { if (R.Smoke.Num() >= 8) break; S = &R.Smoke.AddDefaulted_GetRef(); }
			UNiagaraComponent* N = S->Comp.Get();
			if (!N)
			{
				// (one pooled, looping component a place, put from one spot to the next: nothing fired and forgotten)
				N = NewObject<UNiagaraComponent>(this, NAME_None, RF_Transient);
				N->SetupAttachment(GetRootComponent());
				N->SetUsingAbsoluteLocation(true); N->SetUsingAbsoluteRotation(true); N->SetUsingAbsoluteScale(true);
				N->SetAutoActivate(false); N->SetAsset(LavaSmoke31System);
				N->SetCastShadow(false);
				N->RegisterComponent();
				S->Comp = N; LavaSmokes31.Add(N);
			}
			if (!RDLaySane23(Q.At, FVector(LavaSmokeScale31))) continue;
			N->SetWorldLocationAndRotation(Q.At, FRotator::ZeroRotator); N->SetWorldScale3D(FVector(LavaSmokeScale31));
			N->SetVisibility(true); N->Activate(true);
			S->bOn = true; S->Spot = Q.Id;
		}
	}
}

// ================================================================================================ the nearest lava, and she by it
FString ARDDungeonGenerator::FindLava31(const FString& KindName, float Xm, float Ym, float MaxKm) const
{
	if (!Wild.IsValid() || !Wild->bReady) return TEXT("none|the world is not ready");
	const FRDWildWorld& W = *Wild;
	const FString Kn = KindName.TrimStartAndEnd().ToLower();
	const int32 Ask = Kn.IsEmpty() ? 0 : Kn.StartsWith(TEXT("riv")) ? 1 : Kn.StartsWith(TEXT("poo")) ? 2 : Kn.StartsWith(TEXT("gul")) ? 3 : -1;
	if (Ask < 0) return FString::Printf(TEXT("none|no kind of lava named '%s' (river, pool, gully)"), *KindName);
	const FVector2D P(Xm, Ym); const double Max = MaxKm * 1000.0;
	struct FCand { double D; int32 Kind, I; FVector2D At; };
	TArray<FCand> Cs;
	if (Ask == 0 || Ask == 2)
		for (int32 I = 0; I < W.LavaPools29.Num(); ++I) { const double D = FVector2D::Distance(P, W.LavaPools29[I].C); if (D <= Max) Cs.Add({ D, 2, I, W.LavaPools29[I].C }); }
	if (Ask == 0 || Ask == 1)
		for (int32 I = 0; I < W.LavaRivers29.Num(); ++I)
		{
			const FRDWildWorld::FLavaRiver29& Rv = W.LavaRivers29[I];
			float Next = 30.f;
			for (int32 S = 0; S + 1 < Rv.P.Num(); ++S)
			{
				if (Rv.L[S + 1] < Next || Rv.L.Last() - Rv.L[S] < 20.f) continue;
				Next = Rv.L[S + 1] + 20.f;
				const double D = FVector2D::Distance(P, Rv.P[S + 1]);
				if (D <= Max) Cs.Add({ D, 1, I, Rv.P[S + 1] });
			}
		}
	if (Ask == 0 || Ask == 3)
	{
		// (the volcanoes' middles from the biomes' blend on rings 1.5 km apart, the nearest four; then each cone's gullies on a 30 m polar
		// lattice, the widest sixty points of them)
		TArray<FVector2D> Sites;
		double First = -1.0;
		for (double R = 0.0; R <= Max && Sites.Num() < 4 && (First < 0.0 || R < First + 12000.0); R += 1500.0)
		{
			const int32 Na = R < 1.0 ? 1 : FMath::CeilToInt32(2.0 * PI * R / 1500.0);
			for (int32 A = 0; A < Na && Sites.Num() < 4; ++A)
			{
				const double An = 2.0 * PI * A / Na;
				int32 Bi[4]; float Bw[4]; FVector2D Si[4];
				const int32 N = W.Blend(P.X + FMath::Cos(An) * R, P.Y + FMath::Sin(An) * R, Bi, Bw, Si);
				for (int32 Q = 0; Q < N; ++Q)
					if (Bw[Q] > 0.5f && W.Biomes.IsValidIndex(Bi[Q]) && W.Biomes[Bi[Q]].Shape == ERDWShape::Volcano
						&& !Sites.ContainsByPredicate([&](const FVector2D& S) { return FVector2D::Distance(S, Si[Q]) < 50.0; }))
					{
						Sites.Add(Si[Q]);
						if (First < 0.0) First = R;
					}
			}
		}
		for (int32 Sn = 0; Sn < Sites.Num(); ++Sn)
		{
			TArray<TPair<float, FVector2D>> Wide;
			for (double R = 760.0; R < 3300.0; R += 30.0)
			{
				const int32 Na = FMath::CeilToInt32(2.0 * PI * R / 30.0);
				for (int32 A = 0; A < Na; ++A)
				{
					const double An = 2.0 * PI * A / Na;
					const FVector2D Q = Sites[Sn] + FVector2D(FMath::Cos(An), FMath::Sin(An)) * R;
					const float E = RDL31cGully(W, Q.X, Q.Y, nullptr);
					if (E < -2.f) Wide.Add(TPair<float, FVector2D>(E, Q));
				}
			}
			Wide.Sort([](const TPair<float, FVector2D>& A, const TPair<float, FVector2D>& B) { return A.Key < B.Key; });
			for (int32 I = 0; I < FMath::Min(60, Wide.Num()); ++I) { const double D = FVector2D::Distance(P, Wide[I].Value); if (D <= Max) Cs.Add({ D, 3, Sn, Wide[I].Value }); }
		}
	}
	if (Cs.Num() == 0) return FString::Printf(TEXT("none|no lava %swithin %.0f km (%s)"), Kn.IsEmpty() ? TEXT("") : *(Kn + TEXT(" ")), MaxKm, *W.LavaStats29);
	Cs.Sort([](const FCand& A, const FCand& B) { return A.D < B.D; });
	static const TCHAR* Names[4] = { TEXT("none"), TEXT("river"), TEXT("pool"), TEXT("gully") };
	int32 Tried = 0;
	for (const FCand& C : Cs)
	{
		if (++Tried > 240) break;
		const TSharedPtr<const FRDWLavaNear31, ESPMode::ThreadSafe> Near = RDWildLavaNear31(W, C.At.X - 60.0, C.At.Y - 60.0, C.At.X + 60.0, C.At.Y + 60.0);
		FRDWLavaAt31 At0;
		if (RDWildLavaEdge31(W, Near.Get(), C.At.X, C.At.Y, &At0) > -0.8f || At0.Kind != C.Kind) continue;
		// (out of it 16 ways to 6 m past its edge: the gentlest dry ground there)
		float Best = 99.f, BestE = 0.f; FVector2D Stand = C.At;
		for (int32 A = 0; A < 16; ++A)
		{
			const double An = A * PI / 8.0; const FVector2D U(FMath::Cos(An), FMath::Sin(An));
			for (double T = 1.0; T < 55.0; T += 0.5)
			{
				const FVector2D Q = C.At + U * T;
				const float E = RDWildLavaEdge31(W, Near.Get(), Q.X, Q.Y);
				if (E < 6.f) continue;
				FRDWSample S; W.Sample(Q.X, Q.Y, S, false);
				if (S.WaterKind != 0 || S.Lava > 0.05f || S.Road > 0.3f) break;
				const float H = W.Height(Q.X, Q.Y); float Sl = 0.f;
				for (int32 K = 0; K < 4; ++K) Sl = FMath::Max(Sl, FMath::Abs(W.Height(Q.X + FMath::Cos(K * PI / 2.0) * 2.0, Q.Y + FMath::Sin(K * PI / 2.0) * 2.0) - H) * 0.5f);
				if (Sl < Best) { Best = Sl; BestE = E; Stand = Q; }
				break;
			}
		}
		if (Best > (C.Kind == 3 ? 0.6f : 0.35f)) continue;          // (a rise a metre: 31 degrees on a cone, 19 elsewhere)
		return FString::Printf(TEXT("ok|%s|%d|%.2f|%.2f|%.2f|%.2f|%.2f|%.2f|%.2f|%.2f"), Names[C.Kind], C.I, C.At.X, C.At.Y, Stand.X, Stand.Y, At0.Edge, BestE, Best, C.D / 1000.0);
	}
	return FString::Printf(TEXT("none|%d lava places within %.0f km, none of the nearest %d with ground to stand on by it"), Cs.Num(), MaxKm, FMath::Min(Tried, 240));
}

FString ARDDungeonGenerator::ConsoleGoToLava31(const FString& KindName)
{
	APawn* Pw = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Pw) return TEXT("no|rd.GoToLava: she is not in play");
	if (!bWild || !Wild.IsValid() || !Wild->bReady) return TEXT("no|rd.GoToLava: only on brokenspire, once its world is made");
	const FVector2D From(Pw->GetActorLocation().X / 100.0, Pw->GetActorLocation().Y / 100.0);
	const FString F = FindLava31(KindName, (float)From.X, (float)From.Y, 400.f);
	TArray<FString> A; F.ParseIntoArray(A, TEXT("|"), false);
	if (A.Num() < 11 || A[0] != TEXT("ok")) return TEXT("no|rd.GoToLava: ") + (A.Num() > 1 ? A[1] : F);
	const FVector2D At(FCString::Atod(*A[3]), FCString::Atod(*A[4]));
	FVector2D P(FCString::Atod(*A[5]), FCString::Atod(*A[6]));
	FVector2D Q = P;
	if (WildStandableNear(Q, 12.0) && RDWildLavaEdgeAt31(*Wild, Q.X, Q.Y) > 3.f) P = Q;
	if (!WildPutDownNear(P)) return TEXT("no|rd.GoToLava: she could not be put down there");
	ShowCover16(TEXT("teleport"));
	const FRotator Face(0.0, FMath::RadiansToDegrees(FMath::Atan2(At.Y - P.Y, At.X - P.X)), 0.0);
	Pw->SetActorRotation(Face);
	if (AController* C = Pw->GetController()) C->SetControlRotation(FRotator(-14.0, Face.Yaw, 0.0));
	UE_LOG(LogRDList31c, Display, TEXT("RDGOTOLAVA %s"), *F);
	return FString::Printf(TEXT("ok|%s|%.1f|%.1f|%.1f|%.1f|%s"), *A[1], P.X, P.Y, At.X, At.Y, *A[10]);
}

namespace
{
	void RDL31cGoToLavaCommand(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
	{
		ARDDungeonGenerator* G = nullptr;
		if (World) for (TActorIterator<ARDDungeonGenerator> It(World); It; ++It) { G = *It; break; }
		if (!G) { Ar.Log(TEXT("rd.GoToLava: no generator in this world")); return; }
		const FString R = G->ConsoleGoToLava31(FString::Join(Args, TEXT(" ")));
		TArray<FString> P; R.ParseIntoArray(P, TEXT("|"), false);
		const FString Say = P.Num() >= 7 && P[0] == TEXT("ok") ? FString::Printf(TEXT("rd.GoToLava: to a lava %s, %s km away"), *P[1], *P[6]) : P.Num() > 1 ? P[1] : R;
		Ar.Log(Say);
		UE_LOG(LogRDList31c, Display, TEXT("%s"), *Say);
		if (G->GetPlayerCombat()) G->GetPlayerCombat()->ShowMessage(Say.Left(160));
	}

	FAutoConsoleCommandWithWorldArgsAndOutputDevice GRDL31cGoToLavaCmd(TEXT("rd.GoToLava"),
		TEXT("For testing: to the nearest lava from her, put down 6 m from its edge facing it (the map's teleport): rd.GoToLava [river | pool | gully]; with no kind the nearest of any. A gully is the lava down a volcano's cone"),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateStatic(&RDL31cGoToLavaCommand));
}

// ================================================================================================ the tests' measures
FString ARDDungeonGenerator::GetLavaEdge31(float Xm, float Ym) const
{
	if (!Wild.IsValid() || !Wild->bReady) return TEXT("99|0|0|0");
	FRDWLavaAt31 A; RDWildLavaEdgeAt31(*Wild, Xm, Ym, &A);
	return FString::Printf(TEXT("%.3f|%d|%.3f|%.3f"), A.Edge, A.Kind, A.Flow.X, A.Flow.Y);
}

void ARDDungeonGenerator::LavaTestCam31(float Xm, float Ym, float Up, float Yaw, float Pitch, float Fov)
{
	APlayerController* Pc = UGameplayStatics::GetPlayerController(this, 0);
	if (!Pc || !Wild.IsValid() || !Wild->bReady) return;
	if (Up <= 0.f)
	{
		if (Pc->GetPawn()) Pc->SetViewTarget(Pc->GetPawn());
		if (LavaCam31) { LavaCam31->Destroy(); LavaCam31 = nullptr; }
		return;
	}
	const FVector At(Xm * 100.0, Ym * 100.0, Wild->ToZ(Wild->Height(Xm, Ym)) + Up * 100.0);
	if (!IsValid(LavaCam31))
	{
		FActorSpawnParameters Sp; Sp.ObjectFlags |= RF_Transient; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		LavaCam31 = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), At, FRotator::ZeroRotator, Sp);
	}
	if (!LavaCam31) return;
	LavaCam31->SetActorLocationAndRotation(At, FRotator(Pitch, Yaw, 0.0));
	LavaCam31->GetCameraComponent()->SetFieldOfView(Fov); LavaCam31->GetCameraComponent()->SetConstraintAspectRatio(false);
	Pc->SetViewTarget(LavaCam31);
}

FString ARDDungeonGenerator::GetLavaLook31Info() const
{
	int32 Surf = 0, Tris = 0, Bank = 0, Pend = 0, Rocks = 0, Smoke = 0;
	if (!LavaRt31.IsValid()) return FString::Printf(TEXT("%d|0|%s|0|0|0|0|0|0|0|0|0|0"), RDLavaLook31Switch(), LavaMaterial31 ? *LavaMaterial31->GetName() : TEXT("none"));
	const FRDLavaRt31& R = *LavaRt31;
	for (const auto& Kv : R.Recs)
	{
		if (Kv.Value.Comp.IsValid() && Kv.Value.Comp->IsVisible()) { ++Surf; Tris += Kv.Value.Tris; Bank += Kv.Value.BankTris; }
		if (Kv.Value.bPending || Kv.Value.Key != Kv.Value.Want) ++Pend;
		for (const TWeakObjectPtr<UInstancedStaticMeshComponent>& I : Kv.Value.RockComps) if (I.IsValid()) Rocks += I->GetInstanceCount();
	}
	for (const FRDLavaRt31::FSmoke& S : R.Smoke) if (S.bOn) ++Smoke;
	return FString::Printf(TEXT("%d|%d|%s|%d|%d|%d|%d|%d|%d|%d|%.1f|%.1f|%d"), RDLavaLook31Switch(), R.State, LavaMaterial31 ? *LavaMaterial31->GetName() : TEXT("none"),
		Surf, Tris, Bank, Rocks, Smoke, Pend, R.Refused, R.Jobs > 0 ? R.SumMs / R.Jobs : 0.0, R.MaxMs, R.Flips);
}

FString ARDDungeonGenerator::GetLavaOutline31(float Xm, float Ym, float Rm, bool bOld) const
{
	// ---- the drawn meshes' own edges: the look's where both ends are on the cut (its own data 0), the sheet's (bOld) where one triangle alone has them
	TMap<FIntPoint, TArray<FIntPoint>> Adj; TSet<uint64> Has;
	auto Kp = [](const FVector2D& P, double Ox, double Oy) { return FIntPoint(FMath::RoundToInt32((P.X - Ox) * 50.0), FMath::RoundToInt32((P.Y - Oy) * 50.0)); };
	const double Ox = Xm, Oy = Ym;
	auto EdgeKey = [](FIntPoint A, FIntPoint B)
	{
		if (B.X < A.X || (B.X == A.X && B.Y < A.Y)) Swap(A, B);
		return HashCombine(GetTypeHash(A), GetTypeHash(B)) | ((uint64)HashCombine(GetTypeHash(B), GetTypeHash(A) * 31u) << 32);
	};
	int32 Drawn = 0; float LiftMin = 1e9f, LiftMax = -1e9f;
	auto Take = [&](const FProcMeshSection* S, const FVector& Org, const FRDL31cGrid* G)
	{
		if (!S || !S->bSectionVisible) return;
		auto At = [&](uint32 I) { return FVector2D((Org.X + S->ProcVertexBuffer[I].Position.X) / 100.0, (Org.Y + S->ProcVertexBuffer[I].Position.Y) / 100.0); };
		TMap<uint64, int32> Uses; TMap<uint64, TPair<FIntPoint, FIntPoint>> Ends;
		for (int32 T = 0; T + 2 < S->ProcIndexBuffer.Num(); T += 3)
		{
			const uint32 Id[3] = { S->ProcIndexBuffer[T], S->ProcIndexBuffer[T + 1], S->ProcIndexBuffer[T + 2] };
			if (FVector2D::Distance(At(Id[0]), FVector2D(Ox, Oy)) > Rm) continue;
			++Drawn;
			for (int32 K = 0; K < 3; ++K)
			{
				const uint32 A = Id[K], B = Id[(K + 1) % 3];
				if (G)
				{
					const FVector& Pa = S->ProcVertexBuffer[A].Position;
					const float L = (float)Pa.Z - G->ZAt(Pa.X, Pa.Y);
					LiftMin = FMath::Min(LiftMin, L); LiftMax = FMath::Max(LiftMax, L);
				}
				if (!bOld && (FMath::Abs(S->ProcVertexBuffer[A].UV2.X) > 0.01 || FMath::Abs(S->ProcVertexBuffer[B].UV2.X) > 0.01)) continue;
				const FVector2D Pa = At(A), Pb = At(B);
				if (bOld)
				{
					// (a chunk's border is no outline)
					auto OnB = [this](double V) { return FMath::Abs(V - FMath::RoundToDouble(V / WildChunkM) * WildChunkM) < 0.05; };
					if ((OnB(Pa.X) && OnB(Pb.X)) || (OnB(Pa.Y) && OnB(Pb.Y))) continue;
				}
				const FIntPoint Ka = Kp(Pa, Ox, Oy), Kb = Kp(Pb, Ox, Oy);
				if (Ka == Kb) continue;
				const uint64 Ek = EdgeKey(Ka, Kb);
				++Uses.FindOrAdd(Ek); Ends.Add(Ek, TPair<FIntPoint, FIntPoint>(Ka, Kb));
			}
		}
		for (const auto& Kv : Uses)
		{
			if (Kv.Value != 1) continue;          // (an edge of two triangles is inside it: a chord between two points of the cut read as a corner of 112 degrees)
			bool bIn = false; Has.Add(Kv.Key, &bIn);
			if (bIn) continue;
			const TPair<FIntPoint, FIntPoint>& Ed = Ends[Kv.Key];
			Adj.FindOrAdd(Ed.Key).Add(Ed.Value); Adj.FindOrAdd(Ed.Value).Add(Ed.Key);
		}
	};
	const int32 Nv = FMath::RoundToInt(WildChunkM / WildStepM) + 1;
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C) || C->bMaking || WildChunkNearM16(Kv.Key, FVector2D(Xm, Ym)) > Rm) continue;
		if (bOld) { if (C->WaterMesh) Take(C->WaterMesh->GetProcMeshSection(3), C->GetActorLocation(), nullptr); continue; }
		const FRDLavaRt31::FRec* Rc = LavaRt31.IsValid() ? LavaRt31->Recs.Find(Kv.Key) : nullptr;
		UProceduralMeshComponent* P = Rc ? Rc->Comp.Get() : nullptr;
		if (!P || !P->IsVisible() || !C->Ground) continue;
		FRDL31cGrid G; const bool bG = G.Fill(C->Ground->GetProcMeshSection(0), Nv, C->DrawEvery16, WildStepM * 100.0);
		Take(P->GetProcMeshSection(0), P->GetComponentLocation(), bG ? &G : nullptr);
	}
	// ---- each line walked end to end, a point taken every metre, and the turn from one metre to the next
	double Len = 0.0, Worst = 0.0; FVector2D WAt(0.0, 0.0); int32 Turns = 0, Over45 = 0, Lines = 0;
	TSet<uint64> Gone;
	auto Walk = [&](FIntPoint Start)
	{
		TArray<FVector2D> L; FIntPoint Cur = Start; L.Add(FVector2D(Cur.X / 50.0, Cur.Y / 50.0));
		for (;;)
		{
			const TArray<FIntPoint>* Nx = Adj.Find(Cur); bool bWent = false;
			if (Nx) for (const FIntPoint& Q : *Nx)
			{
				bool bIn = false; Gone.Add(EdgeKey(Cur, Q), &bIn);
				if (bIn) continue;
				Cur = Q; L.Add(FVector2D(Cur.X / 50.0, Cur.Y / 50.0)); bWent = true; break;
			}
			if (!bWent) break;
		}
		if (L.Num() < 3) return;
		++Lines;
		TArray<FVector2D> M; M.Add(L[0]); double Carry = 0.0;
		for (int32 I = 0; I + 1 < L.Num(); ++I)
		{
			const double D = FVector2D::Distance(L[I], L[I + 1]); Len += D;
			double T = 1.0 - Carry;
			while (T <= D) { M.Add(FMath::Lerp(L[I], L[I + 1], T / D)); T += 1.0; }
			Carry = D - (T - 1.0);
		}
		for (int32 I = 1; I + 1 < M.Num(); ++I)
		{
			const FVector2D A = (M[I] - M[I - 1]).GetSafeNormal(), B = (M[I + 1] - M[I]).GetSafeNormal();
			const double An = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector2D::DotProduct(A, B), -1.0, 1.0)));
			++Turns; if (An > 45.0) ++Over45;
			if (An > Worst) { Worst = An; WAt = M[I] + FVector2D(Ox, Oy); }
		}
	};
	for (const auto& Kv : Adj) if (Kv.Value.Num() == 1) Walk(Kv.Key);
	for (const auto& Kv : Adj) Walk(Kv.Key);
	return FString::Printf(TEXT("%d|%d|%.1f|%.1f|%d|%d|%.1f|%.1f|%.2f|%.2f"), Drawn, Lines, Len, Worst, Turns, Over45, WAt.X, WAt.Y, LiftMin > 1e8f ? 0.f : LiftMin, LiftMax < -1e8f ? 0.f : LiftMax);
}

FString ARDDungeonGenerator::GetLavaOnIt31(float Xm, float Ym, float Rm) const
{
	if (!Wild.IsValid() || !Wild->bReady) return TEXT("0|0|0|0|0|");
	const FRDWildWorld& W = *Wild;
	const FVector2D O(Xm, Ym);
	const TSharedPtr<const FRDWLavaNear31, ESPMode::ThreadSafe> Near = RDWildLavaNear31(W, Xm - Rm, Ym - Rm, Xm + Rm, Ym + Rm);
	int32 Plants = 0, PlantsOn = 0, Others = 0, OthersOn = 0, Decals = 0, DecalsOn = 0;
	TMap<FString, int32> Names;
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C) || WildChunkNearM16(Kv.Key, O) > Rm) continue;
		TArray<UInstancedStaticMeshComponent*> Is; C->GetComponents(Is);
		for (UInstancedStaticMeshComponent* I : Is)
		{
			if (!I || !I->IsVisible() || !I->GetStaticMesh()) continue;
			UHierarchicalInstancedStaticMeshComponent* H = Cast<UHierarchicalInstancedStaticMeshComponent>(I);
			const bool bPlant = H && (C->Foliage.Contains(H) || C->NearFoliage.Contains(H));
			for (int32 K = 0; K < I->GetInstanceCount(); ++K)
			{
				FTransform T; if (!I->GetInstanceTransform(K, T, true)) continue;
				const FVector2D P(T.GetLocation().X / 100.0, T.GetLocation().Y / 100.0);
				if (FVector2D::Distance(P, O) > Rm) continue;
				const bool bOnIt = RDWildLavaEdge31(W, Near.Get(), P.X, P.Y) < 0.f;
				if (bPlant) { ++Plants; if (bOnIt) ++PlantsOn; } else { ++Others; if (bOnIt) ++OthersOn; }
				if (bOnIt) ++Names.FindOrAdd(I->GetStaticMesh()->GetName());
			}
		}
	}
	TArray<UDecalComponent*> Ds; GetComponents(Ds);
	for (const UDecalComponent* D : Ds)
	{
		if (!D || !D->IsVisible()) continue;
		const FVector2D P(D->GetComponentLocation().X / 100.0, D->GetComponentLocation().Y / 100.0);
		if (FVector2D::Distance(P, O) > Rm) continue;
		++Decals;
		if (RDWildLavaEdge31(W, Near.Get(), P.X, P.Y) < 0.f) { ++DecalsOn; ++Names.FindOrAdd(TEXT("decal")); }
	}
	FString Nm; for (const auto& Kv : Names) Nm += (Nm.IsEmpty() ? TEXT("") : TEXT(",")) + FString::Printf(TEXT("%s x%d"), *Kv.Key, Kv.Value);
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%s"), Plants, PlantsOn, Others, OthersOn, Decals, DecalsOn, *Nm);
}
