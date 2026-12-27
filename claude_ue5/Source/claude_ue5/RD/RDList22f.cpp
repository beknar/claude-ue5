// The user's list of 2026-12-03 (docs/improvements22.txt, its plan docs/improvements22_plan.md), PR 8 (item 8, its first part): "small towns
// should have their own wooden wall, a palisade and gate that can be opened and closed. a few militia men in leather armor should guard those
// gates". Each terraced village (RDList15f.cpp) a ring of the bandit palisade's logs (s12_palisade#, Hive_Sherwood's SM_bigwall) just outside
// its terraces and their ramps; a gate where each road crosses the ring (the towns' "Palisade gate" design, g12 of gates18.json: its frame and
// its leaf, the leaf on a hinge that F swings as a wild house's door); two militiamen at each gate (958 militia's Viking bodies), their sword
// by day, a lantern at night, fighting what comes within 25 m of their gate, or into the village within 40 m of it (the town guards' fight
// without a section: straight steps over the wilds' ground). rd.Palisade22 0: none of it (the villages as before).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDTown.h"
#include "RD/RDMonster.h"
#include "RD/RDSection.h"          // (RDLaySane23)
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "RD/RDGameInstance.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList22f, Log, All);

static TAutoConsoleVariable<int32> CVarRDPalisade22(TEXT("rd.Palisade22"), 1,
	TEXT("The list of 2026-12-03 (item 8): 1 = each terraced village a palisade with a gate on every road and two militiamen a gate (laid with the village's chunk); 0 = as before"));

namespace
{
	bool RDL22fOn() { return CVarRDPalisade22.GetValueOnGameThread() != 0; }
	/** the logs' height (cm): the bandit palisade's (sites12.json's h=4) */
	constexpr float RDL22fWallH = 400.f;
	/** PR 8's review: on a slope the wall's top stands at least this over the highest ground under each log (cm), a log stretched up to
	 *  RDL22fMaxK of its height for it, shortened (to a quarter of its length at least) where that is not enough */
	constexpr float RDL22fMinOver = 350.f;
	constexpr float RDL22fMaxK = 1.6f;
	/** what comes within this of a gate's post or of the ring is the militia's (cm) */
	constexpr float RDL22fWatchCm = 2500.f;
	/** inside the ring, what comes within this of its post (cm) */
	constexpr float RDL22fWatchInCm = 4000.f;
	/** the logs overlap along the ring by this share of a log's length */
	constexpr float RDL22fOverlap = 0.15f;
	/** a road's solid bed from its middle (cm; RDWildWorld.cpp's Sample: a minor road's dirt 1.7 to 2.1 m, a major road's cobbles and
	 *  shoulder 4.3 to 4.9 m); along the ring it is wider by its slant */
	constexpr double RDL22fBedMinor = 190.0, RDL22fBedMajor = 480.0;
	/** a gate's frame posts past its leaf's reach (g12's posts at 202 to 233 cm), and the least logs' length between two openings (cm) */
	constexpr double RDL22fPostOut = 30.0, RDL22fBetween = 60.0;
	/** the plants kept off the ring (either side of its line, cm), and off each opening's way (6 m out and in, its reach and 1.5 m) */
	constexpr double RDL22fBand = 250.0, RDL22fWayOut = 600.0, RDL22fWayPad = 150.0;
	/** the key a shut gate is kept under in the game's kept keys (saved): (13 << 40) + its village x 16 + its gate */
	int64 RDL22fGateKey(int32 Village, int32 Gate) { return (13LL << 40) + (int64)(uint32)Village * 16 + (Gate & 15); }

	/** a piece by its box (RDWildRuin12.cpp's LayRuinPiece): its box's middle at At (cm), turned Yaw, scaled Sc; its bottom on the lowest ground
	 *  under its footprint (five points along its long side on both its faces), less Sink; its height stretched (Sc.Z, up to MaxK) so its top
	 *  stands MinOver over the highest of them. Its transform, and the hidden collider's over its box (the thickness at least MinT). Returns
	 *  the stretch it needed (over MaxK: too steep for its length) */
	float RDL22fBoxPlace(const ARDDungeonGenerator* G, const FBox& B, const FVector2D& At, float Yaw, FVector& Sc, float Sink, float MinT, float MinOver, float MaxK,
		FTransform& OutXf, FTransform& OutCol)
	{
		const FVector Bc = B.GetCenter(), Be = B.GetExtent();
		auto Turned = [&](const FVector& S, FVector& Lo, FVector& Hi)
		{
			const FTransform T(FRotator(0.f, Yaw, 0.f), FVector::ZeroVector, S);
			Lo = FVector(1e9); Hi = FVector(-1e9);
			for (int32 I = 0; I < 8; ++I)
			{
				const FVector Q = T.TransformPosition(FVector((I & 1) ? B.Max.X : B.Min.X, (I & 2) ? B.Max.Y : B.Min.Y, (I & 4) ? B.Max.Z : B.Min.Z));
				Lo = Lo.ComponentMin(Q); Hi = Hi.ComponentMax(Q);
			}
			return T;
		};
		FVector Lo, Hi;
		FTransform T = Turned(Sc, Lo, Hi);
		const FVector Mid = (Lo + Hi) * 0.5f;
		// (the footprint's own points as turned, not its turned box's: a long log at 45 degrees has its box's corners metres off it)
		// (its bottom by the ground under its faces; its top by the ground where one stands at them, 50 cm out)
		const bool bLongX = Be.X * FMath::Abs(Sc.X) >= Be.Y * FMath::Abs(Sc.Y);
		const float Across = FMath::Max((float)(bLongX ? Be.Y * FMath::Abs(Sc.Y) : Be.X * FMath::Abs(Sc.X)), 1.f);
		const float Wide = 1.f + 50.f / Across;
		float Gz = 1e9f, Gh = -1e9f;
		for (int32 I = 0; I < 5; ++I)
			for (int32 J = 0; J < 4; ++J)
			{
				const float U = -1.f + 0.5f * I, V = ((J & 1) ? 1.f : -1.f) * (J >= 2 ? Wide : 1.f);
				const FVector L = bLongX ? FVector(Bc.X + Be.X * U, Bc.Y + Be.Y * V, 0.f) : FVector(Bc.X + Be.X * V, Bc.Y + Be.Y * U, 0.f);
				const FVector Q = T.TransformPosition(L) - FVector(Mid.X, Mid.Y, 0.f);
				const float Z = G->WildGroundZ(FVector(At.X + Q.X, At.Y + Q.Y, 0.0));
				if (J < 2) Gz = FMath::Min(Gz, Z);
				Gh = FMath::Max(Gh, Z);
			}
		const float Hb = FMath::Max(Be.Z * 2.f * FMath::Abs(Sc.Z), 1.f);
		const float Need = (Gh + MinOver - (Gz - Sink)) / Hb;
		if (Need > 1.f) { Sc.Z *= FMath::Min(Need, MaxK); T = Turned(Sc, Lo, Hi); }
		const FVector W(At.X - Mid.X, At.Y - Mid.Y, Gz - Lo.Z - Sink);
		OutXf = FTransform(FRotator(0.f, Yaw, 0.f), W, Sc);
		const FVector Ctr = OutXf.TransformPosition(Bc);
		const FVector Sz = Be * 2.f * Sc.GetAbs();
		OutCol = FTransform(FRotator(0.f, Yaw, 0.f), Ctr, FVector(FMath::Max(Sz.X, MinT), FMath::Max(Sz.Y, MinT), FMath::Max(Sz.Z, 5.f)) / 100.f);
		return Need;
	}

	/** whether a point is the militiaman's to fight (K: its leash's share): within 25 m of its post, or inside the ring within 40 m of it (through
	 *  its gate). Not anything within the whole ring's reach: the far gates' men ran straight at it from outside and stood at the logs */
	bool RDL22fInWatch(const ARDTownsfolk* T, const FVector& M, float K)
	{
		if (!T) return false;
		const float Dp = FVector::Dist2D(M, T->Post);
		return Dp < RDL22fWatchCm * K || (FVector2D::Distance(FVector2D(M.X, M.Y), T->Militia22Mid) < T->Militia22Ring && Dp < RDL22fWatchInCm * K);
	}

	/** a static mesh laid on the chunk (world transform), its piece's material, collision and hiding */
	UStaticMeshComponent* RDL22fMesh(ARDWildChunk* C, USceneComponent* Parent, UStaticMesh* M, const FTransform& T, bool bWorld, bool bCollide, bool bHidden, UMaterialInterface* Mat, FName Tag)
	{
		if (!C || !M || !Parent) return nullptr;
		// (the list of 2026-12-03 (the second), PR 1: never a zero or NaN scale or place: a matrix the renderer cannot invert, and Lumen's cards
		// assert on it (the editor crashed by the palisaded villages: each burst of InverseFast errors came 20 ms after a palisade was laid))
		if (!RDLaySane23(T.GetLocation(), T.GetScale3D()) || T.GetRotation().ContainsNaN())
		{
			UE_LOG(LogRDList22f, Warning, TEXT("RDPALISADE22 %s (%s) not laid: place %s scale %s"), *M->GetName(), *Tag.ToString(), *T.GetLocation().ToString(), *T.GetScale3D().ToString());
			return nullptr;
		}
		UStaticMeshComponent* Sm = NewObject<UStaticMeshComponent>(C);
		Sm->SetStaticMesh(M);
		Sm->SetupAttachment(Parent);
		if (!bWorld) Sm->SetRelativeTransform(T);
		if (Mat) for (int32 I = 0; I < Sm->GetNumMaterials(); ++I) Sm->SetMaterial(I, Mat);
		if (!bCollide) Sm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (bHidden) { Sm->SetVisibility(false); Sm->SetHiddenInGame(true); Sm->SetCastShadow(false); }
		Sm->ComponentTags.Add(Tag);
		Sm->RegisterComponent();
		if (bWorld) Sm->SetWorldTransform(T);
		C->PlaceProps.Add(Sm);
		return Sm;
	}

	/** a gate's leaf as a chunk door (its pivot), or none */
	ARDWildChunk::FDoor* RDL22fDoor(const ARDDungeonGenerator::FPalisade22& X, int32 Gate)
	{
		ARDWildChunk* C = X.Chunk.Get();
		if (!C || !X.Gates.IsValidIndex(Gate) || !X.Gates[Gate].Pivot.IsValid()) return nullptr;
		const USceneComponent* Pv = X.Gates[Gate].Pivot.Get();
		return C->Doors.FindByPredicate([Pv](const ARDWildChunk::FDoor& D) { return D.Pivot.Get() == Pv; });
	}

	/** a gate's bays' leaves set as one of them (Src) is: its way and its target (they move together) */
	void RDL22fSyncBays(const ARDDungeonGenerator::FPalisade22& X, int32 Gate, const ARDWildChunk::FDoor& Src)
	{
		ARDWildChunk* C = X.Chunk.Get();
		if (!C || !X.Gates.IsValidIndex(Gate)) return;
		for (const TWeakObjectPtr<USceneComponent>& Bp : X.Gates[Gate].Bays)
		{
			const USceneComponent* Pv = Bp.Get();
			if (!Pv || Pv == Src.Pivot.Get()) continue;
			if (ARDWildChunk::FDoor* D = C->Doors.FindByPredicate([Pv](const ARDWildChunk::FDoor& Dd) { return Dd.Pivot.Get() == Pv; })) { D->OpenYaw = D->OutYaw == Src.OutYaw ? Src.OpenYaw : -Src.OpenYaw; D->Target = Src.Target; }          // (a leaf hinged on the other side: the other way)
		}
	}

	/** whether a gate lets one through now: an opening with no leaf always, a leaf swung (almost) wide and not being shut */
	bool RDL22fGateOpen(const ARDDungeonGenerator::FPalisade22& X, int32 Gate)
	{
		if (!X.Gates.IsValidIndex(Gate)) return false;
		if (!X.Gates[Gate].Pivot.IsValid()) return true;          // (no leaf: a road's opening, or the bandits' frame alone)
		const ARDWildChunk::FDoor* D = RDL22fDoor(X, Gate);
		return D && D->Target > 0.5f && D->Alpha > 0.85f;
	}
}

bool ARDDungeonGenerator::FPalisadeClear22::Contains(const FVector2D& P) const
{
	if (!Box.bIsValid || !Box.IsInside(P)) return false;
	if (FMath::Abs(FVector2D::Distance(P, Mid) - Ring) <= Band) return true;
	for (const FRect& R : Ways)
	{
		const FVector2D D = P - R.C;
		const double Co = FMath::Cos(R.Yaw), Si = FMath::Sin(R.Yaw);
		if (FMath::Abs(D.X * Co + D.Y * Si) <= R.H.X && FMath::Abs(-D.X * Si + D.Y * Co) <= R.H.Y) return true;
	}
	return false;
}

bool ARDDungeonGenerator::InPalisadeClear22(const FVector2D& P) const
{
	if (!RDL22fOn()) return false;
	for (const TPair<int32, FPalisadeClear22>& Kv : PalisadeClears22) if (Kv.Value.Contains(P)) return true;
	return false;
}

bool ARDDungeonGenerator::PalisadeOverChunk22(const ARDWildChunk* C) const
{
	if (!C || PalisadeClears22.Num() == 0 || !RDL22fOn()) return false;
	const FVector O = C->GetActorLocation();
	const FBox2D Cb(FVector2D(O.X, O.Y), FVector2D(O.X, O.Y) + FVector2D(WildChunkM * 100.0));
	for (const TPair<int32, FPalisadeClear22>& Kv : PalisadeClears22) if (Kv.Value.Box.bIsValid && Kv.Value.Box.Intersect(Cb)) return true;
	return false;
}

void ARDDungeonGenerator::FilterPalisadePlants22(const ARDWildChunk* C, TArray<FTransform>& X) const
{
	if (!C || !C->Ground) return;
	const FTransform Gt = C->Ground->GetComponentTransform();
	X.RemoveAll([&](const FTransform& T) { const FVector W = Gt.TransformPosition(T.GetLocation()); return InPalisadeClear22(FVector2D(W.X, W.Y)); });
}

void ARDDungeonGenerator::ClearPalisadePlants22(const FPalisadeClear22& Cl, ARDWildChunk* Only)
{
	// (PR 8's review: the chunks whose square the bare ground reaches, not every chunk within 375 m of each gate)
	// (the fifth run: a tree of an instanced patch laid by a place's parts (LayWildParts' inst=, not the chunk's plant table) stood in the
	// ring's band, in a chunk laid after the palisade. Every instanced plant component of the chunk now, whoever laid it, and the small
	// pieces (rocks, bushes, debris: a box under 6 m across) standing on the band; on an opening's way only the smallest (under 2 m), so a
	// village's ramp wall or a place's building on a way's inner end is left. Run when the palisade is laid, and after each chunk's places
	// (ClearPalisadeChunk22): whatever the order the chunks and their places are laid in)
	if (!Cl.Box.bIsValid) return;
	const FBox Wb(FVector(Cl.Box.Min.X, Cl.Box.Min.Y, -1e6), FVector(Cl.Box.Max.X, Cl.Box.Max.Y, 1e6));
	auto OnBand = [&](const FVector2D& P) { return Cl.Box.IsInside(P) && FMath::Abs(FVector2D::Distance(P, Cl.Mid) - Cl.Ring) <= Cl.Band; };
	for (const auto& Kv : WildChunks)
	{
		ARDWildChunk* Cw = Kv.Value;
		if (!IsValid(Cw) || !Cw->Ground || (Only && Cw != Only)) continue;
		const FVector O = Cw->GetActorLocation();
		if (!Cl.Box.Intersect(FBox2D(FVector2D(O.X, O.Y), FVector2D(O.X, O.Y) + FVector2D(WildChunkM * 100.0)))) continue;
		TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Hs(Cw);
		bool bCut29 = false;
		for (UHierarchicalInstancedStaticMeshComponent* Hm : Hs)
		{
			if (!Hm || Hm->ComponentHasTag(TEXT("RDPalisade22")) || Hm->ComponentHasTag(TEXT("RDPalisade22Col"))) continue;
			TArray<int32> Out;
			for (const int32 I : Hm->GetInstancesOverlappingBox(Wb, true))
			{
				FTransform It; if (!Hm->GetInstanceTransform(I, It, true)) continue;
				// (the eighth run: a tree rooted just past the 2.5 m band leaned its trunk and crown over the logs (SM_Tree05 at 177 degrees): the
				// instanced plants, trees above all, are kept 6 m off the wall either side, a cleared strip as a village keeps round its palisade)
				const FVector2D Ip(It.GetLocation().X, It.GetLocation().Y);
				if (Cl.Contains(Ip) || (Cl.Box.IsInside(Ip) && FMath::Abs(FVector2D::Distance(Ip, Cl.Mid) - Cl.Ring) <= 600.0)) Out.Add(I);
			}
			if (Out.Num() > 0) { Hm->RemoveInstances(Out); bCut29 = true; }
		}
		if (bCut29) WildLogsRefresh29(Cw);          // (the list of 2026-12-17, PR 3's review: a near chunk's log boxes where its plants are now)
		TInlineComponentArray<UStaticMeshComponent*> Ss(Cw);
		for (UStaticMeshComponent* Sm : Ss)
		{
			if (!Sm || Sm->IsA<UInstancedStaticMeshComponent>() || !Sm->IsVisible() || Sm->ComponentHasTag(TEXT("RDPalisadeGate22")) || Sm->ComponentHasTag(TEXT("RDPalisadeLeaf22"))) continue;
			const FVector2D Bc(Sm->Bounds.Origin.X, Sm->Bounds.Origin.Y);
			const float Rad = Sm->Bounds.SphereRadius;
			if (!Cl.Box.IsInside(Bc) || Rad > 600.f) continue;
			if (!OnBand(Bc) && !(Rad < 200.f && Cl.Contains(Bc))) continue;
			// (never a container's or a door's piece: its F stays where it was)
			if (Cw->Doors.ContainsByPredicate([&](const ARDWildChunk::FDoor& D) { return FVector2D::Distance(FVector2D(D.At.X, D.At.Y), Bc) < 250.0; })) continue;
			Sm->SetVisibility(false); Sm->SetHiddenInGame(true); Sm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			{ extern void RDDropBoxes29(USceneComponent*); RDDropBoxes29(Sm); }          // (the list of 2026-12-17, PR 3's review: its hidden box with it)
		}
	}
}

void ARDDungeonGenerator::ClearPalisadeChunk22(ARDWildChunk* C)
{
	if (!C || !RDL22fOn()) return;
	for (const TPair<int32, FPalisadeClear22>& Kv : PalisadeClears22) ClearPalisadePlants22(Kv.Value, C);
}

// ================================================================================================ the palisade, its gates and its militia
void ARDDungeonGenerator::LayPalisade22(ARDWildChunk* C, const FRDWildPlace& P, const FRDWTerraces& T)
{
	if (!RDL22fOn() || !C || !C->Ground || !Wild.IsValid()) return;
	Palisades22.RemoveAll([&](const FPalisade22& X) { return X.Village == P.Id || !X.Chunk.IsValid(); });
	if (!TerraceCube15) TerraceCube15 = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	TArray<UStaticMesh*> Ms; WildPiecesOf(TEXT("s12_palisade#"), Ms);
	// (the list of 2026-12-25, PR 13: a forge, holy or arcane village's own wall and gate)
	const FRDVillagePiece32* Wall32 = VillagePiece32(P.Style32, TEXT("Wall"));
	const FRDGateDesign18* Gate32 = Wall32 ? VillageGates32.FindByPredicate([&](const FRDGateDesign18& D) { return D.Id == FName(VillageKind32(P.Style32)); }) : nullptr;
	if (!Gate32) Wall32 = nullptr;
	if (Wall32) { Ms.Reset(); Ms.Add(Wall32->Mesh); }
	if (Ms.Num() == 0 || !TerraceCube15) { UE_LOG(LogRDList22f, Warning, TEXT("RDPALISADE22 %s: no palisade piece (s12_palisade#) or no cube"), *P.Name); return; }
	UStaticMesh* LogM = Ms[(int32)(FRDWildWorld::Hash(P.Id, 2208, Wild->Seed) % (uint32)Ms.Num())];
	// ---- the log: turned so its long side runs along the ring, scaled to the wall's height
	const FBox Lb = LogM->GetBoundingBox();
	const FVector Ls = Lb.GetSize();
	const bool bAlongY = Ls.Y > Ls.X;
	const float S0 = Wall32 ? 1.f : RDL22fWallH / FMath::Max((float)Ls.Z, 1.f);
	const float LogLen = Wall32 ? 400.f : (bAlongY ? Ls.Y : Ls.X) * S0;          // (its panels 4 m, a post on their joint)
	// ---- the ring: past the terraces and their ramps (T.R: the farthest pad's corner and the longest ramp, 24 m), and past where the village's
	// ways begin (VillageWayInsetM: inside the ring, so each crosses it)
	const FVector2D MidM = T.Mid;
	const double Rm = FMath::Max(T.R + 3.0, Wild->VillageWayInsetM() + 6.0);
	const double Rc = Rm * 100.0;
	const double Circ = 2.0 * PI * Rc;
	const FVector2D MidC = MidM * 100.0;
	// ---- the gate's design: the towns' palisade gate (its frame and leaf pieces on the generator, 951 gates); the leaf's half width from its pieces
	const FRDGateDesign18* Gd = Gate32 ? Gate32 : GateDesigns18.FindByPredicate([](const FRDGateDesign18& D) { return D.Id == FName(TEXT("g12")); });
	FBox LeafBox(ForceInit);
	if (Gd)
		for (int32 K = 0; K < Gd->Leaf.Num(); ++K)
			if (const FRDPiece* Lp = Piece(Gd->Leaf[K]); Lp && Lp->Mesh)
				LeafBox += Lp->Mesh->GetBoundingBox().TransformBy(Lp->Adjust * (Gd->LeafXf.IsValidIndex(K) ? Gd->LeafXf[K] : FTransform::Identity));
	const float Hl = Gate32 ? 300.f : LeafBox.IsValid ? FMath::Max(FMath::Abs((float)LeafBox.Min.Y), FMath::Abs((float)LeafBox.Max.Y)) : 206.f;
	// (the logs end 5 cm past the leaf's edge, between the frame's posts (g12's at 202 to 233 cm): a 25 cm slit stood between the leaf's box and
	// the logs' at Hl + 25 in the first reckoning)
	const float Wg = Hl + 5.f;
	// ---- where the roads (the village's ways, a track, a major road passing) cross the ring, and how much of the ring each one's solid bed
	// takes there (its bed's half width over its slant to the ring: PR 8's review, a road merged into a gate 5 m off ran into the logs)
	struct FOp { double L = 0.0, R = 0.0; int32 Road = -1; bool bMajor = false; };
	TArray<FOp> Ops;
	{
		const FBox2D Bx(MidM - FVector2D(Rm + 10.0), MidM + FVector2D(Rm + 10.0));
		TArray<int32> Rs; Wild->RoadsIn(Bx, true, Rs); Wild->RoadsIn(Bx, false, Rs);
		TSet<int32> Seen;
		for (const int32 Ri : Rs)
		{
			if (!Wild->Roads.IsValidIndex(Ri) || Seen.Contains(Ri)) continue;
			Seen.Add(Ri);
			const auto& Rd = Wild->Roads[Ri];
			const bool bMajorRd = !(Rd.bTrack || Rd.bMinor);
			const double Bed = bMajorRd ? RDL22fBedMajor : RDL22fBedMinor;
			const TArray<FVector2D>& Pt = Rd.P;
			for (int32 I = 0; I + 1 < Pt.Num(); ++I)
			{
				const FVector2D D = Pt[I + 1] - Pt[I], F = Pt[I] - MidM;
				const double A = FVector2D::DotProduct(D, D), B = 2.0 * FVector2D::DotProduct(F, D), Cc = FVector2D::DotProduct(F, F) - Rm * Rm;
				const double Disc = B * B - 4.0 * A * Cc;
				if (A < 1e-6 || Disc < 0.0) continue;
				const double Sq = FMath::Sqrt(Disc);
				for (const double Tt : { (-B - Sq) / (2.0 * A), (-B + Sq) / (2.0 * A) })
				{
					if (Tt < 0.0 || Tt >= 1.0) continue;
					const FVector2D Q = Pt[I] + D * Tt;
					double Ang = FMath::Atan2(Q.Y - MidM.Y, Q.X - MidM.X); if (Ang < 0.0) Ang += 2.0 * PI;
					const FVector2D Radial = (Q - MidM).GetSafeNormal();
					const double Slant = FMath::Max(FMath::Abs(FVector2D::DotProduct(D.GetSafeNormal(), Radial)), 0.25);
					const double H = FMath::Min(Bed / Slant, 1500.0), S = Ang * Rc;
					Ops.Add({ S - H, S + H, Ri, bMajorRd });
				}
			}
		}
	}
	// (no road crosses: one gate toward the nearest road within 3 km, else the village's own way)
	if (Ops.Num() == 0)
	{
		int32 Ri = -1, Sg = -1; double Tt = 0.0; FVector2D At;
		const bool bRoad = Wild->NearestRoadPoint(MidM, 3000.0, false, Ri, Sg, Tt, At);
		double Ang = bRoad ? FMath::Atan2(At.Y - MidM.Y, At.X - MidM.X) : FMath::DegreesToRadians((double)P.Yaw); if (Ang < 0.0) Ang += 2.0 * PI;
		Ops.Add({ Ang * Rc, Ang * Rc, bRoad ? Ri : -1, false });
	}
	// ---- the leaves the generator's gate designs offer (the coordinator's of 2026-12-03: a bed wider than g12's leaf takes a design whose leaf
	// spans it, a timber one first, chosen by the village's hash): each medieval design's leaf box measured from its pieces as g12's. The
	// table's designs were all made for the towns' 4.04 m gap, so none is expected to; then the gate is bays of g12 side by side, each its
	// own frame and leaf, the leaves moving together (one F, one kept state)
	// (the seventh run: only the timber designs whose frames are wood (g12's Viking posts, g04's beams): g17's wrought gate, measured with a
	// 14 m box (its size never measured, gates18.json says), "spanned" a minor road's slant and stood as two stone pillars in the palisade
	// with its 14 m leaf swung over the logs. A leaf wider than 2.5 m a side is a mismeasure, not a gate)
	struct FDz { const FRDGateDesign18* D = nullptr; FBox Lb = FBox(ForceInit); float Half = 0.f, Depth = 0.f; bool bTimber = false; };
	TArray<FDz> Dz;
	for (const FRDGateDesign18& Dg : GateDesigns18)
	{
		if (Gate32 || Dg.bModern || Dg.Leaf.Num() == 0 || !(Dg.Id == FName(TEXT("g12")) || Dg.Id == FName(TEXT("g04")))) continue;
		FDz Z; Z.D = &Dg;
		for (int32 K = 0; K < Dg.Leaf.Num(); ++K)
			if (const FRDPiece* Lp = Piece(Dg.Leaf[K]); Lp && Lp->Mesh)
				Z.Lb += Lp->Mesh->GetBoundingBox().TransformBy(Lp->Adjust * (Dg.LeafXf.IsValidIndex(K) ? Dg.LeafXf[K] : FTransform::Identity));
		if (!Z.Lb.IsValid) continue;
		Z.Half = FMath::Max(FMath::Abs((float)Z.Lb.Min.Y), FMath::Abs((float)Z.Lb.Max.Y));
		Z.Depth = FMath::Max(FMath::Abs((float)Z.Lb.Min.X), FMath::Abs((float)Z.Lb.Max.X));
		Z.bTimber = true;
		if (Z.Half > 250.f) continue;
		Dz.Add(Z);
	}
	// (bays of g12: one beside the next so their posts (202 to 233 cm from a bay's middle) meet)
	const double Pitch = 2.0 * Hl + (Gate32 ? 210.0 : 50.0);          // (a village kind's own: its towers 210 cm)
	// (the logs stop past where an open leaf lies: swung 90 degrees inward on its hinge at its edge, its depth (its box across the ring as it
	// stands shut) reaches that far past the hinge's line, over the end log (the seventh run: a leaf over log 215). g12's posts (202 to 233
	// cm) cover what that leaves between the leaf's edge and the first log)
	const float LeafD = Gate32 ? 10.f : LeafBox.IsValid ? FMath::Max(FMath::Abs((float)LeafBox.Min.X), FMath::Abs((float)LeafBox.Max.X)) : 10.f;
	const float WgL = FMath::Max(Wg, Hl + LeafD + 10.f);
	struct FPlan { double Reach = 0.0; bool bLeaf = false; int32 Bays = 1; const FDz* Z = nullptr; };
	auto PlanOf = [&](const FOp& O) -> FPlan
	{
		FPlan Pn; const double Need = (O.R - O.L) * 0.5;
		if (!Gd) { Pn.bLeaf = Need <= Wg; Pn.Reach = Pn.bLeaf ? (double)Wg : Need; return Pn; }
		Pn.bLeaf = true;
		if (Need <= Wg) { Pn.Reach = WgL; return Pn; }
		TArray<const FDz*> Span, SpanT;
		for (const FDz& Z : Dz) if (Z.Half + 5.f >= Need) { Span.Add(&Z); if (Z.bTimber) SpanT.Add(&Z); }
		const TArray<const FDz*>& Use = SpanT.Num() > 0 ? SpanT : Span;
		if (Use.Num() > 0)
		{
			Pn.Z = Use[(int32)(FRDWildWorld::Hash(P.Id, 2290, Wild->Seed) % (uint32)Use.Num())];
			Pn.Reach = Pn.Z->Half + FMath::Max(5.f, Pn.Z->Depth + 10.f); return Pn;
		}
		Pn.Bays = 1 + FMath::CeilToInt((Need - Wg) / (Pitch * 0.5));
		Pn.Reach = (Pn.Bays - 1) * Pitch * 0.5 + WgL;
		return Pn;
	};
	// (each crossing's opening: its gate's reach and its posts; two openings with less than a log's piece between them made one, until none are)
	auto Fin = [&](const FOp& O, double& Lo, double& Hi)
	{
		const FPlan Pn = PlanOf(O);
		const double Cm = (O.L + O.R) * 0.5;
		Lo = Pn.bLeaf ? Cm - Pn.Reach - RDL22fPostOut : O.L; Hi = Pn.bLeaf ? Cm + Pn.Reach + RDL22fPostOut : O.R;
		return Pn;
	};
	for (int32 Pass = 0; Pass < 64 && Ops.Num() > 1; ++Pass)
	{
		Ops.Sort([](const FOp& X, const FOp& Y) { return X.L < Y.L; });
		bool bMerged = false;
		for (int32 I = 0; I < Ops.Num() && !bMerged; ++I)
		{
			const int32 J = (I + 1) % Ops.Num();
			const double Wrap = J == 0 ? Circ : 0.0;
			double Li, Hi, Lj, Hj; Fin(Ops[I], Li, Hi); Fin(Ops[J], Lj, Hj);
			if (Lj + Wrap - Hi >= RDL22fBetween) continue;
			Ops[I].L = FMath::Min(Ops[I].L, Ops[J].L + Wrap); Ops[I].R = FMath::Max(Ops[I].R, Ops[J].R + Wrap); Ops[I].bMajor |= Ops[J].bMajor;
			Ops.RemoveAt(J); bMerged = true;
		}
		if (!bMerged) break;
	}
	struct FG { double A; FPlan Pn; int32 Road; double Need; bool bMajor; };
	TArray<FG> Gates;
	for (const FOp& O : Ops)
	{
		double Lo, Hi; const FPlan Pn = Fin(O, Lo, Hi);
		const double Cm = (O.L + O.R) * 0.5;
		Gates.Add({ FMath::Fmod(Cm / Rc + 4.0 * PI, 2.0 * PI), Pn, O.Road, (O.R - O.L) * 0.5, O.bMajor });
	}
	Gates.Sort([](const FG& X, const FG& Y) { return X.A < Y.A; });
	// ---- the record (a chunk laid again lays it again)
	FPalisade22 Rec;
	Rec.Village = P.Id; Rec.Name = P.Name; Rec.MidM = MidM; Rec.RingM = (float)Rm; Rec.TerraceRM = (float)T.R; Rec.Chunk = C;
	Rec.Mesh = LogM->GetName(); Rec.PieceLen = LogLen; Rec.PieceH = RDL22fWallH;
	// ---- the ground kept bare: a band along the ring, each opening's way (kept by village: every chunk laid later leaves them out too)
	{
		FPalisadeClear22 Cl;
		Cl.Mid = MidC; Cl.Ring = Rc; Cl.Band = RDL22fBand;
		Cl.Box = FBox2D(MidC - FVector2D(Rc + RDL22fWayOut + 100.0), MidC + FVector2D(Rc + RDL22fWayOut + 100.0));
		for (const FG& Gt : Gates)
			Cl.Ways.Add({ MidC + FVector2D(FMath::Cos(Gt.A), FMath::Sin(Gt.A)) * Rc, Gt.A, FVector2D(RDL22fWayOut, Gt.Pn.Reach + RDL22fWayPad) });
		ClearPalisadePlants22(PalisadeClears22.Add(P.Id, MoveTemp(Cl)));
	}
	// ---- the logs (one instanced mesh, seen and met by the visibility channel only) and their hidden colliders (one instanced box, everything
	// meets it: the pack's log need not stop her (the ruins' lesson), and a box is no gap where a log's shape has one)
	UInstancedStaticMeshComponent* Logs = NewObject<UInstancedStaticMeshComponent>(C);
	Logs->SetStaticMesh(LogM);
	Logs->SetupAttachment(C->Ground.Get());
	Logs->SetMobility(EComponentMobility::Movable);
	Logs->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Logs->SetCollisionResponseToAllChannels(ECR_Ignore);
	Logs->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Logs->ComponentTags.Add(TEXT("RDPalisade22"));
	Logs->RegisterComponent();
	Logs->SetWorldTransform(FTransform::Identity);
	C->PlaceProps.Add(Logs);
	UInstancedStaticMeshComponent* Cols = NewObject<UInstancedStaticMeshComponent>(C);
	Cols->SetStaticMesh(TerraceCube15);
	Cols->SetupAttachment(C->Ground.Get());
	Cols->SetMobility(EComponentMobility::Movable);
	Cols->SetVisibility(false); Cols->SetHiddenInGame(true); Cols->SetCastShadow(false);
	Cols->ComponentTags.Add(TEXT("RDPalisade22Col"));
	Cols->RegisterComponent();
	Cols->SetWorldTransform(FTransform::Identity);
	C->PlaceProps.Add(Cols);
	Rec.Logs = Logs; Rec.Cols = Cols;
	// (all the logs gathered and added at once (PR 8's review: ~150 instances added one at a time, each rebuilding the component's data))
	TArray<FTransform> LogXf, ColXf;
	int32 Steep = 0;
	auto LayArc = [&](double A0, double A1)
	{
		const double Len = (A1 - A0) * Rc;
		if (Len < 20.0) { if (Len > 0.0) Rec.Gaps.Add(FString::Printf(TEXT("gap|%.2f|%.2f|short"), FMath::RadiansToDegrees(A0), FMath::RadiansToDegrees(A1))); return; }
		// (each log along the arc from where the last one began less its overlap, the last one's end at the arc's end; on steep ground a log
		// is shortened until its stretch to stand RDL22fMinOver over its highest ground is within RDL22fMaxK (PR 8's review: on 25 to 30 degree
		// slopes the 5 m logs stood 1.1 to 1.7 m over their uphill end))
		double S = 0.0, WetFrom = -1.0;
		for (int32 Guard = 0; Guard < 4000; ++Guard)
		{
			// (the last log fills what is left (a quarter of a log at least) rather than being pulled back over the one before it: pulled back,
			// it stood over most of that log, and taller there (its own stretch), its top 31 cm over the other's middle in the fifth run)
			double L = FMath::Min((double)LogLen, Len);
			if (S + L > Len) L = FMath::Min(FMath::Max(Len - S, (double)LogLen * 0.25), Len);
			double S1 = FMath::Min(S, Len - L);
			const double Am0 = A0 + (S1 + 0.5 * L) / Rc;
			const FVector2D Pm = MidC + FVector2D(FMath::Cos(Am0), FMath::Sin(Am0)) * Rc;
			// (no log in water 30 cm deep or more: the ring is open there, and says so)
			FRDWSample Sw; Wild->Sample(Pm.X / 100.0, Pm.Y / 100.0, Sw, false);
			if (Sw.WaterKind != 0 && Sw.Water > Sw.H + 0.3f)
			{
				if (WetFrom < 0.0) WetFrom = A0 + S1 / Rc;
			}
			else
			{
				if (WetFrom >= 0.0) { Rec.Gaps.Add(FString::Printf(TEXT("gap|%.2f|%.2f|water"), FMath::RadiansToDegrees(WetFrom), FMath::RadiansToDegrees(A0 + S1 / Rc))); WetFrom = -1.0; }
				FTransform Xf, Cx; float Need = 1.f;
				for (int32 Try = 0; ; ++Try)
				{
					S1 = FMath::Min(S, Len - L);
					const double A = A0 + (S1 + 0.5 * L) / Rc;
					const FVector2D Pc = MidC + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Rc;
					const float Kl = (float)(L / FMath::Max((double)LogLen, 1.0));
					FVector Sc = bAlongY ? FVector(S0, S0 * Kl, S0) : FVector(S0 * Kl, S0, S0);
					const float TanDeg = (float)FMath::RadiansToDegrees(A) + 90.f;
					Need = RDL22fBoxPlace(this, Lb, Pc, bAlongY ? TanDeg - 90.f : TanDeg, Sc, 20.f, 60.f, RDL22fMinOver, RDL22fMaxK, Xf, Cx);
					if (Need <= RDL22fMaxK || L <= LogLen * 0.26 || Try >= 4) break;
					L = FMath::Max(L * 0.55, LogLen * 0.25);
				}
				if (Need > RDL22fMaxK) ++Steep;
				LogXf.Add(Xf); ColXf.Add(Cx);
				++Rec.Pieces;
			}
			if (S1 + L >= Len - 1.0) break;
			S = S1 + L * (1.0 - (Wall32 ? 0.01 : RDL22fOverlap));
		}
		if (WetFrom >= 0.0) Rec.Gaps.Add(FString::Printf(TEXT("gap|%.2f|%.2f|water"), FMath::RadiansToDegrees(WetFrom), FMath::RadiansToDegrees(A1)));
	};
	for (int32 K = 0; K < Gates.Num(); ++K)
	{
		const double Ga = Gates[K].A, Gb = K + 1 < Gates.Num() ? Gates[K + 1].A : Gates[0].A + 2.0 * PI;
		const double Ra = Gates[K].Pn.Reach / Rc, Rb = (K + 1 < Gates.Num() ? Gates[K + 1].Pn.Reach : Gates[0].Pn.Reach) / Rc;
		Rec.Gaps.Add(FString::Printf(TEXT("gap|%.2f|%.2f|%s"), FMath::RadiansToDegrees(Ga - Ra), FMath::RadiansToDegrees(Ga + Ra), Gates[K].Pn.bLeaf ? TEXT("gate") : TEXT("road")));
		LayArc(Ga + Ra, Gb - Rb);
	}
	Logs->AddInstances(LogXf, false, true);
	Cols->AddInstances(ColXf, false, true);
	// ---- the gates: the design's frame (its posts' hidden colliders among its parts) and its leaf on a pivot at its -Y edge, a chunk door
	// (F: WildDoorInteract swings it away from her); open at first, inward, unless she shut it in this game (kept: RDL22fGateKey)
	TArray<int32> Pool;
	for (int32 I = 0; I < Townsfolk.Num(); ++I) if (Townsfolk[I].Mesh && Townsfolk[I].Town == TEXT("Wild.Militia22")) Pool.Add(I);
	if (Pool.Num() == 0) for (int32 I = 0; I < Townsfolk.Num(); ++I) if (Townsfolk[I].Mesh && Townsfolk[I].Role == ERDTownRole::Militia) Pool.Add(I);
	if (Wall32)
	{
		// (a village kind's guards are its city's)
		static const TCHAR* const Of32[5] = { TEXT(""), TEXT("Ashenreach"), TEXT("Vel Morrath"), TEXT("Kethrys Spire"), TEXT("Wild.Waste33") };
		TArray<int32> Own; for (int32 I = 0; I < Townsfolk.Num(); ++I) if (Townsfolk[I].Mesh && Townsfolk[I].Role == ERDTownRole::Militia && Townsfolk[I].Town == FName(Of32[P.Style32])) Own.Add(I);
		if (Own.Num() > 0) Pool = Own;
	}
	for (int32 K = 0; K < Gates.Num(); ++K)
	{
		const double A = Gates[K].A;
		const FVector2D Dir(FMath::Cos(A), FMath::Sin(A)), Tg(-Dir.Y, Dir.X);
		const FVector2D Gc = MidC + Dir * Rc;
		const FPlan& Pn = Gates[K].Pn;
		const float Reach = (float)Pn.Reach;
		// (the frame stands on the lowest ground under its passage and posts)
		float Gz = 1e9f;
		for (const FVector2D& Q : { Gc, Gc + Tg * Reach, Gc - Tg * Reach, Gc + Dir * 150.0, Gc - Dir * 150.0 }) Gz = FMath::Min(Gz, WildGroundZ(FVector(Q.X, Q.Y, 0.0)));
		const float Yaw = (float)FMath::RadiansToDegrees(A);
		const FTransform GateT(FRotator(0.f, Yaw, 0.f), FVector(Gc.X, Gc.Y, Gz));
		const FRDGateDesign18* Dd = Pn.Z ? Pn.Z->D : Gd;
		const FBox DLb = Pn.Z ? Pn.Z->Lb : LeafBox;
		const float DHl = Pn.Z ? Pn.Z->Half : Hl;
		FPalisade22::FGate Rg; Rg.At = FVector(Gc.X, Gc.Y, Gz); Rg.Yaw = Yaw; Rg.Half = Pn.bLeaf ? DHl : 0.f; Rg.Reach = Reach; Rg.Road = Gates[K].Road;
		Rg.Need = (float)Gates[K].Need; Rg.bMajor = Gates[K].bMajor;
		Rg.Design = !Pn.bLeaf ? FName(TEXT("open")) : Dd ? Dd->Id : FName();
		if (!Pn.bLeaf)
		{
			// (no design on the generator and a road wider than the bandits' frame: its whole bed open; its militia stand either side)
			++Rec.Open;
			UE_LOG(LogRDList22f, Warning, TEXT("RDPALISADE22 %s: opening %d (%.0f cm of road bed either side) has no leaf: no gate design on the generator"), *P.Name, K, Gates[K].Need);
		}
		else if (Dd)
		{
			// (each bay: the design's frame (its parts beside the posts only on the outer side of the outer bays: a neighbour's passage is
			// there) and its leaf on a pivot at its -Y edge, a chunk door (F: WildDoorInteract swings it away from her); open at first, inward,
			// unless she shut it in this game (kept: RDL22fGateKey); the bays' leaves move together (NotePalisadeGate22))
			const bool bShut = IsWildKeyKept14(RDL22fGateKey(P.Id, K));
			for (int32 Bi = 0; Bi < Pn.Bays; ++Bi)
			{
				const float Off = (float)((Bi - (Pn.Bays - 1) * 0.5) * Pitch);
				const FTransform BayT = FTransform(FVector(0.f, Off, 0.f)) * GateT;
				for (int32 F = 0; F < Dd->Frame.Num(); ++F)
				{
					const FRDPiece* Fp = Piece(Dd->Frame[F]);
					if (!Fp || !Fp->Mesh) continue;
					const FTransform Fx = Fp->Adjust * (Dd->FrameXf.IsValidIndex(F) ? Dd->FrameXf[F] : FTransform::Identity);
					if (Pn.Bays > 1)
					{
						const FBox Pb = Fp->Mesh->GetBoundingBox().TransformBy(Fx);
						if ((Pb.Min.Y > DHl + 40.f && Bi < Pn.Bays - 1) || (Pb.Max.Y < -DHl - 40.f && Bi > 0)) continue;
					}
					RDL22fMesh(C, C->Ground.Get(), Fp->Mesh, Fx * BayT, true, Fp->bCollision, Fp->bHidden, Fp->Material, TEXT("RDPalisadeGate22"));
				}
				USceneComponent* Root = NewObject<USceneComponent>(C);
				Root->SetupAttachment(C->Ground.Get());
				Root->RegisterComponent();
				Root->SetWorldTransform(BayT);
				// (the list of 2026-12-25, PR 13: a village kind's gate: two leaves, each on its own hinge (its mesh's origin), moved together as bays are)
				if (Gate32)
				{
					const FVector Bc2 = BayT.GetLocation();
					for (int32 L = 0; L < Dd->Leaf.Num(); ++L)
					{
						const FRDPiece* Lp = Piece(Dd->Leaf[L]);
						if (!Lp || !Lp->Mesh || !Dd->LeafXf.IsValidIndex(L)) continue;
						USceneComponent* Pl = NewObject<USceneComponent>(C);
						Pl->SetupAttachment(Root); Pl->SetRelativeLocation(Dd->LeafXf[L].GetLocation()); Pl->RegisterComponent();
						if (UStaticMeshComponent* Lm = RDL22fMesh(C, Pl, Lp->Mesh, Lp->Adjust, false, false, false, Lp->Material, TEXT("RDPalisadeGate22"))) Lm->ComponentTags.Add(TEXT("RDPalisadeLeafMesh22"));
						const FBox Mb = Lp->Mesh->GetBoundingBox().TransformBy(Lp->Adjust); const FVector Mc = Mb.GetCenter(), Ms2 = Mb.GetSize();
						RDL22fMesh(C, Pl, TerraceCube15, FTransform(FQuat::Identity, FVector(Mc.X, Mc.Y, Mb.Max.Z * 0.5f), FVector(FMath::Max((float)Ms2.X, 25.f), (float)Ms2.Y, (float)Mb.Max.Z) / 100.f),
							false, true, true, nullptr, TEXT("RDPalisadeLeaf22"));
						ARDWildChunk::FDoor Dr;
						Dr.Pivot = Pl;
						Dr.At = FVector(Bc2.X, Bc2.Y, WildGroundZ(FVector(Bc2.X, Bc2.Y, 0.0)) + 100.f);
						Dr.Span = DHl; Dr.Out = FVector(Dir.X, Dir.Y, 0.f);
						// (one along +Y from its hinge opens outward at one quarter turn, one along -Y at the other)
						Dr.OutYaw = Mc.Y > 0.f ? -90.f : 90.f; Dr.OpenYaw = -Dr.OutYaw; Dr.Kind = TEXT("gate");
						Dr.Alpha = Dr.Target = bShut ? 0.f : 1.f;
						Pl->SetRelativeRotation(FRotator(0.f, Dr.OpenYaw * Dr.Alpha, 0.f));
						C->Doors.Add(Dr); Rg.Bays.Add(Pl);
					}
					continue;
				}
				USceneComponent* Pv = NewObject<USceneComponent>(C);
				Pv->SetupAttachment(Root);
				Pv->SetRelativeLocation(FVector(0.f, -DHl, 0.f));
				Pv->RegisterComponent();
				const FTransform Shift(FVector(0.f, DHl, 0.f));
				int32 LeafN = 0;
				for (int32 L = 0; L < Dd->Leaf.Num(); ++L)
					if (const FRDPiece* Lp = Piece(Dd->Leaf[L]); Lp && Lp->Mesh)
						if (UStaticMeshComponent* Lm = RDL22fMesh(C, Pv, Lp->Mesh, Lp->Adjust * (Dd->LeafXf.IsValidIndex(L) ? Dd->LeafXf[L] : FTransform::Identity) * Shift, false, false, false, Lp->Material, TEXT("RDPalisadeGate22")))
						{
							// (the leaf's seen pieces, for the tests: the seventh run's pictures showed no leaf at the gate, open or shut)
							Lm->ComponentTags.Add(TEXT("RDPalisadeLeafMesh22"));
							++LeafN;
						}
				if (LeafN == 0 || !DLb.IsValid) continue;
				// (one hidden box over the whole leaf, from the ground under the gate to its top: it swings with the leaf and stops her and
				// monsters while it is shut; the leaf's own pieces collide with nothing)
				const float Z0 = FMath::Min(0.f, (float)DLb.Min.Z), Z1 = (float)DLb.Max.Z;
				const FVector Ct = DLb.GetCenter(), Sz = DLb.GetSize();
				RDL22fMesh(C, Pv, TerraceCube15, FTransform(FQuat::Identity, FVector(Ct.X, Ct.Y + DHl, (Z0 + Z1) * 0.5f), FVector(FMath::Max((float)Sz.X, 25.f), FMath::Max((float)Sz.Y, 5.f), FMath::Max(Z1 - Z0, 5.f)) / 100.f),
					false, true, true, nullptr, TEXT("RDPalisadeLeaf22"));
				ARDWildChunk::FDoor Dr;
				Dr.Pivot = Pv;
				// (at the ground under its middle, not the lowest under its posts; F's reach to its line (Span: WildDoorNear))
				const FVector Bc = BayT.GetLocation();
				Dr.At = FVector(Bc.X, Bc.Y, WildGroundZ(FVector(Bc.X, Bc.Y, 0.0)) + 100.f);
				Dr.Span = DHl;
				Dr.Out = FVector(Dir.X, Dir.Y, 0.f);
				// (the leaf runs along +Y from its hinge, the frame's X outward: the quarter turn that lays it outward (RDWild10.cpp's rule)); open at
				// first it lies inward, so one shutting it from the road outside (where she and the militia stand) is not swept by its 4 m
				Dr.OutYaw = FVector::DotProduct(FRotator(0.f, 90.f, 0.f).RotateVector(FVector(0.f, 1.f, 0.f)), FVector(1.f, 0.f, 0.f)) > 0.f ? 90.f : -90.f;
				Dr.OpenYaw = -Dr.OutYaw;
				Dr.Kind = TEXT("gate");
				// (shut by her in this game: laid shut (PR 8's review: a chunk laid again opened it))
				Dr.Alpha = Dr.Target = bShut ? 0.f : 1.f;
				Pv->SetRelativeRotation(FRotator(0.f, Dr.OpenYaw * Dr.Alpha, 0.f));
				C->Doors.Add(Dr);
				Rg.Bays.Add(Pv);
			}
			if (Rg.Bays.Num() > 0) Rg.Pivot = Rg.Bays[0];
		}
		else
		{
			// (no design on the generator: the bandits' gate frame alone (the gap stays open), said in the log)
			FRandomStream Rr((int32)FRDWildWorld::Hash(P.Id, 2209 + K, Wild->Seed));
			TArray<UStaticMesh*> Gm; WildPiecesOf(TEXT("s12_woodgate#"), Gm);
			if (UStaticMesh* Wm = Gm.Num() > 0 ? Gm[Rr.RandRange(0, Gm.Num() - 1)] : nullptr)
				LayRuinPiece(C, Wm, FVector(Gc.X, Gc.Y, 0.0), FRotator(0.f, Yaw + 90.f, 0.f), FVector(550.f / FMath::Max((float)Wm->GetBoundingBox().GetSize().Z, 1.f)), 10.f, false);
			++Rec.Open;
			UE_LOG(LogRDList22f, Warning, TEXT("RDPALISADE22 %s: no gate design g12 on the generator (951 gates): gate %d left open"), *P.Name, K);
		}
		// ---- its militia: two, outside, one each side of the way 1.2 m past its reach (the open leaves lie inward), facing out
		FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const float Side = Reach - 5.f;
		for (int32 S = 0; S < 2 && Pool.Num() > 0; ++S)
		{
			const uint32 Hk = FRDWildWorld::Hash(P.Id, 2300 + K * 4 + S, Wild->Seed);
			const int32 D = Pool[(int32)(Hk % (uint32)Pool.Num())];
			const float Sy = S == 0 ? -1.f : 1.f;
			FVector Wp = GateT.TransformPosition(FVector(260.f, Sy * (Side + 125.f), 0.f));
			for (int32 Tr = 0; Tr < 5; ++Tr)
			{
				const FVector Q = GateT.TransformPosition(FVector(260.f + 60.f * Tr, Sy * (Side + 125.f + 40.f * Tr), 0.f));
				const float Qz = WildGroundZ(FVector(Q.X, Q.Y, 0.0));
				if (WildSpotFree14(C, FVector(Q.X, Q.Y, Qz + 100.f), 0.f, FVector(35.f, 35.f, 70.f))) { Wp = Q; break; }
			}
			Wp.Z = WildGroundZ(FVector(Wp.X, Wp.Y, 0.0)) + 92.f;
			ARDTownsfolk* Tf = GetWorld()->SpawnActor<ARDTownsfolk>(ARDTownsfolk::StaticClass(), FTransform(FRotator(0.f, Yaw, 0.f), Wp), Sp);
			if (!Tf) continue;
			Tf->Init(this, nullptr, D, Wp, Yaw, 0.f, HashCombine((uint32)P.Id, (uint32)(K * 4 + S) * 7919u + 29u));
			Tf->SetTitle(FString::Printf(TEXT("%s of %s"), *Tf->Title, *P.Name));
			for (const FString& L : Townsfolk[D].Lines) Tf->OwnLines.Add(L.Replace(TEXT("{village}"), *P.Name));
			Tf->bMilitia22 = true; Tf->Militia22Mid = MidC; Tf->Militia22Ring = (float)Rc; Tf->Militia22Slot = S; Tf->Militia22Gate = K; Tf->Militia22Village = P.Id;
			Tf->Tags.Add(FName(*FString::Printf(TEXT("RDMilitia22|%d|%d|%d"), P.Id, K, S)));
			C->Props.Add(Tf);
			WildMilitia22.Add(Tf);
			Rec.Militia.Add(Tf);
			// (killed in this game, it lies dead: kind 4 of the people's keys, the village's id and its gate)
			KeepWildFolk14(Tf, WildFolkKey14(4, ((int64)P.Id << 4) | (K & 15), S));
			if (!Tf->IsWildDead14())
			{
				// (a militiaman stands three blows where a villager stands one)
				Tf->WildHealth14 = Tf->GetWildHealth14() * 3.f;
				Tf->MilitiaArms22();
			}
		}
		Rec.Gates.Add(Rg);
	}
	if (Pool.Num() == 0) UE_LOG(LogRDList22f, Warning, TEXT("RDPALISADE22 %s: no militia defs (958 militia) and no Militia role: no guards"), *P.Name);
	UE_LOG(LogRDList22f, Log, TEXT("RDPALISADE22 %s: ring %.0f m (terraces %.0f m), %d logs of %s (%.0f cm, %d too steep for their least length), %d openings (%d with leaves, %d open), %d militia"), *P.Name, Rm, T.R, Rec.Pieces, *Rec.Mesh, LogLen,
		Steep, Rec.Gates.Num(), Rec.Gates.FilterByPredicate([](const FPalisade22::FGate& G) { return G.Pivot.IsValid(); }).Num(), Rec.Open, Rec.Militia.Num());
	Palisades22.Add(MoveTemp(Rec));
}

void ARDDungeonGenerator::TickPalisade22(float Dt)
{
	PalisadeClock22 += Dt;
	if (PalisadeClock22 < 2.f) return;
	PalisadeClock22 = 0.f;
	Palisades22.RemoveAll([](const FPalisade22& X) { return !X.Chunk.IsValid(); });
	WildMilitia22.RemoveAll([](const TWeakObjectPtr<ARDTownsfolk>& W) { return !W.IsValid(); });
	// (their arms for the hour: a lantern at night for one of each pair, the sword otherwise; the ones fighting keep theirs drawn)
	for (const TWeakObjectPtr<ARDTownsfolk>& W : WildMilitia22) if (ARDTownsfolk* Tf = W.Get()) Tf->MilitiaArms22();
}

const ARDDungeonGenerator::FPalisade22* ARDDungeonGenerator::NearestPalisade22(const FVector2D& AtM, float Km) const
{
	const FPalisade22* Best = nullptr; double Bd = Km * 1000.0;
	for (const FPalisade22& X : Palisades22)
	{
		if (!X.Chunk.IsValid()) continue;
		const double D = FVector2D::Distance(X.MidM, AtM);
		if (D < Bd) { Bd = D; Best = &X; }
	}
	return Best;
}

TArray<FString> ARDDungeonGenerator::GetPalisades22(FVector2D AtM, float Km) const
{
	// "palisade|<village>|<name>|<mid x m>|<mid y m>|<ring m>|<terraces R m>|<logs>|<gates>|<log mesh>|<log length cm>|<height cm>|<militia>|<openings with no leaf>",
	// "gate|<k>|<x>|<y>|<z>|<yaw>|<leaf half cm>|<logs' end cm>|<alpha>|<target>|<design>|<road>|<bays>|<bed's half cm>|<major road>|<first bay x>|
	// <first bay y>|<least alpha>|<most alpha>" (an opening with no leaf: design "open", alpha and target -1), "gap|<from deg>|<to deg>|<gate|road|water|short>",
	// "militia|<gate>|<slot>|<title>|<body>|<x>|<y>|<z>|<post x>|<post y>|<fighting>|<fights>|<strikes>|<hits>|<dead>|<lantern>|<sword>|<ticking>|<health>"
	TArray<FString> Out;
	const FPalisade22* X = NearestPalisade22(AtM, Km);
	if (!X) return Out;
	Out.Add(FString::Printf(TEXT("palisade|%d|%s|%.1f|%.1f|%.1f|%.1f|%d|%d|%s|%.0f|%.0f|%d|%d"), X->Village, *X->Name, X->MidM.X, X->MidM.Y, X->RingM, X->TerraceRM, X->Pieces, X->Gates.Num(),
		*X->Mesh, X->PieceLen, X->PieceH, X->Militia.Num(), X->Open));
	for (int32 K = 0; K < X->Gates.Num(); ++K)
	{
		const FPalisade22::FGate& G = X->Gates[K];
		const ARDWildChunk::FDoor* D = RDL22fDoor(*X, K);
		// (and its bays, the half width its road's bed needs, a major road's, the first bay's middle, the least and most open of its leaves)
		float Amin = D ? D->Alpha : -1.f, Amax = Amin;
		const ARDWildChunk* Cg = X->Chunk.Get();
		for (const TWeakObjectPtr<USceneComponent>& Bp : G.Bays)
			if (const ARDWildChunk::FDoor* Db = Cg ? Cg->Doors.FindByPredicate([&Bp](const ARDWildChunk::FDoor& Dd) { return Dd.Pivot == Bp; }) : nullptr) { Amin = FMath::Min(Amin, Db->Alpha); Amax = FMath::Max(Amax, Db->Alpha); }
		// (and the first leaf's turn as it stands (its pivot's yaw against its frame, degrees: 0 shut, about 90 open), read from the
		// component, not the door's numbers; the angle open, and the game's clock: a reader can tell a leaf not turning from a clock stopped)
		const USceneComponent* Pv0 = G.Pivot.Get();
		const float LeafYaw = Pv0 ? FMath::Abs(FRotator::NormalizeAxis(Pv0->GetRelativeRotation().Yaw)) : -1.f;
		Out.Add(FString::Printf(TEXT("gate|%d|%.0f|%.0f|%.0f|%.1f|%.0f|%.0f|%.2f|%.0f|%s|%d|%d|%.0f|%d|%.0f|%.0f|%.2f|%.2f|%.1f|%.1f|%.2f"), K, G.At.X, G.At.Y, G.At.Z, G.Yaw, G.Half, G.Reach, D ? D->Alpha : -1.f, D ? D->Target : -1.f,
			*G.Design.ToString(), G.Road, G.Bays.Num(), G.Need, G.bMajor ? 1 : 0, D ? D->At.X : G.At.X, D ? D->At.Y : G.At.Y, Amin, Amax, LeafYaw, D ? FMath::Abs(D->OpenYaw) : -1.f,
			GetWorld() ? GetWorld()->GetTimeSeconds() : -1.f));
	}
	for (const FString& L : X->Gaps) Out.Add(L);
	for (const TWeakObjectPtr<ARDTownsfolk>& W : X->Militia)
	{
		const ARDTownsfolk* Tf = W.Get();
		if (!Tf) continue;
		const FVector L = Tf->GetActorLocation();
		const USkeletalMesh* Bm = Tf->GetBody() ? Tf->GetBody()->GetSkeletalMeshAsset() : nullptr;
		Out.Add(FString::Printf(TEXT("militia|%d|%d|%s|%s|%.0f|%.0f|%.0f|%.0f|%.0f|%d|%d|%d|%d|%d|%d|%d|%d|%.1f"), Tf->Militia22Gate, Tf->Militia22Slot, *Tf->Title, Bm ? *Bm->GetName() : TEXT("-"),
			L.X, L.Y, L.Z, Tf->Post.X, Tf->Post.Y, Tf->IsFighting() ? 1 : 0, Tf->GuardFights, Tf->GuardStrikes, Tf->GuardHits, Tf->IsWildDead14() ? 1 : 0, Tf->HasLantern() ? 1 : 0,
			Tf->IsSwordDrawn() ? 1 : 0, Tf->IsActorTickEnabled() ? 1 : 0, Tf->GetWildHealth14()));
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetPalisadeLogs22(int32 Village) const
{
	TArray<FString> Out;
	const FPalisade22* X = Palisades22.FindByPredicate([Village](const FPalisade22& Y) { return Y.Village == Village && Y.Chunk.IsValid(); });
	const UInstancedStaticMeshComponent* Cc = X ? X->Cols.Get() : nullptr;
	if (!Cc) return Out;
	for (int32 I = 0; I < Cc->GetInstanceCount(); ++I)
	{
		FTransform T; if (!Cc->GetInstanceTransform(I, T, true)) continue;
		// (the engine's cube: 100 cm, about its middle; its long side's way as the yaw)
		const FVector S = T.GetScale3D().GetAbs() * 100.f, L = T.GetLocation();
		const bool bY = S.Y > S.X;
		Out.Add(FString::Printf(TEXT("col|%d|%.0f|%.0f|%.0f|%.0f|%.1f|%.0f|%.0f"), I, L.X, L.Y, L.Z - S.Z * 0.5f, L.Z + S.Z * 0.5f, T.Rotator().Yaw + (bY ? 90.f : 0.f), FMath::Max(S.X, S.Y), FMath::Min(S.X, S.Y)));
	}
	return Out;
}

FString ARDDungeonGenerator::ProbePalisadeGate22(int32 Village, int32 Gate) const
{
	const FPalisade22* X = Palisades22.FindByPredicate([Village](const FPalisade22& Y) { return Y.Village == Village && Y.Chunk.IsValid(); });
	const ARDWildChunk::FDoor* D = X ? RDL22fDoor(*X, Gate) : nullptr;
	if (!D) return FString::Printf(TEXT("probe|none|%d"), X ? X->Gates.Num() : -1);
	auto Says = [&](double Along)
	{
		const FVector Q(D->At.X + D->Out.X * Along, D->At.Y + D->Out.Y * Along, 0.0);
		return WildDoorDescribe(FVector(Q.X, Q.Y, WildGroundZ(Q) + 90.f));
	};
	// (whether F from 1.5 m out and in takes this very leaf (its pivot), and how many gate leaves stand within 3 m of it in all the chunks:
	// a second one laid there would take F in its place)
	auto Takes = [&](double Along)
	{
		const FVector Q(D->At.X + D->Out.X * Along, D->At.Y + D->Out.Y * Along, 0.0);
		int32 Di = -1; const ARDWildChunk* Fc = WildDoorNear(FVector(Q.X, Q.Y, WildGroundZ(Q) + 90.f), 190.f, Di);
		return Fc && Fc->Doors.IsValidIndex(Di) && Fc->Doors[Di].Pivot == D->Pivot ? 1 : 0;
	};
	int32 Leaves = 0;
	for (const auto& Kv : WildChunks)
		if (const ARDWildChunk* Cw = Kv.Value; IsValid(Cw))
			for (const ARDWildChunk::FDoor& Dw : Cw->Doors) if (Dw.Span > 0.f && FVector::Dist2D(Dw.At, D->At) < 300.f) ++Leaves;
	return FString::Printf(TEXT("probe|%d|%d|%.0f|%.0f|%.0f|%.0f|%d|%s|%s|%d|%d|%d"), X->Chunk->bNear ? 1 : 0, D->Pivot.IsValid() ? 1 : 0, D->At.X, D->At.Y, D->At.Z, D->Span,
		bWildHouseInsides ? 1 : 0, *Says(150.0), *Says(-150.0), Takes(150.0), Takes(-150.0), Leaves);
}

int32 ARDDungeonGenerator::CountPalisadePlants22(int32 Village, float BandCm) const
{
	// (every laid chunk's plants, far and near, by where they stand: within BandCm of the ring's line, or on an opening's way 3 m out and in
	// within its reach)
	const FPalisade22* X = Palisades22.FindByPredicate([Village](const FPalisade22& Y) { return Y.Village == Village && Y.Chunk.IsValid(); });
	if (!X) return -1;
	const FVector2D Mid = X->MidM * 100.0; const double Ring = X->RingM * 100.0;
	const FBox Wb(FVector(Mid.X - Ring - 400.0, Mid.Y - Ring - 400.0, -1e6), FVector(Mid.X + Ring + 400.0, Mid.Y + Ring + 400.0, 1e6));
	int32 N = 0;
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* Cw = Kv.Value;
		if (!IsValid(Cw)) continue;
		auto Count = [&](const UHierarchicalInstancedStaticMeshComponent* Hm)
		{
			if (!Hm) return;
			for (const int32 I : Hm->GetInstancesOverlappingBox(Wb, true))
			{
				FTransform It; if (!Hm->GetInstanceTransform(I, It, true)) continue;
				const FVector2D P(It.GetLocation().X, It.GetLocation().Y);
				bool bIn = FMath::Abs(FVector2D::Distance(P, Mid) - Ring) < BandCm;
				for (const FPalisade22::FGate& G : X->Gates)
				{
					if (bIn) break;
					const FVector2D D = P - FVector2D(G.At.X, G.At.Y);
					const double Yr = FMath::DegreesToRadians((double)G.Yaw);
					bIn = FMath::Abs(D.X * FMath::Cos(Yr) + D.Y * FMath::Sin(Yr)) < 300.0 && FMath::Abs(-D.X * FMath::Sin(Yr) + D.Y * FMath::Cos(Yr)) < G.Reach;
				}
				if (bIn) ++N;
			}
		};
		for (const UHierarchicalInstancedStaticMeshComponent* Hm : Cw->Foliage) Count(Hm);
		for (const UHierarchicalInstancedStaticMeshComponent* Hm : Cw->NearFoliage) Count(Hm);
	}
	return N;
}

int32 ARDDungeonGenerator::SetPalisadeColliders22(bool bOn)
{
	// (tests: the logs' hidden boxes off, so a trace meets only what is seen (PR #150's review: a hole test that traces the colliders laid over
	// the same boxes cannot fail))
	int32 N = 0;
	for (const FPalisade22& X : Palisades22)
		if (UInstancedStaticMeshComponent* Cc = X.Cols.Get()) { Cc->SetCollisionEnabled(bOn ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision); ++N; }
	return N;
}

bool ARDDungeonGenerator::SetPalisadeGate22(int32 Village, int32 Gate, bool bOpen)
{
	const FPalisade22* X = Palisades22.FindByPredicate([Village](const FPalisade22& Y) { return Y.Village == Village; });
	ARDWildChunk::FDoor* D = X ? RDL22fDoor(*X, Gate) : nullptr;
	if (!D) return false;
	if (bOpen && D->Target < 0.5f && D->Alpha < 0.05f) D->OpenYaw = -D->OutYaw;          // (inward, as laid)
	D->Target = bOpen ? 1.f : 0.f;
	NotePalisadeGate22(D->Pivot.Get(), !bOpen);
	return true;
}

void ARDDungeonGenerator::NotePalisadeGate22(const USceneComponent* Pivot, bool bShut)
{
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI || !Pivot) return;
	for (const FPalisade22& X : Palisades22)
		for (int32 K = 0; K < X.Gates.Num(); ++K)
			if (X.Gates[K].Pivot.Get() == Pivot || X.Gates[K].Bays.ContainsByPredicate([Pivot](const TWeakObjectPtr<USceneComponent>& B) { return B.Get() == Pivot; }))
			{
				// (its other bays' leaves as this one's)
				if (const ARDWildChunk* C = X.Chunk.Get())
					if (const ARDWildChunk::FDoor* Src = C->Doors.FindByPredicate([Pivot](const ARDWildChunk::FDoor& Dd) { return Dd.Pivot.Get() == Pivot; })) RDL22fSyncBays(X, K, *Src);
				const int64 Key = RDL22fGateKey(X.Village, K);
				if (bShut) GI->WildKilled.AddUnique(Key); else GI->WildKilled.Remove(Key);
				return;
			}
}

bool ARDDungeonGenerator::PalisadeGateHolds22(const FVector& A, const FVector& B, float& WaitSince, float Now)
{
	// (a traveller walks the road's points straight (RDWild10.cpp's TickRoad): at a shut gate it waits, and after a while lets itself through
	// (PR 8's review: it walked through the shut leaf))
	if (!RDL22fOn() || Palisades22.Num() == 0) { WaitSince = -1.f; return false; }
	for (const FPalisade22& X : Palisades22)
	{
		const double Dm = FVector2D::Distance(FVector2D(B.X, B.Y), X.MidM * 100.0);
		if (FMath::Abs(Dm - X.RingM * 100.0) > 400.0) continue;
		for (int32 K = 0; K < X.Gates.Num(); ++K)
		{
			ARDWildChunk::FDoor* D = RDL22fDoor(X, K);
			if (!D || (D->Target > 0.5f && D->Alpha > 0.85f)) continue;
			const FPalisade22::FGate& G = X.Gates[K];
			const FVector2D Out(D->Out.X, D->Out.Y), Tg(-Out.Y, Out.X), Gb(B.X - G.At.X, B.Y - G.At.Y), Ga(A.X - G.At.X, A.Y - G.At.Y);
			const double Ab = FVector2D::DotProduct(Gb, Out), Aa = FVector2D::DotProduct(Ga, Out);
			// (its next step within 90 cm of the leaf's line, inside its passage, and not walking away from it)
			if (FMath::Abs(Ab) > 90.0 || FMath::Abs(FVector2D::DotProduct(Gb, Tg)) > G.Reach + 40.0 || FMath::Abs(Ab) > FMath::Abs(Aa) + 1.0) continue;
			if (WaitSince < 0.f) WaitSince = Now;
			if (Now - WaitSince > 12.f && D->Target < 0.5f)
			{
				D->OpenYaw = Aa > 0.0 ? -D->OutYaw : D->OutYaw;          // (away from it, as F swings it away from her)
				D->Target = 1.f;
				NotePalisadeGate22(D->Pivot.Get(), false);
			}
			return true;
		}
	}
	WaitSince = -1.f;
	return false;
}

int32 ARDDungeonGenerator::MilitiaWay22(const ARDTownsfolk* T, const FVector& Goal, FVector& OutAim, double& OutRemain) const
{
	OutAim = Goal;
	if (!T) { OutRemain = 0.0; return 0; }
	const FVector L = T->GetActorLocation();
	const FVector2D L2(L.X, L.Y), G2(Goal.X, Goal.Y);
	OutRemain = FVector2D::Distance(L2, G2);
	const FPalisade22* X = Palisades22.FindByPredicate([T](const FPalisade22& Y) { return Y.Village == T->Militia22Village && Y.Chunk.IsValid(); });
	if (!X || T->Militia22Ring <= 0.f) return 0;
	const bool bInL = FVector2D::Distance(L2, T->Militia22Mid) < T->Militia22Ring, bInG = FVector2D::Distance(G2, T->Militia22Mid) < T->Militia22Ring;
	if (bInL == bInG) return 0;
	// (on either side of the ring: through the open gate that makes the shortest way, from a point 3 m before it on its side to 3 m past it)
	const double Sd = bInL ? -300.0 : 300.0;
	int32 Best = -1; double Bc = 1e18;
	for (int32 K = 0; K < X->Gates.Num(); ++K)
	{
		if (!RDL22fGateOpen(*X, K)) continue;
		const FVector2D Gc(X->Gates[K].At.X, X->Gates[K].At.Y), Out = FVector2D(Gc - T->Militia22Mid).GetSafeNormal();
		const FVector2D Near = Gc + Out * Sd, Far = Gc - Out * Sd;
		const double Cst = FVector2D::Distance(L2, Near) + 600.0 + FVector2D::Distance(Far, G2);
		if (Cst < Bc) { Bc = Cst; Best = K; }
	}
	if (Best < 0)
	{
		// (every gate shut: to its own gate's near side, and no further)
		const int32 K = X->Gates.IsValidIndex(T->Militia22Gate) ? T->Militia22Gate : 0;
		if (!X->Gates.IsValidIndex(K)) return 0;
		const FVector2D Gc(X->Gates[K].At.X, X->Gates[K].At.Y), Out = FVector2D(Gc - T->Militia22Mid).GetSafeNormal(), Near = Gc + Out * Sd;
		OutAim = FVector(Near.X, Near.Y, L.Z); OutRemain = FVector2D::Distance(L2, Near);
		return -1;
	}
	const FPalisade22::FGate& G = X->Gates[Best];
	const FVector2D Gc(G.At.X, G.At.Y), Out = FVector2D(Gc - T->Militia22Mid).GetSafeNormal(), Tg(-Out.Y, Out.X);
	const FVector2D Near = Gc + Out * Sd, Far = Gc - Out * Sd;
	// (in the passage's way (across it within 60 % of its reach, along it within 3.3 m): through to the far point; else to the near one)
	const FVector2D Dl = L2 - Gc;
	if (FMath::Abs(FVector2D::DotProduct(Dl, Tg)) < FMath::Max(G.Reach * 0.6, 80.0) && FMath::Abs(FVector2D::DotProduct(Dl, Out)) < 330.0)
	{
		OutAim = FVector(Far.X, Far.Y, L.Z); OutRemain = FVector2D::Distance(L2, Far) + FVector2D::Distance(Far, G2);
	}
	else { OutAim = FVector(Near.X, Near.Y, L.Z); OutRemain = Bc; }
	return 1;
}

// ================================================================================================ the militiaman
void ARDTownsfolk::ShowGuardSword22(bool bShow)
{
	if (!bShow) { if (GuardSword) GuardSword->SetVisibility(false); return; }
	const FRDTownsfolkDef* D = Gen && Gen->Townsfolk.IsValidIndex(Def) ? &Gen->Townsfolk[Def] : nullptr;
	if (!D || !D->GuardWeapon || !Body) return;
	// (as the town's guards draw theirs (RDList11.cpp): its def's weapon on hand_r at its grip)
	if (!GuardSword)
	{
		GuardSword = NewObject<UStaticMeshComponent>(this, TEXT("RDGuardSword"));
		GuardSword->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		GuardSword->SetupAttachment(Body, TEXT("hand_r"));
		GuardSword->RegisterComponent();
	}
	GuardSword->SetStaticMesh(D->GuardWeapon);
	GuardSword->AttachToComponent(Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("hand_r"));
	GuardSword->SetRelativeTransform(D->GuardGrip);
	GuardSword->SetVisibility(true);
}

void ARDTownsfolk::MilitiaArms22()
{
	if (!Gen || !bMilitia22 || bWildDead14 || IsFighting()) return;
	// (the lantern and the sword are both held in the right hand: at night the first of each pair holds the lantern, the second its sword)
	const float H = Gen->GetTownHour();
	if ((H >= 20.f || H < 6.f) && Militia22Slot == 0) { ShowGuardSword22(false); SetLantern(true); }
	else { SetLantern(false); ShowGuardSword22(true); }
}

ARDMonster* ARDTownsfolk::FindMilitiaFoe22(float Now) const
{
	if (!Gen) return nullptr;
	FVector Aim; double Rem;
	// (one that struck it just now, wherever it stands, unless a shut gate stands between)
	if (ARDMonster* By = Cast<ARDMonster>(WildFleeFrom14.Get()); By && !By->IsDead() && !By->IsAlly() && Now < WildFleeUntil14 && Gen->MilitiaWay22(this, By->GetActorLocation(), Aim, Rem) >= 0) return By;
	const FVector L = GetActorLocation();
	ARDMonster* Best = nullptr; float BestD = 1e12f;
	for (ARDMonster* Mo : Gen->GetMonsters())
	{
		if (!IsValid(Mo) || Mo->IsDead() || Mo->IsAlly() || Mo->bCaged || Mo->IsPeaceful18()) continue;
		const FVector M = Mo->GetActorLocation();
		if (FMath::Abs(M.Z - L.Z) > 600.f || !RDL22fInWatch(this, M, 1.f)) continue;
		const float D = FVector::Dist2D(M, L);
		if (D >= BestD) continue;
		// (PR 8's review: one on the other side of the ring with every gate shut is not its to fight: it pushed at the leaf for ever)
		if (Gen->MilitiaWay22(this, M, Aim, Rem) < 0) continue;
		Best = Mo; BestD = D;
	}
	if (Best) return Best;
	// (the call to arms: a militiaman of the village fighting within TownGuardCall brings it, as the town's guards (the first test's
	// militiawoman fought a rat alone for 40 s)); never a dead one's (PR 8's review)
	for (const TWeakObjectPtr<ARDTownsfolk>& W : Gen->FightingGuards)
	{
		const ARDTownsfolk* O = W.Get();
		if (!O || O == this || !O->bMilitia22 || O->IsWildDead14() || !O->IsFighting() || FVector::Dist2D(O->GetActorLocation(), L) > Gen->TownGuardCall) continue;
		ARDMonster* F = O->GuardFoe.Get();
		if (F && !F->IsDead() && RDL22fInWatch(this, F->GetActorLocation(), 1.25f) && Gen->MilitiaWay22(this, F->GetActorLocation(), Aim, Rem) >= 0) return F;
	}
	return nullptr;
}

int32 ARDTownsfolk::Militia22StepTo(const FVector& Goal, int32 Kind, float Sp, float Dt, float Now, float Patience, bool& bNoProgress, bool& bMoved)
{
	bNoProgress = false; bMoved = false;
	if (!Gen) return 0;
	FVector Aim; double Rem;
	const int32 Way = Gen->MilitiaWay22(this, Goal, Aim, Rem);
	// (its progress by the way left, not by whether a step moved it: a slide along the logs moves it and gets it nowhere (PR 8's review))
	if (Kind != Militia22GoalKind) { Militia22GoalKind = Kind; Militia22Best = Rem; Militia22BestAt = Now; }
	if (Rem < Militia22Best - 50.0) { Militia22Best = Rem; Militia22BestAt = Now; }
	bNoProgress = Now - Militia22BestAt > Patience;
	FVector Dv = Aim - GetActorLocation(); Dv.Z = 0.f;
	if (Way < 0 && Dv.Size() < 60.f) { Militia22BestAt = Now; return Way; }          // (at its side of the shut gate: it waits there)
	if (!Dv.IsNearlyZero(1.f)) bMoved = StepOnGround14(Dv.GetSafeNormal(), Sp, Dt);
	return Way;
}

bool ARDTownsfolk::TickMilitia22(float Dt, float Now)
{
	// (PR 8's review: killed in a fight (by her, by lightning), its fight is over: no longer a foe the monsters turn to, a fighter the others
	// answer, or a sword in its hand)
	if (bWildDead14 && (bGuardEngaged || GuardFoe.IsValid())) { UAnimationAsset* Keep = CurAnim; EndGuardFight(Now, false); CurAnim = Keep; }
	// (dead, turned on her by a lock (the ninth phase's rules) or the switch off: the wild people's tick as before)
	if (!Gen || bWildDead14 || bWildHostile14 || !RDL22fOn()) return false;
	ARDMonster* Foe = GuardFoe.Get();
	// (a foe gone (destroyed with its chunk), dead or run past the leash: the fight ends, its arms for the hour back)
	if (!Foe && bGuardEngaged) { EndGuardFight(Now, false); MilitiaArms22(); }
	if (Foe && (Foe->IsDead() || !RDL22fInWatch(this, Foe->GetActorLocation(), 1.25f)))
	{
		EndGuardFight(Now, false); MilitiaArms22();
		Foe = nullptr;
	}
	if (!Foe && Now >= GuardScanAt && Now >= GuardRestUntil)
	{
		GuardScanAt = Now + 0.4f;
		Foe = FindMilitiaFoe22(Now);
		if (Foe)
		{
			// (to arms: its lantern down, its sword drawn; its health a guard's (TownGuardBlowsToBeat of the foe's blows: beaten, it falls back)
			GuardFoe = Foe; ++GuardFights; bGuardEngaged = true;
			Gen->FightingGuards.AddUnique(this);
			if (Act != 0) EndWork();
			Path.Reset(); FaceUntil = -100.f;
			GuardHealth = FMath::Max(Foe->GetDamage(), 1.f) * Gen->TownGuardBlowsToBeat;
			SetLantern(false); ShowGuardSword22(true);
			UE_LOG(LogRDList22f, Log, TEXT("RDMILITIA22 %s takes on %s %.0f m off"), *Title, *Foe->GetName(), FVector::Dist2D(Foe->GetActorLocation(), GetActorLocation()) / 100.f);
		}
	}
	if (!Foe)
	{
		// (struck by her, it runs (TickWild14's); else back to its post over the ground, through an open gate if it is on the ring's other
		// side; every gate shut, it waits at its side of its own)
		if (Now < WildFleeUntil14 || Now < WildCowerUntil14) return false;
		FVector Dp = Post - GetActorLocation(); Dp.Z = 0.f;
		if (Dp.Size() > 50.f && FaceUntil < Now)
		{
			bool bNoProg = false, bMoved = false;
			const int32 Way = Militia22StepTo(Post, 1, Speed, Dt, Now, 4.f, bNoProg, bMoved);
			// (no nearer for 4 s with a way open: put at its post)
			if (bNoProg && Way >= 0) { SetActorLocation(Post, false); Militia22GoalKind = 0; }
			SetClip(bMoved);
			return true;
		}
		Militia22GoalKind = 0;
		if (CurAnim != IdleAnim && Act == 0 && !bInBed) SetClip(false);
		return false;
	}
	// ---- the fight (RDList11.cpp's TickGuardFight, its steps over the wilds' ground)
	WildFleeUntil14 = WildCowerUntil14 = -100.f;
	const FVector L = GetActorLocation(), Fl = Foe->GetActorLocation();
	FVector Dv = Fl - L; Dv.Z = 0.f;
	const float Dist = Dv.Size();
	const float Gap = Dist - Capsule->GetScaledCapsuleRadius() - Foe->GetCapsuleComponent()->GetScaledCapsuleRadius();
	auto Face = [&](const FVector& Dir, float Rate)
	{
		if (Dir.IsNearlyZero(1.f)) return;
		SetActorRotation(FRotator(0.f, FMath::RInterpConstantTo(GetActorRotation(), Dir.Rotation(), Dt, Rate).Yaw, 0.f));
	};
	if (GuardSwingT >= 0.f)
	{
		Militia22GoalKind = 0;          // (striking is getting somewhere)
		GuardSwingT += Dt;
		Face(Dv, 360.f);
		if (!bGuardHitDone && GuardSwingT >= GuardSwingHit)
		{
			bGuardHitDone = true;
			if (Gap < 160.f && FVector::DotProduct(Dv.GetSafeNormal(), GetActorForwardVector()) > 0.3f)
			{
				const float Dmg = FMath::Max(Foe->GetMaxHealth() * Gen->TownGuardBlowShare, 1.f);
				++GuardHits; GuardDamageDone += Dmg;
				{ FRDHitTypeScope29 Ts(Gen->HitType29, ERDDamageType::Slash); Foe->ApplyDamage(Dmg, this); }          // (the list of 2026-12-17: a militiaman's blade)
				Gen->AddHitText(Fl + FVector(0, 0, Foe->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()), Dmg, false);
			}
		}
		if (GuardSwingT >= GuardSwingLen) { GuardSwingT = -1.f; GuardReadyAt = Now + 0.25f; CurAnim = nullptr; }
		return true;
	}
	if (Gap < 110.f)
	{
		Militia22GoalKind = 0;
		Face(Dv, 420.f);
		if (Now >= GuardReadyAt && FVector::DotProduct(Dv.GetSafeNormal(), GetActorForwardVector()) > 0.7f)
		{
			const int32 Nk = Gen->TownGuardStrikes.Num();
			UAnimSequenceBase* Sa = Nk > 0 ? Gen->TownGuardStrikes[(GuardSwingK++) % Nk].Get() : nullptr;
			const int32 K = Nk > 0 ? (GuardSwingK - 1) % Nk : -1;
			const float Rate = FMath::Max(Gen->TownGuardStrikeRate, 0.2f);
			if (Sa)
			{
				CurAnim = Sa; CurRate = Rate;
				Body->PlayAnimation(Sa, false);
				Body->SetPlayRate(Rate);
				GuardSwingLen = Sa->GetPlayLength() / Rate;
				const float Ht = Gen->TownGuardHitTimes.IsValidIndex(K) ? Gen->TownGuardHitTimes[K] : Sa->GetPlayLength() * 0.45f;
				GuardSwingHit = FMath::Clamp(Ht / Rate, 0.05f, GuardSwingLen);
			}
			else { GuardSwingLen = 1.f; GuardSwingHit = 0.45f; SetClip(false); }          // (no strike clips on the generator: a blow all the same)
			GuardSwingT = 0.f; bGuardHitDone = false; ++GuardStrikes;
			return true;
		}
		SetClip(false);
		return true;
	}
	// (on its way: straight at it, round what stands between as a wild person steps (StepOnGround14), through an open gate if it is across
	// the ring; no way to it (every gate shut) or no nearer for 6 s (pushing at the logs, at a leaf): the fight given up a while (PR 8's review))
	const float Run = FMath::Max(Gen->TownGuardRunSpeed, 100.f);
	bool bNoProg = false, bMoved = false;
	const int32 Way = Militia22StepTo(Fl, 2, Run, Dt, Now, 6.f, bNoProg, bMoved);
	if (Way < 0 || bNoProg)
	{
		UE_LOG(LogRDList22f, Log, TEXT("RDMILITIA22 %s gives up on %s (%s)"), *Title, *Foe->GetName(), Way < 0 ? TEXT("the gate is shut") : TEXT("no nearer in 6 s"));
		EndGuardFight(Now, false); MilitiaArms22();
		GuardRestUntil = Now + 6.f; Militia22GoalKind = 0;
		return true;
	}
	if (UAnimationAsset* Rc = WorkClip(TEXT("Run"))) PlayAnim(Rc, 1.f);
	else if (WalkAnim) PlayAnim(WalkAnim, FMath::Clamp(Run / FMath::Max(ClipSpeed, 10.f), 0.8f, 2.4f));
	return true;
}
