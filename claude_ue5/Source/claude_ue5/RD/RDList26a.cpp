// The user's list of 2026-12-09 (docs/improvements26.txt; the plan docs/improvements26_plan.md), PR 1: the dungeon's four fixes.
//   "the healing fountain is sometimes missing": a fountain room whose quadrants all refused the fountain (a shaped room's floor, a small
//   room with no quadrant) lays it on the room's free spot nearest its middle off the lanes, at 1, 0.85 or 0.7 of its size; a room that
//   still takes none is given back the kind it had before AssignSpecialRooms made it special, and furnished as that from a stream of its
//   own (RDFOUNTAIN26 in the log). The draws the fountain room would have taken from the room's stream are taken all the same, so the
//   rooms after it are laid as before. rd.Fountain26 0: the room left without its fountain, as before.
//   "the treasury's lanterns float in the air": the crystal and its light were laid at a pedestal's height whether the pedestal was laid
//   or refused. Now only on a laid pedestal, at its top read from its mesh (rd.Treasury26). The treasury's other furnishing is checked
//   already: its walls' things (FurnishWalls) are laid only where their own piece was laid.
//   "the crusher's block can be walked through": once it lands it is solid (a hidden box over it that blocks her and the monsters, not the
//   camera); whoever stands under it is first pushed out to its nearest free side; a spent crusher's block is laid down again when its set
//   is built again (rd.Crusher26).
//   "a weapon with a slash broken down at the anvil loses the slash": a weapon with a slash on it is refused ("take the slash off first"),
//   the anvil's break-all passes it by, the anvil's list marks it; RemoveSlash takes it off as before (rd.SlashKeep26 0: broken down with
//   the slash back in her pack, as before).
// No draw of the plan's or the section's streams is added: the layouts stay as they were.
#include "RD/RDSection.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDCombat.h"
#include "RD/RDList34.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/CollisionProfile.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList26a, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDFountain26(TEXT("rd.Fountain26"), 1, TEXT("A fountain room whose quadrants refuse the fountain lays it on its nearest free spot (smaller if need be), or is given back its kind (1); or is left without one as before (0). Read as a set is furnished"));
	TAutoConsoleVariable<int32> CVarRDTreasury26(TEXT("rd.Treasury26"), 1, TEXT("A treasury's crystal and light only on a pedestal laid, at its top (1); or at a pedestal's height whether laid or not, as before (0). Read as a set is furnished"));
	TAutoConsoleVariable<int32> CVarRDCrusher26(TEXT("rd.Crusher26"), 1, TEXT("A crusher's block is solid once it lands and is laid again with its set (1); or is passed through and gone when the set is built again, as before (0)"));
	TAutoConsoleVariable<int32> CVarRDSlashKeep26(TEXT("rd.SlashKeep26"), 1, TEXT("A weapon with a slash on it is not broken down at the anvil until the slash is taken off (1); or is, the slash back in her pack, as before (0)"));
	const FName RDL26aBlock(TEXT("RDCrusherBlock26"));
	const FName RDL26aCol(TEXT("RDCrusher26"));
	const FName RDL26aInteractive(TEXT("RDInteractive"));

	/** every instance of a mesh among the actor's instanced components (world transforms) */
	void RDL26aInstances(const AActor* A, const UStaticMesh* M, TArray<FTransform>& Out)
	{
		Out.Reset();
		if (!A || !M) return;
		TArray<UInstancedStaticMeshComponent*> Comps; A->GetComponents<UInstancedStaticMeshComponent>(Comps);
		for (const UInstancedStaticMeshComponent* C : Comps)
		{
			if (!C || C->GetStaticMesh() != M) continue;
			for (int32 I = 0; I < C->GetInstanceCount(); ++I) { FTransform X; if (C->GetInstanceTransform(I, X, true)) Out.Add(X); }
		}
	}

	FString RDL26aKindName(ERDRoomKind K)
	{
		const UEnum* E = StaticEnum<ERDRoomKind>();
		return E ? E->GetNameStringByValue((int64)K) : FString::FromInt((int32)K);
	}

	bool RDL26aIsFountain(ERDRoomKind K)
	{
		return K == ERDRoomKind::HealFountain || K == ERDRoomKind::SpeedFountain || K == ERDRoomKind::ManaFountain || K == ERDRoomKind::Shrine;
	}
}

bool RDFountain26On() { return CVarRDFountain26.GetValueOnGameThread() != 0; }
bool RDTreasury26On() { return CVarRDTreasury26.GetValueOnGameThread() != 0; }
bool RDCrusher26On() { return CVarRDCrusher26.GetValueOnGameThread() != 0; }
bool RDSlashKeep26On() { return CVarRDSlashKeep26.GetValueOnGameThread() != 0; }

// ================================================================================================ the fountain
float ARDSection::PieceTop26(FName Name, float Fallback) const
{
	const FRDPiece* P = Pc(Name);
	if (!P) return Fallback;
	if (P->Mesh) return (float)P->Mesh->GetBoundingBox().TransformBy(P->Adjust).Max.Z;
	return P->Size.Z;
}

bool ARDSection::FountainAnywhere26(int32 RI, FName Main, FVector& OutAt, float& OutScale)
{
	const FRDPiece* Mp = Pc(Main);
	if (!Mp || !Rooms.IsValidIndex(RI) || !Generator) return false;
	const FRoom& Rm = Rooms[RI];
	const float S = Generator->TileSize;
	const FBox2D B = RoomBox(Rm);
	const FVector Ctr(B.GetCenter(), GetActorLocation().Z);
	const FVector Lc = TileWorld(Rm.Lane);
	// (the room's free tiles, nearest its middle first; ties by place, so every build takes the same)
	TArray<FIntPoint> Tiles;
	for (int32 X = Rm.Min.X; X < Rm.Max.X; ++X)
		for (int32 Y = Rm.Min.Y; Y < Rm.Max.Y; ++Y)
		{
			const FIntPoint T(X, Y);
			if (In(T) && Type[Idx(T)] == 1 && Owner[Idx(T)] == RI && !Blocked[Idx(T)]) Tiles.Add(T);
		}
	Tiles.Sort([&](const FIntPoint& A, const FIntPoint& Bt)
	{
		const double Da = FVector::DistSquared2D(TileWorld(A), Ctr), Db = FVector::DistSquared2D(TileWorld(Bt), Ctr);
		if (FMath::Abs(Da - Db) > 1.0) return Da < Db;
		return A.X != Bt.X ? A.X < Bt.X : A.Y < Bt.Y;
	});
	for (const float Sc : { 1.f, 0.85f, 0.7f })
		for (const FIntPoint& T : Tiles)
		{
			const FVector P = TileWorld(T);
			const FVector To = (Ctr - P) * FVector(1, 1, 0);
			const float Yaw = To.SizeSquared() > 1.f ? To.Rotation().Yaw : 0.f;
			FVector Fc; FVector2D Fs; float Front;
			FootOf(Mp, FTransform(FRotator(0, Yaw, 0), P, FVector(Sc)), Fc, Fs, Front);
			// (off the lanes, the door lines, with its whole footprint: its box across the world's axes kept 15 cm off the lane tiles)
			const float Cy = FMath::Abs(FMath::Cos(FMath::DegreesToRadians(Yaw))), Sy = FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Yaw)));
			const float Hx = 0.5f * (Fs.X * Cy + Fs.Y * Sy), Hy = 0.5f * (Fs.X * Sy + Fs.Y * Cy);
			if (FMath::Abs(Fc.X - Lc.X) <= S * 0.5f + Hx + 15.f || FMath::Abs(Fc.Y - Lc.Y) <= S * 0.5f + Hy + 15.f) continue;
			// (on the room's own floor, on no tile another thing blocks)
			if (!OnRoomFloor(Fc, Yaw, Fs, RI)) continue;
			bool bFree = true;
			const FRotator Rt(0, Yaw, 0);
			const FVector2D Hh = Fs * 0.5f - FVector2D(12.f);
			for (const FVector2D& C : { FVector2D(0, 0), FVector2D(-Hh.X, -Hh.Y), FVector2D(Hh.X, -Hh.Y), FVector2D(Hh.X, Hh.Y), FVector2D(-Hh.X, Hh.Y) })
			{
				const FIntPoint Tc = WorldToLocal(Fc + Rt.RotateVector(FVector(C.X, C.Y, 0)));
				if (!In(Tc) || Blocked[Idx(Tc)]) { bFree = false; break; }
			}
			if (!bFree) continue;
			// (and on no other footprint: AddPiece refuses one)
			if (!AddPieceAt(Main, P, Yaw, Sc)) continue;
			if (Mp->bCollision) MarkBlocked(P, Yaw, FVector2D(Mp->Size.X, Mp->Size.Y) * Sc);
			OutAt = P; OutScale = Sc;
			return true;
		}
	return false;
}

bool ARDSection::FountainAfterQuads26(FRandomStream& R, int32 RI, FName Main, const FVector& At, bool bLaid)
{
	if (!Rooms.IsValidIndex(RI) || !Generator) return false;
	FFountain26 Rec; Rec.Room = RI; Rec.At = At;
	if (bLaid) { Rec.How = TEXT("quad"); Fountain26.Add(Rec); return false; }
	if (!RDFountain26On()) { Rec.How = TEXT("none"); Fountain26.Add(Rec); return false; }
	const ERDRoomKind K = Rooms[RI].Kind;
	FVector P; float Sc = 1.f;
	if (FountainAnywhere26(RI, Main, P, Sc))
	{
		FFixture Fx; Fx.Kind = K; Fx.At = P; Fx.Room = RI;
		Fixtures.Add(Fx);
		const FRDPiece* Mp = Pc(Main);
		const FLinearColor Glow = K == ERDRoomKind::HealFountain ? FLinearColor(1.f, 0.35f, 0.3f) : K == ERDRoomKind::SpeedFountain ? FLinearColor(0.45f, 1.f, 0.4f) : FLinearColor(0.35f, 0.55f, 1.f);
		AddLight(P + FVector(0, 0, FMath::Min((Mp ? Mp->Size.Z * Sc : 120.f) + 120.f, Generator->RoomHeight - 60.f)), Glow, 90.f, 900.f, false, 0.05f);
		Rec.How = TEXT("tile"); Rec.At = P; Rec.Scale = Sc; Fountain26.Add(Rec);
		return false;
	}
	// ---- nowhere: the room given back its kind. First the draws the fountain room takes from R after its fountain (Furnish's fountain
	// case and what follows the switch), so the rooms after it are laid as before
	const FRoom& Rm = Rooms[RI];
	const FBox2D B = RoomBox(Rm);
	const float Z0 = GetActorLocation().Z;
	for (const FVector& Cn : { FVector(B.Min.X + 150, B.Min.Y + 150, Z0), FVector(B.Max.X - 150, B.Max.Y - 150, Z0) })
		if (LaneFree(Rm, Cn, 60.f)) R.FRandRange(0, 360);          // (the candles' turn)
	for (int32 D = 0; D < 2; ++D)
	{
		// (the debris; its two coordinates drawn one after the other as the original's are)
		const float X = R.FRandRange(B.Min.X + 80, B.Max.X - 80);
		const float Y = R.FRandRange(B.Min.Y + 80, B.Max.Y - 80);
		if (LaneFree(Rm, FVector(X, Y, 0), 40.f)) R.FRandRange(0, 360);
	}
	if (!IsOpenTheme27())
	{
		// (LightRoom's default kind: a torch every 900 cm, twice that in a town; two draws a torch)
		const float Spacing = Generator->bTown ? 1800.f : 900.f;
		for (int32 Side = 0; Side < 4; ++Side)
			for (int32 Ns = WallSlots(Rm, Side, Spacing, 40.f, 140.f).Num(); Ns > 0; --Ns) { R.FRandRange(0.8f, 1.2f); R.FRand(); }
	}
	ERDRoomKind Old = Rm.KindBefore26;
	if (RDL26aIsFountain(Old)) Old = ERDRoomKind::Junction;
	UE_LOG(LogRDList26a, Log, TEXT("RDFOUNTAIN26 set (%d,%d) room %d: no spot takes the %s; given back its kind %s%s"), Coord.X, Coord.Y, RI,
		*RDL26aKindName(K), *RDL26aKindName(Old), bBuildStatic ? TEXT("") : TEXT(" (not drawn)"));
	Rec.How = TEXT("reverted"); Fountain26.Add(Rec);
	Rooms[RI].Kind = Old;
	FRandomStream Rh((int32)HashCombine((uint32)Seed ^ 0x26F0u, (uint32)RI));
	Furnish(Rh, RI);
	return true;
}

TArray<FString> ARDSection::GetFountain26Lines() const
{
	TArray<FString> Out;
	const FRDPiece* Fp = Pc(TEXT("Fountain"));
	TArray<FTransform> Fx; RDL26aInstances(this, Fp ? Fp->Mesh.Get() : nullptr, Fx);
	for (const FFountain26& F : Fountain26)
	{
		if (!Rooms.IsValidIndex(F.Room)) continue;
		int32 Meshes = 0, Fixes = 0;
		for (const FTransform& X : Fx) if (RoomAt(X.GetLocation()) == F.Room) ++Meshes;
		for (const FFixture& Fi : Fixtures) if (Fi.Room == F.Room) ++Fixes;
		Out.Add(FString::Printf(TEXT("fountain26|%d|%s|%s|%.1f|%.1f|%.1f|%.2f|%d|%d|%s"), F.Room, *GetRoomKind(F.Room), *F.How, F.At.X, F.At.Y, F.At.Z, F.Scale,
			Meshes, Fixes, *RDL26aKindName(Rooms[F.Room].KindBefore26)));
	}
	return Out;
}

// ================================================================================================ the treasury
TArray<FString> ARDSection::GetTreasury26Lines() const
{
	TArray<FString> Out;
	const FRDPiece* Pp = Pc(TEXT("Pedestal"));
	const FRDPiece* Cp = Pc(TEXT("Crystal"));
	if (!Pp || !Cp || !Pp->Mesh || !Cp->Mesh) { Out.Add(TEXT("error26|no pedestal or crystal piece")); return Out; }
	TArray<FTransform> Peds, Crys; RDL26aInstances(this, Pp->Mesh, Peds); RDL26aInstances(this, Cp->Mesh, Crys);
	const FBox PBox = Pp->Mesh->GetBoundingBox(), CBox = Cp->Mesh->GetBoundingBox();
	TArray<UPointLightComponent*> Lights; GetComponents<UPointLightComponent>(Lights);
	const FLinearColor Blue(0.55f, 0.6f, 1.f);
	for (int32 RI = 0; RI < Rooms.Num(); ++RI)
	{
		if (Rooms[RI].Kind != ERDRoomKind::Treasury) continue;
		// (the pedestals of the room: the middle of their drawn box (a piece's pivot is not its middle: 126 cm off), their top)
		TArray<FVector> PedAt;
		for (const FTransform& X : Peds) if (RoomAt(X.GetLocation()) == RI) { const FBox Wb = PBox.TransformBy(X); PedAt.Add(FVector(Wb.GetCenter().X, Wb.GetCenter().Y, Wb.Max.Z)); }
		auto Nearest = [&](const FVector& P, float& OutD) -> int32
		{
			int32 Best = -1; OutD = 1e9f;
			for (int32 K = 0; K < PedAt.Num(); ++K) { const float D = FVector::Dist2D(P, PedAt[K]); if (D < OutD) { OutD = D; Best = K; } }
			return Best;
		};
		int32 NC = 0, NL = 0;
		for (const FTransform& X : Crys)
		{
			if (RoomAt(X.GetLocation()) != RI) continue;
			++NC;
			const FBox Wb = CBox.TransformBy(X);
			float D; const int32 K = Nearest(X.GetLocation(), D);
			// (a line down from under the crystal: what it meets)
			FHitResult Hit; FCollisionQueryParams Q(SCENE_QUERY_STAT(RDTreasury26), true);
			const FVector From(X.GetLocation().X, X.GetLocation().Y, Wb.Min.Z - 1.f);
			const bool bHit = GetWorld() && GetWorld()->LineTraceSingleByChannel(Hit, From, From - FVector(0, 0, 600.f), ECC_Visibility, Q);
			const UInstancedStaticMeshComponent* Hc = bHit ? Cast<UInstancedStaticMeshComponent>(Hit.GetComponent()) : nullptr;
			const bool bOnPed = Hc && Hc->GetStaticMesh() == Pp->Mesh;
			Out.Add(FString::Printf(TEXT("crystal26|%d|%.1f|%.1f|%.1f|%.1f|%.1f|%.1f|%.1f|%d"), RI, X.GetLocation().X, X.GetLocation().Y, Wb.Min.Z,
				K >= 0 ? D : -1.f, K >= 0 ? PedAt[K].Z : 0.f, K >= 0 ? Wb.Min.Z - PedAt[K].Z : 9999.f, bHit ? Hit.ImpactPoint.Z : -99999.f, bOnPed ? 1 : 0));
		}
		for (const UPointLightComponent* L : Lights)
		{
			if (!L || RoomAt(L->GetComponentLocation()) != RI) continue;
			const FLinearColor C = L->GetLightColor();
			if (FMath::Abs(C.R - Blue.R) > 0.04f || FMath::Abs(C.G - Blue.G) > 0.04f || FMath::Abs(C.B - Blue.B) > 0.04f) continue;
			++NL;
			const FVector P = L->GetComponentLocation();
			float D; const int32 K = Nearest(P, D);
			Out.Add(FString::Printf(TEXT("light26|%d|%.1f|%.1f|%.1f|%.1f|%.1f"), RI, P.X, P.Y, P.Z, K >= 0 ? D : -1.f, K >= 0 ? P.Z - PedAt[K].Z : 9999.f));
		}
		const int32* Qn = TreasuryQuads26.Find(RI);
		Out.Insert(FString::Printf(TEXT("room26|%d|%d|%d|%d|%d"), RI, Qn ? *Qn : -1, PedAt.Num(), NC, NL), 0);
	}
	return Out;
}

// ================================================================================================ the crusher
void ARDSection::CrusherSolid26(int32 I, UStaticMeshComponent* Block, bool bRelay)
{
	if (!RDCrusher26On() || !Block || !Generator || !TrapList.IsValidIndex(I)) return;
	UStaticMesh* M = Block->GetStaticMesh();
	UWorld* W = GetWorld();
	if (!M || !W) return;
	Block->ComponentTags.AddUnique(RDL26aBlock);
	CrusherLow34(I, Block);          // (list 34: in a hallway it can be stepped over)
	const FBox LB = M->GetBoundingBox();
	const FTransform Xf = Block->GetComponentTransform();
	const FVector Half = LB.GetExtent() * Xf.GetScale3D().GetAbs();
	const FVector Mid = Xf.TransformPosition(LB.GetCenter());
	const FQuat Q = Xf.GetRotation();
	// (whoever stands under it, out to its nearest free side first: she, a monster, an ally)
	FString Pushed;
	for (TActorIterator<ACharacter> It(W); It; ++It)
	{
		ACharacter* Ch = *It;
		const UCapsuleComponent* Cap = Ch ? Ch->GetCapsuleComponent() : nullptr;
		if (!Cap) continue;
		const float Rad = Cap->GetScaledCapsuleRadius(), HH = Cap->GetScaledCapsuleHalfHeight();
		const FVector L = Ch->GetActorLocation();
		const FVector Lo = Q.UnrotateVector(L - Mid);
		if (FMath::Abs(Lo.X) >= Half.X + Rad || FMath::Abs(Lo.Y) >= Half.Y + Rad || FMath::Abs(Lo.Z) >= Half.Z + HH) continue;
		struct FWay { FVector At; float D; };
		TArray<FWay> Ways;
		for (int32 Ax = 0; Ax < 2; ++Ax)
			for (int32 Sg = -1; Sg <= 1; Sg += 2)
			{
				FVector Np = Lo;
				if (Ax == 0) Np.X = Sg * (Half.X + Rad + 15.f); else Np.Y = Sg * (Half.Y + Rad + 15.f);
				FVector Wp = Mid + Q.RotateVector(FVector(Np.X, Np.Y, 0.f)); Wp.Z = L.Z;
				Ways.Add({ Wp, (float)FVector::Dist2D(Wp, L) });
			}
		Ways.Sort([](const FWay& A, const FWay& Bw) { return A.D < Bw.D; });
		FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDCrusher26), false, Ch);
		bool bOut = false;
		for (const FWay& Wy : Ways)
		{
			if (const FIntPoint Wt = WorldToLocal(Wy.At); !IsWalkable(Wt) && !(RDWayOut34() && Wt == WorldToLocal(Mid))) continue;          // (its own tile, just marked as no way, still holds whoever stood under it)
			if (W->OverlapBlockingTestByChannel(Wy.At, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Rad, HH), Qp)) continue;
			Ch->SetActorLocation(Wy.At, false, nullptr, ETeleportType::TeleportPhysics);
			if (UCharacterMovementComponent* Mv = Ch->GetCharacterMovement()) Mv->StopMovementImmediately();
			Pushed += FString::Printf(TEXT("%s%s:%.0f"), Pushed.IsEmpty() ? TEXT("") : TEXT(","), *Ch->GetName(), Wy.D);
			bOut = true;
			break;
		}
		if (!bOut) Pushed += FString::Printf(TEXT("%s%s:stuck"), Pushed.IsEmpty() ? TEXT("") : TEXT(","), *Ch->GetName());
	}
	CrusherPush26.Add(I, Pushed);
	// (then the box: it blocks her and the monsters, not the camera)
	UBoxComponent* Bx = NewObject<UBoxComponent>(this);
	Bx->ComponentTags.Add(RDL26aInteractive); Bx->ComponentTags.Add(RDL26aCol);
	Bx->SetMobility(EComponentMobility::Movable);
	Bx->SetupAttachment(RootComponent);
	Bx->SetBoxExtent(Half, false);
	Bx->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Bx->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Bx->SetHiddenInGame(true);
	Bx->SetCanEverAffectNavigation(false);
	Bx->RegisterComponent();
	Bx->SetWorldLocationAndRotation(Mid, Q);
	TrapList[I].Comps.Add(Bx);
	UE_LOG(LogRDList26a, Log, TEXT("RDCRUSHER26 set (%d,%d) trap %d: the block %s at (%.0f, %.0f, %.0f), half (%.0f, %.0f, %.0f)%s%s"), Coord.X, Coord.Y, I,
		bRelay ? TEXT("laid again") : TEXT("landed"), Mid.X, Mid.Y, Mid.Z, Half.X, Half.Y, Half.Z, Pushed.IsEmpty() ? TEXT("") : TEXT("; pushed out "), *Pushed);
}

void ARDSection::CrusherRelay26(int32 I)
{
	if (!RDCrusher26On() || !Generator || !TrapList.IsValidIndex(I)) return;
	FTrapInst& T = TrapList[I];
	if (!Generator->Traps.IsValidIndex(T.Def)) return;
	const FRDTrapDef& D = Generator->Traps[T.Def];
	if (D.Kind != ERDTrapKind::Crusher || T.State != 2) return;
	for (const TWeakObjectPtr<USceneComponent>& C : T.Comps) if (C.IsValid() && C->ComponentHasTag(RDL26aBlock)) return;
	UStaticMesh* Mesh = D.Missile ? D.Missile.Get() : D.Mesh.Get();
	if (!Mesh) return;
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->ComponentTags.Add(RDL26aInteractive);
	C->SetMobility(EComponentMobility::Movable);
	C->SetStaticMesh(Mesh);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetupAttachment(RootComponent);
	C->RegisterComponent();
	C->SetWorldTransform(D.MissileTransform * FTransform(FRotator(0, T.Yaw, 0), T.At));          // (down where it fell: on the trap's place)
	T.Comps.Add(C);
	CrusherSolid26(I, C, true);
}

TArray<FString> ARDSection::GetCrusher26Lines() const
{
	TArray<FString> Out;
	if (!Generator) return Out;
	for (int32 I = 0; I < TrapList.Num(); ++I)
	{
		const FTrapInst& T = TrapList[I];
		if (!Generator->Traps.IsValidIndex(T.Def) || Generator->Traps[T.Def].Kind != ERDTrapKind::Crusher) continue;
		const UStaticMeshComponent* Blk = nullptr; const UBoxComponent* Bx = nullptr;
		for (const TWeakObjectPtr<USceneComponent>& C : T.Comps)
		{
			if (!C.IsValid()) continue;
			if (C->ComponentHasTag(RDL26aBlock)) Blk = Cast<UStaticMeshComponent>(C.Get());
			if (C->ComponentHasTag(RDL26aCol)) Bx = Cast<UBoxComponent>(C.Get());
		}
		const FVector Bp = Bx ? Bx->GetComponentLocation() : Blk ? Blk->GetComponentLocation() : FVector::ZeroVector;
		const FVector Bh = Bx ? Bx->GetScaledBoxExtent() : FVector::ZeroVector;
		const float By = Bx ? Bx->GetComponentRotation().Yaw : 0.f;
		const bool bCol = Bx && Bx->IsCollisionEnabled() && Bx->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block;
		const FString* Pu = CrusherPush26.Find(I);
		Out.Add(FString::Printf(TEXT("crusher26|%d|%d|%.1f|%.1f|%.1f|%d|%.1f|%.1f|%.1f|%.1f|%.1f|%.1f|%.1f|%d|%s"), I, T.State, T.At.X, T.At.Y, T.At.Z, Blk ? 1 : 0,
			Bp.X, Bp.Y, Bp.Z, Bh.X, Bh.Y, Bh.Z, By, bCol ? 1 : 0, Pu ? **Pu : TEXT("")));
	}
	return Out;
}

// ================================================================================================ the anvil
FString URDCombatComponent::SlashKeepRefusal26(int32 Index) const
{
	if (!RDSlashKeep26On() || !Generator || !Generator->Weapons.IsValidIndex(Index)) return FString();
	const FRDWeaponDef& W = Generator->Weapons[Index];
	if (W.Slash.IsNone() || W.Item.IsNone()) return FString();
	return FString::Printf(TEXT("The %s has the %s on it: take the slash off first"), *W.Name.ToString().ToLower(), *W.Slash.ToString().ToLower());
}

FString URDCombatComponent::GetCraftSlash26(const FString& Code) const
{
	if (!Code.StartsWith(TEXT("w")) || !Generator) return FString();
	const int32 I = FCString::Atoi(*Code.Mid(1));
	return SlashKeepRefusal26(I).IsEmpty() ? FString() : Generator->Weapons[I].Slash.ToString();
}
