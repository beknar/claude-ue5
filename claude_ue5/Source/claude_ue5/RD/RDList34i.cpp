/** The user's list of 2026-12-28, PR 9: a way out of every room (found by the headless dungeon runs, 2026-12-28).
 *  - A teleport trap never carries her into a locked room (a vault whose key lies elsewhere had no way out), and a vault opens from the inside.
 *  - A crusher's block that fell in a hallway stands 40 cm high, driven into the floor: beside it there was no room for her, and a block of
 *    90 cm shut the hallway for good. In a room it stands as it did.
 *  - The deep halls' wall whose collision ran 5 m past its stone over the doorways beside it: 987 walls.
 *  rd.WayOut34 0: as before (the wall's collision is the mesh's). GetDoorways34: every doorway measured with a body of her size. */
#include "RDSection.h"
#include "RDDungeonGenerator.h"
#include "RDCombat.h"
#include "RDList34.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList34i, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDWayOut34(TEXT("rd.WayOut34"), 1, TEXT("A vault opens from the inside, no teleport trap ends in a locked room, and a crusher's block in a hallway can be stepped over (1); or as before (0)"));
}
bool RDWayOut34() { return CVarRDWayOut34.GetValueOnGameThread() != 0; }

/** she stands inside a locked vault and asks for its door: it is open for good, no key taken. False: it stays as it is */
bool ARDDungeonGenerator::VaultFromInside34(ARDSection* S, int32 Room, const FVector& From)
{
	if (!RDWayOut34() || !S || Room < 0 || S->GetRoomKindEnum(Room) != ERDRoomKind::Vault || S->RoomAt(From) != Room) return false;
	const URDCombatComponent* Pc = GetPlayerCombat(); const AActor* Her = Pc ? Pc->GetOwner() : nullptr;
	if (!Her || FVector::Dist2D(Her->GetActorLocation(), From) > 100.f) return false;          // (she herself, not a monster shut in there)
	const FIntVector Key(S->Coord.X, S->Coord.Y, Room);
	if (!VaultsOpened.Contains(Key)) { VaultsOpened.Add(Key); UE_LOG(LogRDList34i, Log, TEXT("RDVAULT opened from the inside at (%d,%d) room %d"), Key.X, Key.Y, Key.Z); }
	return true;
}

bool ARDSection::VaultShut34(int32 Room) const
{
	return RDWayOut34() && Generator && !Generator->bTown && Rooms.IsValidIndex(Room) && Rooms[Room].Kind == ERDRoomKind::Vault && !Generator->VaultsOpened.Contains(FIntVector(Coord.X, Coord.Y, Room));
}

/** a place for one of a room's monsters (bInRoom: its boss's, who waits in the room itself): where it lies on no floor (the throne of a round room can stand behind its wall, and the usurper fell out of the dungeon), the room's nearest free tile */
FVector ARDSection::OnFloor34(int32 Room, const FVector& P, bool bInRoom, int32& Moved) const
{
	const FIntPoint T = WorldToLocal(P);
	if (!RDWayOut34() || !Generator || Generator->bTown || Generator->bCave15 || !Rooms.IsValidIndex(Room) || (In(T) && (bInRoom ? RoomAtLocal(T) == Room : Type[Idx(T)] != 0))) return P;
	const TArray<FVector> F = GetRoomFreeTilesNear(Room, P);
	if (F.Num() == 0) return P;
	const int32 K = FMath::Min(Moved++, F.Num() - 1);          // (two of them never on one tile)
	UE_LOG(LogRDList34i, Log, TEXT("RDFLOOR34 (%d,%d) room %d: a monster's place %.0f,%.0f has no floor, set at %.0f,%.0f"), Coord.X, Coord.Y, Room, P.X, P.Y, F[K].X, F[K].Y);
	return FVector(F[K].X, F[K].Y, P.Z);
}

/** a crusher's block in a hallway, or on the tile before a doorway, driven into the floor until 40 cm of it stand (her step is 45) */
void ARDSection::CrusherLow34(int32 I, UStaticMeshComponent* Block)
{
	if (!RDWayOut34() || !Block || !Block->GetStaticMesh() || !TrapList.IsValidIndex(I)) return;
	const FVector At = Block->GetComponentLocation();
	if (RoomAt(FVector(At.X, At.Y, TrapList[I].At.Z)) >= 0)
	{
		// (in a room she walks round it, but not where it fills the tile before a door: 54 cm a side)
		const FIntPoint T = WorldToLocal(At); bool bDoor = false;
		for (const FIntPoint& D : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) }) bDoor |= DoorEdges.Contains(EdgeKey(T, T + D));
		if (!bDoor)
		{
			// (its tile is no way any more: autoplay and the monsters walked at it. Where the tiles round it would lose one another by it, it is sunk instead)
			if (!In(T) || !IsWalkable(T)) return;
			TArray<FIntPoint> Nb, P; for (const FIntPoint& D : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) }) if (IsWalkable(T + D) && RoomAtLocal(T + D) == RoomAtLocal(T)) Nb.Add(T + D);
			Blocked[Idx(T)] = 1; bool bApart = false;
			for (int32 K = 1; K < Nb.Num() && !bApart; ++K) bApart = !FindPath(Nb[0], Nb[K], P) || P.Num() > 12;
			if (!bApart) return;
			Blocked[Idx(T)] = 0;
		}
	}
	const FBox B = Block->GetStaticMesh()->GetBoundingBox().TransformBy(Block->GetComponentTransform());
	const float Over = B.Max.Z - (TrapList[I].At.Z + 40.f);
	if (Over > 0.f) Block->AddWorldOffset(FVector(0, 0, -Over));
}

/** every doorway of the set (its leaves taken away): can a body of her size (35 cm, from her step up) go through its middle, wall and frame (60 cm each way; what stands further in
 *  the room she walks round)?
 *  "way|<x>|<y>|<theme's wall or doorway met, empty: free>|<met x>|<met y>|<met z>" */
TArray<FString> ARDSection::GetDoorways34() const
{
	TArray<FString> Out; const UWorld* W = GetWorld(); if (!W) return Out;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RDDoorways34), false);
	for (TActorIterator<ACharacter> It(W); It; ++It) Q.AddIgnoredActor(*It);
	for (const FMover& M : Doors) for (const UStaticMeshComponent* P : M.Parts) if (P) Q.AddIgnoredComponent(P);
	TSet<FIntVector4> Seen;
	for (const FMover& M : Doors)
	{
		if (M.bCell || M.bLift || M.TileA.X < 0 || M.TileB.X < 0) continue;
		const FIntVector4 K(M.TileA.X, M.TileA.Y, M.TileB.X, M.TileB.Y); if (Seen.Contains(K)) continue; Seen.Add(K);
		const FVector A = TileWorld(M.TileA), B = TileWorld(M.TileB), Mid = (A + B) * 0.5f, D = (B - A).GetSafeNormal2D();
		const FVector Up(0, 0, 45.f + 66.f); FHitResult H;
		const bool bHit = W->SweepSingleByChannel(H, Mid - D * 60.f + Up, Mid + D * 60.f + Up, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(35.f, 66.f), Q);
		const UStaticMeshComponent* Sm = bHit ? Cast<UStaticMeshComponent>(H.GetComponent()) : nullptr;
		Out.Add(FString::Printf(TEXT("way|%.0f|%.0f|%s|%.0f|%.0f|%.0f"), Mid.X, Mid.Y, !bHit ? TEXT("") : Sm && Sm->GetStaticMesh() ? *Sm->GetStaticMesh()->GetName() : *GetNameSafe(H.GetComponent()), H.ImpactPoint.X, H.ImpactPoint.Y, H.ImpactPoint.Z));
	}
	return Out;
}

/** a piece allowed on a room's lanes (the list of 2026-12-28, PR 11): the hearth of a 3-tile kitchen lay on the lane's own tile, and up to 47 of a set's 49 rooms had no way to the first */
bool ARDSection::CutsRoom34(int32 RI, const FVector& Loc, float Yaw, const FVector2D& Size) const
{
	if (!Rooms.IsValidIndex(RI)) return false;
	const FRoom& Rm = Rooms[RI]; const FVector2D H = Size * 0.5f - FVector2D(15.f); if (H.X <= 0.f || H.Y <= 0.f) return false;
	FBox2D Bx(ForceInit); const FRotator Rt(0, Yaw, 0);
	for (const FVector2D& C : { FVector2D(-H.X, -H.Y), FVector2D(H.X, -H.Y), FVector2D(H.X, H.Y), FVector2D(-H.X, H.Y) }) { const FVector P = Loc + Rt.RotateVector(FVector(C.X, C.Y, 0)); Bx += FVector2D(P.X, P.Y); }
	const FIntPoint A = WorldToLocal(FVector(Bx.Min, 0)), B = WorldToLocal(FVector(Bx.Max, 0));
	// (the lanes' own tiles alone: a way round an altar was shut by the pews laid after it, and nothing else is ever laid on a lane)
	auto Open = [&](const FIntPoint& T, bool bWith) { return IsWalkable(T) && RoomAtLocal(T) == RI && (T.X == Rm.Lane.X || T.Y == Rm.Lane.Y) && !(bWith && T.X >= A.X && T.X <= B.X && T.Y >= A.Y && T.Y <= B.Y); };
	TArray<FIntPoint> Gates; if (Open(Rm.Lane, false)) Gates.Add(Rm.Lane);
	for (int32 Side = 0; Side < 4; ++Side)
	{
		if (!Rm.bDoorSide[Side]) continue;
		const FIntPoint In_ = Side == 0 ? FIntPoint(Rm.Min.X, Rm.Lane.Y) : Side == 1 ? FIntPoint(Rm.Max.X - 1, Rm.Lane.Y) : Side == 2 ? FIntPoint(Rm.Lane.X, Rm.Min.Y) : FIntPoint(Rm.Lane.X, Rm.Max.Y - 1);
		if (Open(In_, false)) Gates.AddUnique(In_);
	}
	auto Flood = [&](bool bWith)
	{
		TSet<FIntPoint> Seen; TArray<FIntPoint> Q; if (Gates.Num() == 0 || !Open(Gates[0], bWith)) return Seen;
		Q.Add(Gates[0]); Seen.Add(Gates[0]);
		for (int32 K = 0; K < Q.Num(); ++K) for (const FIntPoint& D : { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) }) { const FIntPoint T = Q[K] + D; if (!Seen.Contains(T) && Open(T, bWith)) { Seen.Add(T); Q.Add(T); } }
		return Seen;
	};
	const TSet<FIntPoint> Was = Flood(false), Is = Flood(true);
	for (const FIntPoint& G : Gates) if (Was.Contains(G) && !Is.Contains(G)) return true;
	return false;
}

/** the rooms no path reaches, and the blocked tiles on the shortest way to each group of them */
TArray<FString> ARDSection::GetUnreachable34() const
{
	TArray<FString> Out; const UWorld* W = GetWorld(); if (!W || !Generator || Rooms.Num() == 0) return Out;
	TArray<int32> Cost, Prev; Cost.Init(MAX_int32, N * N); Prev.Init(-1, N * N); TArray<FIntPoint> Path;
	FIntPoint From = Rooms[0].Lane; TArray<int32> Now, Next;
	if (FindPath(From, From, Path) && Path.Num() > 0) From = Path[0];
	Cost[Idx(From)] = 0; Now.Add(Idx(From));
	// (a step over a blocked tile costs one, any other nothing: the way that crosses the fewest)
	for (int32 Level = 0; Now.Num() > 0; ++Level)
	{
		for (int32 K = 0; K < Now.Num(); ++K)
		{
			const FIntPoint T(Now[K] % N, Now[K] / N); if (Cost[Now[K]] != Level) continue;
			for (const FIntPoint& D : { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) })
			{
				const FIntPoint Nb = T + D; if (!In(Nb) || Type[Idx(Nb)] == 0) continue;
				const int16 Oa = Owner[Idx(T)], Ob = Owner[Idx(Nb)];
				if (Oa != Ob && !((Oa >= 0 && Oa < 1000 && Rooms[Oa].Kind == ERDRoomKind::Junction) || (Ob >= 0 && Ob < 1000 && Rooms[Ob].Kind == ERDRoomKind::Junction)) && !DoorEdges.Contains(EdgeKey(T, Nb))) continue;
				const int32 C = Level + (IsWalkable(Nb) ? 0 : 1); if (C >= Cost[Idx(Nb)]) continue;
				Cost[Idx(Nb)] = C; Prev[Idx(Nb)] = Now[K]; (C == Level ? Now : Next).Add(Idx(Nb));
			}
		}
		Now = MoveTemp(Next); Next.Reset();
	}
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RDUnreach34), false); for (TActorIterator<ACharacter> It(W); It; ++It) Q.AddIgnoredActor(*It);
	TMap<FString, TArray<int32>> Groups;
	for (int32 I = 0; I < Rooms.Num(); ++I)
	{
		if (FindPath(Rooms[0].Lane, Rooms[I].Lane, Path)) continue;
		FString Why; if (Cost[Idx(Rooms[I].Lane)] == MAX_int32) Why = TEXT("no way at all, not over a blocked tile either");
		for (int32 C = Idx(Rooms[I].Lane), K = 0; C >= 0 && K < N * N && Why.Len() < 700; C = Prev[C], ++K)
		{
			const FIntPoint T(C % N, C / N); if (IsWalkable(T)) continue;
			TArray<FOverlapResult> Hs; TSet<FString> Nm; const float S = Generator->TileSize;
			W->OverlapMultiByChannel(Hs, TileWorld(T) + FVector(0, 0, 130.f), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeBox(FVector(S * 0.44f, S * 0.44f, 90.f)), Q);
			for (const FOverlapResult& H : Hs) { const UStaticMeshComponent* Sm = Cast<UStaticMeshComponent>(H.GetComponent()); Nm.Add(Sm && Sm->GetStaticMesh() ? Sm->GetStaticMesh()->GetName() : GetNameSafe(H.GetComponent())); }
			const int32 Rr = RoomAtLocal(T);
			Why += FString::Printf(TEXT("[%d %d (%s): %s] "), T.X, T.Y, Rr < 0 ? TEXT("hallway") : *FString::Printf(TEXT("room %d, %s, shape %d, %d %d to %d %d, lane %d %d"), Rr, *GetRoomKind(Rr), (int32)Rooms[Rr].Shape, Rooms[Rr].Min.X, Rooms[Rr].Min.Y, Rooms[Rr].Max.X, Rooms[Rr].Max.Y, Rooms[Rr].Lane.X, Rooms[Rr].Lane.Y), *FString::Join(Nm.Array(), TEXT(", ")));
		}
		Groups.FindOrAdd(Why).Add(I);
	}
	for (const TPair<FString, TArray<int32>>& G : Groups)
	{
		const FRoom& Rm = Rooms[G.Value[0]];
		Out.Add(FString::Printf(TEXT("%d|%d|%s|%dx%d|%s"), G.Value.Num(), G.Value[0], *GetRoomKind(G.Value[0]), Rm.Max.X - Rm.Min.X, Rm.Max.Y - Rm.Min.Y, *G.Key));
	}
	return Out;
}
