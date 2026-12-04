// The user's list of 2026-12-03 (the second, docs/improvements23.txt, its plan docs/improvements23_plan.md), PR 2: the black slabs collide.
//  "in brokenspire, in some of the burned down/broken houses, there are flat black slabs with a shimmering exterior that the player can walk
//  through. these slabs can be found in the dungeon. these slabs should have a collision layer."
//
// The two suspects are laid with no collision: `Debris` (SM_Debris_01, 770) in the burned houses (RDTownPlan.cpp's rubble, and the Crypt
// room's FurnishWalls) and the dungeon's rooms and hallways (RDSection.cpp's clutter), and `Town.CharredBeam` (882) in the burned houses.
// Each laid instance of either gets a hidden box over its mesh's bounds as it is laid (the instance's own transform), in play only:
//  - no tile is marked blocked and nothing is drawn from any stream: the layout and every later placement stay as they were;
//  - the boxes are made from the section's instanced components after it is built (ContinueGenerate) or activated (ActivateForPlay), so
//    the saved sections (the castle's start set, Brokenspire's saved town) need no rebuild: their instances are read where the map keeps them;
//  - a piece lying across a room's lane, a hallway's middle, a doorway's tile or a stair keeps no box (counted: GetSlabs23's summary);
//  - the box blocks her, the monsters and her bolts, never the camera (as the caves' rocks, RDList22.cpp).
// rd.Slabs23 (1 the boxes, 0 none, as before); ApplySlabs23 makes them again on a section built already.

#include "RD/RDSection.h"
#include "RD/RDDungeonGenerator.h"
#include "Engine/StaticMesh.h"
#include "Engine/CollisionProfile.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList23b, Log, All);

static TAutoConsoleVariable<int32> CVarRDSlabs23(TEXT("rd.Slabs23"), 1,
	TEXT("The list of 2026-12-03 (the second), PR 2: 1 = the laid Debris and charred beams have a hidden box over their bounds (she cannot walk through them); 0 = none, as before. A section built after the change (or ApplySlabs23) takes it"));
static TAutoConsoleVariable<float> CVarRDSlabs23Lane(TEXT("rd.Slabs23Lane"), 50.f,
	TEXT("The list of 2026-12-03 (the second), PR 2: a piece whose footprint comes within this many cm of a room's lane line or a hallway's middle line keeps no box (her capsule passes the line)"));

static const FName RDSlab23Tag(TEXT("RDSlab23"));

/** the piece's plain name if it is one of the slabs ("Debris", "Town.CharredBeam", or a theme's "<theme>.Debris"), else none */
static FName RDSlab23Kind(const FName& PieceName)
{
	const FString S = PieceName.ToString();
	if (S == TEXT("Debris") || S.EndsWith(TEXT(".Debris"))) return FName(TEXT("Debris"));
	if (S == TEXT("Town.CharredBeam") || S.EndsWith(TEXT(".CharredBeam"))) return FName(TEXT("Town.CharredBeam"));
	return NAME_None;
}

int32 ARDSection::ApplySlabs23()
{
	Slabs23Lines.Reset();
	// (the boxes made before go first: a restart activates the kept set again, a town is replanned)
	{
		TInlineComponentArray<UBoxComponent*> Old(this);
		for (UBoxComponent* B : Old) if (B && B->ComponentHasTag(RDSlab23Tag)) B->DestroyComponent();
	}
	UWorld* W = GetWorld();
	if (!Generator || bCensus || !W || !W->IsGameWorld() || !RootComponent) return 0;
	const bool bOn = CVarRDSlabs23.GetValueOnGameThread() != 0;
	// ---- the slabs' meshes: every piece of the table that is one (its theme's too)
	TMap<const UStaticMesh*, FName> Kinds;
	for (const TPair<FName, FRDPiece>& KV : Generator->Pieces)
	{
		const FName K = RDSlab23Kind(KV.Key);
		if (!K.IsNone() && KV.Value.Mesh && !KV.Value.bHidden) Kinds.Add(KV.Value.Mesh, K);
	}
	// ---- the doorways' tiles (both sides of every door edge: EdgeKey's A and the tile +X or +Y of it)
	TSet<FIntPoint> DoorTiles;
	for (const TPair<int64, int32>& E : DoorEdges)
	{
		const int64 Key = E.Key;
		const FIntPoint A((int32)((Key >> 40) & 0xFFFFF) - 512, (int32)((Key >> 20) & 0xFFFFF) - 512);
		const int32 D = (int32)(Key & 0xFFFFF) - 4;
		DoorTiles.Add(A);
		DoorTiles.Add(D == 2 ? A + FIntPoint(1, 0) : A + FIntPoint(0, 1));
	}
	const float S = Generator->TileSize;
	const float Band = FMath::Max(0.f, CVarRDSlabs23Lane.GetValueOnGameThread());
	const FVector L0 = GetActorLocation();
	// (why a footprint point keeps its piece from a box: 0 none, 1 a lane, 2 a doorway, 3 a stair)
	auto Why = [&](const FVector& P) -> int32
	{
		const FIntPoint T = WorldToLocal(P);
		if (!In(T) || Type.Num() != N * N || Owner.Num() != N * N) return 0;
		if (Type[Idx(T)] == 0) return 0;          // (in a wall: nobody walks there)
		if (DoorTiles.Contains(T)) return 2;
		if (IsStairTile(T)) return 3;
		const int32 O = Owner[Idx(T)];
		if (O >= 0 && O < 1000 && Rooms.IsValidIndex(O))
		{
			const FVector Lc = TileWorld(Rooms[O].Lane);
			return FMath::Abs(P.X - Lc.X) < Band || FMath::Abs(P.Y - Lc.Y) < Band ? 1 : 0;
		}
		// (a hallway's middle line; the town's ground is one hallway, its whole square: no line there)
		if (O >= 1000 && !Generator->bTown && Corrs.IsValidIndex(O - 1000))
		{
			const FCorr& C = Corrs[O - 1000];
			if (C.bHoriz) return FMath::Abs(P.Y - (L0.Y + (C.Min.Y + C.Max.Y) * 0.5f * S)) < Band ? 1 : 0;
			return FMath::Abs(P.X - (L0.X + (C.Min.X + C.Max.X) * 0.5f * S)) < Band ? 1 : 0;
		}
		return 0;
	};
	int32 NSolid = 0, NLane = 0, NDoor = 0, NStair = 0, NAll = 0;
	TMap<FName, int32> ByKind;
	const FTransform RootXf = RootComponent->GetComponentTransform();
	TInlineComponentArray<UInstancedStaticMeshComponent*> Is(this);
	for (UInstancedStaticMeshComponent* H : Is)
	{
		if (!H || H->ComponentHasTag(RDSlab23Tag)) continue;
		const UStaticMesh* M = H->GetStaticMesh();
		const FName* K = M ? Kinds.Find(M) : nullptr;
		if (!K) continue;
		if (H->GetCollisionEnabled() != ECollisionEnabled::NoCollision) continue;          // (laid solid already: a wall's, a theme's)
		const FBox Bx = M->GetBoundingBox();
		const FVector Ctr = Bx.GetCenter(), Ext = Bx.GetExtent();
		for (int32 I = 0; I < H->GetInstanceCount(); ++I)
		{
			FTransform T;
			if (!H->GetInstanceTransform(I, T, true)) continue;
			++NAll;
			const FVector Sc = T.GetScale3D().GetAbs();
			const FVector E(FMath::Max(Ext.X * Sc.X, 1.f), FMath::Max(Ext.Y * Sc.Y, 1.f), FMath::Max(Ext.Z * Sc.Z, 1.f));
			const FVector C = T.TransformPosition(Ctr);
			const FQuat Q = T.GetRotation();
			// (its footprint sampled every 25 cm or closer, its corners too)
			int32 Res = 0;
			const int32 Nx = FMath::Max(1, FMath::CeilToInt(E.X * 2.f / 25.f)), Ny = FMath::Max(1, FMath::CeilToInt(E.Y * 2.f / 25.f));
			for (int32 A = 0; A <= Nx && Res == 0; ++A)
				for (int32 B = 0; B <= Ny && Res == 0; ++B)
				{
					const FVector Lp(-E.X + 2.f * E.X * A / Nx, -E.Y + 2.f * E.Y * B / Ny, 0.f);
					Res = Why(C + Q.RotateVector(Lp));
				}
			const bool bSolid = bOn && Res == 0;
			NLane += Res == 1; NDoor += Res == 2; NStair += Res == 3;
			if (bSolid)
			{
				UBoxComponent* Bc = NewObject<UBoxComponent>(this);
				Bc->SetMobility(RootComponent->Mobility);
				Bc->SetupAttachment(RootComponent);
				Bc->SetRelativeTransform(FTransform(Q, C).GetRelativeTransform(RootXf));
				Bc->SetBoxExtent(E, false);
				Bc->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
				Bc->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
				Bc->SetGenerateOverlapEvents(false);
				Bc->SetCanEverAffectNavigation(false);
				Bc->SetHiddenInGame(true);
				Bc->SetVisibility(false);
				Bc->ComponentTags.Add(RDSlab23Tag);
				Bc->RegisterComponent();
				++NSolid; ++ByKind.FindOrAdd(*K);
			}
			// (for the tests: each piece, its box (middle, half sizes, yaw), whether it has one and why not)
			Slabs23Lines.Add(FString::Printf(TEXT("slab|%s|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%d|%s"), *K->ToString(), C.X, C.Y, C.Z, E.X, E.Y, E.Z,
				Q.Rotator().Yaw, bSolid ? 1 : 0, Res == 1 ? TEXT("lane") : Res == 2 ? TEXT("door") : Res == 3 ? TEXT("stair") : bOn ? TEXT("") : TEXT("off")));
		}
	}
	Slabs23Lines.Insert(FString::Printf(TEXT("slabs23|%d|%d|%d|%d|%d|%d|%d|%d"), bOn ? 1 : 0, NAll, NSolid, NLane, NDoor, NStair,
		ByKind.FindRef(FName(TEXT("Debris"))), ByKind.FindRef(FName(TEXT("Town.CharredBeam")))), 0);
	if (NAll > 0)
		UE_LOG(LogRDList23b, Log, TEXT("RDSLABS23 (%d,%d)%s: %d laid, %d boxed, %d on a lane, %d in a doorway, %d on a stair"), Coord.X, Coord.Y,
			Generator->bTown ? TEXT(" town") : TEXT(""), NAll, NSolid, NLane, NDoor, NStair);
	return NSolid;
}
