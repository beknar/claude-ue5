// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 6: "There is a straight line separating
// Brokenspire and the farmland. This should be more blended in between."
//
// Why the line: a town's section draws its own ground over its whole square (ARDSection::TownGround, RDTownPlan.cpp: one procedural mesh
// "TownGround" in the town's ground material, M_IV_Ground: Hive Sherwood's grass in its own olive colour, the forest floor's patches), and
// the wilds' chunks sink their ground under that square from its edge (RDWildChunk.cpp's bTownHole). Outside the wall the town's ground
// therefore runs on to the square's straight edge, where the chunks' ground (M_RD_WildGround: the biome's colour from above, the farms' bright
// green, times the grass's detail) begins. The heights already meet there (the town's lift is 0 near its section's edge and the land within
// 400 m of a town site is flat at its height): the line is two materials and two colours meeting on a straight edge.
//
// What this does (rd.EdgeBlend29 1): once the wilds' world is ready and the town's section is built, the town ground's triangles outside the
// wall (every vertex outside it, dry, not sunk, not by the harbour) are drawn instead by a second procedural mesh "EdgeBand29" in the wilds'
// own ground material, on the same vertices (positions and normals: no seam in height, nothing to fight in depth), with the wilds' own vertex
// data (RDWildGroundVertex on the world's sample there) eased in by a weight s: 0 at the wall's foot, 1 at the section's edge, over
// rd.EdgeBlend29BandM (30 m) or the whole way to the edge where the wall stands nearer. At s 0 a vertex carries the town's look in the wilds'
// material (the generator's EdgeTownTint29 for the grass, EdgeEarthTint29 for its earth roads, measured by 887 edge29), its earth roads and
// cobbles as the wilds' road and cobble layers; at s 1 it is the chunk's vertex at that point to the bit, so the chunks' ground meets it with no
// line. The town ground keeps every vertex (the clutter's ground paint and GetTownGroundColorAt index them) and only its index buffer loses
// the band's triangles. The world's samples are taken on the thread pool (a hundred thousand or so a town), the band made on the game thread
// when they are in. rd.EdgeBlend29 0 gives the town ground its triangles back and hides the band at once: the hard edge as before.
//
// The rim (g29f: the colours met across the edge on every side, and a line 2 m wide still lay along it, dark on the -X and -Y sides, light
// on +X): the chunks' ground outside the hole took its normals from the sunk heights, so the vertex on the square's edge leant ~30 degrees
// toward the 2.2 m drop 2 m inside it and the strip out to the next vertex was lit as a slope. With rd.EdgeBlend29 1 as a chunk's job is
// asked (WildTownHole stamps FRDWChunkData::Edge29Rim) the ground outside the hole and on its rim takes its normals from the land's own
// heights (RDWildComputeChunk); a chunk made before the switch changed keeps the normals it was made with.
//
// Inside the wall nothing changes. The plants are not part of it: the wilds' plants still stop 6 m past the square's edge (RDWildChunk.cpp's
// town cut) and the town grows none of its own grass outside its wall.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDWild.h"
#include "RD/RDWildChunkData.h"
#include "RD/RDProcMesh21.h"
#include "ProceduralMeshComponent.h"
#include "Async/Async.h"
#include "Async/ParallelFor.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include <atomic>

DEFINE_LOG_CATEGORY_STATIC(LogRDEdge29, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDEdgeBlend29(TEXT("rd.EdgeBlend29"), 1,
		TEXT("A town's drawn ground outside its wall eased into the wilds' ground over rd.EdgeBlend29BandM, in the wilds' material (1), or the town's ground to its section's straight edge as before (0); switched at once"));
	TAutoConsoleVariable<float> CVarRDEdgeBlend29BandM(TEXT("rd.EdgeBlend29BandM"), 30.f,
		TEXT("The width (m) over which the town's look outside its wall gives way to the wilds' (read when a town's band is made)"));

	/** a cobbled vertex's tint at the wall (the wilds' cobble layer takes its hue from the vertex colour) */
	const FLinearColor RDE29CobbleTint(0.16f, 0.15f, 0.13f, 1.f);

	FORCEINLINE float RDE29Smooth(float T) { T = FMath::Clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }

	/** as ARDSection::InsideTownBorder, on a copy of the outline (world cm) */
	bool RDE29Inside(const TArray<FVector2D>& B, const FVector2D& W)
	{
		bool bIn = false;
		for (int32 I = 0, J = B.Num() - 1; I < B.Num(); J = I++)
			if (((B[I].Y > W.Y) != (B[J].Y > W.Y)) && (W.X < (B[J].X - B[I].X) * (W.Y - B[I].Y) / (B[J].Y - B[I].Y) + B[I].X)) bIn = !bIn;
		return bIn;
	}

	/** as ARDSection::TownBorderDist (cm) */
	float RDE29Dist(const TArray<FVector2D>& B, const FVector2D& W)
	{
		float Dm = 1e9f;
		for (int32 I = 0, J = B.Num() - 1; I < B.Num(); J = I++)
			Dm = FMath::Min(Dm, (float)FMath::PointDistToSegment(FVector(W, 0.f), FVector(B[J], 0.f), FVector(B[I], 0.f)));
		return Dm;
	}

	/** the section's town ground: the one TownGround made last (the review of PR #285: matched by its whole name it was not found where the
	 *  clutter's finders, RDClutter26.cpp and RDClutter26Wear.cpp, find it by the name's start); a ground saved with the level by its name */
	UProceduralMeshComponent* RDE29FindGround(const ARDSection* A)
	{
		if (UProceduralMeshComponent* G = A->TownGroundMesh29.Get(); IsValid(G)) return G;
		TInlineComponentArray<UProceduralMeshComponent*> Cs(A);
		for (UProceduralMeshComponent* C : Cs) if (IsValid(C) && C->GetName().StartsWith(TEXT("TownGround"))) return C;
		return nullptr;
	}

	/** a vertex TownGround sank out of sight, told by its height where its flags are not kept (a ground saved with the level): under a floor or
	 *  Heaven's streets exactly -40, the harbour's bed exactly -260, with no bump or lift added; the open ground's ruts reach -6.5 cm and its
	 *  hollows -TownLiftAmp (140 cm), so no depth below the ground tells them apart */
	bool RDE29SunkZ(double Z) { return FMath::Abs(Z + 40.0) < 1e-4 || FMath::Abs(Z + 260.0) < 1e-4; }
}

/** one town ground's band, computed on the thread pool from copies of what it needs */
struct FRDEdge29Job
{
	// ---- in: the town ground's section 0 (local cm), the wall's outline (world cm), the component's transform
	TArray<FVector> P, Nr;
	TArray<FColor> C;
	TArray<uint32> Idx;
	TArray<uint8> Sunk;                       // (TownGround's own sunk flags, a vertex each; empty: told by RDE29SunkZ)
	TArray<FVector2D> Border;
	FTransform Xf;
	float Side = 0.f, BandCm = 3000.f;
	FBox2D Harb = FBox2D(ForceInit);          // (the harbour's rectangle grown by a tile, local cm)
	bool bHarb = false, bG28 = false;
	FLinearColor Tint = FLinearColor::Black, Earth = FLinearColor::Black;
	TSharedPtr<FRDWildWorld, ESPMode::ThreadSafe> W;
	// ---- out
	TArray<float> S;                          // (each ground vertex's weight, -1 not in the band)
	TArray<FVector> BV, BN;
	TArray<FLinearColor> BC;
	TArray<FVector2D> U0, U1, U2, U3;
	TArray<FProcMeshTangent> BTan;
	TArray<int32> BTri;
	TArray<uint32> Cut;
	int32 Samples = 0, Water = 0;
	double Ms = 0.0;
	std::atomic<bool> bDone { false };
};

static void RDE29Compute(FRDEdge29Job& J)
{
	const double T0 = FPlatformTime::Seconds();
	const int32 Nv = J.P.Num();
	J.S.Init(-1.f, Nv);
	if (!J.W.IsValid() || J.Border.Num() < 3 || Nv == 0) return;
	const FRDWildWorld& W = *J.W;
	TArray<FRDWGroundVertex> Gv; Gv.SetNum(Nv);
	std::atomic<int32> Samples { 0 }, Water { 0 };
	const bool bFlags = J.Sunk.Num() == Nv;
	ParallelFor(Nv, [&](int32 K)
	{
		const FVector& P = J.P[K];
		// (sunk: under a building's floor or Heaven's streets, the harbour's bed; the harbour and its quays are the town's own. The review of
		// PR #285: told by depth (P.Z < -5 cm) the ruts' lows and the hollows outside the wall were taken for sunk, and their triangles left
		// specks of the town's look in the band)
		if (bFlags ? J.Sunk[K] != 0 : RDE29SunkZ(P.Z)) return;
		if (J.bHarb && J.Harb.IsInside(FVector2D(P.X, P.Y))) return;
		const FVector Wp = J.Xf.TransformPosition(P);
		const FVector2D W2(Wp.X, Wp.Y);
		if (RDE29Inside(J.Border, W2)) return;
		// (s: 0 at the wall's foot, 1 at the section's edge, over the band or the whole way where the edge is nearer)
		const float DOut = RDE29Dist(J.Border, W2);
		const float DEdge = FMath::Max(0.f, FMath::Min(FMath::Min((float)P.X, (float)P.Y), FMath::Min(J.Side - (float)P.X, J.Side - (float)P.Y)));
		const float Span = FMath::Min(J.BandCm, DOut + DEdge);
		const float S = Span > 1.f ? RDE29Smooth(DOut / Span) : 1.f;
		FRDWSample Q; W.Sample(Wp.X / 100.0, Wp.Y / 100.0, Q, true);
		Samples.fetch_add(1, std::memory_order_relaxed);
		if (Q.WaterKind != 0 || Q.Lava > 0.01f) { Water.fetch_add(1, std::memory_order_relaxed); return; }
		// (the town's look at this vertex: its earth (the A layer, the trodden R worn into it) and its cobbles (G) as the wilds' road and cobble
		// layers, its grass and earth's hue in the tint; eased to the world's own sample by s)
		const FColor& Tc = J.C[K];
		const float Tr = FMath::Clamp((Tc.A + Tc.R) / 255.f, 0.f, 1.f), Tg = FMath::Clamp(Tc.G / 255.f, 0.f, 1.f);
		const float Te = Tr * (1.f - Tg);
		FLinearColor TownC = FMath::Lerp(J.Tint, J.Earth, Te);
		TownC = FMath::Lerp(TownC, RDE29CobbleTint, Tg);
		FRDWSample Q2 = Q;
		const FLinearColor Wc = Q.Color;
		Q2.Color = FLinearColor(FMath::Lerp(TownC.R, Wc.R, S), FMath::Lerp(TownC.G, Wc.G, S), FMath::Lerp(TownC.B, Wc.B, S), Wc.A);
		Q2.Road = FMath::Lerp(Te, Q.Road, S);
		Q2.Cobble = FMath::Lerp(Tg, Q.Cobble, S);
		Q2.Rock *= S; Q2.Snow *= S; Q2.Sand *= S; Q2.Mud *= S; Q2.Field *= S; Q2.Lava *= S;
		FRDWGroundLayers28 L;
		if (J.bG28)
		{
			// (no fresh water within 400 m of a town site (RDWildWorld.cpp's Feature): the bank's distance is its far end)
			L = RDWildGround28Weights(W, Q, Wp.X / 100.0, Wp.Y / 100.0, 10.f);
			L.Litter *= S; L.Wet *= S; L.Tilled *= S;
		}
		Gv[K] = RDWildGroundVertex(Q2, J.Nr[K], FLinearColor::Black, 0.f, J.bG28 ? &L : nullptr);
		J.S[K] = S;
	});
	J.Samples = Samples.load(); J.Water = Water.load();
	// ---- the band's vertices (every ground vertex in it, in order) and triangles (those whose three vertices are in it); the rest the cut
	TArray<int32> Map; Map.Init(-1, Nv);
	for (int32 K = 0; K < Nv; ++K)
	{
		if (J.S[K] < 0.f) continue;
		Map[K] = J.BV.Num();
		const FVector& N = J.Nr[K];
		J.BV.Add(J.P[K]); J.BN.Add(N);
		J.BC.Add(Gv[K].C);
		J.U0.Add(Gv[K].UV0); J.U1.Add(Gv[K].UV1); J.U2.Add(Gv[K].UV2); J.U3.Add(Gv[K].UV3);
		// (the detail textures' U runs along X, as the chunks' tangent)
		J.BTan.Add(FProcMeshTangent((FVector(1, 0, 0) - N * N.X).GetSafeNormal(), false));
	}
	J.Cut.Reserve(J.Idx.Num());
	for (int32 T = 0; T + 2 < J.Idx.Num(); T += 3)
	{
		const int32 A = (int32)J.Idx[T], B = (int32)J.Idx[T + 1], C = (int32)J.Idx[T + 2];
		const bool bBand = Map.IsValidIndex(A) && Map.IsValidIndex(B) && Map.IsValidIndex(C) && Map[A] >= 0 && Map[B] >= 0 && Map[C] >= 0;
		// (the same winding as the town ground's)
		if (bBand) { J.BTri.Add(Map[A]); J.BTri.Add(Map[B]); J.BTri.Add(Map[C]); }
		else { J.Cut.Add(J.Idx[T]); J.Cut.Add(J.Idx[T + 1]); J.Cut.Add(J.Idx[T + 2]); }
	}
	J.Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
}

static bool RDEdgeBlend29On() { return CVarRDEdgeBlend29.GetValueOnGameThread() != 0; }
int32 RDEdgeBlend29Switch() { return CVarRDEdgeBlend29.GetValueOnAnyThread(); }

// ================================================================================================ the section's side
void ARDSection::ResetEdge29()
{
	if (UProceduralMeshComponent* B = Edge29Band.Get()) B->DestroyComponent();
	// (the ground's triangles given back, if it is still there)
	if (UProceduralMeshComponent* G = Edge29Ground.Get(); G && Edge29Full.Num() > 0)
		if (FProcMeshSection* Sec = G->GetProcMeshSection(0)) { Sec->ProcIndexBuffer = Edge29Full; G->MarkRenderStateDirty(); }
	Edge29Ground.Reset(); Edge29Band.Reset(); Edge29Job.Reset();
	Edge29Full.Empty(); Edge29Cut.Empty(); Edge29S.Empty();
	Edge29State = 0; Edge29Verts = Edge29Tris = Edge29Samples = Edge29Water = 0; Edge29Ms = 0.0;
	bEdge29Shown = false;
	Edge29Why.Reset();
}

void ARDSection::ApplyEdge29(bool bOn)
{
	UProceduralMeshComponent* G = Edge29Ground.Get();
	UProceduralMeshComponent* B = Edge29Band.Get();
	if (!G || !B) return;
	FProcMeshSection* Sec = G->GetProcMeshSection(0);
	if (!Sec) return;
	// (in place, as the clutter's ground paint changes the colours: the proxy is made again from the sections; the ground has no collision)
	Sec->ProcIndexBuffer = bOn ? Edge29Cut : Edge29Full;
	G->MarkRenderStateDirty();
	B->SetVisibility(bOn);
	B->SetHiddenInGame(!bOn);
	bEdge29Shown = bOn;
	UE_LOG(LogRDEdge29, Log, TEXT("RDEDGE29 %s: the town ground %d triangles, the band %d"), bOn ? TEXT("on") : TEXT("off"), Sec->ProcIndexBuffer.Num() / 3, bOn ? Edge29Tris : 0);
}

void ARDSection::TickEdge29()
{
	if (!Generator) return;
	const bool bOn = RDEdgeBlend29On();
	// ---- the town ground: looked for once a second until found; a ground gone (the section built again) lets its band go
	if (!IsValid(Edge29Ground.Get()))
	{
		if (Edge29State != 0 || Edge29Band.IsValid()) ResetEdge29();
		const double Now = FPlatformTime::Seconds();
		if (Now < Edge29Look) return;
		Edge29Look = Now + 1.0;
		UProceduralMeshComponent* G = RDE29FindGround(this);
		if (!G) return;
		Edge29Ground = G;
		Edge29State = 0;
	}
	UProceduralMeshComponent* G = Edge29Ground.Get();
	switch (Edge29State)
	{
	case 0:
	{
		// (made when it is asked for, the town built and the world ready: the wall's outline comes with the town's plan)
		if (!bOn || IsBuilding() || TownBorder.Num() < 3 || !Generator->IsWildReady()) return;
		const FProcMeshSection* Sec = G->GetProcMeshSection(0);
		if (!Sec || Sec->ProcVertexBuffer.Num() < 4 || Sec->ProcIndexBuffer.Num() < 3) { Edge29State = 3; Edge29Why = TEXT("no ground section"); return; }
		TSharedPtr<FRDEdge29Job, ESPMode::ThreadSafe> J = MakeShared<FRDEdge29Job, ESPMode::ThreadSafe>();
		const int32 Nv = Sec->ProcVertexBuffer.Num();
		J->P.SetNumUninitialized(Nv); J->Nr.SetNumUninitialized(Nv); J->C.SetNumUninitialized(Nv);
		for (int32 K = 0; K < Nv; ++K) { const FProcMeshVertex& V = Sec->ProcVertexBuffer[K]; J->P[K] = V.Position; J->Nr[K] = V.Normal; J->C[K] = V.Color; }
		J->Idx = Sec->ProcIndexBuffer;
		// (the vertices TownGround sank, from where it made them: only for that very ground and its vertex count)
		if (G == TownGroundMesh29.Get() && TownGroundSunk29.Num() == Nv) J->Sunk = TownGroundSunk29;
		Edge29Full = Sec->ProcIndexBuffer;
		J->Border = TownBorder;
		J->Xf = G->GetComponentTransform();
		const float M = Generator->TileSize;
		J->Side = N * M;
		J->BandCm = FMath::Clamp(CVarRDEdgeBlend29BandM.GetValueOnGameThread(), 2.f, 200.f) * 100.f;
		if (TownHarbour.Area() > 0)
		{
			J->bHarb = true;
			J->Harb = FBox2D(FVector2D((TownHarbour.Min.X - 1) * M, (TownHarbour.Min.Y - 1) * M), FVector2D((TownHarbour.Max.X + 1) * M, (TownHarbour.Max.Y + 1) * M));
		}
		J->bG28 = RDWildGround28Switch() != 0;
		J->Tint = Generator->EdgeTownTint29; J->Earth = Generator->EdgeEarthTint29;
		J->W = Generator->Wild;
		Edge29Job = J;
		Edge29State = 1;
		Async(EAsyncExecution::ThreadPool, [J]() { RDE29Compute(*J); J->bDone.store(true); });
		return;
	}
	case 1:
	{
		if (!Edge29Job.IsValid()) { Edge29State = 0; return; }
		if (!Edge29Job->bDone.load()) return;
		TSharedPtr<FRDEdge29Job, ESPMode::ThreadSafe> J = Edge29Job;
		Edge29Job.Reset();
		Edge29Samples = J->Samples; Edge29Water = J->Water; Edge29Ms = J->Ms;
		Edge29Verts = J->BV.Num(); Edge29Tris = J->BTri.Num() / 3;
		Edge29S = MoveTemp(J->S);
		if (Edge29Tris == 0) { Edge29State = 3; Edge29Why = TEXT("no triangle outside the wall"); UE_LOG(LogRDEdge29, Log, TEXT("RDEDGE29 %s: no band (%s)"), *GetName(), *Edge29Why); return; }
		const double T0 = FPlatformTime::Seconds();
		UProceduralMeshComponent* B = RDNewProcMesh21(this, MakeUniqueObjectName(this, UProceduralMeshComponent::StaticClass(), FName(TEXT("EdgeBand29"))));
		B->SetupAttachment(G->GetAttachParent() ? G->GetAttachParent() : RootComponent.Get());
		B->SetRelativeTransform(G->GetRelativeTransform());
		B->bUseAsyncCooking = false;
		B->RegisterComponent();
		AddInstanceComponent(B);
		B->CreateMeshSection_LinearColor(0, J->BV, J->BTri, J->BN, J->U0, J->U1, J->U2, J->U3, J->BC, J->BTan, false);
		if (Generator->WildGroundMaterial) B->SetMaterial(0, Generator->WildGroundMaterial);
		B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		B->SetCastShadow(G->CastShadow);
		B->ComponentTags.Add(FName(TEXT("Edge29")));
		Edge29Band = B;
		Edge29Cut = MoveTemp(J->Cut);
		Edge29State = 2;
		UE_LOG(LogRDEdge29, Log, TEXT("RDEDGE29 %s: band %d vertices, %d triangles over %.0f m; %d samples (%d water) in %.0f ms on the pool, made in %.1f ms; sunk told by %s"),
			*GetName(), Edge29Verts, Edge29Tris, J->BandCm / 100.f, Edge29Samples, Edge29Water, Edge29Ms, (FPlatformTime::Seconds() - T0) * 1000.0,
			J->Sunk.Num() > 0 ? TEXT("the ground's flags") : TEXT("their heights"));
		ApplyEdge29(bOn);
		return;
	}
	case 2:
		if (bOn != bEdge29Shown) ApplyEdge29(bOn);
		return;
	default:
		return;
	}
}

// ================================================================================================ the generator's side
void ARDDungeonGenerator::TickEdge29()
{
	for (const auto& Kv : Sections)
		if (ARDSection* S = Kv.Value.Get(); IsValid(S)) S->TickEdge29();
}

TArray<FVector> ARDDungeonGenerator::GetEdgePoints29(int32 Side) const
{
	TArray<FVector> Out;
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S || Side < 0 || Side > 3) return Out;
	UProceduralMeshComponent* G = S->Edge29Ground.Get();
	if (!G) G = RDE29FindGround(S);
	const FProcMeshSection* Sec = G ? G->GetProcMeshSection(0) : nullptr;
	const int32 Nv = S->GetTownTiles() * 3 + 1;
	if (!Sec || Sec->ProcVertexBuffer.Num() != Nv * Nv) return Out;
	const FTransform Xf = G->GetComponentTransform();
	// (a vertex a tile along the side: 0 -X, 1 +X, 2 -Y, 3 +Y; the town ground's vertex (I, J) stands at (I, J) metres from the corner)
	for (int32 E = 0; E < Nv; E += 3)
	{
		const int32 I = Side == 0 ? 0 : (Side == 1 ? Nv - 1 : E), J = Side == 2 ? 0 : (Side == 3 ? Nv - 1 : E);
		Out.Add(Xf.TransformPosition(Sec->ProcVertexBuffer[I * Nv + J].Position));
	}
	return Out;
}

FString ARDDungeonGenerator::GetEdgeDraw29(FVector At) const
{
	// "<what>|<s>|<a wild chunk there>|<the band shown>|<inside the wall>": what "out" (outside the town's square), "band" (a band vertex
	// nearest: its weight), "town" (the town ground's)
	const int32 Ix = FMath::FloorToInt(At.X / 100.0 / WildChunkM), Iy = FMath::FloorToInt(At.Y / 100.0 / WildChunkM);
	const TObjectPtr<ARDWildChunk>* Ch = WildChunks.Find(FIntPoint(Ix, Iy));
	const bool bChunk = Ch && IsValid(Ch->Get());
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S) return FString::Printf(TEXT("out|-1|%d|0|0"), bChunk ? 1 : 0);
	const float St = TileSize / 3.f;
	const int32 Nv = S->GetTownTiles() * 3 + 1;
	const FVector L = At - S->GetActorLocation();
	const bool bIn = S->TownBorder.Num() >= 3 && S->InsideTownBorder(FVector2D(At.X, At.Y));
	if (L.X < 0.0 || L.Y < 0.0 || L.X > S->GetTownTiles() * TileSize || L.Y > S->GetTownTiles() * TileSize) return FString::Printf(TEXT("out|-1|%d|%d|%d"), bChunk ? 1 : 0, S->bEdge29Shown ? 1 : 0, bIn ? 1 : 0);
	const int32 I = FMath::Clamp(FMath::RoundToInt(L.X / St), 0, Nv - 1), J = FMath::Clamp(FMath::RoundToInt(L.Y / St), 0, Nv - 1);
	const float Sw = S->Edge29S.IsValidIndex(I * Nv + J) ? S->Edge29S[I * Nv + J] : -1.f;
	return FString::Printf(TEXT("%s|%.3f|%d|%d|%d"), Sw >= 0.f ? TEXT("band") : TEXT("town"), Sw, bChunk ? 1 : 0, S->bEdge29Shown ? 1 : 0, bIn ? 1 : 0);
}

FString ARDDungeonGenerator::GetEdgeInfo29() const
{
	// "edge29|<switch>|<band m>|<state: 0 waiting, 1 sampling, 2 made, 3 none>|<band vertices>|<band triangles>|<the ground's triangles drawn>|
	// <the ground's triangles in all>|<samples>|<water samples>|<ms on the pool>|<shown>|<why>|<town tint r,g,b>|<earth tint r,g,b>|<wall points>"
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	int32 Drawn = -1;
	if (S)
		if (UProceduralMeshComponent* G = S->Edge29Ground.Get())
			if (const FProcMeshSection* Sec = G->GetProcMeshSection(0)) Drawn = Sec->ProcIndexBuffer.Num() / 3;
	return FString::Printf(TEXT("edge29|%d|%.1f|%d|%d|%d|%d|%d|%d|%d|%.1f|%d|%s|%.4f,%.4f,%.4f|%.4f,%.4f,%.4f|%d"),
		CVarRDEdgeBlend29.GetValueOnGameThread(), CVarRDEdgeBlend29BandM.GetValueOnGameThread(),
		S ? S->Edge29State : -1, S ? S->Edge29Verts : 0, S ? S->Edge29Tris : 0, Drawn, S ? S->Edge29Full.Num() / 3 : 0,
		S ? S->Edge29Samples : 0, S ? S->Edge29Water : 0, S ? S->Edge29Ms : 0.0, S && S->bEdge29Shown ? 1 : 0, S ? *S->Edge29Why : TEXT("no section"),
		EdgeTownTint29.R, EdgeTownTint29.G, EdgeTownTint29.B, EdgeEarthTint29.R, EdgeEarthTint29.G, EdgeEarthTint29.B, S ? S->TownBorder.Num() : 0);
}
