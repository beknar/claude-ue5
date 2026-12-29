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
