// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 3: things that float or that she walks
// through in the wilds.
//   - "red bushes floating in the plains, the arctic and the grasslands ... they appear to be moving from the ground to the air" (and green
//     specks in the sky). Two causes are fixed here, each behind its own switch under rd.Float29 (0: the wilds as list 28 left them):
//       * rd.Float29Wpo: the plants whose material's base is one of rd.Float29Masters (MM_Foliage: the bearberry's master, Pivot Painter 2
//         wind with no pivot textures set on its instances, driven by a collection nothing sets, outside 977 wind's list, so rd.WildWind28 0
//         never stilled it; its offset is bounded at 2 m by 944) drawn without their world position offset;
//       * rd.Float29Seat: a chunk drawn every 2nd or 4th vertex of its 2 m grid (RDList16c.cpp's levels of detail) has its plants moved by the
//         coarse surface's height less the 2 m surface's at each plant (they were laid on the 2 m ground and stood over the coarse chord of
//         every convex slope: a far bush hung in the air and sank back as she came near and the chunk was drawn finer). Back on the 2 m
//         ground when the chunk is drawn at every vertex again.
//   - "in the hills, large branches and logs need collision" (rd.Logs29): the plants of the tables whose mesh is a log, a trunk or a branch
//     (by name) 1 m long and 20 cm high or more, as a chunk comes near (SetWildNear), solid to her and the monsters on the Pawn channel only
//     (the traces, the camera and F's reach pass): their own simple collision, or hidden boxes over each instance where the mesh has none;
//     and the places' pieces laid without collision (the hills' caches', nests' and ambushes' Wildlands branches) the same.
//   - "in tobin's croft, there are some thatch parts that appear to float with no support underneath them, that are not part of a house"
//     (rd.Croft29, farms laid after the change): a kit building's roof brought down onto its walls' measured top where the style's wall is
//     shorter than the roof's line, its gables' fill walls stretched to the gable's storey, and a yard thing (hay, a woodpile, a trough)
//     laid on the lowest ground under its footprint, not on the ground at its middle. GetWildCroft29 lists every piece of a farm with what
//     holds it up, for the test to name what floats either way.
//   PR #289's review: a place's piece's hidden box destroyed with its piece wherever a path destroys the piece (RDDestroyPiece29) and taken
//   off with it where one hides it (RDDropBoxes29: a scene component's DestroyComponent hands its children to its parent, so the box had
//   stood on where no branch was); a near chunk's plant boxes made again after its plants are cleared (a house's, a farm's, a clearing's,
//   a palisade's band) or seated (WildLogsRefresh29); the croft's roof brought down onto the tallest of the pieces its walls are made of
//   (Wall, WallWindow, Doorway, Pillar), never into one; the seat's grids made once a call and indexed without a walk, a component's step
//   kept on the component, and the reseating spread over frames (rd.Float29SeatMs) instead of inside the ground's one swap a frame.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDWildChunkData.h"
#include "RD/RDTypes.h"
#include "ProceduralMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Materials/Material.h"
#include "PhysicsEngine/BodySetup.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList29b, Log, All);

// (the list of 2026-12-19's PR 4, RDList30b.cpp: the bases that bob a plant besides rd.Float29Masters)
bool RDFloat30BaseBobs(const FString& BaseName);
bool RDBobMesh31(const UStaticMesh* M);          // (the list of 2026-12-24, PR 3: RDList31b.cpp)

static TAutoConsoleVariable<int32> CVarRDFloat29(TEXT("rd.Float29"), 1,
	TEXT("The list of 2026-12-17, PR 3: 1 = the wilds' floating plants fixed (rd.Float29Wpo, rd.Float29Seat); 0 = the plants as list 28 left them (applied at once to every loaded chunk)"));
static TAutoConsoleVariable<int32> CVarRDFloat29Wpo(TEXT("rd.Float29Wpo"), 1,
	TEXT("PR 3, while rd.Float29 is 1: the plants whose material's base is one of rd.Float29Masters drawn without their world position offset (1), or with it (0)"));
static TAutoConsoleVariable<int32> CVarRDFloat29Seat(TEXT("rd.Float29Seat"), 1,
	TEXT("PR 3, while rd.Float29 is 1: a far chunk's plants moved onto its ground as it is drawn (every 2nd or 4th vertex) (1), or left on the 2 m ground (0)"));
static TAutoConsoleVariable<FString> CVarRDFloat29Masters(TEXT("rd.Float29Masters"), TEXT("MM_Foliage"),
	TEXT("PR 3: the base materials (by name, comma-separated) whose plants rd.Float29Wpo draws without their world position offset; components made after the change"));
static TAutoConsoleVariable<int32> CVarRDLogs29(TEXT("rd.Logs29"), 1,
	TEXT("PR 3: the wilds' logs and big branches solid to her and the monsters (1), or walked through as before (0) (the plants applied at once on the near chunks; the places' pieces as they are laid)"));
static TAutoConsoleVariable<int32> CVarRDCroft29(TEXT("rd.Croft29"), 1,
	TEXT("PR 3: the farms' roofs on their walls' measured top, the gables filled to their storey, the yard things on their footprint's lowest ground (1), or as before (0); farms laid after the change (RebuildWildFarm29 lays one again)"));
static TAutoConsoleVariable<float> CVarRDFloat29SeatMs(TEXT("rd.Float29SeatMs"), 1.0f,
	TEXT("PR 3's review: the far plants' seats (rd.Float29Seat) moved over frames, at most this many ms of a frame (at least one plant component a frame); 0 = each chunk's at once where its ground is made or swapped, as before; a switch's change seats every chunk at once either way"));

namespace
{
	const FName RDL29bFloatTag(TEXT("rdw_float29"));
	const FName RDL29bLogTag(TEXT("rdw_log29"));          // (a plant component whose own collision is switched on near her)
	const FName RDL29bBoxTag(TEXT("rdw_log29box"));          // (the hidden boxes of a plant component whose mesh has no simple shape)
	const FName RDL29bBoxedTag(TEXT("rdw_log29b"));          // (a plant component that has its boxes now)
	const FName RDL29bPlaceTag(TEXT("rdw_log29p"));          // (a place's piece, or its box, made solid by PR 3)
	const FName RDL29bWindTag(TEXT("rdw_wind28"));
	const TCHAR* RDL29bSeatPre = TEXT("rd_seat29_");

	bool RDL29bFloatOn() { return CVarRDFloat29.GetValueOnGameThread() != 0; }
	bool RDL29bWpoOn() { return RDL29bFloatOn() && CVarRDFloat29Wpo.GetValueOnGameThread() != 0; }
	bool RDL29bSeatOn() { return RDL29bFloatOn() && CVarRDFloat29Seat.GetValueOnGameThread() != 0; }
	bool RDL29bLogsOn() { return CVarRDLogs29.GetValueOnGameThread() != 0; }

	/** a material's base is one of rd.Float29Masters */
	bool RDL29bMaster(const UMaterialInterface* M, FString* OutName = nullptr)
	{
		if (!M) return false;
		const UMaterial* B = const_cast<UMaterialInterface*>(M)->GetBaseMaterial();
		if (!B) return false;
		if (OutName) *OutName = B->GetName();
		TArray<FString> Names; CVarRDFloat29Masters.GetValueOnGameThread().ParseIntoArray(Names, TEXT(","), true);
		for (FString& N : Names) { N.TrimStartAndEndInline(); if (!N.IsEmpty() && B->GetName().Equals(N, ESearchCase::IgnoreCase)) return true; }
		return RDFloat30BaseBobs(B->GetName());
	}

	bool RDL29bCompMaster(const UPrimitiveComponent* H, FString* OutName = nullptr)
	{
		if (!H) return false;
		bool bAny = false;
		for (int32 S = 0; S < H->GetNumMaterials() && !bAny; ++S) bAny = RDL29bMaster(H->GetMaterial(S), OutName);
		if (!bAny && OutName && H->GetNumMaterials() > 0) { UMaterialInterface* M0 = H->GetMaterial(0); const UMaterial* B0 = M0 ? M0->GetBaseMaterial() : nullptr; *OutName = B0 ? B0->GetName() : FString(TEXT("-")); }
		return bAny;
	}

	/** a mesh of a log, a trunk lying or a branch, by its name; never a grass, flower, reed or crop of the tables */
	bool RDL29bLogName(const UStaticMesh* M, const FString& Kind)
	{
		if (!M) return false;
		if (Kind == TEXT("grass") || Kind == TEXT("flower") || Kind == TEXT("reed") || Kind == TEXT("crop")) return false;
		const FString N = M->GetName().ToLower();
		static const TCHAR* Words[] = { TEXT("log"), TEXT("branch"), TEXT("trunk"), TEXT("fallen"), TEXT("deadtree"), TEXT("dead_tree"), TEXT("driftwood") };
		for (const TCHAR* W : Words) if (N.Contains(W)) return true;
		return false;
	}

	/** big enough to stop her and lying: 1 m along its longer side, 20 cm high, lower than 0.8 of its length (a dead tree standing, whose box
	 *  would be its crown's, is left as it is), at this scale */
	bool RDL29bBig(const UStaticMesh* M, const FVector& Scale)
	{
		if (!M) return false;
		const FVector S = M->GetBoundingBox().GetSize() * Scale.GetAbs();
		const double L = FMath::Max(S.X, S.Y);
		return L >= 100.0 && S.Z >= 20.0 && S.Z <= 0.8 * L;
	}

	/** the mesh has a simple shape of its own (or its faces stand for it) */
	bool RDL29bHasSimple(const UStaticMesh* M)
	{
		const UBodySetup* B = M ? M->GetBodySetup() : nullptr;
		return B && (B->AggGeom.GetElementCount() > 0 || B->CollisionTraceFlag == CTF_UseComplexAsSimple);
	}

	/** solid to pawns (her, the monsters, the horse) and the allies' channel only: the traces, the camera and F pass */
	void RDL29bSolid(UPrimitiveComponent* P, bool bOn)
	{
		if (!P) return;
		if (!bOn) { P->SetCollisionEnabled(ECollisionEnabled::NoCollision); return; }
		P->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		P->SetCollisionResponseToAllChannels(ECR_Ignore);
		P->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		P->SetCollisionResponseToChannel(ECC_RDAlly, ECR_Block);
	}

	bool RDL29bBlocksPawn(const UPrimitiveComponent* P)
	{
		return P && P->IsCollisionEnabled() && P->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block;
	}

	UStaticMesh* RDL29bCube()
	{
		static TWeakObjectPtr<UStaticMesh> Cube;
		if (!Cube.IsValid()) Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		return Cube.Get();
	}

	/** the full 2 m grid of a chunk: its collision's section (every chunk keeps it, RDList16c.cpp), or its drawn section while that is
	 *  drawn at every vertex; Nv x Nv vertices, row-major (I * Nv + J), in the ground's frame */
	const FProcMeshSection* RDL29bFull(const ARDWildChunk* C, int32 Nv)
	{
		if (!C) return nullptr;
		if (C->GroundCollision)
			if (const FProcMeshSection* S = C->GroundCollision->GetProcMeshSection(0); S && S->ProcVertexBuffer.Num() >= Nv * Nv) return S;
		if (C->Ground && C->DrawEvery16 <= 1)
			if (const FProcMeshSection* S = C->Ground->GetProcMeshSection(0); S && S->ProcVertexBuffer.Num() >= Nv * Nv) return S;
		return nullptr;
	}

	/** the surface drawn on every Ev-th vertex of the full grid (and its last), its indices made once (PR #289's review: they were made
	 *  again, and walked from the first, twice for every plant seated) */
	struct FRDL29bGrid
	{
		const FProcMeshSection* S = nullptr;
		int32 Nv = 0, M = 0;
		double StCm = 200.0;
		TArray<int32, TInlineAllocator<160>> Ix;

		bool Init(const FProcMeshSection* InS, int32 InNv, int32 InEv, double InStCm)
		{
			S = nullptr; Nv = InNv; StCm = InStCm; M = 0; Ix.Reset();
			if (!InS || InNv < 2 || InS->ProcVertexBuffer.Num() < InNv * InNv) return false;
			S = InS;
			const int32 Ev = FMath::Max(1, InEv);
			for (int32 I = 0; I < Nv; I += Ev) Ix.Add(I);
			if (Ix.Last() != Nv - 1) Ix.Add(Nv - 1);
			M = Ix.Num();
			return true;
		}

		/** the cell (its first index A, its share F) along one axis: the cell the walk from the first index found, found at once (every
		 *  index but the last is a multiple of the step), then checked both ways so it is the walk's to the bit */
		void Cell(double L, int32& A, double& F) const
		{
			const double G = FMath::Clamp(L / StCm, 0.0, (double)(Nv - 1));
			const int32 Ev = M > 1 ? FMath::Max(1, Ix[1] - Ix[0]) : 1;
			A = FMath::Clamp((int32)(G / Ev), 0, FMath::Max(0, M - 2));
			while (A > 0 && Ix[A] > G) --A;
			while (A + 2 < M && Ix[A + 1] <= G) ++A;
			F = FMath::Clamp((G - Ix[A]) / FMath::Max(1, Ix[A + 1] - Ix[A]), 0.0, 1.0);
		}

		/** the height (cm, the ground's frame) at a point of the chunk: the same cells and the same split from (a+1, b) to (a, b+1) as
		 *  RDWildDrawGround16 draws (RDList18.cpp's RDL18DrawnZ) */
		bool Z(double Lx, double Ly, float& Out) const
		{
			if (!S || M < 2) return false;
			if (Lx < -1.0 || Ly < -1.0 || Lx > (Nv - 1) * StCm + 1.0 || Ly > (Nv - 1) * StCm + 1.0) return false;
			int32 A, B; double Fa, Fb; Cell(Lx, A, Fa); Cell(Ly, B, Fb);
			auto Pz = [&](int32 a, int32 b) { return S->ProcVertexBuffer[Ix[a] * Nv + Ix[b]].Position.Z; };
			const float Z00 = Pz(A, B), Z10 = Pz(A + 1, B), Z01 = Pz(A, B + 1), Z11 = Pz(A + 1, B + 1);
			Out = Fa + Fb <= 1.0 ? (float)(Z00 + (Z10 - Z00) * Fa + (Z01 - Z00) * Fb) : (float)(Z11 + (Z01 - Z11) * (1.0 - Fa) + (Z10 - Z11) * (1.0 - Fb));
			return true;
		}
	};

	/** the height (cm, the ground's frame) of the surface drawn on every Ev-th vertex of the full grid at a point of the chunk (the tests'
	 *  measures: a grid made for the one point) */
	bool RDL29bGridZ(const FProcMeshSection* S, int32 Nv, int32 Ev, double StCm, double Lx, double Ly, float& Z)
	{
		FRDL29bGrid Gd;
		return Gd.Init(S, Nv, Ev, StCm) && Gd.Z(Lx, Ly, Z);
	}

	/** the step a chunk's (or a plant component's) plants were last seated on, by its tags (1: the 2 m ground they were laid on) */
	int32 RDL29bSeatedIn(const TArray<FName>& Tags, FName* OutTag = nullptr)
	{
		for (const FName& T : Tags)
		{
			const FString S = T.ToString();
			if (S.StartsWith(RDL29bSeatPre)) { if (OutTag) *OutTag = T; return FMath::Max(1, FCString::Atoi(*S.RightChop(FCString::Strlen(RDL29bSeatPre)))); }
		}
		return 1;
	}

	/** the step a chunk's plants were last all seated on (1: the 2 m ground they were laid on) */
	int32 RDL29bSeated(const ARDWildChunk* C, FName* OutTag = nullptr)
	{
		return RDL29bSeatedIn(C->Tags, OutTag);
	}

	/** a plant component the seat moves: one with instances, not cut before the first coarse ring (never seen on a coarse chunk: left as
	 *  laid, so its place never depends on the step) */
	bool RDL29bSeatable(const UHierarchicalInstancedStaticMeshComponent* H, float NearCm)
	{
		if (!H || H->GetInstanceCount() == 0) return false;
		return !(H->InstanceEndCullDistance > 0 && H->InstanceEndCullDistance < NearCm);
	}

	void RDL29bChanged(IConsoleVariable*)
	{
		if (!GEngine) return;
		for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
		{
			UWorld* W = Ctx.World();
			if (!W || !W->IsGameWorld()) continue;
			for (TActorIterator<ARDDungeonGenerator> It(W); It; ++It) It->ApplyLive29();
		}
	}

	struct FRDL29bHook
	{
		FRDL29bHook()
		{
			CVarRDFloat29->SetOnChangedCallback(FConsoleVariableDelegate::CreateStatic(&RDL29bChanged));
			CVarRDFloat29Wpo->SetOnChangedCallback(FConsoleVariableDelegate::CreateStatic(&RDL29bChanged));
			CVarRDFloat29Seat->SetOnChangedCallback(FConsoleVariableDelegate::CreateStatic(&RDL29bChanged));
			CVarRDLogs29->SetOnChangedCallback(FConsoleVariableDelegate::CreateStatic(&RDL29bChanged));
		}
	};
	FRDL29bHook GRDL29bHook;
}

// ================================================================================================ the plants' offset
/** the list of 2026-12-19, PR 4 (RDList30b.cpp) asks it: list 29's rule takes the offset off its masters now */
bool RDFloat29WpoOn30() { return RDL29bWpoOn(); }

void RDFloat29Comp(UHierarchicalInstancedStaticMeshComponent* H)
{
	// (called first in WildWindComp28 for every plant component the chunks make: one whose material's base is a master of the list is
	// tagged (for the switch's live change) and drawn without its offset; a component 977 wind sways is set again by its own rule after this)
	if (!H || !H->GetStaticMesh() || !(RDL29bCompMaster(H) || RDBobMesh31(H->GetStaticMesh()))) return;
	H->ComponentTags.AddUnique(RDL29bFloatTag);
	const bool bEval = !RDL29bWpoOn();
	if (H->bEvaluateWorldPositionOffset != bEval) H->SetEvaluateWorldPositionOffset(bEval);
}

// ================================================================================================ the far plants seated on the drawn ground
void ARDDungeonGenerator::SeatWildPlants29(ARDWildChunk* C, bool bNow)
{
	// (PR #289's review: queued and seated a budget a frame (TickWildSeat29), not inside the ground's one swap a frame; at once when asked
	// (a switch's change, a chunk she is put on) or with rd.Float29SeatMs 0)
	if (!IsValid(C) || C->bMaking || !C->Ground) return;
	const int32 Want = RDL29bSeatOn() ? FMath::Max(1, C->DrawEvery16) : 1;
	const bool bQueued = WildSeatQueue29.ContainsByPredicate([C](const TWeakObjectPtr<ARDWildChunk>& Q) { return Q.Get() == C; });
	if (Want == RDL29bSeated(C) && !bQueued) return;
	if (bNow || CVarRDFloat29SeatMs.GetValueOnGameThread() <= 0.f)
	{
		StepWildSeat29(C, FPlatformTime::Seconds(), -1.0);
		WildSeatQueue29.RemoveAll([C](const TWeakObjectPtr<ARDWildChunk>& Q) { return !Q.IsValid() || Q.Get() == C; });
		return;
	}
	if (!bQueued) WildSeatQueue29.Add(TWeakObjectPtr<ARDWildChunk>(C));
}

bool ARDDungeonGenerator::StepWildSeat29(ARDWildChunk* C, double T0, double BudgetMs)
{
	// (each plant component moved from the step it was seated on (its own tag) to the step its chunk is drawn at now: Dz the drawn
	// surface's height less the one it stood on, at each plant, as before. True once every component stands on it (or nothing can be done:
	// the chunk gone, not made, no full grid); false when the frame's budget (BudgetMs over T0; under 0 none) ran out first, at least one
	// component moved a call)
	if (!IsValid(C) || C->bMaking || !C->Ground) return true;
	const int32 Want = RDL29bSeatOn() ? FMath::Max(1, C->DrawEvery16) : 1;
	const int32 Nv = FMath::RoundToInt(WildChunkM / WildStepM) + 1;
	const FProcMeshSection* S = RDL29bFull(C, Nv);
	if (!S) return true;
	const double StCm = WildStepM * 100.0;
	const FTransform Gt = C->Ground->GetComponentTransform();
	const float Sz = (float)Gt.GetScale3D().Z;
	// (a component cut before the first coarse ring is never seen on a coarse chunk: left as laid, so its place never depends on the step)
	const float NearCm = (float)FMath::Max(0.0, WildLod1M16 - 80.0) * 100.f;
	// (the grids made once a call: the step drawn now, and each step a component stood on (1, 2 or 4))
	FRDL29bGrid Gw; Gw.Init(S, Nv, Want, StCm);
	FRDL29bGrid Gh[3]; int32 GhEv[3] = { 0, 0, 0 };
	auto HaveGrid = [&](int32 Ev) -> const FRDL29bGrid&
	{
		for (int32 K = 0; K < 3; ++K)
		{
			if (GhEv[K] == Ev) return Gh[K];
			if (GhEv[K] == 0) { GhEv[K] = Ev; Gh[K].Init(S, Nv, Ev, StCm); return Gh[K]; }
		}
		GhEv[2] = Ev; Gh[2].Init(S, Nv, Ev, StCm);
		return Gh[2];
	};
	int32 Moved = 0, Seated = 0;
	bool bAll = true;
	// (the near plants are made from the kept 2 m places each time the chunk comes near, where it is drawn at every vertex: left as made)
	for (UHierarchicalInstancedStaticMeshComponent* H : C->Foliage)
	{
		if (!RDL29bSeatable(H, NearCm)) continue;
		FName HaveTag = NAME_None;
		const int32 HaveEv = RDL29bSeatedIn(H->ComponentTags, &HaveTag);
		if (HaveEv == Want) continue;
		if (BudgetMs >= 0.0 && Seated > 0 && (FPlatformTime::Seconds() - T0) * 1000.0 > BudgetMs) { bAll = false; break; }
		const FRDL29bGrid& Gv = HaveGrid(HaveEv);
		const int32 N = H->GetInstanceCount();
		TArray<FTransform> Xs; Xs.SetNum(N);
		bool bAny = false;
		for (int32 I = 0; I < N; ++I)
		{
			FTransform X; H->GetInstanceTransform(I, X, true);
			const FVector L = Gt.InverseTransformPosition(X.GetLocation());
			float Zw = 0.f, Zh = 0.f;
			if (Gw.Z(L.X, L.Y, Zw) && Gv.Z(L.X, L.Y, Zh))
			{
				const float Dz = (Zw - Zh) * Sz;
				if (FMath::Abs(Dz) > 2.f) { bAny = true; ++Moved; }
				X.AddToTranslation(FVector(0.0, 0.0, Dz));
			}
			Xs[I] = X;
		}
		if (bAny) H->BatchUpdateInstancesTransforms(0, Xs, true, true, true);
		if (!HaveTag.IsNone()) H->ComponentTags.Remove(HaveTag);
		if (Want > 1) H->ComponentTags.Add(FName(*FString::Printf(TEXT("%s%d"), RDL29bSeatPre, Want)));
		++Seated;
	}
	WildSeat29Moved += Moved;
	if (!bAll) return false;
	FName ChunkTag = NAME_None;
	const int32 Had = RDL29bSeated(C, &ChunkTag);
	if (!ChunkTag.IsNone()) C->Tags.Remove(ChunkTag);
	if (Want > 1) C->Tags.Add(FName(*FString::Printf(TEXT("%s%d"), RDL29bSeatPre, Want)));
	++WildSeat29Chunks;
	// (its plants moved: a near chunk's log boxes made again where they now stand)
	if (Had != Want) WildLogsRefresh29(C);
	return true;
}

void ARDDungeonGenerator::TickWildSeat29()
{
	// (the queued chunks seated in order, rd.Float29SeatMs of a frame at most; a chunk left half way goes on next frame)
	if (WildSeatQueue29.Num() == 0) return;
	const double T0 = FPlatformTime::Seconds();
	const double BudgetMs = FMath::Max(0.0, (double)CVarRDFloat29SeatMs.GetValueOnGameThread());
	while (WildSeatQueue29.Num() > 0)
	{
		if (!StepWildSeat29(WildSeatQueue29[0].Get(), T0, BudgetMs <= 0.0 ? -1.0 : BudgetMs)) break;
		WildSeatQueue29.RemoveAt(0);
		if (BudgetMs > 0.0 && (FPlatformTime::Seconds() - T0) * 1000.0 > BudgetMs) break;
	}
	WildSeat29MsMax = FMath::Max(WildSeat29MsMax, (FPlatformTime::Seconds() - T0) * 1000.0);
}

// ================================================================================================ the logs and big branches solid
void ARDDungeonGenerator::WildLogs29(ARDWildChunk* C, bool bNear)
{
	if (!IsValid(C)) return;
	// (its boxes taken away; made again below while it is near and the switch is on)
	{
		TInlineComponentArray<UInstancedStaticMeshComponent*> Is(C);
		for (UInstancedStaticMeshComponent* B : Is) if (B && B->ComponentHasTag(RDL29bBoxTag)) B->DestroyComponent();
	}
	const bool bOn = bNear && RDL29bLogsOn();
	TMap<const UStaticMesh*, FString> KindOf;
	if (bOn) for (const FRDWildBiome& Bi : WildBiomes) for (const FRDWildFoliage& F : Bi.Foliage) if (F.Mesh) KindOf.FindOrAdd(F.Mesh, F.Kind);
	UStaticMesh* Cube = RDL29bCube();
	auto One = [&](UHierarchicalInstancedStaticMeshComponent* H)
	{
		if (!H) return;
		H->ComponentTags.Remove(RDL29bBoxedTag);
		if (H->ComponentHasTag(RDL29bLogTag)) { RDL29bSolid(H, bOn); return; }
		if (!bOn || H->ComponentHasTag(TEXT("rdw_col"))) return;          // (the table's solid ones already block near her)
		UStaticMesh* M = H->GetStaticMesh();
		const FString* Kind = KindOf.Find(M);
		if (!M || !RDL29bLogName(M, Kind ? *Kind : FString())) return;
		if (RDL29bHasSimple(M))
		{
			if (!RDL29bBig(M, FVector::OneVector)) return;
			H->ComponentTags.AddUnique(RDL29bLogTag);
			RDL29bSolid(H, true);
			return;
		}
		if (!Cube) return;
		// (no shape of its own: a hidden box over each big instance, its sides 0.85 of the mesh's box across (a branch's twigs), its height whole)
		const FBox Bb = M->GetBoundingBox();
		TArray<FTransform> Bx;
		for (int32 I = 0; I < H->GetInstanceCount(); ++I)
		{
			FTransform X; H->GetInstanceTransform(I, X, true);
			if (!RDL29bBig(M, X.GetScale3D())) continue;
			const FVector Sz = Bb.GetSize() * X.GetScale3D().GetAbs() * FVector(0.85, 0.85, 1.0) / 100.0;
			Bx.Add(FTransform(X.GetRotation(), X.TransformPosition(Bb.GetCenter()), Sz.ComponentMax(FVector(0.05))));
		}
		if (Bx.Num() == 0) return;
		UInstancedStaticMeshComponent* B = NewObject<UInstancedStaticMeshComponent>(C);
		B->SetStaticMesh(Cube);
		B->SetupAttachment(C->Ground);
		B->SetHiddenInGame(true); B->SetVisibility(false); B->SetCastShadow(false);
		B->bReceivesDecals = false;
		B->ComponentTags.Add(RDL29bBoxTag);
		RDL29bSolid(B, true);
		B->RegisterComponent();
		B->AddInstances(Bx, false, true);
		H->ComponentTags.AddUnique(RDL29bBoxedTag);
	};
	for (UHierarchicalInstancedStaticMeshComponent* H : C->Foliage) One(H);
	for (UHierarchicalInstancedStaticMeshComponent* H : C->NearFoliage) One(H);
}

void ARDDungeonGenerator::WildLogsRefresh29(ARDWildChunk* C)
{
	// (PR #289's review: the boxes over the plants whose mesh has no shape are copies of their instances' places as the chunk came near;
	// whatever takes plants out of a near chunk (a house's, a farm's, a clearing's or a palisade's clear) or moves them (the seat) makes
	// them again, or a box stood in a cleared room or at a plant's old height. Only a near chunk with boxes: the plants solid by their own
	// shape follow their instances)
	if (!IsValid(C) || !C->bNear) return;
	bool bBoxed = false;
	for (const UHierarchicalInstancedStaticMeshComponent* H : C->Foliage) if (H && H->ComponentHasTag(RDL29bBoxedTag)) { bBoxed = true; break; }
	if (!bBoxed) for (const UHierarchicalInstancedStaticMeshComponent* H : C->NearFoliage) if (H && H->ComponentHasTag(RDL29bBoxedTag)) { bBoxed = true; break; }
	if (bBoxed) WildLogs29(C, true);
}

void RDLogs29Piece(UStaticMeshComponent* Sm, const FString& Prefix, bool bCollide)
{
	// (LayWildPiece's piece laid without collision (the places' branches): solid by its own shape, or a hidden box over it)
	if (!Sm || bCollide || !RDL29bLogsOn()) return;
	UStaticMesh* M = Sm->GetStaticMesh();
	if (!M) return;
	const bool bByName = Prefix.StartsWith(TEXT("branch")) || Prefix.StartsWith(TEXT("log")) || RDL29bLogName(M, FString());
	if (!bByName || !RDL29bBig(M, Sm->GetComponentScale())) return;
	Sm->ComponentTags.AddUnique(RDL29bPlaceTag);
	// (a branch's own simple shapes are a few hulls round its thickest limbs: d29c walked through SM_Branch_medium2 "solid by its shape" 11 cm
	// from its middle. A branch takes the box over it; a log or a trunk its own shape)
	if (RDL29bHasSimple(M) && !M->GetName().ToLower().Contains(TEXT("branch"))) { RDL29bSolid(Sm, true); return; }
	const FBox Bb = M->GetBoundingBox();
	UBoxComponent* Bx = NewObject<UBoxComponent>(Sm->GetOwner() ? (UObject*)Sm->GetOwner() : (UObject*)Sm);
	Bx->SetupAttachment(Sm);
	Bx->SetRelativeLocation(Bb.GetCenter());
	Bx->SetBoxExtent(Bb.GetExtent() * FVector(0.85, 0.85, 1.0), false);
	Bx->SetHiddenInGame(true);
	Bx->ComponentTags.Add(RDL29bPlaceTag);
	RDL29bSolid(Bx, true);
	Bx->RegisterComponent();
}

void RDDropBoxes29(USceneComponent* P)
{
	// (PR #289's review: the hidden boxes RDLogs29Piece hung on a place's piece, destroyed: a scene component's DestroyComponent hands its
	// children to its parent (USceneComponent::OnComponentDestroyed), so a box outlived its piece and stopped her where no branch was.
	// Called with the piece destroyed (RDDestroyPiece29) or hidden for good)
	if (!IsValid(P) || !P->ComponentHasTag(RDL29bPlaceTag)) return;
	TArray<USceneComponent*> Kids; P->GetChildrenComponents(false, Kids);
	for (USceneComponent* K : Kids) if (UBoxComponent* Bx = Cast<UBoxComponent>(K); Bx && Bx->ComponentHasTag(RDL29bPlaceTag)) Bx->DestroyComponent();
}

void RDDestroyPiece29(UActorComponent* X)
{
	// (a place's piece destroyed with its PR 3 box: every path that destroys a piece LayWildPiece or LayRuinPiece laid)
	if (!X) return;
	if (USceneComponent* Sc = Cast<USceneComponent>(X)) RDDropBoxes29(Sc);
	X->DestroyComponent();
}

void ARDDungeonGenerator::ApplyLive29()
{
	// (a switch changed: every loaded chunk's plants' offset, seats and logs as the switches now say; the places' pieces solid or not)
	const bool bEval = !RDL29bWpoOn();
	const bool bLogs = RDL29bLogsOn();
	for (const auto& Kv : WildChunks)
	{
		ARDWildChunk* C = Kv.Value;
		if (!IsValid(C) || C->bMaking) continue;
		auto Wpo = [&](UHierarchicalInstancedStaticMeshComponent* H)
		{
			if (H && H->ComponentHasTag(RDL29bFloatTag) && !H->ComponentHasTag(RDL29bWindTag) && H->bEvaluateWorldPositionOffset != bEval) H->SetEvaluateWorldPositionOffset(bEval);
		};
		for (UHierarchicalInstancedStaticMeshComponent* H : C->Foliage) Wpo(H);
		for (UHierarchicalInstancedStaticMeshComponent* H : C->NearFoliage) Wpo(H);
		SeatWildPlants29(C, true);
		WildLogs29(C, C->bNear);
		for (UStaticMeshComponent* Sm : C->PlaceProps)
		{
			if (!IsValid(Sm) || !Sm->ComponentHasTag(RDL29bPlaceTag)) continue;
			// (PR #289's review: a piece hidden for good (a palisade's band) is not made solid again)
			const bool bOn = bLogs && Sm->IsVisible();
			if (RDL29bHasSimple(Sm->GetStaticMesh())) RDL29bSolid(Sm, bOn);
			TArray<USceneComponent*> Kids; Sm->GetChildrenComponents(false, Kids);
			for (USceneComponent* K : Kids) if (UBoxComponent* Bx = Cast<UBoxComponent>(K); Bx && Bx->ComponentHasTag(RDL29bPlaceTag)) RDL29bSolid(Bx, bOn);
		}
	}
}

// ================================================================================================ the croft
bool RDCroft29On() { return CVarRDCroft29.GetValueOnGameThread() != 0; }

float RDCroft29Top(const ARDDungeonGenerator* G, const FString& Style, float Top)
{
	// (the roof's lowest point at its storey brought down onto the walls' top, both measured through their Adjust: only down, never up (a
	// roof whose eave hangs below the walls' top is as the kit made it). PR #289's review: the walls' top is the tallest of every piece a
	// wall line is made of (WildKitBuilding lays them all at 2 cm: Wall, WallWindow, Doorway, Pillar), so no doorway, window or pillar
	// taller than the plain wall stands through the roof brought down)
	if (!G || !RDCroft29On()) return Top;
	const FRDPiece* W = G->Piece(FName(*FString::Printf(TEXT("Town.%s_Wall"), *Style)));
	const FRDPiece* R = G->Piece(FName(*FString::Printf(TEXT("Town.%s_Roof"), *Style)));
	if (!W || !W->Mesh || !R || !R->Mesh) return Top;
	float WallTop = 2.f + (float)W->Mesh->GetBoundingBox().TransformBy(W->Adjust).Max.Z;
	static const TCHAR* WallParts29[] = { TEXT("WallWindow"), TEXT("Doorway"), TEXT("Pillar") };
	for (const TCHAR* Wp : WallParts29)
		if (const FRDPiece* Q = G->Piece(FName(*FString::Printf(TEXT("Town.%s_%s"), *Style, Wp))); Q && Q->Mesh)
			WallTop = FMath::Max(WallTop, 2.f + (float)Q->Mesh->GetBoundingBox().TransformBy(Q->Adjust).Max.Z);
	const float RoofBot = Top + (float)R->Mesh->GetBoundingBox().TransformBy(R->Adjust).Min.Z;
	const float Gap = RoofBot - WallTop;
	return Gap > 3.f ? Top - Gap : Top;
}

float RDCroft29WallScaleZ(const ARDDungeonGenerator* G, const FString& Style, float M)
{
	// (a gable's fill wall stretched to the gable's storey (M) where the style's wall is shorter: the gaps between its storeys)
	if (!G || !RDCroft29On()) return 1.f;
	const FRDPiece* W = G->Piece(FName(*FString::Printf(TEXT("Town.%s_Wall"), *Style)));
	if (!W || !W->Mesh) return 1.f;
	const float Hw = (float)W->Mesh->GetBoundingBox().TransformBy(W->Adjust).GetSize().Z;
	return Hw > 1.f && Hw < M - 5.f ? M / Hw : 1.f;
}

float RDCroft29YardZ(const ARDDungeonGenerator* G, const UStaticMesh* M, const FVector2D& AtM, float YawDeg, float Sc, float Z)
{
	// (a yard thing's bottom on the lowest ground under its footprint (its box's corners at 0.8, turned and scaled), not the ground at its
	// middle: a haystack 3 m across on a 15 degree slope hung 40 cm over the ground on its downhill side)
	if (!G || !M || !RDCroft29On()) return Z;
	const FBox B = M->GetBoundingBox();
	const FVector E = B.GetExtent() * Sc * 0.8f;
	const FQuat Q = FRotator(0.f, YawDeg, 0.f).Quaternion();
	float Lo = Z;
	for (int32 Sx = -1; Sx <= 1; Sx += 2)
		for (int32 Sy = -1; Sy <= 1; Sy += 2)
		{
			const FVector P = FVector(AtM.X * 100.0, AtM.Y * 100.0, 0.0) + Q.RotateVector(FVector(Sx * E.X, Sy * E.Y, 0.0));
			Lo = FMath::Min(Lo, G->WildGroundZ(P));
		}
	return Lo;
}

// ================================================================================================ the tests' measures
FString ARDDungeonGenerator::GetWildFloat29Info() const
{
	// ("<float29>|<wpo>|<seat>|<logs>|<croft>|<masters>|<plant components of a master>|<of them drawn with an offset>|<chunks seated coarse>|
	//  <chunks seated since play>|<plants moved since play>|<log components solid by their shape>|<log components boxed>|<boxes>|<places' pieces made solid>|
	//  <chunks waiting for their seat>|<longest frame's seating ms>")
	int32 Fc = 0, FcOn = 0, Seated = 0, LogC = 0, Boxed = 0, Boxes = 0, Places = 0;
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C)) continue;
		if (RDL29bSeated(C) > 1) ++Seated;
		auto Count = [&](const UHierarchicalInstancedStaticMeshComponent* H)
		{
			if (!H) return;
			if (H->ComponentHasTag(RDL29bFloatTag)) { ++Fc; if (H->bEvaluateWorldPositionOffset) ++FcOn; }
			if (H->ComponentHasTag(RDL29bLogTag) && RDL29bBlocksPawn(H)) ++LogC;
			if (H->ComponentHasTag(RDL29bBoxedTag)) ++Boxed;
		};
		for (const UHierarchicalInstancedStaticMeshComponent* H : C->Foliage) Count(H);
		for (const UHierarchicalInstancedStaticMeshComponent* H : C->NearFoliage) Count(H);
		TInlineComponentArray<UInstancedStaticMeshComponent*> Is(const_cast<ARDWildChunk*>(C));
		for (const UInstancedStaticMeshComponent* B : Is) if (B && B->ComponentHasTag(RDL29bBoxTag)) Boxes += B->GetInstanceCount();
		for (const UStaticMeshComponent* Sm : C->PlaceProps) if (IsValid(Sm) && Sm->ComponentHasTag(RDL29bPlaceTag)) ++Places;
	}
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%s|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%.2f"), CVarRDFloat29.GetValueOnGameThread(), CVarRDFloat29Wpo.GetValueOnGameThread(),
		CVarRDFloat29Seat.GetValueOnGameThread(), CVarRDLogs29.GetValueOnGameThread(), CVarRDCroft29.GetValueOnGameThread(), *CVarRDFloat29Masters.GetValueOnGameThread().Replace(TEXT("|"), TEXT("/")),
		Fc, FcOn, Seated, WildSeat29Chunks, WildSeat29Moved, LogC, Boxed, Boxes, Places, WildSeatQueue29.Num(), WildSeat29MsMax);
}

TArray<FString> ARDDungeonGenerator::GetWildPlants29(const FString& Kinds, float Rm, int32 MaxLines) const
{
	// (tests: the plants within Rm of her of the kinds asked (comma-separated table kinds, "master" for the components of a master, empty:
	// all), each measured on its instance against the ground as its chunk draws it: "pl|<mesh>|<kind>|<base material>|<x cm>|<y cm>|<z cm>|
	// <bottom cm>|<top cm>|<drawn ground cm>|<2 m ground cm>|<gap cm: its box's lowest bottom corner (at 0.7) over the drawn ground under it>|
	// <chunk's step>|<offset drawn 0/1>|<master 0/1>|<distance m>", the nearest MaxLines; first "sum|<plants>|<gap over 15>|<over 50>|<largest gap>|
	// <over 15 on chunks drawn at 1>|<at 2>|<at 4>|<plants at 1>|<at 2>|<at 4>")
	TArray<FString> Out;
	if (!IsWildReady() || !GetWorld()) return Out;
	const APlayerController* Pc = GetWorld()->GetFirstPlayerController();
	const APawn* P = Pc ? Pc->GetPawn() : nullptr;
	if (!P) return Out;
	const FVector Her = P->GetActorLocation();
	TArray<FString> Want; Kinds.ParseIntoArray(Want, TEXT(","), true);
	for (FString& K : Want) K.TrimStartAndEndInline();
	const bool bMasterOnly = Want.Contains(TEXT("master"));
	TMap<const UStaticMesh*, FString> KindOf;
	for (const FRDWildBiome& B : WildBiomes) for (const FRDWildFoliage& F : B.Foliage) if (F.Mesh) KindOf.FindOrAdd(F.Mesh, F.Kind);
	const int32 Nv = FMath::RoundToInt(WildChunkM / WildStepM) + 1;
	const double StCm = WildStepM * 100.0;
	struct FLine { double D; FString S; };
	TArray<FLine> Lines;
	int32 N = 0, Over15 = 0, Over50 = 0; float Max = -1e9f;
	int32 ByEvOver[3] = { 0, 0, 0 }, ByEvN[3] = { 0, 0, 0 };
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C) || C->bMaking || !C->Ground) continue;
		const double Cm = WildChunkM * 100.0;
		const FVector Co = C->Ground->GetComponentLocation();
		const double Ex = FMath::Max3(Co.X - Her.X, 0.0, Her.X - (Co.X + Cm)), Ey = FMath::Max3(Co.Y - Her.Y, 0.0, Her.Y - (Co.Y + Cm));
		if (Ex * Ex + Ey * Ey > (double)Rm * Rm * 1e4) continue;
		const FProcMeshSection* S = RDL29bFull(C, Nv);
		if (!S) continue;
		const FTransform Gt = C->Ground->GetComponentTransform();
		const int32 Ev = FMath::Max(1, C->DrawEvery16);
		const int32 Ei = Ev <= 1 ? 0 : Ev == 2 ? 1 : 2;
		auto Scan = [&](const UHierarchicalInstancedStaticMeshComponent* H)
		{
			if (!H || !H->GetStaticMesh()) return;
			const UStaticMesh* M = H->GetStaticMesh();
			const FString* Kp = KindOf.Find(M);
			const FString Kind = Kp ? *Kp : FString(TEXT("-"));
			FString Base;
			const bool bMaster = RDL29bCompMaster(H, &Base);
			if (bMasterOnly ? !bMaster : (Want.Num() > 0 && !Want.Contains(Kind))) return;
			const FBox Bb = M->GetBoundingBox();
			const FVector Mid = Bb.GetCenter(), E = Bb.GetExtent() * 0.7;
			for (int32 I = 0; I < H->GetInstanceCount(); ++I)
			{
				FTransform X; H->GetInstanceTransform(I, X, true);
				const FVector W = X.GetLocation();
				const double D = FVector::Dist2D(W, Her) / 100.0;
				if (D > Rm) continue;
				const FBox Wb = Bb.TransformBy(X);
				float Gap = 1e9f; bool bOk = true;
				for (int32 Sx = -1; Sx <= 1 && bOk; Sx += 2)
					for (int32 Sy = -1; Sy <= 1 && bOk; Sy += 2)
					{
						const FVector Cw = X.TransformPosition(FVector(Mid.X + Sx * E.X, Mid.Y + Sy * E.Y, Bb.Min.Z));
						const FVector L = Gt.InverseTransformPosition(Cw);
						float Gz = 0.f;
						if (!RDL29bGridZ(S, Nv, Ev, StCm, L.X, L.Y, Gz)) { bOk = false; break; }
						Gap = FMath::Min(Gap, (float)(Cw.Z - Gt.TransformPosition(FVector(L.X, L.Y, Gz)).Z));
					}
				if (!bOk) continue;
				const FVector L0 = Gt.InverseTransformPosition(W);
				float Zd = 0.f, Zf = 0.f;
				RDL29bGridZ(S, Nv, Ev, StCm, L0.X, L0.Y, Zd); RDL29bGridZ(S, Nv, 1, StCm, L0.X, L0.Y, Zf);
				const float Zdw = (float)Gt.TransformPosition(FVector(L0.X, L0.Y, Zd)).Z, Zfw = (float)Gt.TransformPosition(FVector(L0.X, L0.Y, Zf)).Z;
				++N; ++ByEvN[Ei]; Max = FMath::Max(Max, Gap);
				if (Gap > 15.f) { ++Over15; ++ByEvOver[Ei]; }
				if (Gap > 50.f) ++Over50;
				Lines.Add({ D, FString::Printf(TEXT("pl|%s|%s|%s|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.1f|%d|%d|%d|%.1f"), *M->GetName(), *Kind, *Base, W.X, W.Y, W.Z, Wb.Min.Z, Wb.Max.Z,
					Zdw, Zfw, Gap, Ev, H->bEvaluateWorldPositionOffset ? 1 : 0, bMaster ? 1 : 0, D) });
			}
		};
		for (const UHierarchicalInstancedStaticMeshComponent* H : C->Foliage) Scan(H);
		for (const UHierarchicalInstancedStaticMeshComponent* H : C->NearFoliage) Scan(H);
	}
	Lines.Sort([](const FLine& A, const FLine& B) { return A.D < B.D; });
	Out.Add(FString::Printf(TEXT("sum|%d|%d|%d|%.1f|%d|%d|%d|%d|%d|%d"), N, Over15, Over50, N > 0 ? Max : 0.f, ByEvOver[0], ByEvOver[1], ByEvOver[2], ByEvN[0], ByEvN[1], ByEvN[2]));
	for (int32 I = 0; I < Lines.Num() && I < FMath::Max(0, MaxLines); ++I) Out.Add(Lines[I].S);
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetWildLogs29(float Rm) const
{
	// (tests: every plant or place piece within Rm of her whose mesh is a log, a trunk or a branch by its name (or a place's piece PR 3 made
	// solid): "<fol|poi>|<mesh>|<kind>|<x cm>|<y cm>|<bottom cm>|<top cm>|<length cm>|<width cm>|<yaw of its long side>|<big 0/1>|<solid 0/1>|<how: shape|box|none>")
	TArray<FString> Out;
	if (!IsWildReady() || !GetWorld()) return Out;
	const APlayerController* Pc = GetWorld()->GetFirstPlayerController();
	const APawn* P = Pc ? Pc->GetPawn() : nullptr;
	if (!P) return Out;
	const FVector Her = P->GetActorLocation();
	TMap<const UStaticMesh*, FString> KindOf;
	for (const FRDWildBiome& B : WildBiomes) for (const FRDWildFoliage& F : B.Foliage) if (F.Mesh) KindOf.FindOrAdd(F.Mesh, F.Kind);
	auto Line = [&](const TCHAR* What, const UStaticMesh* M, const FString& Kind, const FTransform& X, bool bSolid, const TCHAR* How)
	{
		const FBox Bb = M->GetBoundingBox();
		const FBox Wb = Bb.TransformBy(X);
		const FVector Sz = Bb.GetSize() * X.GetScale3D().GetAbs();
		const bool bAlongX = Sz.X >= Sz.Y;
		const FVector Ax = X.GetRotation().RotateVector(bAlongX ? FVector::ForwardVector : FVector::RightVector);
		const FVector Mid = X.TransformPosition(Bb.GetCenter());
		Out.Add(FString::Printf(TEXT("%s|%s|%s|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.1f|%d|%d|%s"), What, *M->GetName(), *Kind, Mid.X, Mid.Y, Wb.Min.Z, Wb.Max.Z,
			FMath::Max(Sz.X, Sz.Y), FMath::Min(Sz.X, Sz.Y), FMath::RadiansToDegrees(FMath::Atan2(Ax.Y, Ax.X)), RDL29bBig(M, X.GetScale3D()) ? 1 : 0, bSolid ? 1 : 0, How));
	};
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C) || C->bMaking) continue;
		auto Scan = [&](const UHierarchicalInstancedStaticMeshComponent* H)
		{
			if (!H || !H->GetStaticMesh()) return;
			const UStaticMesh* M = H->GetStaticMesh();
			const FString* Kp = KindOf.Find(M);
			const FString Kind = Kp ? *Kp : FString(TEXT("-"));
			if (!RDL29bLogName(M, Kind)) return;
			const bool bShape = RDL29bBlocksPawn(H);
			const bool bBoxed = H->ComponentHasTag(RDL29bBoxedTag);
			for (int32 I = 0; I < H->GetInstanceCount(); ++I)
			{
				FTransform X; H->GetInstanceTransform(I, X, true);
				if (FVector::Dist2D(X.GetLocation(), Her) > Rm * 100.f) continue;
				const bool bBox = bBoxed && RDL29bBig(M, X.GetScale3D());
				Line(TEXT("fol"), M, Kind, X, bShape || bBox, bShape ? TEXT("shape") : bBox ? TEXT("box") : TEXT("none"));
			}
		};
		for (const UHierarchicalInstancedStaticMeshComponent* H : C->Foliage) Scan(H);
		for (const UHierarchicalInstancedStaticMeshComponent* H : C->NearFoliage) Scan(H);
		for (const UStaticMeshComponent* Sm : C->PlaceProps)
		{
			if (!IsValid(Sm) || !Sm->GetStaticMesh()) continue;
			const UStaticMesh* M = Sm->GetStaticMesh();
			if (!Sm->ComponentHasTag(RDL29bPlaceTag) && !RDL29bLogName(M, FString())) continue;
			if (FVector::Dist2D(Sm->GetComponentLocation(), Her) > Rm * 100.f) continue;
			bool bBox = false;
			TArray<USceneComponent*> Kids; Sm->GetChildrenComponents(false, Kids);
			for (const USceneComponent* K : Kids) if (const UBoxComponent* Bx = Cast<UBoxComponent>(K); Bx && Bx->ComponentHasTag(RDL29bPlaceTag) && RDL29bBlocksPawn(Bx)) bBox = true;
			const bool bShape = RDL29bBlocksPawn(Sm);
			Line(TEXT("poi"), M, TEXT("-"), Sm->GetComponentTransform(), bShape || bBox, bShape ? TEXT("shape") : bBox ? TEXT("box") : TEXT("none"));
		}
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetWildCroft29(const FString& NamePart) const
{
	// (tests: every loaded farm whose name holds NamePart: "farm|<id>|<name>|<x m>|<y m>|<yaw>|<design>|<design's name>"; its buildings
	// "bld|<kind>|<style>|<x cm>|<y cm>|<half along cm>|<half across cm>|<yaw>"; and every piece of its batches that is seen:
	// "piece|<mesh>|<role>|<x cm>|<y cm>|<bottom cm>|<top cm>|<ground low cm>|<ground high cm>|<in a building 0/1>|<held 0/1>|<hangs cm>"
	// (role: "<Style>_<Part>" of the house kit, "yard:<kind>" of the wild pieces, "cube" (the plinths and steps) or "-"; held: on the ground,
	// or over a held piece it overlaps whose top reaches its bottom (30 cm), the ground's pieces first; hangs: its bottom over the lowest
	// ground under its box's corners at 0.8)
	TArray<FString> Out;
	if (!IsWildReady()) return Out;
	// (what each mesh is: the house kit's pieces, then the wild pieces of the yard's names)
	TMap<const UStaticMesh*, FString> RoleOf;
	static const TCHAR* Styles[] = { TEXT("Timber"), TEXT("Stone"), TEXT("Thatch"), TEXT("Burnt") };
	for (const TCHAR* St : Styles)
		for (const auto& Kv : Pieces)
		{
			const FString Nm = Kv.Key.ToString();
			const FString Pre = FString::Printf(TEXT("Town.%s_"), St);
			if (Kv.Value.Mesh && Nm.StartsWith(Pre)) RoleOf.FindOrAdd(Kv.Value.Mesh, Nm.RightChop(5));
		}
	static const TCHAR* Yard[] = { TEXT("hay"), TEXT("well"), TEXT("cart"), TEXT("woodpile"), TEXT("trough"), TEXT("scarecrow"), TEXT("log"), TEXT("paddock"), TEXT("fence") };
	for (const TCHAR* Y : Yard) { TArray<UStaticMesh*> Ms; WildPiecesOf(Y, Ms); for (UStaticMesh* M : Ms) RoleOf.FindOrAdd(M, FString(TEXT("yard:")) + Y); }
	const UStaticMesh* Cube = RDL29bCube();
	for (const FRDWildFarmRec& F : WildFarms)
	{
		if (!NamePart.IsEmpty() && !F.Name.Contains(NamePart, ESearchCase::IgnoreCase)) continue;
		const FRDFarmDesign* Dz = FarmDesigns.IsValidIndex(F.Design) ? &FarmDesigns[F.Design] : nullptr;
		Out.Add(FString::Printf(TEXT("farm|%d|%s|%.1f|%.1f|%.1f|%d|%s|%d"), F.Id, *F.Name, F.At.X, F.At.Y, F.Yaw, F.Design, Dz ? *Dz->Name.ToString() : TEXT("-"), F.Chunk.IsValid() ? 1 : 0));
		// (its buildings' rectangles in the world, from its design as WildKitBuilding lays them)
		struct FRect { FVector2D C; float Hx, Hy, Yaw; };
		TArray<FRect> Rects;
		if (Dz)
			for (const FRDFarmPart& Pt : Dz->Parts)
			{
				const FString K = Pt.Kind.ToString();
				if (K != TEXT("house") && K != TEXT("barn") && K != TEXT("shed") && K != TEXT("coop") && K != TEXT("granary")) continue;
				const float A = FMath::DegreesToRadians(F.Yaw);
				const FVector2D Fw(FMath::Cos(A), FMath::Sin(A)), Sd(-Fw.Y, Fw.X);
				const FVector2D Cm = (F.At + Fw * Pt.U + Sd * Pt.V) * 100.0;
				const float Hx = FMath::Clamp(Pt.Nx, 2, 6) * TileSize * 0.5f, Hy = FMath::Clamp(Pt.Ny, 2, 8) * TileSize * 0.5f;
				Rects.Add({ Cm, Hx, Hy, F.Yaw + Pt.Yaw });
				static const TCHAR* StN[] = { TEXT("Timber"), TEXT("Stone"), TEXT("Thatch") };
				Out.Add(FString::Printf(TEXT("bld|%s|%s|%.0f|%.0f|%.0f|%.0f|%.1f"), *K, StN[FMath::Clamp(Pt.Style, 0, 2)], Cm.X, Cm.Y, Hx, Hy, F.Yaw + Pt.Yaw));
			}
		auto InBld = [&](const FVector& W)
		{
			for (const FRect& R : Rects)
			{
				const float A = FMath::DegreesToRadians(R.Yaw);
				const FVector2D D(W.X - R.C.X, W.Y - R.C.Y);
				const float U = D.X * FMath::Cos(A) + D.Y * FMath::Sin(A), V = -D.X * FMath::Sin(A) + D.Y * FMath::Cos(A);
				// (its eaves and gables reach past its walls: 1.2 m)
				if (FMath::Abs(U) <= R.Hx + 120.f && FMath::Abs(V) <= R.Hy + 120.f) return true;
			}
			return false;
		};
		struct FPc { FString Mesh, Role; FBox B; float Glo, Ghi; bool bIn; bool bHeld = false; };
		TArray<FPc> Ps;
		for (const auto& Kv : F.Batch)
		{
			const UInstancedStaticMeshComponent* Is = Kv.Value.Get();
			if (!Is || !Is->GetStaticMesh() || Kv.Key.EndsWith(TEXT("|1")) || !Is->IsVisible()) continue;          // (the hidden colliders)
			const UStaticMesh* M = Is->GetStaticMesh();
			const FString* Rp = RoleOf.Find(M);
			const FString RoleS = M == Cube ? FString(TEXT("cube")) : Rp ? *Rp : FString(TEXT("-"));
			const FBox Bb = M->GetBoundingBox();
			for (int32 I = 0; I < Is->GetInstanceCount(); ++I)
			{
				FTransform X; Is->GetInstanceTransform(I, X, true);
				FPc P; P.Mesh = M->GetName(); P.Role = RoleS; P.B = Bb.TransformBy(X);
				P.Glo = 1e9f; P.Ghi = -1e9f;
				const FVector Mid = Bb.GetCenter(), E = Bb.GetExtent() * 0.8;
				for (int32 Sx = -1; Sx <= 1; ++Sx)
					for (int32 Sy = -1; Sy <= 1; ++Sy)
					{
						if (Sx != 0 && Sy == 0) continue;
						if (Sx == 0 && Sy != 0) continue;
						const FVector Cw = X.TransformPosition(FVector(Mid.X + Sx * E.X, Mid.Y + Sy * E.Y, Bb.Min.Z));
						const float G = WildGroundZ(Cw);
						P.Glo = FMath::Min(P.Glo, G); P.Ghi = FMath::Max(P.Ghi, G);
					}
				P.bIn = InBld(X.GetLocation());
				Ps.Add(P);
			}
		}
		// (held: the ground's own first, then whatever stands on a held piece, until nothing more is held)
		for (FPc& P : Ps) P.bHeld = P.B.Min.Z <= P.Ghi + 40.f;
		for (bool bMore = true; bMore;)
		{
			bMore = false;
			for (int32 J = 0; J < Ps.Num(); ++J)
			{
				FPc& Pj = Ps[J];
				if (Pj.bHeld) continue;
				for (int32 I = 0; I < Ps.Num(); ++I)
				{
					const FPc& Pi = Ps[I];
					if (I == J || !Pi.bHeld) continue;
					const bool bXY = Pi.B.Min.X <= Pj.B.Max.X + 5.0 && Pj.B.Min.X <= Pi.B.Max.X + 5.0 && Pi.B.Min.Y <= Pj.B.Max.Y + 5.0 && Pj.B.Min.Y <= Pi.B.Max.Y + 5.0;
					if (bXY && Pi.B.Max.Z >= Pj.B.Min.Z - 30.0 && Pi.B.Min.Z <= Pj.B.Min.Z + 10.0) { Pj.bHeld = true; bMore = true; break; }
				}
			}
		}
		for (const FPc& P : Ps)
		{
			const FVector C3 = P.B.GetCenter();
			Out.Add(FString::Printf(TEXT("piece|%s|%s|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%d|%d|%.0f"), *P.Mesh, *P.Role, C3.X, C3.Y, P.B.Min.Z, P.B.Max.Z, P.Glo, P.Ghi,
				P.bIn ? 1 : 0, P.bHeld ? 1 : 0, P.B.Min.Z - P.Glo));
		}
	}
	return Out;
}

bool ARDDungeonGenerator::RebuildWildFarm29(int32 Id)
{
	// (tests: a loaded farm laid again where it stands, with the switches as they are now: its farmstead found again by its id)
	if (!IsWildReady()) return false;
	const FRDWildFarmRec* F = WildFarms.FindByPredicate([&](const FRDWildFarmRec& R) { return R.Id == Id; });
	if (!F) return false;
	ARDWildChunk* C = F->Chunk.Get();
	if (!IsValid(C)) return false;
	const FVector2D At = F->At;
	TArray<FRDWildPlace> Ps;
	Wild->FarmsteadsIn(At.X - 5.0, At.Y - 5.0, At.X + 5.0, At.Y + 5.0, Ps);
	const FRDWildPlace* P = Ps.FindByPredicate([&](const FRDWildPlace& Q) { return Q.Id == Id; });
	if (!P) { UE_LOG(LogRDList29b, Warning, TEXT("RDCROFT29 farm %d not found again at (%.0f, %.0f) m"), Id, At.X, At.Y); return false; }
	const FRDWildPlace Copy = *P;
	RemoveWildFarm(Id);
	SpawnWildFarm(C, Copy);
	return WildFarms.ContainsByPredicate([&](const FRDWildFarmRec& R) { return R.Id == Id; });
}
