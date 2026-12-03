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
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList22f, Log, All);

static TAutoConsoleVariable<int32> CVarRDPalisade22(TEXT("rd.Palisade22"), 1,
	TEXT("The list of 2026-12-03 (item 8): 1 = each terraced village a palisade with a gate on every road and two militiamen a gate (laid with the village's chunk); 0 = as before"));

namespace
{
	bool RDL22fOn() { return CVarRDPalisade22.GetValueOnGameThread() != 0; }
	/** the logs' height (cm): the bandit palisade's (sites12.json's h=4) */
	constexpr float RDL22fWallH = 400.f;
	/** what comes within this of a gate's post or of the ring is the militia's (cm) */
	constexpr float RDL22fWatchCm = 2500.f;
	/** inside the ring, what comes within this of its post (cm) */
	constexpr float RDL22fWatchInCm = 4000.f;
	/** the logs overlap along the ring by this share of a log's length */
	constexpr float RDL22fOverlap = 0.15f;

	/** a piece by its box (RDWildRuin12.cpp's LayRuinPiece): its box's middle at At (cm), turned Yaw, scaled Sc; its bottom on the lowest ground
	 *  under its footprint's four corners, its two ends and its middle (the wilds' rule), less Sink. Its transform, and the hidden collider's over
	 *  its box (the thickness at least MinT) */
	void RDL22fBoxPlace(const ARDDungeonGenerator* G, const FBox& B, const FVector2D& At, float Yaw, const FVector& Sc, float Sink, float MinT, FTransform& OutXf, FTransform& OutCol)
	{
		const FTransform T(FRotator(0.f, Yaw, 0.f), FVector::ZeroVector, Sc);
		FVector Lo(1e9), Hi(-1e9);
		for (int32 I = 0; I < 8; ++I)
		{
			const FVector Q = T.TransformPosition(FVector((I & 1) ? B.Max.X : B.Min.X, (I & 2) ? B.Max.Y : B.Min.Y, (I & 4) ? B.Max.Z : B.Min.Z));
			Lo = Lo.ComponentMin(Q); Hi = Hi.ComponentMax(Q);
		}
		const FVector Mid = (Lo + Hi) * 0.5f;
		// (the footprint's own corners as turned, not its turned box's: a long log at 45 degrees has its box's corners metres off it)
		const FVector Bc = B.GetCenter(), Be = B.GetExtent();
		float Gz = 1e9f;
		for (const FVector2D& L : { FVector2D(-1, -1), FVector2D(1, -1), FVector2D(-1, 1), FVector2D(1, 1), FVector2D(-1, 0), FVector2D(1, 0), FVector2D(0, -1), FVector2D(0, 1), FVector2D(0, 0) })
		{
			const FVector Q = T.TransformPosition(FVector(Bc.X + Be.X * L.X, Bc.Y + Be.Y * L.Y, 0.f)) - FVector(Mid.X, Mid.Y, 0.f);
			Gz = FMath::Min(Gz, G->WildGroundZ(FVector(At.X + Q.X, At.Y + Q.Y, 0.0)));
		}
		const FVector W(At.X - Mid.X, At.Y - Mid.Y, Gz - Lo.Z - Sink);
		OutXf = FTransform(FRotator(0.f, Yaw, 0.f), W, Sc);
		const FVector Ctr = OutXf.TransformPosition(Bc);
		const FVector Sz = Be * 2.f * Sc.GetAbs();
		OutCol = FTransform(FRotator(0.f, Yaw, 0.f), Ctr, FVector(FMath::Max(Sz.X, MinT), FMath::Max(Sz.Y, MinT), Sz.Z) / 100.f);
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
}

// ================================================================================================ the palisade, its gates and its militia
void ARDDungeonGenerator::LayPalisade22(ARDWildChunk* C, const FRDWildPlace& P, const FRDWTerraces& T)
{
	if (!RDL22fOn() || !C || !C->Ground || !Wild.IsValid()) return;
	Palisades22.RemoveAll([&](const FPalisade22& X) { return X.Village == P.Id || !X.Chunk.IsValid(); });
	if (!TerraceCube15) TerraceCube15 = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	TArray<UStaticMesh*> Ms; WildPiecesOf(TEXT("s12_palisade#"), Ms);
	if (Ms.Num() == 0 || !TerraceCube15) { UE_LOG(LogRDList22f, Warning, TEXT("RDPALISADE22 %s: no palisade piece (s12_palisade#) or no cube"), *P.Name); return; }
	UStaticMesh* LogM = Ms[(int32)(FRDWildWorld::Hash(P.Id, 2208, Wild->Seed) % (uint32)Ms.Num())];
	// ---- the log: turned so its long side runs along the ring, scaled to the wall's height
	const FBox Lb = LogM->GetBoundingBox();
	const FVector Ls = Lb.GetSize();
	const bool bAlongY = Ls.Y > Ls.X;
	const float S0 = RDL22fWallH / FMath::Max((float)Ls.Z, 1.f);
	const float LogLen = (bAlongY ? Ls.Y : Ls.X) * S0;
	// ---- the ring: past the terraces and their ramps (T.R: the farthest pad's corner and the longest ramp, 24 m), and past where the village's
	// ways begin (VillageWayInsetM: inside the ring, so each crosses it)
	const FVector2D MidM = T.Mid;
	const double Rm = FMath::Max(T.R + 3.0, Wild->VillageWayInsetM() + 6.0);
	const double Rc = Rm * 100.0;
	const FVector2D MidC = MidM * 100.0;
	// ---- the gate's design: the towns' palisade gate (its frame and leaf pieces on the generator, 951 gates); the leaf's half width from its pieces
	const FRDGateDesign18* Gd = GateDesigns18.FindByPredicate([](const FRDGateDesign18& D) { return D.Id == FName(TEXT("g12")); });
	FBox LeafBox(ForceInit);
	if (Gd)
		for (int32 K = 0; K < Gd->Leaf.Num(); ++K)
			if (const FRDPiece* Lp = Piece(Gd->Leaf[K]); Lp && Lp->Mesh)
				LeafBox += Lp->Mesh->GetBoundingBox().TransformBy(Lp->Adjust * (Gd->LeafXf.IsValidIndex(K) ? Gd->LeafXf[K] : FTransform::Identity));
	const float Hl = LeafBox.IsValid ? FMath::Max(FMath::Abs((float)LeafBox.Min.Y), FMath::Abs((float)LeafBox.Max.Y)) : 206.f;
	// (the logs end 5 cm past the leaf's edge, between the frame's posts (g12's at 202 to 233 cm): a 25 cm slit stood between the leaf's box and
	// the logs' at Hl + 25 in the first reckoning)
	const float Wg = Hl + 5.f;
	// ---- where the roads (the village's ways, a track, a major road passing) cross the ring: a gate at each, two closer than two gates and 6 m one
	TArray<double> Cross; TArray<int32> CrossRoad;
	{
		const FBox2D Bx(MidM - FVector2D(Rm + 10.0), MidM + FVector2D(Rm + 10.0));
		TArray<int32> Rs; Wild->RoadsIn(Bx, true, Rs); Wild->RoadsIn(Bx, false, Rs);
		TSet<int32> Seen;
		for (const int32 Ri : Rs)
		{
			if (!Wild->Roads.IsValidIndex(Ri) || Seen.Contains(Ri)) continue;
			Seen.Add(Ri);
			const TArray<FVector2D>& Pt = Wild->Roads[Ri].P;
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
					Cross.Add(FMath::Atan2(Q.Y - MidM.Y, Q.X - MidM.X)); CrossRoad.Add(Ri);
				}
			}
		}
	}
	// (no road crosses: one gate toward the nearest road within 3 km, else the village's own way)
	if (Cross.Num() == 0)
	{
		int32 Ri = -1, Sg = -1; double Tt = 0.0; FVector2D At;
		const bool bRoad = Wild->NearestRoadPoint(MidM, 3000.0, false, Ri, Sg, Tt, At);
		Cross.Add(bRoad ? FMath::Atan2(At.Y - MidM.Y, At.X - MidM.X) : FMath::DegreesToRadians((double)P.Yaw)); CrossRoad.Add(bRoad ? Ri : -1);
	}
	struct FCr { double A; int32 Road; };
	TArray<FCr> Cr;
	for (int32 I = 0; I < Cross.Num(); ++I) Cr.Add({ FMath::UnwindRadians(Cross[I]), CrossRoad[I] });
	Cr.Sort([](const FCr& X, const FCr& Y) { return X.A < Y.A; });
	const double MinSep = (2.0 * Wg + 600.0) / Rc;
	TArray<TArray<FCr>> Groups;
	for (const FCr& X : Cr)
	{
		if (Groups.Num() > 0 && X.A - Groups.Last().Last().A < MinSep) Groups.Last().Add(X);
		else Groups.Add({ X });
	}
	// (across the -180 / 180 seam: the last group joins the first, its angles a turn less)
	if (Groups.Num() > 1 && Groups[0][0].A + 2.0 * PI - Groups.Last().Last().A < MinSep)
	{
		for (FCr X : Groups.Last()) { X.A -= 2.0 * PI; Groups[0].Insert(X, 0); }
		Groups.Pop();
	}
	struct FG { double A; int32 Road; };
	TArray<FG> Gates;
	for (const TArray<FCr>& Gr : Groups)
	{
		double S = 0.0; for (const FCr& X : Gr) S += X.A;
		Gates.Add({ S / Gr.Num(), Gr[0].Road });
	}
	Gates.Sort([](const FG& X, const FG& Y) { return X.A < Y.A; });
	// ---- the record (a chunk laid again lays it again)
	FPalisade22 Rec;
	Rec.Village = P.Id; Rec.Name = P.Name; Rec.MidM = MidM; Rec.RingM = (float)Rm; Rec.TerraceRM = (float)T.R; Rec.Chunk = C;
	Rec.Mesh = LogM->GetName(); Rec.PieceLen = LogLen; Rec.PieceH = RDL22fWallH;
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
	auto LayArc = [&](double A0, double A1)
	{
		const double Len = (A1 - A0) * Rc;
		if (Len < 100.0) { Rec.Gaps.Add(FString::Printf(TEXT("gap|%.2f|%.2f|short"), FMath::RadiansToDegrees(A0), FMath::RadiansToDegrees(A1))); return; }
		// (each log's middle on the ring, the first's and last's ends at the arc's ends; a stretch shorter than a log one log drawn in to it)
		int32 N = 1; double C0 = (A0 + A1) * 0.5, C1 = C0; float Kl = 1.f;
		if (Len <= LogLen) Kl = (float)(Len / LogLen);
		else
		{
			C0 = A0 + 0.5 * LogLen / Rc; C1 = A1 - 0.5 * LogLen / Rc;
			N = FMath::CeilToInt((C1 - C0) * Rc / ((1.f - RDL22fOverlap) * LogLen)) + 1;
		}
		const FVector Sc = bAlongY ? FVector(S0, S0 * Kl, S0) : FVector(S0 * Kl, S0, S0);
		double WetFrom = 1e9;
		for (int32 I = 0; I < N; ++I)
		{
			const double A = N == 1 ? C0 : C0 + (C1 - C0) * I / (N - 1);
			const FVector2D Pc = MidC + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Rc;
			// (no log in water 30 cm deep or more: the ring is open there, and says so)
			FRDWSample S; Wild->Sample(Pc.X / 100.0, Pc.Y / 100.0, S, false);
			if (S.WaterKind != 0 && S.Water > S.H + 0.3f) { WetFrom = FMath::Min(WetFrom, A); continue; }
			if (WetFrom < 1e8) { Rec.Gaps.Add(FString::Printf(TEXT("gap|%.2f|%.2f|water"), FMath::RadiansToDegrees(WetFrom), FMath::RadiansToDegrees(A))); WetFrom = 1e9; }
			const float TanDeg = (float)FMath::RadiansToDegrees(A) + 90.f;
			FTransform Xf, Cx;
			RDL22fBoxPlace(this, Lb, Pc, bAlongY ? TanDeg - 90.f : TanDeg, Sc, 20.f, 60.f, Xf, Cx);
			Logs->AddInstance(Xf, true);
			Cols->AddInstance(Cx, true);
			++Rec.Pieces;
		}
		if (WetFrom < 1e8) Rec.Gaps.Add(FString::Printf(TEXT("gap|%.2f|%.2f|water"), FMath::RadiansToDegrees(WetFrom), FMath::RadiansToDegrees(C1)));
	};
	for (int32 K = 0; K < Gates.Num(); ++K)
	{
		const double Ga = Gates[K].A, Gb = K + 1 < Gates.Num() ? Gates[K + 1].A : Gates[0].A + 2.0 * PI;
		Rec.Gaps.Add(FString::Printf(TEXT("gap|%.2f|%.2f|gate"), FMath::RadiansToDegrees(Ga - Wg / Rc), FMath::RadiansToDegrees(Ga + Wg / Rc)));
		LayArc(Ga + Wg / Rc, Gb - Wg / Rc);
	}
	// ---- the gates: the design's frame (its posts' hidden colliders among its parts) and its leaf on a pivot at its -Y edge, a chunk door
	// (F: WildDoorInteract swings it away from her); open at first, inward
	TArray<int32> Pool;
	for (int32 I = 0; I < Townsfolk.Num(); ++I) if (Townsfolk[I].Mesh && Townsfolk[I].Town == TEXT("Wild.Militia22")) Pool.Add(I);
	if (Pool.Num() == 0) for (int32 I = 0; I < Townsfolk.Num(); ++I) if (Townsfolk[I].Mesh && Townsfolk[I].Role == ERDTownRole::Militia) Pool.Add(I);
	for (int32 K = 0; K < Gates.Num(); ++K)
	{
		const double A = Gates[K].A;
		const FVector2D Dir(FMath::Cos(A), FMath::Sin(A)), Tg(-Dir.Y, Dir.X);
		const FVector2D Gc = MidC + Dir * Rc;
		// (the frame stands on the lowest ground under its passage and posts)
		float Gz = 1e9f;
		for (const FVector2D& Q : { Gc, Gc + Tg * Wg, Gc - Tg * Wg, Gc + Dir * 150.0, Gc - Dir * 150.0 }) Gz = FMath::Min(Gz, WildGroundZ(FVector(Q.X, Q.Y, 0.0)));
		const float Yaw = (float)FMath::RadiansToDegrees(A);
		const FTransform GateT(FRotator(0.f, Yaw, 0.f), FVector(Gc.X, Gc.Y, Gz));
		FPalisade22::FGate Rg; Rg.At = FVector(Gc.X, Gc.Y, Gz); Rg.Yaw = Yaw; Rg.Half = Hl; Rg.Reach = Wg; Rg.Road = Gates[K].Road; Rg.Design = Gd ? Gd->Id : FName();
		// (the trees and grass of the gate's way taken out, in every chunk laid there)
		for (const auto& Kv : WildChunks)
			if (ARDWildChunk* Cw = Kv.Value; IsValid(Cw) && Cw->Ground)
			{
				const FVector Cl = Cw->GetActorLocation();
				if (FVector::Dist2D(Cl, FVector(Gc.X, Gc.Y, 0.0)) < WildChunkM * 150.f) WildClearRect(Cw, FVector(Gc.X, Gc.Y, Gz), Yaw, FVector2D(600.f, Wg + 150.f));
			}
		if (Gd)
		{
			for (int32 F = 0; F < Gd->Frame.Num(); ++F)
			{
				const FRDPiece* Fp = Piece(Gd->Frame[F]);
				if (!Fp || !Fp->Mesh) continue;
				RDL22fMesh(C, C->Ground.Get(), Fp->Mesh, Fp->Adjust * (Gd->FrameXf.IsValidIndex(F) ? Gd->FrameXf[F] : FTransform::Identity) * GateT, true, Fp->bCollision, Fp->bHidden, Fp->Material, TEXT("RDPalisadeGate22"));
			}
			USceneComponent* Root = NewObject<USceneComponent>(C);
			Root->SetupAttachment(C->Ground.Get());
			Root->RegisterComponent();
			Root->SetWorldTransform(GateT);
			USceneComponent* Pv = NewObject<USceneComponent>(C);
			Pv->SetupAttachment(Root);
			Pv->SetRelativeLocation(FVector(0.f, -Hl, 0.f));
			Pv->RegisterComponent();
			const FTransform Shift(FVector(0.f, Hl, 0.f));
			int32 LeafN = 0;
			for (int32 L = 0; L < Gd->Leaf.Num(); ++L)
				if (const FRDPiece* Lp = Piece(Gd->Leaf[L]); Lp && Lp->Mesh)
					LeafN += RDL22fMesh(C, Pv, Lp->Mesh, Lp->Adjust * (Gd->LeafXf.IsValidIndex(L) ? Gd->LeafXf[L] : FTransform::Identity) * Shift, false, false, false, Lp->Material, TEXT("RDPalisadeGate22")) ? 1 : 0;
			if (LeafN > 0 && LeafBox.IsValid)
			{
				// (one hidden box over the whole leaf, from the ground under the gate to its top: it swings with the leaf and stops her and
				// monsters while it is shut; the leaf's own pieces collide with nothing)
				const float Z0 = FMath::Min(0.f, (float)LeafBox.Min.Z), Z1 = (float)LeafBox.Max.Z;
				const FVector Ct = LeafBox.GetCenter(), Sz = LeafBox.GetSize();
				RDL22fMesh(C, Pv, TerraceCube15, FTransform(FQuat::Identity, FVector(Ct.X, Ct.Y + Hl, (Z0 + Z1) * 0.5f), FVector(FMath::Max((float)Sz.X, 25.f), (float)Sz.Y, Z1 - Z0) / 100.f),
					false, true, true, nullptr, TEXT("RDPalisadeLeaf22"));
				ARDWildChunk::FDoor Dr;
				Dr.Pivot = Pv;
				Dr.At = FVector(Gc.X, Gc.Y, Gz + 100.f);
				Dr.Out = FVector(Dir.X, Dir.Y, 0.f);
				// (the leaf runs along +Y from its hinge, the frame's X outward: the quarter turn that lays it outward (RDWild10.cpp's rule)); open at
				// first it lies inward, so one shutting it from the road outside (where she and the militia stand) is not swept by its 4 m
				Dr.OutYaw = FVector::DotProduct(FRotator(0.f, 90.f, 0.f).RotateVector(FVector(0.f, 1.f, 0.f)), FVector(1.f, 0.f, 0.f)) > 0.f ? 90.f : -90.f;
				Dr.OpenYaw = -Dr.OutYaw;
				Dr.Kind = TEXT("gate");
				Dr.Alpha = Dr.Target = 1.f;
				Pv->SetRelativeRotation(FRotator(0.f, Dr.OpenYaw, 0.f));
				C->Doors.Add(Dr);
				Rg.Pivot = Pv;
			}
		}
		else
		{
			// (no design on the generator: the bandits' gate frame alone (the gap stays open), said in the log)
			FRandomStream Rr((int32)FRDWildWorld::Hash(P.Id, 2209 + K, Wild->Seed));
			TArray<UStaticMesh*> Gm; WildPiecesOf(TEXT("s12_woodgate#"), Gm);
			if (UStaticMesh* Wm = Gm.Num() > 0 ? Gm[Rr.RandRange(0, Gm.Num() - 1)] : nullptr)
				LayRuinPiece(C, Wm, FVector(Gc.X, Gc.Y, 0.0), FRotator(0.f, Yaw + 90.f, 0.f), FVector(550.f / FMath::Max((float)Wm->GetBoundingBox().GetSize().Z, 1.f)), 10.f, false);
			UE_LOG(LogRDList22f, Warning, TEXT("RDPALISADE22 %s: no gate design g12 on the generator (951 gates): gate %d left open"), *P.Name, K);
		}
		// ---- its militia: two, outside, one each side of the way 3.3 m from its middle (the open leaf lies inward), facing out
		FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		for (int32 S = 0; S < 2 && Pool.Num() > 0; ++S)
		{
			const uint32 Hk = FRDWildWorld::Hash(P.Id, 2300 + K * 4 + S, Wild->Seed);
			const int32 D = Pool[(int32)(Hk % (uint32)Pool.Num())];
			const float Sy = S == 0 ? -1.f : 1.f;
			FVector Wp = GateT.TransformPosition(FVector(260.f, Sy * (Hl + 125.f), 0.f));
			for (int32 Tr = 0; Tr < 5; ++Tr)
			{
				const FVector Q = GateT.TransformPosition(FVector(260.f + 60.f * Tr, Sy * (Hl + 125.f + 40.f * Tr), 0.f));
				const float Qz = WildGroundZ(FVector(Q.X, Q.Y, 0.0));
				if (WildSpotFree14(C, FVector(Q.X, Q.Y, Qz + 100.f), 0.f, FVector(35.f, 35.f, 70.f))) { Wp = Q; break; }
			}
			Wp.Z = WildGroundZ(FVector(Wp.X, Wp.Y, 0.0)) + 92.f;
			ARDTownsfolk* Tf = GetWorld()->SpawnActor<ARDTownsfolk>(ARDTownsfolk::StaticClass(), FTransform(FRotator(0.f, Yaw, 0.f), Wp), Sp);
			if (!Tf) continue;
			Tf->Init(this, nullptr, D, Wp, Yaw, 0.f, HashCombine((uint32)P.Id, (uint32)(K * 4 + S) * 7919u + 29u));
			Tf->SetTitle(FString::Printf(TEXT("%s of %s"), *Tf->Title, *P.Name));
			for (const FString& L : Townsfolk[D].Lines) Tf->OwnLines.Add(L.Replace(TEXT("{village}"), *P.Name));
			Tf->bMilitia22 = true; Tf->Militia22Mid = MidC; Tf->Militia22Ring = (float)Rc; Tf->Militia22Slot = S; Tf->Militia22Gate = K;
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
	UE_LOG(LogRDList22f, Log, TEXT("RDPALISADE22 %s: ring %.0f m (terraces %.0f m), %d logs of %s (%.0f cm), %d gates, %d militia"), *P.Name, Rm, T.R, Rec.Pieces, *Rec.Mesh, LogLen, Rec.Gates.Num(), Rec.Militia.Num());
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
	// "palisade|<village>|<name>|<mid x m>|<mid y m>|<ring m>|<terraces R m>|<logs>|<gates>|<log mesh>|<log length cm>|<height cm>|<militia>",
	// "gate|<k>|<x>|<y>|<z>|<yaw>|<leaf half cm>|<logs' end cm>|<alpha>|<target>|<design>|<road>", "gap|<from deg>|<to deg>|<gate|water|short>",
	// "militia|<gate>|<slot>|<title>|<body>|<x>|<y>|<z>|<post x>|<post y>|<fighting>|<fights>|<strikes>|<hits>|<dead>|<lantern>|<sword>|<ticking>|<health>"
	TArray<FString> Out;
	const FPalisade22* X = NearestPalisade22(AtM, Km);
	if (!X) return Out;
	Out.Add(FString::Printf(TEXT("palisade|%d|%s|%.1f|%.1f|%.1f|%.1f|%d|%d|%s|%.0f|%.0f|%d"), X->Village, *X->Name, X->MidM.X, X->MidM.Y, X->RingM, X->TerraceRM, X->Pieces, X->Gates.Num(),
		*X->Mesh, X->PieceLen, X->PieceH, X->Militia.Num()));
	const ARDWildChunk* C = X->Chunk.Get();
	for (int32 K = 0; K < X->Gates.Num(); ++K)
	{
		const FPalisade22::FGate& G = X->Gates[K];
		const ARDWildChunk::FDoor* D = C && G.Pivot.IsValid() ? C->Doors.FindByPredicate([&G](const ARDWildChunk::FDoor& Dd) { return Dd.Pivot == G.Pivot; }) : nullptr;
		Out.Add(FString::Printf(TEXT("gate|%d|%.0f|%.0f|%.0f|%.1f|%.0f|%.0f|%.2f|%.0f|%s|%d"), K, G.At.X, G.At.Y, G.At.Z, G.Yaw, G.Half, G.Reach, D ? D->Alpha : -1.f, D ? D->Target : -1.f,
			*G.Design.ToString(), G.Road));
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
	ARDWildChunk* C = X ? X->Chunk.Get() : nullptr;
	if (!C || !X->Gates.IsValidIndex(Gate) || !X->Gates[Gate].Pivot.IsValid()) return false;
	ARDWildChunk::FDoor* D = C->Doors.FindByPredicate([&](const ARDWildChunk::FDoor& Dd) { return Dd.Pivot == X->Gates[Gate].Pivot; });
	if (!D) return false;
	if (bOpen && D->Target < 0.5f && D->Alpha < 0.05f) D->OpenYaw = -D->OutYaw;          // (inward, as laid)
	D->Target = bOpen ? 1.f : 0.f;
	return true;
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
	// (one that struck it just now, wherever it stands)
	if (ARDMonster* By = Cast<ARDMonster>(WildFleeFrom14.Get()); By && !By->IsDead() && !By->IsAlly() && Now < WildFleeUntil14) return By;
	const FVector L = GetActorLocation();
	ARDMonster* Best = nullptr; float BestD = 1e12f;
	for (ARDMonster* Mo : Gen->GetMonsters())
	{
		if (!IsValid(Mo) || Mo->IsDead() || Mo->IsAlly() || Mo->bCaged || Mo->IsPeaceful18()) continue;
		const FVector M = Mo->GetActorLocation();
		if (FMath::Abs(M.Z - L.Z) > 600.f || !RDL22fInWatch(this, M, 1.f)) continue;
		const float D = FVector::Dist2D(M, L);
		if (D < BestD) { Best = Mo; BestD = D; }
	}
	if (Best) return Best;
	// (the call to arms: a militiaman of the village fighting within TownGuardCall brings it, as the town's guards (the first test's
	// militiawoman fought a rat alone for 40 s))
	for (const TWeakObjectPtr<ARDTownsfolk>& W : Gen->FightingGuards)
	{
		const ARDTownsfolk* O = W.Get();
		if (!O || O == this || !O->bMilitia22 || !O->IsFighting() || FVector::Dist2D(O->GetActorLocation(), L) > Gen->TownGuardCall) continue;
		ARDMonster* F = O->GuardFoe.Get();
		if (F && !F->IsDead() && RDL22fInWatch(this, F->GetActorLocation(), 1.25f)) return F;
	}
	return nullptr;
}

bool ARDTownsfolk::TickMilitia22(float Dt, float Now)
{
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
		// (struck by her, it runs (TickWild14's); else back to its post, straight over the ground)
		if (Now < WildFleeUntil14 || Now < WildCowerUntil14) return false;
		FVector Dp = Post - GetActorLocation(); Dp.Z = 0.f;
		if (Dp.Size() > 50.f && FaceUntil < Now)
		{
			const bool bMoved = StepOnGround14(Dp.GetSafeNormal(), Speed, Dt);
			Militia22Stuck = bMoved ? 0.f : Militia22Stuck + Dt;
			// (walled in on its way back for 3 s: put at its post)
			if (Militia22Stuck > 3.f) { SetActorLocation(Post, false); Militia22Stuck = 0.f; }
			SetClip(true);
			return true;
		}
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
		GuardSwingT += Dt;
		Face(Dv, 360.f);
		if (!bGuardHitDone && GuardSwingT >= GuardSwingHit)
		{
			bGuardHitDone = true;
			if (Gap < 160.f && FVector::DotProduct(Dv.GetSafeNormal(), GetActorForwardVector()) > 0.3f)
			{
				const float Dmg = FMath::Max(Foe->GetMaxHealth() * Gen->TownGuardBlowShare, 1.f);
				++GuardHits; GuardDamageDone += Dmg;
				Foe->ApplyDamage(Dmg, this);
				Gen->AddHitText(Fl + FVector(0, 0, Foe->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()), Dmg, false);
			}
		}
		if (GuardSwingT >= GuardSwingLen) { GuardSwingT = -1.f; GuardReadyAt = Now + 0.25f; CurAnim = nullptr; }
		return true;
	}
	if (Gap < 110.f)
	{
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
	// (on its way: straight at it, round what stands between as a wild person steps (StepOnGround14))
	const float Run = FMath::Max(Gen->TownGuardRunSpeed, 100.f);
	StepOnGround14(Dv.GetSafeNormal(), Run, Dt);
	if (UAnimationAsset* Rc = WorkClip(TEXT("Run"))) PlayAnim(Rc, 1.f);
	else if (WalkAnim) PlayAnim(WalkAnim, FMath::Clamp(Run / FMath::Max(ClipSpeed, 10.f), 0.8f, 2.4f));
	return true;
}
