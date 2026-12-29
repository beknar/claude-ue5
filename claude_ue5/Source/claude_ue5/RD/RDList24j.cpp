// The user's list of 2026-12-05 (docs/improvements24.txt, "4. Clutter and mess" and "5. Sound"; the plan docs/improvements24_plan.md), PR 10:
// clutter, loose animals and sound in every city's market square (RDSquareLife24.h).
//   "Barrels, crates, sacks, broken baskets, straw and dung on the cobbles, cabbage leaves under the stalls, puddles and a gutter down the middle.
//   Awnings and bunting strung between buildings, laundry lines overhead, signs hanging over doors, banners for market day. Animals loose in the
//   square: chickens, pigeons that scatter when she runs through, a dog sniffing at stalls, a goat tied to a post, cats on the walls."
//   "a loud crowd murmur bed that rises with the number of people near the player; hawkers' calls from each stall by trade, positioned in 3D; the
//   smith's hammer, a bell, cart wheels on cobbles, dogs barking, a baby crying, laughter and arguing."
//   - the clutter: one hierarchical instanced component a piece ("Town.Clutter24.<name>", Heaven's "Heaven.Clutter24.<name>", 963 squares24
//     clutter), laid when the square's actor is made from hashes of the town's seed (never the plan's or the section's streams: the saved build
//     and its containers are the same with rd.Clutter24 0 and 1); the whole High layout drawn first, then each piece kept by a hash of its own
//     under the Crowd line's share (ClutterShare24: Low 50 %, Medium 75 %, High 100 %), so Low's pieces are among Medium's and High's; the solid
//     pieces by the square's walls, their footprints in the town's ("Clutter24.<kind>": the crowd's lines and the places of work keep off them),
//     off the roads through the square, the roads' mouths, the doors, the stands and their fronts, the well's ring, PR 9's places and the posts,
//     and clear of whatever the world already has there (a box overlap); the flat things (straw, dung, puddles) off the same and the roads'
//     middle lines; cabbage leaves under the stands; the gutter along the middle line of the main road through the square; awnings, banners (on
//     market days: a hash of the game's day) and hanging signs (the town's own board, over the homes' doors: the trades have theirs) on the
//     square's walls; bunting and laundry strung between two buildings over the square, each line traced clear first. Heaven: bins, bikes,
//     cones, newspaper boxes, boxes by the shops' doors, puddles; no straw, dung, leaves, gutter, lines or banners.
//   - the animals: skinned components on lines of their own (no capsule, no controller, no collision): hens (the farm's) and pigeons (the
//     farm's hen drawn small and grey-blue: no pigeon in the packs) peck about a home and scatter when she runs within 3 m (the hens run off a
//     few metres, the pigeons fly off in an arc, those beside them too), a dog (the wilds' wolf, small: no medieval dog in the packs) walks from
//     stand to stand over the crowd's free tiles and sniffs at each, a goat tied by a rope to a post by a wall, cats (the wilds' squirrel at a
//     cat's size: no cat in the packs) on the tops of the crates and barrels.
//   - the sound: the crowd's bed (Town.Crowd24, a 2D loop) at the share of the crowd's members within 20 m of her (full at 30) by day; each
//     stand's hawker (Town.Hawk24.<trade>, Heaven.Hawk24.<trade>: voices24.py's lines) from behind its counter every 8 to 20 s while she is within
//     25 m, the fishmonger at his table (Town.Hawk24.Fish); the smith's hammer by the smithy's door (Town.Hammer24) in runs of strokes; the bell
//     (Town.Bell) at the well on the hour; a cart rolling on the main road (Town.Cart24); the dog's bark (Town.Bark24); laughter (Town.Laugh24)
//     and arguing (Town.Argue24) from the crowd's members near her. No baby: the library has none (said by 963 sounds). Every sound from a stream
//     of its own (SndR), at the Environment volume. rd.SquareSound24 0 none of it, and Heaven's own crowd loop back.
#include "RD/RDSquareLife24.h"
#include "RD/RDSquare24.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDCrowd24.h"
#include "RD/RDTown.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimationAsset.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "CollisionQueryParams.h"
#include "WorldCollision.h"
#include "UObject/UObjectIterator.h"
#include "RD/RDList25a.h"
#include "RD/RDList34.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList24j, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDClutter24(TEXT("rd.Clutter24"), 1, TEXT("The squares' clutter (1), or none (0)"));
	TAutoConsoleVariable<int32> CVarRDAnimals24(TEXT("rd.Animals24"), 1, TEXT("The squares' loose animals (1), or none (0)"));
	TAutoConsoleVariable<int32> CVarRDSquareSound24(TEXT("rd.SquareSound24"), 1, TEXT("The squares' sounds: the crowd's bed, the hawkers, the smith, the bell, carts, the dog, laughter and arguing (1), or none (0)"));
	TAutoConsoleVariable<int32> CVarRDMarketDay24(TEXT("rd.MarketDay24"), -1, TEXT("A market day in the squares (its banners): -1 by a hash of the game's day, 0 not, 1 it is"));
	TAutoConsoleVariable<float> CVarRDScatter24(TEXT("rd.Scatter24"), 250.f, TEXT("How fast she must go (cm/s) for the square's hens and pigeons within 3 m to scatter"));

	const FIntPoint RDJ24Dir4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };
	const FName RDJ24Tag(TEXT("RDClutter24"));
	constexpr float RDJ24Dormant = 15000.f;
	/** the square's frontages: the tiles this far round it (its walls are often across a lane) */
	constexpr int32 RDJ24Ext = 2;
	const TCHAR* RDJ24Trades[12] = { TEXT("Weapons"), TEXT("Armour"), TEXT("Shields"), TEXT("Jewels"), TEXT("Potions"), TEXT("Food"), TEXT("Scribe"), TEXT("Books"),
		TEXT("Herbs"), TEXT("Tinker"), TEXT("Chandler"), TEXT("Enchanter") };
	const TCHAR* RDJ24Pennants[5] = { TEXT("Red"), TEXT("Blue"), TEXT("Yellow"), TEXT("Green"), TEXT("White") };
	const TCHAR* RDJ24Cloths[5] = { TEXT("White"), TEXT("Beige"), TEXT("Grey"), TEXT("Blue"), TEXT("Red") };

	uint32 RDJ24Hash(uint32 A, uint32 B) { return HashCombine(A * 2654435761u + 0x2424Au, B * 40503u ^ 0x85EBCA6Bu); }
	float RDJ24Unit(uint32 H) { return (float)(H % 1000003u) / 1000003.f; }
	FVector RDJ24Dir(float Yaw) { return FRotator(0.f, Yaw, 0.f).Vector(); }
	float RDJ24Yaw(const FVector& D) { return FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); }
}

// (the list of 2026-12-17, PR 2 (RDList29a.cpp): a wall piece with posts set on the ground, its height squeezed under the eaves; false: its
// posts cannot stand there (OutWhy))
FString RDAwningFootWhy29(const FString& Why);
bool RDAwningStand29(const ARDDungeonGenerator* G, const ARDSection* S, const AActor* Self, FName Piece, float Yaw, const FVector& WallAt, int32 Storeys,
	TFunctionRef<bool(const FVector&, FString&)> FootFree, FVector& InOutAt, FVector& OutScale, FString& OutWhy, TArray<FVector>* OutFeet = nullptr);
/** a posted piece's post: its footprint's radius (the review of PR #284) */
constexpr float RDAwPost29R = 15.f;

bool RDClutter24On() { return CVarRDClutter24.GetValueOnGameThread() != 0; }
bool RDAnimals24On() { return CVarRDAnimals24.GetValueOnGameThread() != 0; }
bool RDSquareLifeSound24On() { return CVarRDSquareSound24.GetValueOnGameThread() != 0; }

// ================================================================================================ the section's side
float ARDSection::TileSize24() const { return Generator ? Generator->TileSize : 300.f; }

int32 ARDSection::BldAtTile24(FIntPoint T) const
{
	for (int32 I = 0; I < TownBlds.Num(); ++I)
	{
		const FTownBld& B = TownBlds[I];
		if (T.X >= B.Min.X && T.X < B.Max.X && T.Y >= B.Min.Y && T.Y < B.Max.Y) return I;
	}
	return -1;
}

void ARDSection::SquareWalls24(TArray<FVector>& At, TArray<FVector>& Out, TArray<int32>& Bld) const
{
	At.Reset(); Out.Reset(); Bld.Reset();
	const float M = TileSize24();
	// (the town's open ground is the one hallway: Type 2, owner 1000; a building's rooms are Type 1 (v24: read the other way round, no wall was
	// found and every point refused); the square and its frontages two tiles round it)
	const FIntRect Sq(TownSquare.Min - FIntPoint(RDJ24Ext, RDJ24Ext), TownSquare.Max + FIntPoint(RDJ24Ext, RDJ24Ext));
	for (int32 X = Sq.Min.X; X < Sq.Max.X; ++X)
		for (int32 Y = Sq.Min.Y; Y < Sq.Max.Y; ++Y)
		{
			const FIntPoint T(X, Y);
			if (!In(T) || !IsWalkable(T) || !Owner.IsValidIndex(Idx(T)) || Owner[Idx(T)] != 1000) continue;
			for (const FIntPoint& D : RDJ24Dir4)
			{
				const FIntPoint O = T + D;
				if (!In(O) || TownTileType(O) != 1 || (Owner.IsValidIndex(Idx(O)) && Owner[Idx(O)] == 1000)) continue;
				const int32 B = BldAtTile24(O);
				if (B < 0) continue;
				const FVector C = LocalToWorld(T);
				At.Add(C + FVector(D.X, D.Y, 0.f) * (M * 0.5f));
				Out.Add(FVector(-D.X, -D.Y, 0.f));
				Bld.Add(B);
			}
		}
}

FString ARDSection::Clutter24Why(const FVector& P, float R, bool bFlat, bool bStallTiles26, bool bPost29) const
{
	const FIntPoint T = WorldToLocal(P);
	if (!In(T) || Type.Num() != N * N) return TEXT("off the town");
	const bool bInSquare = TownSquare.Contains(T);
	if (!bPost29 && !bInSquare && !FIntRect(TownSquare.Min - FIntPoint(RDJ24Ext, RDJ24Ext), TownSquare.Max + FIntPoint(RDJ24Ext, RDJ24Ext)).Contains(T)) return TEXT("off the square");
	if (!IsWalkable(T))
	{
		const bool bBlk26 = Blocked.IsValidIndex(Idx(T)) && Blocked[Idx(T)];
		// (list 26, PR 7: the tiles a stand's footprint blocks (PlanTown's MarkBlocked, 260 cm less 15 each side) are where its own clutter stands)
		bool bStall26 = false;
		if (bBlk26 && bStallTiles26 && Type[Idx(T)] != 0)
			for (const FTownSpot& Sp : TownSpots)
			{
				if (Sp.Kind != TS_Stall || FVector::Dist2D(Sp.At, P) > 900.f) continue;
				FBox2D Bx26(ForceInit);
				for (const FVector2D& Cn26 : { FVector2D(-115.f, -115.f), FVector2D(115.f, -115.f), FVector2D(115.f, 115.f), FVector2D(-115.f, 115.f) })
				{ const FVector Pc26 = Sp.At + FRotator(0, Sp.Yaw, 0).RotateVector(FVector(Cn26.X, Cn26.Y, 0)); Bx26 += FVector2D(Pc26.X, Pc26.Y); }
				const FIntPoint Lo26 = WorldToLocal(FVector(Bx26.Min, 0)), Hi26 = WorldToLocal(FVector(Bx26.Max, 0));
				if (T.X >= Lo26.X && T.X <= Hi26.X && T.Y >= Lo26.Y && T.Y <= Hi26.Y) { bStall26 = true; break; }
			}
		if (!bStall26) return bBlk26 ? TEXT("a blocked tile") : TEXT("no ground");
	}
	// (the open ground is the one hallway, owner 1000 (Type 2); Type 1 is a building's room)
	if (!Owner.IsValidIndex(Idx(T)) || Owner[Idx(T)] != 1000) return TEXT("not the open ground");
	if (!InsideTownBorder(FVector2D(P.X, P.Y))) return TEXT("outside the wall");
	// (round the square: a solid piece on no road's tile, a flat one where it likes)
	if (!bPost29 && !bInSquare && !bFlat && TownRoadMask.IsValidIndex(Idx(T)) && TownRoadMask[Idx(T)] != 0) return TEXT("a road by the square");
	const float M = TileSize24();
	// (a post's foot (the list of 2026-12-17, PR 2) is asked only what it would stand on or in: the ways' rules below, returned first, would
	// hide a footprint, a stand or a door beside them (the review of PR #284))
	if (!bPost29)
	{
		// (the straight roads through the square: none of their tiles for a solid piece, their middle line for a flat one)
		for (const FIntRect& Rr : TownRoads)
		{
			if (!Rr.Contains(T)) continue;
			const int32 W = Rr.Width(), H = Rr.Height();
			if (FMath::Min(W, H) > 5 || (Rr.Min == TownSquare.Min && Rr.Max == TownSquare.Max)) continue;
			if (!bFlat) return TEXT("a road through the square");
			const bool bAlongY = W <= H;
			if ((bAlongY && T.X == Rr.Min.X + W / 2) || (!bAlongY && T.Y == Rr.Min.Y + H / 2)) return TEXT("a road's middle");
		}
		// (the mouths of the square's roads, where the crowd comes in)
		for (int32 Dx = -1; Dx <= 1; ++Dx)
			for (int32 Dy = -1; Dy <= 1; ++Dy)
			{
				const FIntPoint E = T + FIntPoint(Dx, Dy);
				if (!TownSquare.Contains(E)) continue;
				if (E.X != TownSquare.Min.X && E.Y != TownSquare.Min.Y && E.X != TownSquare.Max.X - 1 && E.Y != TownSquare.Max.Y - 1) continue;
				for (const FIntPoint& D : RDJ24Dir4)
				{
					const FIntPoint O = E + D;
					if (TownSquare.Contains(O) || !In(O)) continue;
					if (IsWalkable(O) && TownRoadMask.IsValidIndex(Idx(O)) && TownRoadMask[Idx(O)] != 0) return TEXT("a mouth of the square's roads");
				}
			}
	}
	const FVector2D Q(P.X, P.Y);
	for (const FFoot& F : TownFeet)
	{
		if (F.Name.ToString().StartsWith(TEXT("Clutter24."))) continue;
		const FVector2D D = (Q - F.C).GetRotated(-F.Yaw);
		if (FMath::Abs(D.X) <= F.H.X + R && FMath::Abs(D.Y) <= F.H.Y + R) return FString::Printf(TEXT("a footprint (%s)"), *F.Name.ToString());
	}
	for (const FTownSpot& Sp : TownSpots)
	{
		const float D = FVector::Dist2D(Sp.At, P);
		if (D > 1200.f) continue;
		if (Sp.Kind == TS_Stall)
		{
			// (the stand, its keeper's room behind it and its buyers' ground before it, as PR 9's rule)
			const FVector2D Dd = (Q - FVector2D(Sp.At.X, Sp.At.Y)).GetRotated(-Sp.Yaw);
			if (Dd.X <= 400.f + R && Dd.X >= -310.f - R && FMath::Abs(Dd.Y) <= 170.f + R) return TEXT("a stand or its queue");
			continue;
		}
		// (the well and the fountain with the crowd's ring of waypoints round them (240 and 520 cm out))
		const float Need = Sp.Kind == TS_Fountain ? 600.f : Sp.Kind == TS_Well ? 300.f : Sp.Kind == TS_Circle || Sp.Kind == TS_Rune ? 220.f : 80.f;
		if (D < Need + R) return FString::Printf(TEXT("a spot (%s)"), *RDTownSpotName(Sp.Kind));
	}
	for (const FTownPost& Po : TownPosts) if (FVector::Dist2D(Po.At, P) < 90.f + R) return TEXT("a post");
	if (!bPost29) for (const FTownWork& W : TownWorks) if (FVector::Dist2D(W.At, P) < 100.f + R) return FString::Printf(TEXT("a place of work (%s)"), *W.Kind.ToString());
	for (const FTownBld& B : TownBlds)
	{
		if (B.DoorSide < 0 || B.DoorSide > 3) continue;
		const FIntPoint Od = RDJ24Dir4[B.DoorSide];
		if (T == B.DoorTile + Od) return TEXT("before a door");
		const FVector Door = LocalToWorld(B.DoorTile) + FVector(Od.X, Od.Y, 0.f) * (M * 0.5f);
		if (FVector::Dist2D(Door, P) < 170.f + R) return TEXT("beside a door");
	}
	return FString();
}

void ARDSection::AddClutter24Foot(FName Kind, const FVector& At, float R)
{
	FFoot F; F.C = FVector2D(At.X, At.Y); F.H = FVector2D(R, R); F.Yaw = 0.f;
	F.Name = FName(*FString::Printf(TEXT("Clutter24.%s"), *Kind.ToString()));
	TownFeet.Add(F);
	CrowdFeetN24 = 0;
}

int32 ARDSection::ClearClutter24Feet()
{
	const int32 N0 = TownFeet.RemoveAll([](const FFoot& F) { return F.Name.ToString().StartsWith(TEXT("Clutter24.")); });
	CrowdFeetN24 = 0;
	return N0;
}

uint32 ARDSection::TownRound24() const
{
	// (what the town laid round the square but the clutter: its other footprints and the places of work's and events' blocked tiles)
	uint32 H = 0x24u;
	for (const FFoot& F : TownFeet) if (!F.Name.ToString().StartsWith(TEXT("Clutter24."))) H = HashCombine(H, HashCombine(GetTypeHash(F.Name), GetTypeHash(FIntPoint(FMath::RoundToInt(F.C.X), FMath::RoundToInt(F.C.Y)))));
	return HashCombine(H, HashCombine((uint32)Work24Blocked.Num(), (uint32)Event24Blocked.Num()));
}

int32 ARDSection::CountClutter24Feet() const
{
	int32 C = 0;
	for (const FFoot& F : TownFeet) if (F.Name.ToString().StartsWith(TEXT("Clutter24."))) ++C;
	return C;
}

// ================================================================================================ the generator's side
bool ARDDungeonGenerator::IsMarketDay24() const
{
	const int32 V = CVarRDMarketDay24.GetValueOnGameThread();
	if (V >= 0) return V != 0;
	return HashCombine((uint32)TownDay * 2654435761u, GetTypeHash(TownName)) % 7u < 3u;
}

float ARDDungeonGenerator::ClutterShareNow24() const
{
	const int32 C = CrowdChoice24();
	return FMath::Clamp((float)(C == 0 ? ClutterShare24.X : C == 1 ? ClutterShare24.Y : ClutterShare24.Z), 0.f, 1.f);
}

void ARDDungeonGenerator::TickSquareLife24(float Dt)
{
	RD_SYS25(SquareLife);          // (the list of 2026-12-07, PR 1: RDList25a.cpp)
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	const bool bAny = RDClutter24On() || RDAnimals24On() || RDSquareLifeSound24On();
	const bool bWant = bAny && bTown && S && !S->IsBuilding() && S->TownSquare.Area() > 0;
	if (SquareLife24 && (!bWant || SquareLife24->Section.Get() != S))
	{
		UE_LOG(LogRDList24j, Log, TEXT("RDSQUARELIFE24 taken away (%s): %d pieces, %d animals"), !bWant ? TEXT("off, or no town") : TEXT("another town"), SquareLife24->Laid.Num(), SquareLife24->Animals.Num());
		SquareLife24->Clear(); SquareLife24->Destroy(); SquareLife24 = nullptr;
	}
	if (SquareLife24) { if (const float Sd = SigStepDt25(SquareLife24, Dt); Sd > 0.f) SquareLife24->Step(Sd); return; }          // (the list of 2026-12-07, PR 3: at the significance manager's rate (RDList25c.cpp))
	if (!bWant || !GetWorld()) return;
	FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ARDSquareLife24* Q = GetWorld()->SpawnActor<ARDSquareLife24>(ARDSquareLife24::StaticClass(), FTransform::Identity, Sp);
	if (!Q) return;
	SquareLife24 = Q;
	// (its draws: the town's own seed and name, never the plan's or the section's streams)
	Q->Init(this, S, HashCombine((uint32)S->Seed * 2654435761u, GetTypeHash(TownName)) ^ 0x5C24u);
	// (the crowd's ground changed under it: its lines laid again off the clutter)
	if (Crowd24) RebuildCrowd24();
}

int32 ARDDungeonGenerator::RebuildSquareLife24()
{
	if (SquareLife24) { SquareLife24->Clear(); SquareLife24->Destroy(); SquareLife24 = nullptr; }
	TickSquareLife24(0.f);
	return SquareLife24 ? SquareLife24->Laid.Num() : 0;
}

TArray<FString> ARDDungeonGenerator::GetClutter24Lines() const
{
	return SquareLife24 ? SquareLife24->ClutterLines() : TArray<FString>();
}

FString ARDDungeonGenerator::Clutter24PointWhy(FVector At, float R, bool bFlat) const
{
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	return S ? S->Clutter24Why(At, R, bFlat) : FString(TEXT("no town"));
}

TArray<FString> ARDDungeonGenerator::GetSquareLifeHawks24() const
{
	TArray<FString> Out;
	if (const ARDSquareLife24* Q = SquareLife24.Get())
		for (int32 I = 0; I < Q->Hawks.Num(); ++I)
		{
			const ARDSquareLife24::FHawk& H = Q->Hawks[I];
			Out.Add(FString::Printf(TEXT("%d|%s|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%d"), I, *H.Key.ToString(), H.At.X, H.At.Y, H.At.Z, H.Front.X, H.Front.Y, H.Front.Z, H.bWorker ? 1 : 0));
		}
	return Out;
}

namespace { TArray<TWeakObjectPtr<UAudioComponent>> RDJ24Hushed; }

TArray<FString> ARDDungeonGenerator::GetPlayingSounds24() const
{
	TArray<FString> Out;
	const UWorld* W = GetWorld();
	for (TObjectIterator<UAudioComponent> It; It; ++It)
	{
		const UAudioComponent* A = *It;
		if (!IsValid(A) || A->GetWorld() != W || !A->IsPlaying()) continue;
		const FVector L = A->GetComponentLocation();
		Out.Add(FString::Printf(TEXT("%s|%s|%s|%.3f|%.0f|%.0f|%.0f|%d"), A->GetOwner() ? *A->GetOwner()->GetName() : TEXT("-"), *A->GetName(), A->Sound ? *A->Sound->GetName() : TEXT("-"),
			A->VolumeMultiplier, L.X, L.Y, L.Z, A->bIsPaused ? 1 : 0));
	}
	return Out;
}

int32 ARDDungeonGenerator::HushOtherSounds24(bool bHush, UAudioComponent* Keep)
{
	int32 N = 0;
	if (!bHush)
	{
		for (const TWeakObjectPtr<UAudioComponent>& A : RDJ24Hushed) if (UAudioComponent* C = A.Get()) { C->SetPaused(false); ++N; }
		RDJ24Hushed.Reset();
		return N;
	}
	const UWorld* W = GetWorld();
	for (TObjectIterator<UAudioComponent> It; It; ++It)
	{
		UAudioComponent* A = *It;
		if (!IsValid(A) || A->GetWorld() != W || !A->IsPlaying() || A == Keep || A->bIsPaused) continue;
		if (SquareLife24 && A->GetOwner() == SquareLife24.Get()) continue;
		A->SetPaused(true); RDJ24Hushed.AddUnique(A); ++N;
	}
	return N;
}

TArray<FString> ARDDungeonGenerator::GetAnimals24Lines() const
{
	return SquareLife24 ? SquareLife24->AnimalLines() : TArray<FString>();
}

FString ARDDungeonGenerator::GetSquareLifeSound24() const
{
	return SquareLife24 ? SquareLife24->SoundState() : FString::Printf(TEXT("%d|0|0|0|0|0|0|0|0|0|0|-|0|0|0|0|0|0"), RDSquareLifeSound24On() ? 1 : 0);
}

bool ARDDungeonGenerator::ForceSquareLifeSound24(FName What)
{
	return SquareLife24 ? SquareLife24->Force(What) : false;
}

// ================================================================================================ the square's actor
ARDSquareLife24::ARDSquareLife24()
{
	PrimaryActorTick.bCanEverTick = false;          // (stepped by the generator: Step)
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Tags.Add(RDJ24Tag);
}

void ARDSquareLife24::Init(ARDDungeonGenerator* InGen, ARDSection* InSection, uint32 InSeed)
{
	Gen = InGen; Section = InSection; TownSeed = InSeed;
	bModern = InGen && InGen->TownPlan == 5;
	SndR.Initialize((int32)(InSeed ^ 0x50D24u));
	LayClutter();
	if (RDAnimals24On()) MakeAnimals();
	InitSound();
	UE_LOG(LogRDList24j, Log, TEXT("RDSQUARELIFE24 %s's square: %d pieces in %d components (%d candidates, %d refused), %d lines, %d animals, %d hawkers' stands%s; seed %u"),
		InGen ? *InGen->TownName : TEXT("?"), Laid.Num(), Hisms.Num(), CandidatesSeen, Refused, Lines.Num(), Animals.Num(), Hawks.Num(), bSmithy ? TEXT(", the smithy") : TEXT(""), TownSeed);
}

void ARDSquareLife24::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Bed) Bed->Stop();
	Super::EndPlay(Reason);
}

void ARDSquareLife24::Clear()
{
	ClearClutter();
	ClearAnimals();
	if (Bed) { Bed->Stop(); Bed->DestroyComponent(); Bed = nullptr; }
	Hawks.Reset();
}

// ------------------------------------------------------------------------------------------------ the clutter
void ARDSquareLife24::ClearClutter()
{
	for (TPair<FName, TObjectPtr<UHierarchicalInstancedStaticMeshComponent>>& Kv : Hisms) if (Kv.Value) Kv.Value->DestroyComponent();
	Hisms.Reset(); Laid.Reset(); Lines.Reset(); RefusedWhy.Reset();
	CandidatesSeen = Refused = 0;
	if (ARDSection* S = Section.Get()) S->ClearClutter24Feet();
}

void ARDSquareLife24::LayClutter()
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	const bool bOn = RDClutter24On();
	LaidKey = G ? (G->CrowdChoice24() * 4 + (G->IsMarketDay24() ? 2 : 0) + (bOn ? 1 : 0)) : -1;
	if (!G || !S || !bOn || !GetWorld()) return;
	UWorld* W = GetWorld();
	const float M = S->TileSize24();
	const float Share = G->ClutterShareNow24();
	const bool bMarket = G->IsMarketDay24();
	LaidShare = Share; ++Lays; LaidRound = (int64)S->TownRound24(); LaidAt = W->GetTimeSeconds();
	const FString Pre = bModern ? TEXT("Heaven.Clutter24.") : TEXT("Town.Clutter24.");
	uint32 Draw = 0;
	auto Next = [&]() { return RDJ24Hash(TownSeed, ++Draw); };
	auto U = [&]() { return RDJ24Unit(Next()); };
	auto Ground = [&](const FVector& P) { return FVector(P.X, P.Y, S->CrowdGroundZ24(FVector2D(P))); };

	// (a piece and its variants by name: "<name>", "<name>_2", "<name>_3"...)
	auto Variants = [&](const TCHAR* Name) -> TArray<FName>
	{
		TArray<FName> Out;
		const FName Base(*(Pre + Name));
		if (G->Piece(Base)) Out.Add(Base);
		for (int32 K = 2; K <= 6; ++K) { const FName V(*FString::Printf(TEXT("%s%s_%d"), *Pre, Name, K)); if (G->Piece(V)) Out.Add(V); }
		return Out;
	};
	// (what will be laid: the whole High layout first, each kept afterwards by a hash of its own under the share)
	struct FWant { FName Kind; FName Piece; FTransform Xf; FRDClutter24 Rec; bool bKeepAlways = false; int32 Group = -1; };
	TArray<FWant> Want;
	auto Refuse = [&](const FString& Why) { ++Refused; ++RefusedWhy.FindOrAdd(FName(*Why.Left(40))); };
	auto Clear3D = [&](const FVector& C, const FVector& Half) -> bool
	{
		FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDSquareLife24), false, this);
		// (what the town has built there, not who passes: a crowd member's capsule near her made the layout differ from laying to laying)
		FCollisionObjectQueryParams Op; Op.AddObjectTypesToQuery(ECC_WorldStatic);
		return !W->OverlapAnyTestByObjectType(C, FQuat::Identity, Op, FCollisionShape::MakeBox(Half), Qp);
	};
	// (PR 8's performers with their rings of onlookers (2.8 m round them); PR 7's queues are in the stand's rule (Clutter24Why) and its passers'
	// ways in are the roads' mouths and the doors, both there too: never the crowd's live places, laid off the clutter in turn (v27))
	TArray<FVector> Rings;
	if (const ARDSquare24* Ev = G->Square24.Get()) for (const FRDSqAct24& A : Ev->Acts) Rings.Add(A.At);
	auto OffOthers = [&](const FVector& P, float R) -> FString
	{
		for (const FVector& A : Rings) if (FVector::Dist2D(A, P) < 360.f + R) return TEXT("a performer's ring");
		for (const ARDSection::FTownWork& Wk : S->TownWorks) if (FVector::Dist2D(Wk.At, P) < 80.f + R) return TEXT("a place of work, by its size");
		return FString();
	};
	// (the list of 2026-12-17, PR 2: each posted awning's feet, by its want (the review of PR #284: the awning's own record is on a wall, R 0,
	// and kept nothing off its posts))
	TArray<TPair<int32, FVector>> PostFeet29;
	auto ApartFrom = [&](const FVector& P, float R, bool bSolidOnly) -> bool
	{
		for (const TPair<int32, FVector>& Pf : PostFeet29) if (FVector::Dist2D(Pf.Value, P) < RDAwPost29R + R + 15.f) return false;
		for (const FWant& Wn : Want)
		{
			if (bSolidOnly && !Wn.Rec.bSolid) continue;
			if (Wn.Rec.Place == 4 || Wn.Rec.Place == 5 || Wn.Rec.Place == 3 || Wn.Rec.Place == 2) continue;
			if (FVector::Dist2D(Wn.Rec.At, P) < Wn.Rec.R + R + 15.f) return false;
		}
		return true;
	};
	auto AddWant = [&](FName Kind, FName Piece, const FVector& At, const FRotator& Rot, const FVector& Scale, float R, uint8 Place, bool bSolid, float Top, bool bAlways = false, int32 Group = -1)
	{
		FWant Wn; Wn.Kind = Kind; Wn.Piece = Piece; Wn.bKeepAlways = bAlways; Wn.Group = Group;
		const FRDPiece* P = G->Piece(Piece);
		Wn.Xf = (P ? P->Adjust : FTransform::Identity) * FTransform(Rot, At, Scale);
		Wn.Rec.Kind = Kind; Wn.Rec.Piece = Piece; Wn.Rec.At = At; Wn.Rec.Yaw = Rot.Yaw; Wn.Rec.R = R; Wn.Rec.Place = Place; Wn.Rec.bSolid = bSolid; Wn.Rec.Top = Top;
		Want.Add(Wn);
	};

	// ---- the walls round the square, in an order drawn from the town's hash
	TArray<FVector> WAt, WOut; TArray<int32> WBld;
	S->SquareWalls24(WAt, WOut, WBld);
	TArray<int32> Order; for (int32 I = 0; I < WAt.Num(); ++I) Order.Add(I);
	for (int32 I = Order.Num() - 1; I > 0; --I) Order.Swap(I, (int32)(Next() % (uint32)(I + 1)));
	int32 Cursor = 0;
	auto NextWall = [&]() -> int32 { if (Order.Num() == 0) return -1; const int32 I = Order[Cursor % Order.Num()]; ++Cursor; return I; };

	// ---- by the walls: the solid pieces (a footprint each; the crates sometimes two high)
	struct FWallKind { const TCHAR* Name; int32 Count; float Fallback; bool bAlong; bool bTip; };
	const TArray<FWallKind> WallKinds = bModern
		? TArray<FWallKind>{ { TEXT("Bin"), 8, 35.f, false, false }, { TEXT("NewsBox"), 4, 35.f, false, false }, { TEXT("Bike"), 6, 30.f, true, false } }
		: TArray<FWallKind>{ { TEXT("Barrel"), 10, 32.f, false, false }, { TEXT("Crate"), 10, 36.f, false, false }, { TEXT("Sack"), 8, 28.f, false, false }, { TEXT("Basket"), 5, 26.f, false, true },
		                     { TEXT("Post"), 1, 10.f, false, false } };
	for (const FWallKind& K : WallKinds)
	{
		const TArray<FName> Vs = Variants(K.Name);
		if (Vs.Num() == 0) { ++RefusedWhy.FindOrAdd(FName(*FString::Printf(TEXT("no piece %s"), K.Name))); continue; }
		int32 Made = 0;
		for (int32 Try = 0; Try < K.Count * 6 && Made < K.Count && Order.Num() > 0; ++Try)
		{
			const int32 Wi = NextWall();
			const FName Pc = Vs[(int32)(Next() % (uint32)Vs.Num())];
			const FRDPiece* P = G->Piece(Pc);
			const FVector Sz = P ? P->Size : FVector(K.Fallback * 2.f);
			// (its footprint's half: across the wall for one leaning along it (a bike), else its larger side)
			const float Depth = K.bAlong ? FMath::Min(Sz.X, Sz.Y) * 0.5f : FMath::Max(Sz.X, Sz.Y) * 0.5f;
			const float R = K.bAlong ? FMath::Max(Sz.X, Sz.Y) * 0.5f : Depth;
			const FVector Along(-WOut[Wi].Y, WOut[Wi].X, 0.f);
			const float Off = (U() - 0.5f) * (M - 2.f * R - 40.f);
			const FVector At = Ground(WAt[Wi] + WOut[Wi] * (30.f + Depth) + Along * Off);
			++CandidatesSeen;
			FString Why = S->Clutter24Why(At, FMath::Min(R, 45.f) * 0.8f, false); if (Why.IsEmpty()) Why = OffOthers(At, FMath::Min(R, 45.f) * 0.8f);
			if (!Why.IsEmpty()) { Refuse(Why); continue; }
			if (!ApartFrom(At, R, false)) { Refuse(TEXT("near another piece")); continue; }
			if (!Clear3D(At + FVector(0, 0, Sz.Z * 0.5f + 8.f), FVector(Depth * 0.8f, Depth * 0.8f, FMath::Max(Sz.Z * 0.5f - 6.f, 5.f)))) { Refuse(TEXT("something stands there")); continue; }
			const float Yaw = RDJ24Yaw(WOut[Wi]) + (K.bAlong ? 90.f : (U() - 0.5f) * 50.f);
			const FRotator Rot = K.bTip ? FRotator(0.f, Yaw, 78.f) : FRotator(0.f, Yaw, 0.f);
			const float S1 = K.bAlong ? 1.f : FMath::Lerp(0.92f, 1.08f, U());
			const FName Kind(K.Name);
			const int32 Grp = Want.Num();
			AddWant(Kind, Pc, At + (K.bTip ? FVector(0, 0, Sz.Y * 0.35f) : FVector::ZeroVector), Rot, FVector(S1), R, 0, true, Sz.Z * S1, Kind == TEXT("Post"), Grp);
			++Made;
			// (a crate on a crate now and then)
			if (Kind == TEXT("Crate") && U() < 0.35f)
			{
				// (on top: no footprint of its own; the bottom one's top is the stack's)
				AddWant(Kind, Pc, At + FVector(0, 0, Sz.Z * S1), FRotator(0.f, Yaw + (U() - 0.5f) * 40.f, 0.f), FVector(S1 * 0.95f), 0.f, 0, false, Sz.Z * S1 * 1.95f, false, Grp);
				Want[Grp].Rec.Top = Sz.Z * S1 * 1.95f;
			}
		}
	}

	// ---- Heaven: boxes by the shops' doors, cones near the kerbs
	if (bModern)
	{
		const TArray<FName> Boxes = Variants(TEXT("Cardboard"));
		if (Boxes.Num() > 0)
			for (int32 Bi = 0; Bi < S->TownBlds.Num(); ++Bi)
			{
				const ARDSection::FTownBld& B = S->TownBlds[Bi];
				if ((B.Kind != TK_Shop && B.Kind != TK_Store) || B.DoorSide < 0 || B.DoorSide > 3) continue;
				const FIntPoint Od = RDJ24Dir4[B.DoorSide];
				if (!FIntRect(S->TownSquare.Min - FIntPoint(RDJ24Ext, RDJ24Ext), S->TownSquare.Max + FIntPoint(RDJ24Ext, RDJ24Ext)).Contains(B.DoorTile + Od)) continue;
				const FVector Out(Od.X, Od.Y, 0.f), Side(-Od.Y, Od.X, 0.f);
				const FVector Door = S->LocalToWorld(B.DoorTile) + Out * (M * 0.5f);
				for (int32 K = 0; K < 2; ++K)
				{
					const FName Pc = Boxes[(int32)(Next() % (uint32)Boxes.Num())];
					const FRDPiece* P = G->Piece(Pc);
					const FVector Sz = P ? P->Size : FVector(60.f);
					const float R = FMath::Max(Sz.X, Sz.Y) * 0.5f;
					const FVector At = Ground(Door + Out * (30.f + R) + Side * ((K == 0 ? 1.f : -1.f) * (200.f + U() * 80.f)));
					++CandidatesSeen;
					FString Why = S->Clutter24Why(At, FMath::Min(R, 40.f) * 0.8f, false); if (Why.IsEmpty()) Why = OffOthers(At, FMath::Min(R, 40.f) * 0.8f);
					if (!Why.IsEmpty()) { Refuse(Why); continue; }
					if (!ApartFrom(At, R, false)) { Refuse(TEXT("near another piece")); continue; }
					if (!Clear3D(At + FVector(0, 0, Sz.Z * 0.5f + 8.f), FVector(R * 0.8f, R * 0.8f, FMath::Max(Sz.Z * 0.5f - 6.f, 5.f)))) { Refuse(TEXT("something stands there")); continue; }
					AddWant(TEXT("Cardboard"), Pc, At, FRotator(0.f, RDJ24Yaw(Out) + (U() - 0.5f) * 30.f, 0.f), FVector(1.f), R, 0, true, Sz.Z);
				}
			}
		const TArray<FName> Cones = Variants(TEXT("Cone"));
		for (int32 K = 0, Made = 0; K < 60 && Made < 6 && Cones.Num() > 0; ++K)
		{
			const FVector Lo = S->LocalToWorld(S->TownSquare.Min), Hi = S->LocalToWorld(S->TownSquare.Max - FIntPoint(1, 1));
			const FVector At = Ground(FVector(FMath::Lerp(Lo.X, Hi.X, U()), FMath::Lerp(Lo.Y, Hi.Y, U()), 0.f));
			++CandidatesSeen;
			FString Why = S->Clutter24Why(At, 25.f, false); if (Why.IsEmpty()) Why = OffOthers(At, 25.f);
			if (!Why.IsEmpty()) { Refuse(Why); continue; }
			if (!ApartFrom(At, 25.f, false)) { Refuse(TEXT("near another piece")); continue; }
			const FName Pc = Cones[(int32)(Next() % (uint32)Cones.Num())];
			AddWant(TEXT("Cone"), Pc, At, FRotator(0.f, U() * 360.f, 0.f), FVector(1.f), 22.f, 0, true, G->Piece(Pc) ? G->Piece(Pc)->Size.Z : 60.f);
			++Made;
		}
	}

	// ---- flat on the ground: straw by the walls, dung, puddles (walkable: no footprint)
	{
		const FVector Lo = S->LocalToWorld(S->TownSquare.Min), Hi = S->LocalToWorld(S->TownSquare.Max - FIntPoint(1, 1));
		struct FFlatKind { const TCHAR* Name; int32 Count; bool bWall; bool bMedieval; };
		const FFlatKind Flats[3] = { { TEXT("Straw"), 8, true, true }, { TEXT("Dung"), 12, false, true }, { TEXT("Puddle"), 8, false, false } };
		for (const FFlatKind& K : Flats)
		{
			if (bModern && K.bMedieval) continue;
			const TArray<FName> Vs = Variants(K.Name);
			if (Vs.Num() == 0) { ++RefusedWhy.FindOrAdd(FName(*FString::Printf(TEXT("no piece %s"), K.Name))); continue; }
			int32 Made = 0;
			for (int32 Try = 0; Try < K.Count * 8 && Made < K.Count; ++Try)
			{
				const FName Pc = Vs[(int32)(Next() % (uint32)Vs.Num())];
				const FRDPiece* P = G->Piece(Pc);
				FVector Sc(1.f);
				const bool bPuddle = FCString::Strcmp(K.Name, TEXT("Puddle")) == 0, bDung = FCString::Strcmp(K.Name, TEXT("Dung")) == 0;
				if (bPuddle) Sc = FVector(FMath::Lerp(1.3f, 2.6f, U()), FMath::Lerp(0.8f, 1.6f, U()), 1.f);
				if (bDung) Sc = FVector(FMath::Lerp(0.8f, 1.3f, U()), FMath::Lerp(0.7f, 1.1f, U()), FMath::Lerp(0.3f, 0.45f, U()));
				const FVector Sz = (P ? P->Size : FVector(60.f)) * Sc;
				const float R = FMath::Max(Sz.X, Sz.Y) * 0.5f;
				FVector At;
				if (K.bWall && WAt.Num() > 0 && (Try % 2) == 0)
				{
					const int32 Wi = NextWall();
					const FVector Along(-WOut[Wi].Y, WOut[Wi].X, 0.f);
					At = WAt[Wi] + WOut[Wi] * (40.f + R + U() * 60.f) + Along * ((U() - 0.5f) * 180.f);
				}
				else At = FVector(FMath::Lerp(Lo.X, Hi.X, U()), FMath::Lerp(Lo.Y, Hi.Y, U()), 0.f);
				At = Ground(At);
				++CandidatesSeen;
				FString Why = S->Clutter24Why(At, FMath::Min(R, 60.f) * 0.7f, true); if (Why.IsEmpty()) Why = OffOthers(At, R);
				if (!Why.IsEmpty()) { Refuse(Why); continue; }
				if (!ApartFrom(At, R, false)) { Refuse(TEXT("near another piece")); continue; }
				const float Yaw = U() * 360.f;
				// (a puddle and dung a hair over the cobbles, as the ground's height there says)
				const FVector Lift(0.f, 0.f, bPuddle ? 0.6f : bDung ? 1.5f : 0.f);
				const int32 Gi = Want.Num();
				AddWant(FName(K.Name), Pc, At + Lift, FRotator(0.f, Yaw, 0.f), Sc, R, 1, false, Sz.Z, false, Gi);
				// (dung in a small heap: two more beside it)
				if (bDung)
					for (int32 J = 0; J < 2; ++J)
					{
						const FVector Pe = At + Lift + FVector((U() - 0.5f) * 30.f, (U() - 0.5f) * 30.f, 1.f);
						const FRotator Re(0.f, U() * 360.f, 0.f); const FVector Se = Sc * FMath::Lerp(0.6f, 0.9f, U());
						if (S->Clutter24Why(Pe, 5.f, true).IsEmpty()) AddWant(FName(K.Name), Pc, Pe, Re, Se, 0.f, 1, false, Sz.Z, false, Gi);
					}
				++Made;
			}
		}
	}

	// ---- under the stands: cabbage leaves and a dropped cabbage (medieval)
	if (!bModern)
	{
		const TArray<FName> Leaves = Variants(TEXT("Leaf")), Cabbages = Variants(TEXT("Cabbage"));
		for (const ARDSection::FTownSpot& Sp : S->TownSpots)
		{
			if (Sp.Kind != TS_Stall || !S->TownSquare.Contains(S->WorldToLocal(Sp.At))) continue;
			const FVector F = RDJ24Dir(Sp.Yaw), Side = RDJ24Dir(Sp.Yaw + 90.f);
			const int32 Grp = Want.Num();
			for (int32 K = 0; K < 4 && Leaves.Num() > 0; ++K)
			{
				const FVector At = Ground(Sp.At + F * FMath::Lerp(-40.f, 120.f, U()) + Side * ((U() - 0.5f) * 240.f)) + FVector(0, 0, 0.8f + K * 0.15f);
				AddWant(TEXT("Leaf"), Leaves[(int32)(Next() % (uint32)Leaves.Num())], At, FRotator(0.f, U() * 360.f, 0.f), FVector(FMath::Lerp(0.8f, 1.4f, U()), FMath::Lerp(0.5f, 0.8f, U()), 1.f), 10.f, 2, false, 1.f, false, Grp);
			}
			if (Cabbages.Num() > 0 && U() < 0.5f)
			{
				const FVector At = Ground(Sp.At + F * FMath::Lerp(0.f, 110.f, U()) + Side * ((U() - 0.5f) * 220.f));
				AddWant(TEXT("Cabbage"), Cabbages[(int32)(Next() % (uint32)Cabbages.Num())], At, FRotator(U() * 30.f, U() * 360.f, 0.f), FVector(1.f), 12.f, 2, false, 18.f, false, Grp);
			}
		}
	}

	// ---- the gutter down the middle of the main road through the square (medieval; kept whole, whatever the share)
	if (!bModern)
		if (const FRDPiece* Gp = G->Piece(FName(*(Pre + TEXT("Gutter")))))
		{
			int32 Best = -1, BestN = 0;
			for (int32 I = 0; I < S->TownRoads.Num(); ++I)
			{
				const FIntRect& Rr = S->TownRoads[I];
				if (FMath::Min(Rr.Width(), Rr.Height()) > 5 || (Rr.Min == S->TownSquare.Min && Rr.Max == S->TownSquare.Max)) continue;
				const FIntRect X(FIntPoint(FMath::Max(Rr.Min.X, S->TownSquare.Min.X), FMath::Max(Rr.Min.Y, S->TownSquare.Min.Y)), FIntPoint(FMath::Min(Rr.Max.X, S->TownSquare.Max.X), FMath::Min(Rr.Max.Y, S->TownSquare.Max.Y)));
				const int32 N_ = (X.Max.X > X.Min.X && X.Max.Y > X.Min.Y) ? X.Area() : 0;
				if (N_ > BestN) { BestN = N_; Best = I; }
			}
			if (Best >= 0)
			{
				const FIntRect& Rr = S->TownRoads[Best];
				const bool bAlongY = Rr.Width() <= Rr.Height();
				const float Yaw = bAlongY ? 90.f : 0.f;
				for (int32 K = bAlongY ? Rr.Min.Y : Rr.Min.X; K < (bAlongY ? Rr.Max.Y : Rr.Max.X); ++K)
				{
					const FIntPoint T = bAlongY ? FIntPoint(Rr.Min.X + Rr.Width() / 2, K) : FIntPoint(K, Rr.Min.Y + Rr.Height() / 2);
					if (!S->TownSquare.Contains(T) || !S->IsWalkable(T)) continue;
					const FVector At = Ground(S->LocalToWorld(T));
					bool bWell = false;
					for (const ARDSection::FTownSpot& Sp : S->TownSpots) if ((Sp.Kind == TS_Well || Sp.Kind == TS_Fountain) && FVector::Dist2D(Sp.At, At) < (Sp.Kind == TS_Fountain ? 520.f : 260.f)) bWell = true;
					if (bWell) continue;
					AddWant(TEXT("Gutter"), FName(*(Pre + TEXT("Gutter"))), At + FVector(0, 0, 0.4f), FRotator(0.f, Yaw, 0.f), FVector(M / FMath::Max(Gp->Size.X, 1.f), 1.f, 1.f), 0.f, 3, false, 1.f, true);
				}
			}
		}

	// ---- on the walls: hanging signs over the homes' doors (the town's own board), awnings, the market day's banners (medieval)
	if (!bModern)
	{
		if (G->Piece(TEXT("Town.Sign")))
			for (int32 Bi = 0; Bi < S->TownBlds.Num(); ++Bi)
			{
				const ARDSection::FTownBld& B = S->TownBlds[Bi];
				if (B.Kind != TK_Home || B.State != 0 || B.DoorSide < 0 || B.DoorSide > 3) continue;
				const FIntPoint Od = RDJ24Dir4[B.DoorSide];
				if (!FIntRect(S->TownSquare.Min - FIntPoint(4, 4), S->TownSquare.Max + FIntPoint(4, 4)).Contains(B.DoorTile + Od)) continue;
				const FVector Out(Od.X, Od.Y, 0.f), Side = RDJ24Dir(RDJ24Yaw(Out) + 90.f);
				const FVector Door = S->LocalToWorld(B.DoorTile) + Out * (M * 0.5f);
				// (where the trades hang theirs: 9 cm out of the wall's line, 140 cm beside the door, 262 cm up (RDTownPlan.cpp's TownShellBuilding))
				const FVector At = Ground(Door) + Out * 9.f + Side * 140.f + FVector(0, 0, 262.f);
				AddWant(TEXT("Sign"), TEXT("Town.Sign"), At, FRotator(0.f, RDJ24Yaw(Out), 0.f), FVector(1.f), 0.f, 5, false, 0.f);
			}
		struct FHighKind { const TCHAR* Name; int32 Count; float Z; float Out; bool bMarket; int32 MinStoreys; };
		const FHighKind Highs[2] = { { TEXT("Awning"), 6, 250.f, 0.f, false, 1 }, { TEXT("Banner"), 6, 380.f, 6.f, true, 2 } };
		for (const FHighKind& K : Highs)
		{
			if (K.bMarket && !bMarket) continue;
			const TArray<FName> Vs = Variants(K.Name);
			if (Vs.Num() == 0) { ++RefusedWhy.FindOrAdd(FName(*FString::Printf(TEXT("no piece %s"), K.Name))); continue; }
			int32 Made = 0;
			for (int32 Try = 0; Try < K.Count * 6 && Made < K.Count && Order.Num() > 0; ++Try)
			{
				const int32 Wi = NextWall();
				const ARDSection::FTownBld& B = S->TownBlds[WBld[Wi]];
				++CandidatesSeen;
				if (B.Storeys < K.MinStoreys || B.State != 0) { Refuse(TEXT("a low or ruined building")); continue; }
				// (not over a door, nor where another hangs)
				bool bDoor = false;
				if (B.DoorSide >= 0 && B.DoorSide <= 3)
				{
					const FIntPoint Od = RDJ24Dir4[B.DoorSide];
					const FVector Door = S->LocalToWorld(B.DoorTile) + FVector(Od.X, Od.Y, 0.f) * (M * 0.5f);
					if (FVector::Dist2D(Door, WAt[Wi]) < 220.f) bDoor = true;
				}
				if (bDoor) { Refuse(TEXT("over a door")); continue; }
				bool bTaken = false;
				for (const FWant& Wn : Want) if (Wn.Rec.Place == 5 && FVector::Dist2D(Wn.Rec.At, WAt[Wi]) < 260.f) bTaken = true;
				if (bTaken) { Refuse(TEXT("a wall hung already")); continue; }
				const FName Pc = Vs[(int32)(Next() % (uint32)Vs.Num())];
				const FRDPiece* P = G->Piece(Pc);
				const float Depth = P ? P->Size.X * 0.5f : 40.f;
				FVector At = Ground(WAt[Wi]) + WOut[Wi] * (K.Out + (K.Out > 0.f ? 0.f : Depth + 12.f)) + FVector(0, 0, K.Z);
				// (the list of 2026-12-17, PR 2: a piece with posts of its own stands on them, its top under the eaves; its feet off what the
				// flat things keep off and off the solid pieces (RDList29a.cpp; rd.Awning29 0 hangs it at its height as before))
				FVector Sc29(1.f); FString Why29; TArray<FVector> Feet29;
				if (!RDAwningStand29(G, S, this, Pc, RDJ24Yaw(WOut[Wi]), WAt[Wi], B.Storeys,
					[&](const FVector& Foot29, FString& FootWhy29) { FootWhy29 = RDAwningFootWhy29(S->Clutter24Why(Foot29, RDAwPost29R, true, false, true)); if (FootWhy29.IsEmpty() && !ApartFrom(Foot29, RDAwPost29R, true)) FootWhy29 = TEXT("a solid piece"); return FootWhy29.IsEmpty(); }, At, Sc29, Why29, &Feet29))
				{ Refuse(Why29); continue; }
				AddWant(FName(K.Name), Pc, At, FRotator(0.f, RDJ24Yaw(WOut[Wi]), 0.f), Sc29, 0.f, 5, false, 0.f);
				// (a posted one's feet kept off by what comes after: the poles here, list 26's clutter by their records and footprints)
				for (const FVector& F29 : Feet29) PostFeet29.Add(TPair<int32, FVector>(Want.Num() - 1, F29));
				++Made;
			}
		}
	}

	// ---- overhead: bunting and laundry strung between two buildings over the square (medieval), each line traced clear first
	if (!bModern)
	{
		const FName Rope(*(Pre + TEXT("Rope")));
		const bool bRope = G->Piece(Rope) != nullptr;
		TArray<FName> Pens, Cloths;
		for (const TCHAR* C : RDJ24Pennants) if (G->Piece(FName(*FString::Printf(TEXT("%sPennant_%s"), *Pre, C)))) Pens.Add(FName(*FString::Printf(TEXT("%sPennant_%s"), *Pre, C)));
		for (const TCHAR* C : RDJ24Cloths) if (G->Piece(FName(*FString::Printf(TEXT("%sCloth_%s"), *Pre, C)))) Cloths.Add(FName(*FString::Printf(TEXT("%sCloth_%s"), *Pre, C)));
		// (the anchors: square walls of buildings two storeys or more, 12 cm out of the wall's line)
		TArray<int32> Anch;
		for (int32 I = 0; I < WAt.Num(); ++I) if (S->TownBlds[WBld[I]].Storeys >= 2 && S->TownBlds[WBld[I]].State == 0) Anch.Add(I);
		RefusedWhy.FindOrAdd(*FString::Printf(TEXT("lines: %d anchors of %d walls"), Anch.Num(), WAt.Num()));
		for (int32 I = Anch.Num() - 1; I > 0; --I) Anch.Swap(I, (int32)(Next() % (uint32)(I + 1)));
		auto Crosses = [](const FVector& A, const FVector& B, const FVector& C, const FVector& D) -> bool
		{
			auto Cr = [](const FVector& O, const FVector& P, const FVector& Q) { return (P.X - O.X) * (Q.Y - O.Y) - (P.Y - O.Y) * (Q.X - O.X); };
			return (Cr(A, B, C) * Cr(A, B, D) < 0.f) && (Cr(C, D, A) * Cr(C, D, B) < 0.f);
		};
		struct FLineKind { const TCHAR* Name; int32 Count; float MinL, MaxL, Z, Sag; };
		const TArray<FName> Pole = Variants(TEXT("Post"));
		const FLineKind LKs[2] = { { TEXT("Bunting"), 4, 900.f, 5000.f, 430.f, 0.03f }, { TEXT("Laundry"), 3, 350.f, 1200.f, 360.f, 0.07f } };
		int32 LineNo = 0;
		for (const FLineKind& K : LKs)
		{
			const bool bBunting = FCString::Strcmp(K.Name, TEXT("Bunting")) == 0;
			if (!bRope || (bBunting ? Pens.Num() : Cloths.Num()) == 0) { ++RefusedWhy.FindOrAdd(FName(*FString::Printf(TEXT("no pieces for %s"), K.Name))); continue; }
			int32 Made = 0;
			for (int32 Ai = 0; Ai < Anch.Num() && Made < K.Count; ++Ai)
				for (int32 Bj = Ai + 1; Bj < Anch.Num() && Made < K.Count; ++Bj)
				{
					const int32 A = Anch[Ai], B = Anch[Bj];
					if (WBld[A] == WBld[B]) { ++RefusedWhy.FindOrAdd(TEXT("line: one building")); continue; }
					const FVector Pa = Ground(WAt[A]) + WOut[A] * 12.f + FVector(0, 0, K.Z), Pb = Ground(WAt[B]) + WOut[B] * 12.f + FVector(0, 0, K.Z);
					const float L = FVector::Dist2D(Pa, Pb);
					if (L < K.MinL || L > K.MaxL) { ++RefusedWhy.FindOrAdd(*FString::Printf(TEXT("%s: out of reach"), K.Name)); continue; }
					// (out over the square from both walls: each end's way out points toward the other)
					const FVector Dab = (Pb - Pa).GetSafeNormal2D();
					if (FVector::DotProduct(Dab, WOut[A]) < 0.3f || FVector::DotProduct(-Dab, WOut[B]) < 0.3f) { ++RefusedWhy.FindOrAdd(*FString::Printf(TEXT("%s: not facing"), K.Name)); continue; }
					++CandidatesSeen;
					bool bBad = false;
					for (const TPair<FVector, FVector>& Ln : Lines)
						if (Crosses(Pa, Pb, Ln.Key, Ln.Value) || FVector::Dist2D(Pa, Ln.Key) < 250.f || FVector::Dist2D(Pa, Ln.Value) < 250.f || FVector::Dist2D(Pb, Ln.Key) < 250.f || FVector::Dist2D(Pb, Ln.Value) < 250.f) bBad = true;
					if (bBad) { Refuse(TEXT("a line's way taken")); continue; }
					// (the sagging line traced clear in four pieces, its ends pulled 40 cm in)
					const float Sag = K.Sag * L;
					auto Pt = [&](float T) { return FMath::Lerp(Pa, Pb, T) - FVector(0, 0, Sag * 4.f * T * (1.f - T)); };
					FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDSquareLife24Line), true, this);
					const float T0 = 40.f / L, T1 = 1.f - 40.f / L;
					for (int32 J = 0; J < 4 && !bBad; ++J)
					{
						FHitResult H;
						if (W->LineTraceSingleByChannel(H, Pt(FMath::Lerp(T0, T1, J / 4.f)), Pt(FMath::Lerp(T0, T1, (J + 1) / 4.f)), ECC_Visibility, Qp)) bBad = true;
					}
					if (bBad) { Refuse(TEXT("a line meets something")); continue; }
					Lines.Add(TPair<FVector, FVector>(Pa, Pb));
					++Made; ++LineNo;
					const int32 Grp = Want.Num();
					const FName Kind(K.Name);
					// (the rope: a piece a straight run along the sag, 100 cm along its +X)
					const int32 Segs = FMath::Max(4, FMath::CeilToInt(L / 120.f));
					for (int32 J = 0; J < Segs; ++J)
					{
						const FVector P0 = Pt((float)J / Segs), P1 = Pt((float)(J + 1) / Segs);
						AddWant(Kind, Rope, P0, (P1 - P0).Rotation(), FVector(FVector::Dist(P0, P1) / 100.f, 1.f, 1.f), 0.f, 4, false, 0.f, false, Grp);
					}
					const float LineYaw = RDJ24Yaw(Pb - Pa);
					if (bBunting)
					{
						const int32 Np = FMath::FloorToInt(L / 40.f);
						for (int32 J = 1; J < Np; ++J)
							AddWant(Kind, Pens[(J + LineNo) % Pens.Num()], Pt((float)J / Np) - FVector(0, 0, 1.f), FRotator(0.f, LineYaw, 0.f), FVector(1.f), 0.f, 4, false, 0.f, false, Grp);
					}
					else
					{
						float Tt = 60.f;
						while (Tt < L - 80.f)
						{
							const float Wd = FMath::Lerp(40.f, 95.f, U()), Ht = FMath::Lerp(50.f, 110.f, U());
							const float Mid = Tt + Wd * 0.5f;
							if (Mid > L - 60.f) break;
							AddWant(Kind, Cloths[(int32)(Next() % (uint32)Cloths.Num())], Pt(Mid / L) - FVector(0, 0, 1.f), FRotator(0.f, LineYaw, 0.f), FVector(Wd / 100.f, 1.f, Ht / 100.f), 0.f, 4, false, 0.f, false, Grp);
							Tt += Wd + FMath::Lerp(15.f, 45.f, U());
						}
					}
				}
		}

		// ---- bunting on poles where the walls gave too few lines (v28: none of Brokenspire's walls faced another within reach and in sight): two
		// poles on the square's open ground 8 to 16 m apart, off everything a solid piece keeps off, the line between their tops traced clear
		if (bRope && Pens.Num() > 0 && Pole.Num() > 0 && Lines.Num() < 2)
		{
			const FVector Lo = S->LocalToWorld(S->TownSquare.Min), Hi = S->LocalToWorld(S->TownSquare.Max - FIntPoint(1, 1));
			const FRDPiece* Pp = G->Piece(Pole[0]);
			const float PoleH = 420.f, Zs = PoleH / FMath::Max(Pp ? (float)Pp->Size.Z : 110.f, 1.f);
			auto FreePole = [&](FVector& Out) -> bool
			{
				for (int32 Tr = 0; Tr < 30; ++Tr)
				{
					const FVector P = Ground(FVector(FMath::Lerp(Lo.X, Hi.X, U()), FMath::Lerp(Lo.Y, Hi.Y, U()), 0.f));
					if (!S->Clutter24Why(P, 40.f, false).IsEmpty() || !OffOthers(P, 40.f).IsEmpty() || !ApartFrom(P, 40.f, false)) continue;
					if (!Clear3D(P + FVector(0, 0, PoleH * 0.5f + 8.f), FVector(15.f, 15.f, PoleH * 0.5f - 6.f))) continue;
					Out = P; return true;
				}
				return false;
			};
			for (int32 Tr = 0; Tr < 25 && Lines.Num() < 2; ++Tr)
			{
				FVector A, B;
				if (!FreePole(A) || !FreePole(B)) { Refuse(TEXT("poles: no ground")); continue; }
				const float L = FVector::Dist2D(A, B);
				if (L < 800.f || L > 1600.f) { ++RefusedWhy.FindOrAdd(TEXT("poles: out of reach")); continue; }
				const FVector Pa = A + FVector(0, 0, PoleH - 15.f), Pb = B + FVector(0, 0, PoleH - 15.f);
				bool bBad = false;
				for (const TPair<FVector, FVector>& Ln : Lines) if (Crosses(Pa, Pb, Ln.Key, Ln.Value)) bBad = true;
				const float Sag = 0.05f * L;
				auto Pt = [&](float Tt) { return FMath::Lerp(Pa, Pb, Tt) - FVector(0, 0, Sag * 4.f * Tt * (1.f - Tt)); };
				FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDSquareLife24Pole), true, this);
				for (int32 J = 0; J < 4 && !bBad; ++J) { FHitResult H; if (W->LineTraceSingleByChannel(H, Pt(0.05f + 0.9f * J / 4.f), Pt(0.05f + 0.9f * (J + 1) / 4.f), ECC_Visibility, Qp)) bBad = true; }
				if (bBad) { Refuse(TEXT("poles: the line meets something")); continue; }
				Lines.Add(TPair<FVector, FVector>(Pa, Pb)); ++LineNo;
				const int32 Grp = Want.Num();
				const FName Kind(TEXT("Bunting"));
				const int32 Segs = FMath::Max(4, FMath::CeilToInt(L / 120.f));
				for (int32 J = 0; J < Segs; ++J)
				{
					const FVector P0 = Pt((float)J / Segs), P1 = Pt((float)(J + 1) / Segs);
					AddWant(Kind, Rope, P0, (P1 - P0).Rotation(), FVector(FVector::Dist(P0, P1) / 100.f, 1.f, 1.f), 0.f, 4, false, 0.f, false, Grp);
				}
				const float LineYaw = RDJ24Yaw(Pb - Pa);
				const int32 Np = FMath::FloorToInt(L / 40.f);
				for (int32 J = 1; J < Np; ++J)
					AddWant(Kind, Pens[(J + LineNo) % Pens.Num()], Pt((float)J / Np) - FVector(0, 0, 1.f), FRotator(0.f, LineYaw, 0.f), FVector(1.f), 0.f, 4, false, 0.f, false, Grp);
				// (the poles themselves: the goat's post's piece, stretched to 4.2 m (built turned: its Adjust the identity), with a footprint)
				for (const FVector& Q : { A, B }) AddWant(TEXT("Pole"), Pole[0], Q, FRotator::ZeroRotator, FVector(1.f, 1.f, Zs), 12.f, 0, true, PoleH, false, Grp);
			}
		}
	}

	// ---- kept by the share (a group with its first: a crate's top, a heap of dung, a line's parts, a stand's leaves), then laid
	TSet<int32> DropGroup;
	for (int32 I = 0; I < Want.Num(); ++I)
	{
		const FWant& Wn = Want[I];
		const int32 Grp = Wn.Group >= 0 ? Wn.Group : I;
		if (Grp != I) continue;
		if (!Wn.bKeepAlways && RDJ24Unit(RDJ24Hash(TownSeed ^ 0xC1u, (uint32)I * 7919u + 13u)) >= Share) DropGroup.Add(I);
	}
	if (Share < 0.999f && DropGroup.Num() == 0)
	{
		int32 Best = -1; float Bu = -1.f;
		for (int32 I = 0; I < Want.Num(); ++I)
		{
			const FWant& Wn = Want[I];
			if ((Wn.Group >= 0 && Wn.Group != I) || Wn.bKeepAlways) continue;
			const float Uu = RDJ24Unit(RDJ24Hash(TownSeed ^ 0xC1u, (uint32)I * 7919u + 13u));
			if (Uu > Bu) { Bu = Uu; Best = I; }
		}
		if (Best >= 0) DropGroup.Add(Best);
	}
	TMap<FName, TArray<FTransform>> ByPiece;
	TArray<TPair<FVector, FVector>> KeptLines;
	for (int32 I = 0; I < Want.Num(); ++I)
	{
		const FWant& Wn = Want[I];
		if (DropGroup.Contains(Wn.Group >= 0 ? Wn.Group : I)) continue;
		// (the list of 2026-12-28: "in every town square, there are these grey discs": the puddles are drawn no more (RDList34a.cpp); kept off
		// above as before, so nothing else in the square moves)
		if (Wn.Kind == FName(TEXT("Puddle")) && !RDPuddles34()) continue;
		ByPiece.FindOrAdd(Wn.Piece).Add(Wn.Xf);
		Laid.Add(Wn.Rec);
		if (Wn.Rec.bSolid && Wn.Rec.R > 0.f) S->AddClutter24Foot(Wn.Kind, Wn.Rec.At, Wn.Rec.R);
		for (const TPair<int32, FVector>& Pf : PostFeet29)
		{
			if (Pf.Key != I) continue;
			FRDClutter24 Rp; Rp.Kind = TEXT("AwningPost"); Rp.Piece = Wn.Piece; Rp.At = Pf.Value; Rp.Yaw = Wn.Rec.Yaw; Rp.R = RDAwPost29R; Rp.Place = 6; Rp.bSolid = true;
			Laid.Add(Rp);
			S->AddClutter24Foot(Rp.Kind, Rp.At, Rp.R);
		}
	}
	// (the lines kept: those whose parts were kept)
	{
		TArray<TPair<FVector, FVector>> All = Lines; Lines.Reset();
		for (const TPair<FVector, FVector>& Ln : All)
			for (const FRDClutter24& C : Laid) if (C.Place == 4 && FVector::Dist(C.At, Ln.Key) < 1.f) { Lines.Add(Ln); break; }
	}
	for (TPair<FName, TArray<FTransform>>& Kv : ByPiece)
	{
		const FRDPiece* P = G->Piece(Kv.Key);
		if (!P || !P->Mesh || Kv.Value.Num() == 0) continue;
		UHierarchicalInstancedStaticMeshComponent* C = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
		C->SetStaticMesh(P->Mesh);
		if (P->Material) C->SetMaterial(0, P->Material);
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(RootComponent);
		C->SetCanEverAffectNavigation(false);
		C->ComponentTags.Add(RDJ24Tag);
		const FString Nm = Kv.Key.ToString();
		const bool bSmall = Nm.Contains(TEXT(".Dung")) || Nm.Contains(TEXT(".Leaf")) || Nm.Contains(TEXT(".Cabbage")) || Nm.Contains(TEXT(".Puddle")) || Nm.Contains(TEXT(".Gutter"));
		const bool bLine = Nm.Contains(TEXT(".Rope")) || Nm.Contains(TEXT(".Pennant_")) || Nm.Contains(TEXT(".Cloth_"));
		// (small things fade out from 40 m and cast no shadow; the lines' parts no shadow either)
		if (bSmall || bLine) C->SetCastShadow(false);
		const float Cull = P->CullDistance > 0.f ? P->CullDistance : bSmall ? 4000.f : bLine ? 7000.f : 0.f;
		if (Cull > 0.f) C->SetCullDistances(0, (int32)Cull);
		if (P->bCollision && !bSmall && !bLine)
		{
			C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			C->SetCollisionObjectType(ECC_WorldStatic);
			C->SetCollisionResponseToAllChannels(ECR_Block);
			C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		}
		else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->RegisterComponent();
		C->SetWorldTransform(FTransform::Identity);
		C->AddInstances(Kv.Value, false, true, false);
		if (Nm.Contains(TEXT(".Gutter"))) RDGutterLook25(C);          // (the list of 2026-12-07: "two reflective grey lines": its look and height, RDList25i.cpp)
		// (the list of 2026-12-24: a channel among cobbles is a bare grey slab on a city's own smooth paving (the package's pictures of 2026-12-25): not shown there)
		const FRDCityGround31* Gd31 = G->CityGroundOf31();
		if (Gd31 && Gd31->Material && Nm.Contains(TEXT(".Gutter"))) C->SetHiddenInGame(true);
		Hisms.Add(Kv.Key, C);
	}
	UE_LOG(LogRDList24j, Log, TEXT("RDCLUTTER24 %s: %d pieces of %d drawn (share %.2f%s), %d components, %d lines, %d footprints"), *G->TownName, Laid.Num(), Want.Num(), Share,
		bMarket ? TEXT(", a market day") : TEXT(""), Hisms.Num(), Lines.Num(), S->CountClutter24Feet());
}

// ------------------------------------------------------------------------------------------------ the animals
float ARDSquareLife24::ARand(FRDSquareAnimal24& A, uint32 Salt)
{
	const uint32 H = HashCombine(HashCombine(TownSeed ^ 0xA21Au, (uint32)A.Id * 2654435761u), Salt ^ (A.Draws * 40503u));
	++A.Draws;
	return RDJ24Unit(H);
}

bool ARDSquareLife24::FreeFlat(const FVector& P, float R) const
{
	const ARDSection* S = Section.Get();
	return S && S->Clutter24Why(P, R, true).IsEmpty();
}

void ARDSquareLife24::ClearAnimals()
{
	for (FRDSquareAnimal24& A : Animals)
	{
		if (A.Body) A.Body->DestroyComponent();
		if (A.Rope) A.Rope->DestroyComponent();
	}
	Animals.Reset();
	bAnimalsMade = false;
}

void ARDSquareLife24::AnimalClip(FRDSquareAnimal24& A, int8 Clip, float Rate)
{
	if (!A.Body) return;
	// (0 idle, 1 eat, 2 walk, 3 run; the list of 2026-12-07, PR 5's Blender animals: 4 sit, 5 take off (once), 6 fly, 7 flee)
	UAnimationAsset* C = Clip == 1 ? (A.Eat ? A.Eat.Get() : A.Idle.Get()) : Clip == 2 ? A.Walk.Get() : Clip == 3 ? (A.Run ? A.Run.Get() : A.Walk.Get())
		: Clip == 4 ? (A.Sit ? A.Sit.Get() : A.Idle.Get()) : Clip == 5 ? (A.TakeOff ? A.TakeOff.Get() : A.Fly ? A.Fly.Get() : A.Walk.Get())
		: Clip == 6 ? (A.Fly ? A.Fly.Get() : A.Walk.Get()) : Clip == 7 ? (A.Flee ? A.Flee.Get() : A.Run ? A.Run.Get() : A.Walk.Get()) : A.Idle.Get();
	if (!C) C = A.Idle ? A.Idle.Get() : A.Walk.Get();
	if (!C) return;
	if (A.Clip != Clip) { A.Body->PlayAnimation(C, Clip != 5 || !A.TakeOff); A.Clip = Clip; A.Playing = C; }
	if (!FMath::IsNearlyEqual(A.Rate, Rate, 0.01f)) { A.Body->SetPlayRate(Rate); A.Rate = Rate; }
}

void ARDSquareLife24::PlaceAnimal(FRDSquareAnimal24& A)
{
	if (!A.Body) return;
	A.Body->SetWorldLocationAndRotation(A.Pos + FVector(0, 0, A.MeshZ * A.Scale), FRotator(0.f, A.Yaw + A.MeshYaw, 0.f));
	if (A.Rope)
	{
		// (the goat's rope from its post's top to its neck)
		const FVector Top = A.Post + FVector(0, 0, 95.f);
		const FVector Neck = A.Pos + RDJ24Dir(A.Yaw) * (A.Reach * 0.5f) + FVector(0, 0, 55.f * A.Scale);
		const FVector D = Neck - Top;
		A.Rope->SetWorldLocationAndRotation(Top, D.Rotation());
		A.Rope->SetWorldScale3D(FVector(D.Size() / 100.f, 1.f, 1.f));
	}
}

void ARDSquareLife24::MakeAnimals()
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	ClearAnimals();
	bAnimalsMade = true;
	Animals25Key = Animals25KeyNow();
	if (!G || !S) return;
	const float Share = G->ClutterShareNow24();
	auto TownDef = [&](const TCHAR* N) -> int32
	{
		int32 I = G->TownAnimals.IndexOfByPredicate([&](const FRDTownAnimalDef& D) { return D.Name == FName(N) && D.Mesh; });
		if (I < 0) I = G->TownAnimals.IndexOfByPredicate([&](const FRDTownAnimalDef& D) { return D.Name.ToString().StartsWith(N) && D.Mesh; });
		return I;
	};
	auto FaunaDef = [&](const TCHAR* N) -> int32 { return G->WildFauna.IndexOfByPredicate([&](const FRDWildFauna& D) { return D.Name == FName(N) && D.Mesh; }); };
	// (the stands' fronts, as the crowd's: the dog's round)
	StallFronts.Reset(); StallIds.Reset();
	for (int32 I = 0; I < S->TownSpots.Num(); ++I)
	{
		const ARDSection::FTownSpot& Sp = S->TownSpots[I];
		if (Sp.Kind != TS_Stall || Sp.Bld < 0 || !S->TownSquare.Contains(S->WorldToLocal(Sp.At))) continue;
		const FVector F = RDJ24Dir(Sp.Yaw);
		for (const float Off : { 0.f, 80.f, -80.f })
		{
			const FVector P = Sp.At + F * 215.f + RDJ24Dir(Sp.Yaw + 90.f) * Off;
			if (S->CrowdFree24(P, 30.f)) { StallFronts.Add(FVector(P.X, P.Y, S->CrowdGroundZ24(FVector2D(P)))); StallIds.Add(I); break; }
		}
	}
	TArray<FVector> WAt, WOut; TArray<int32> WBld;
	S->SquareWalls24(WAt, WOut, WBld);
	uint32 Draw = 0;
	auto U = [&]() { return RDJ24Unit(RDJ24Hash(TownSeed ^ 0xA9u, ++Draw)); };
	const FVector Lo = S->LocalToWorld(S->TownSquare.Min), Hi = S->LocalToWorld(S->TownSquare.Max - FIntPoint(1, 1));
	auto FreePoint = [&](FVector& Out, float R) -> bool
	{
		for (int32 T = 0; T < 40; ++T)
		{
			const FVector P(FMath::Lerp(Lo.X, Hi.X, U()), FMath::Lerp(Lo.Y, Hi.Y, U()), 0.f);
			if (!FreeFlat(P, R)) continue;
			Out = FVector(P.X, P.Y, S->CrowdGroundZ24(FVector2D(P)));
			return true;
		}
		return false;
	};
	auto Make = [&](uint8 Kind, USkeletalMesh* Mesh, UAnimationAsset* Idle, UAnimationAsset* Eat, UAnimationAsset* Walk, UAnimationAsset* Run, float Scale, float MeshYaw, float MeshZ,
		float WalkSpeed, float WalkClip, const FVector& At) -> FRDSquareAnimal24*
	{
		if (!Mesh) return nullptr;
		FRDSquareAnimal24 A;
		A.Kind = Kind; A.Id = Animals.Num(); A.Idle = Idle; A.Eat = Eat; A.Walk = Walk; A.Run = Run; A.Scale = Scale; A.MeshYaw = MeshYaw; A.MeshZ = MeshZ;
		A.WalkSpeed = WalkSpeed; A.WalkClip = FMath::Max(WalkClip, 5.f); A.Pos = At; A.Home = At; A.Yaw = U() * 360.f;
		USkeletalMeshComponent* B = NewObject<USkeletalMeshComponent>(this);
		B->SetSkeletalMeshAsset(Mesh);
		B->SetupAttachment(RootComponent);
		B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		B->SetCanEverAffectNavigation(false);
		B->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		B->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
		B->bEnableUpdateRateOptimizations = true;
		B->SetCastShadow(Kind == 2 || Kind == 3);
		B->SetWorldScale3D(FVector(Scale));
		B->RegisterComponent();
		B->ComponentTags.Add(TEXT("RDAnimal24"));
		// (the pigeons: the hen's mesh in the stage's grey-blue (no pigeon in the packs))
		if (Kind == 1)
			if (const TObjectPtr<UMaterialInterface>* Pm = G->SquareLifeMats24.Find(TEXT("Pigeon")); Pm && *Pm)
				for (int32 K = 0; K < B->GetNumMaterials(); ++K) B->SetMaterial(K, *Pm);
		A.Body = B;
		Animals.Add(A);
		FRDSquareAnimal24& R = Animals.Last();
		AnimalClip(R, 1, 1.f);
		if (const UAnimSequenceBase* Sq = Cast<UAnimSequenceBase>(R.Eat ? R.Eat.Get() : R.Idle.Get())) B->SetPosition(U() * Sq->GetPlayLength(), false);
		R.State = 1; R.Until = 0.f;
		PlaceAnimal(R);
		return &R;
	};
	// ---- hens (not in Heaven) and pigeons (the list of 2026-12-07, PR 5: the Blender pigeons' coats in turn, SquareAnimals25; none: the hen
	// drawn small and grey-blue as list 24's)
	const TArray<int32> P25 = Defs25(1), D25 = Defs25(2), C25 = Defs25(4);
	const int32 Ch = TownDef(TEXT("Chicken"));
	if (Ch >= 0 || P25.Num() > 0)
	{
		FVector Home;
		if (Ch >= 0)
		{
			const FRDTownAnimalDef& D = G->TownAnimals[Ch];
			const int32 Hens = bModern ? 0 : 3 + FMath::RoundToInt(3.f * Share);
			for (int32 K = 0; K < Hens; ++K)
			{
				if (K % 3 == 0 && !FreePoint(Home, 60.f)) break;
				const FVector At = Home + FVector((U() - 0.5f) * 150.f, (U() - 0.5f) * 150.f, 0.f);
				if (!FreeFlat(At, 20.f)) continue;
				if (FRDSquareAnimal24* A = Make(0, D.Mesh, D.Idle, D.Graze, D.Walk, nullptr, D.Scale, D.MeshYaw, 0.f, D.WalkSpeed * D.Scale, D.WalkSpeed * D.Scale, FVector(At.X, At.Y, S->CrowdGroundZ24(FVector2D(At))))) A->Reach = 160.f;
			}
		}
		const int32 Pigeons = 4 + FMath::RoundToInt(6.f * Share);
		if (FreePoint(Home, 120.f))
			for (int32 K = 0; K < Pigeons; ++K)
			{
				const FVector At = Home + FVector((U() - 0.5f) * 220.f, (U() - 0.5f) * 220.f, 0.f);
				if (!FreeFlat(At, 10.f)) continue;
				const FVector Gr(At.X, At.Y, S->CrowdGroundZ24(FVector2D(At)));
				if (P25.Num() > 0)
				{
					const int32 Di = PickDef25(P25, K);
					const FRDSquareAnimal25& D = G->SquareAnimals25[Di];
					const float V = D.WalkClipSpeed * D.Scale;
					if (FRDSquareAnimal24* A = Make(1, D.Mesh, D.Idle, D.Eat, D.Walk, D.Run, D.Scale, D.MeshYaw, D.MeshZ, V, V, Gr)) { A->Reach = 200.f; Apply25(*A, Di); }
				}
				else
				{
					const FRDTownAnimalDef& D = G->TownAnimals[Ch];
					const float Sc = D.Scale * 0.5f;
					if (FRDSquareAnimal24* A = Make(1, D.Mesh, D.Idle, D.Graze, D.Walk, nullptr, Sc, D.MeshYaw, 0.f, D.WalkSpeed * Sc, D.WalkSpeed * Sc, Gr)) A->Reach = 200.f;
				}
			}
	}
	// ---- the dog, from stand to stand: a Blender breed (PR 5; its walk 1.3 times its stride's own speed, 60 to 110 cm/s), else the wilds'
	// wolf made small (no medieval dog in the packs)
	const int32 Wf = FaunaDef(TEXT("Wolf"));
	if (StallFronts.Num() >= 2 && (D25.Num() > 0 || Wf >= 0))
	{
		const int32 First = (int32)(RDJ24Hash(TownSeed, 0xD06u) % (uint32)StallFronts.Num());
		FRDSquareAnimal24* A = nullptr;
		if (D25.Num() > 0)
		{
			const int32 Di = PickDef25(D25, 0);
			const FRDSquareAnimal25& D = G->SquareAnimals25[Di];
			const float Clip = D.WalkClipSpeed * D.Scale;
			A = Make(2, D.Mesh, D.Idle, D.Eat, D.Walk, D.Run, D.Scale, D.MeshYaw, D.MeshZ, FMath::Clamp(Clip * 1.3f, 60.f, 110.f), Clip, StallFronts[First]);
			if (A) Apply25(*A, Di);
		}
		else
		{
			const FRDWildFauna& D = G->WildFauna[Wf];
			const float Sc = D.Scale * 0.62f;
			A = Make(2, D.Mesh, D.Idle, D.Eat, D.Walk, D.Run, Sc, D.MeshYaw, D.MeshZ, 110.f, D.WalkClipSpeed * Sc, StallFronts[First]);
		}
		if (A) { A->Stall = First; A->Visits = 1; A->Seen.Add(First); }
	}
	// ---- the goat by its post (the "Post" piece laid by a wall), on a rope
	const int32 Gt = bModern ? -1 : TownDef(TEXT("Goat"));
	if (Gt >= 0)
		for (const FRDClutter24& C : Laid)
		{
			if (C.Kind != TEXT("Post")) continue;
			const FRDTownAnimalDef& D = G->TownAnimals[Gt];
			// (a free point within its rope's reach, the post's wall behind it)
			FVector At = C.At;
			for (int32 T = 0; T < 16; ++T)
			{
				const FVector P = C.At + RDJ24Dir(U() * 360.f) * FMath::Lerp(80.f, 130.f, U());
				if (FreeFlat(P, 30.f)) { At = FVector(P.X, P.Y, S->CrowdGroundZ24(FVector2D(P))); break; }
			}
			if (At.Equals(C.At)) break;
			if (FRDSquareAnimal24* A = Make(3, D.Mesh, D.Idle, D.Graze, D.Walk, nullptr, D.Scale, D.MeshYaw, 0.f, D.WalkSpeed * D.Scale, D.WalkSpeed * D.Scale, At))
			{
				A->Post = C.At; A->Home = C.At; A->Reach = FMath::Max(D.HalfSize.X * 2.f * D.Scale, 60.f);
				if (const FRDPiece* Rp = G->Piece(TEXT("Town.Clutter24.Rope")))
				{
					UStaticMeshComponent* R = NewObject<UStaticMeshComponent>(this);
					R->SetStaticMesh(Rp->Mesh);
					if (Rp->Material) R->SetMaterial(0, Rp->Material);
					R->SetupAttachment(RootComponent);
					R->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					R->SetCastShadow(false);
					R->SetMobility(EComponentMobility::Movable);
					R->RegisterComponent();
					A->Rope = R;
				}
				PlaceAnimal(*A);
			}
			break;
		}
	// ---- cats on the crates' and barrels' tops: the Blender cat's coats in turn (PR 5; three of them, sitting), else the wilds' squirrel at
	// a cat's size (no cat in the packs)
	const int32 Sq = FaunaDef(TEXT("Squirrel"));
	if (Sq >= 0 || C25.Num() > 0)
	{
		int32 Cats = 0;
		const int32 MaxCats = C25.Num() > 0 ? 3 : 2;
		for (const FRDClutter24& C : Laid)
		{
			if (Cats >= MaxCats) break;
			if (!(C.Kind == TEXT("Crate") || C.Kind == TEXT("Barrel") || C.Kind == TEXT("Bin")) || C.Top < 50.f || U() < 0.4f) continue;
			bool bTaken = false;
			for (const FRDSquareAnimal24& O : Animals) if (O.Kind == 4 && FVector::Dist2D(O.Pos, C.At) < 50.f) bTaken = true;
			if (bTaken) continue;
			const FVector Top(C.At.X, C.At.Y, C.At.Z + C.Top);
			if (C25.Num() > 0)
			{
				const int32 Di = PickDef25(C25, Cats);
				const FRDSquareAnimal25& D = G->SquareAnimals25[Di];
				if (FRDSquareAnimal24* A = Make(4, D.Mesh, D.Idle, nullptr, D.Walk, D.Run, D.Scale, D.MeshYaw, D.MeshZ, 0.f, FMath::Max(D.WalkClipSpeed * D.Scale, 1.f), Top))
				{
					Apply25(*A, Di);
					AnimalClip(*A, 4, 1.f);
					if (const UAnimSequenceBase* Sq_ = Cast<UAnimSequenceBase>(A->Sit.Get())) A->Body->SetPosition(U() * Sq_->GetPlayLength(), false);
					++Cats;
				}
			}
			else
			{
				const FRDWildFauna& D = G->WildFauna[Sq];
				const float Sc = D.Scale * 1.25f;
				if (Make(4, D.Mesh, D.Idle, nullptr, nullptr, nullptr, Sc, D.MeshYaw, D.MeshZ, 0.f, 1.f, Top)) ++Cats;
			}
		}
	}
	UE_LOG(LogRDList24j, Log, TEXT("RDANIMALS24 %d animals (hens from %s, pigeons from %s, the dog from %s, the goat from %s, cats from %s), %d stands for the dog"), Animals.Num(),
		Ch >= 0 ? TEXT("the farm's hen") : TEXT("none"), P25.Num() > 0 ? TEXT("SquareAnimals25") : Ch >= 0 ? TEXT("the farm's hen") : TEXT("none"),
		D25.Num() > 0 ? TEXT("SquareAnimals25") : Wf >= 0 ? TEXT("the wolf") : TEXT("none"), Gt >= 0 ? TEXT("the farm's goat") : TEXT("none"),
		C25.Num() > 0 ? TEXT("SquareAnimals25") : Sq >= 0 ? TEXT("the squirrel") : TEXT("none"), StallFronts.Num());
}

void ARDSquareLife24::NextGoal(FRDSquareAnimal24& A, float Now)
{
	ARDSection* S = Section.Get();
	if (!S) return;
	switch (A.Kind)
	{
	case 2:          // (the dog: another stand, over the crowd's free tiles; a sniff there)
	{
		A.SpeedNow = 0.f;
		if (StallFronts.Num() < 2) { A.State = 0; A.Until = Now + 5.f; AnimalClip(A, A.Sit ? 4 : 0, 1.f); return; }
		// (PR 5: a Blender dog sits a while now and then after a sniff)
		if (A.Sit && A.State == 1 && ARand(A, 0x25A1u) < 0.3f) { A.State = 0; A.Until = Now + FMath::Lerp(4.f, 8.f, ARand(A, 0x25A2u)); AnimalClip(A, 4, 1.f); return; }
		for (int32 T = 0; T < 4; ++T)
		{
			int32 K = (int32)(ARand(A, 0x51u) * StallFronts.Num()) % StallFronts.Num();
			if (K == A.Stall) K = (K + 1) % StallFronts.Num();
			TArray<FVector> Way;
			if (S->CrowdSegFree24(A.Pos, StallFronts[K], 25.f)) Way = { A.Pos, StallFronts[K] };
			else if (!S->CrowdTilePath24(A.Pos, StallFronts[K], Way) || Way.Num() < 2) continue;
			for (FVector& P : Way) P.Z = S->CrowdGroundZ24(FVector2D(P));
			A.Line = MoveTemp(Way); A.Seg = 0; A.Stall = K; A.State = 2;
			AnimalClip(A, 2, FMath::Clamp(A.WalkSpeed / A.WalkClip, 0.5f, 2.5f));
			return;
		}
		A.State = 0; A.Until = Now + 3.f; AnimalClip(A, 0, 1.f);
		return;
	}
	case 4:          // (a cat: sits, now and then turns; a Blender cat sits mostly, and stands a while)
		A.State = 0; A.Until = Now + FMath::Lerp(4.f, 12.f, ARand(A, 0x52u)); A.Yaw += (ARand(A, 0x53u) - 0.5f) * 120.f;
		AnimalClip(A, A.Sit && ARand(A, 0x25A3u) < 0.7f ? 4 : 0, 1.f);
		return;
	default:          // (a hen, a pigeon, the goat: a few steps about its home, then pecking or grazing)
	{
		if (ARand(A, 0x54u) < 0.55f && A.WalkSpeed > 0.f)
		{
			for (int32 T = 0; T < 6; ++T)
			{
				const FVector P = A.Home + RDJ24Dir(ARand(A, 0x55u) * 360.f) * (ARand(A, 0x56u) * A.Reach);
				if (A.Kind != 3 && !FreeFlat(P, 12.f)) continue;
				A.Line = { A.Pos, FVector(P.X, P.Y, S->CrowdGroundZ24(FVector2D(P))) }; A.Seg = 0; A.State = 2;
				AnimalClip(A, 2, 1.f);
				return;
			}
		}
		A.State = 1; A.Until = Now + FMath::Lerp(2.f, 7.f, ARand(A, 0x57u)); AnimalClip(A, ARand(A, 0x58u) < 0.7f ? 1 : 0, 1.f);
		return;
	}
	}
}

void ARDSquareLife24::TickAnimals(float Dt, float Now, const FVector& Her)
{
	ARDSection* S = Section.Get();
	if (!S) return;
	const float Run = CVarRDScatter24.GetValueOnGameThread();
	const bool bRunning = HerSpeed >= Run;
	for (int32 I = 0; I < Animals.Num(); ++I)
	{
		FRDSquareAnimal24& A = Animals[I];
		// ---- she runs within 3 m: a hen runs off a few metres, a pigeon flies off (those beside it with it)
		if ((A.Kind == 0 || A.Kind == 1) && A.State != 3 && bRunning && FVector::Dist2D(A.Pos, Her) < 300.f && Now - A.LastScatter > 1.f)
		{
			TArray<int32> Flock = { I };
			for (int32 J = 0; J < Animals.Num(); ++J)
				if (J != I && Animals[J].Kind == A.Kind && Animals[J].State != 3 && FVector::Dist2D(Animals[J].Pos, A.Pos) < 250.f) Flock.Add(J);
			for (const int32 J : Flock)
			{
				FRDSquareAnimal24& F = Animals[J];
				FVector Away = F.Pos - Her; Away.Z = 0.f;
				if (Away.SizeSquared() < 1.f) Away = RDJ24Dir(F.Yaw);
				const float Base = RDJ24Yaw(Away);
				const bool bFly = F.Kind == 1;
				FVector To = F.Pos;
				for (int32 T = 0; T < 8; ++T)
				{
					const float Yw = Base + (ARand(F, 0x61u) - 0.5f) * 70.f + (T / 2) * ((T % 2) ? 35.f : -35.f);
					const FVector P = F.Pos + RDJ24Dir(Yw) * (bFly ? FMath::Lerp(500.f, 900.f, ARand(F, 0x62u)) : FMath::Lerp(300.f, 550.f, ARand(F, 0x63u)));
					if (FreeFlat(P, 12.f)) { To = FVector(P.X, P.Y, S->CrowdGroundZ24(FVector2D(P))); break; }
				}
				if (To.Equals(F.Pos)) continue;
				F.From = F.Pos; F.To = To; F.T0 = Now;
				const float D = FVector::Dist2D(F.From, F.To);
				F.Dur = bFly ? D / 600.f + 0.4f : D / 420.f;
				F.Arc = bFly ? FMath::Lerp(220.f, 380.f, ARand(F, 0x64u)) : 0.f;
				F.State = 3; F.Line.Reset(); ++F.Scatters; F.LastScatter = Now;
				F.Yaw = RDJ24Yaw(F.To - F.From);
				// (PR 5: a Blender pigeon takes off (once), then flies through the arc)
				if (bFly && (F.TakeOff || F.Fly))
				{
					const ARDDungeonGenerator* G_ = Gen.Get();
					const float To_ = F.TakeOff && G_ && G_->SquareAnimals25.IsValidIndex(F.Def25) ? G_->SquareAnimals25[F.Def25].TakeOffSecs : 0.f;
					F.FlyAt = Now + To_; F.Clip = -1;
					AnimalClip(F, F.TakeOff ? 5 : 6, 1.f);
				}
				else AnimalClip(F, 2, bFly ? 4.f : 3.f);
			}
		}
		// ---- PR 5: she runs at a Blender dog within 3 m: it runs off (Flee) to the stand farthest from her
		if (A.Kind == 2 && A.Flee && A.State != 3 && bRunning && FVector::Dist2D(A.Pos, Her) < 300.f && Now - A.LastScatter > 4.f && StallFronts.Num() >= 2)
		{
			int32 Best = -1; float BestD = -1.f;
			for (int32 K = 0; K < StallFronts.Num(); ++K)
			{
				const float D = FVector::Dist2D(StallFronts[K], Her);
				if (K != A.Stall && D > BestD) { BestD = D; Best = K; }
			}
			TArray<FVector> Way;
			bool bWay = false;
			if (Best >= 0)
			{
				if (S->CrowdSegFree24(A.Pos, StallFronts[Best], 25.f)) { Way.Add(A.Pos); Way.Add(StallFronts[Best]); bWay = true; }
				else bWay = S->CrowdTilePath24(A.Pos, StallFronts[Best], Way) && Way.Num() >= 2;
			}
			if (bWay)
			{
				for (FVector& P : Way) P.Z = S->CrowdGroundZ24(FVector2D(P));
				const ARDDungeonGenerator* G_ = Gen.Get();
				const float V = G_ && G_->SquareAnimals25.IsValidIndex(A.Def25) ? G_->SquareAnimals25[A.Def25].FleeClipSpeed * A.Scale : 300.f;
				A.Line = MoveTemp(Way); A.Seg = 0; A.Stall = Best; A.State = 2; A.SpeedNow = FMath::Max(V, A.WalkSpeed);
				++A.Scatters; A.LastScatter = Now;
				AnimalClip(A, 7, 1.f);
			}
		}
		switch (A.State)
		{
		case 3:
		{
			const float T = FMath::Clamp((Now - A.T0) / FMath::Max(A.Dur, 0.05f), 0.f, 1.f);
			const float E = T * T * (3.f - 2.f * T);
			A.Pos = FMath::Lerp(A.From, A.To, E);
			A.Pos.Z = S->CrowdGroundZ24(FVector2D(A.Pos)) + A.Arc * 4.f * E * (1.f - E);
			A.PeakRise = FMath::Max(A.PeakRise, A.Arc * 4.f * E * (1.f - E));
			if (A.Clip == 5 && A.FlyAt >= 0.f && Now >= A.FlyAt) AnimalClip(A, 6, 1.f);
			if (T >= 1.f) { A.Pos = A.To; A.Home = A.To; A.State = 1; A.Until = Now + FMath::Lerp(3.f, 8.f, ARand(A, 0x65u)); AnimalClip(A, 1, 1.f); }
			break;
		}
		case 2:
		{
			if (A.Line.Num() < 2) { NextGoal(A, Now); break; }
			const FVector To = A.Line[FMath::Min(A.Seg + 1, A.Line.Num() - 1)];
			FVector D = To - A.Pos; D.Z = 0.f;
			const float Len = D.Size(), Step = (A.SpeedNow > 0.f ? A.SpeedNow : A.WalkSpeed) * Dt;
			if (Step >= Len || Len < 1.f)
			{
				A.Pos = FVector(To.X, To.Y, A.Pos.Z);
				if (++A.Seg >= A.Line.Num() - 1)
				{
					A.Line.Reset(); A.Seg = 0; A.SpeedNow = 0.f;
					if (A.Kind == 2)
					{
						// (at a stand: it sniffs there a while)
						++A.Visits; if (A.Stall >= 0) A.Seen.Add(A.Stall);
						if (StallIds.IsValidIndex(A.Stall))
							if (const ARDSection::FTownSpot* Sp = S->TownSpots.IsValidIndex(StallIds[A.Stall]) ? &S->TownSpots[StallIds[A.Stall]] : nullptr) A.Yaw = Sp->Yaw + 180.f;
						A.State = 1; A.Until = Now + FMath::Lerp(4.f, 9.f, ARand(A, 0x66u)); AnimalClip(A, 1, 1.f);
					}
					else { A.State = 1; A.Until = Now + FMath::Lerp(2.f, 6.f, ARand(A, 0x67u)); AnimalClip(A, 1, 1.f); }
				}
			}
			else
			{
				A.Pos += D / Len * Step;
				A.Yaw = FMath::FixedTurn(A.Yaw, RDJ24Yaw(D), 360.f * Dt);
			}
			A.Pos.Z = S->CrowdGroundZ24(FVector2D(A.Pos));
			break;
		}
		default:
			if (Now >= A.Until) NextGoal(A, Now);
			break;
		}
		PlaceAnimal(A);
	}
}

// ------------------------------------------------------------------------------------------------ the sound
void ARDSquareLife24::InitSound()
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	Hawks.Reset(); bSmithy = false;
	if (!G || !S) return;
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const float M = S->TileSize24();
	const FString Pre = bModern ? TEXT("Heaven.Hawk24.") : TEXT("Town.Hawk24.");
	auto KeyOf = [&](const FString& Trade) -> FName
	{
		const FName K(*(Pre + Trade));
		if (G->HasSound(K)) return K;
		const FName T(*(FString(TEXT("Town.Hawk24.")) + Trade));
		return G->HasSound(T) ? T : NAME_None;
	};
	// (each stand's keeper behind its counter, its trade's calls, a voice's pitch of its own)
	for (int32 I = 0; I < S->TownSpots.Num(); ++I)
	{
		const ARDSection::FTownSpot& Sp = S->TownSpots[I];
		if (Sp.Kind != TS_Stall || Sp.Bld < 0 || !S->TownSquare.Contains(S->WorldToLocal(Sp.At))) continue;
		const int32 Trade = FMath::Clamp(Sp.Bld & 15, 0, 11);
		const bool bFish = G->SeaStallTrade21 >= 0 && Trade == G->SeaStallTrade21 && !G->SeaStallTown21.IsEmpty() && G->TownName == G->SeaStallTown21;
		FHawk H;
		H.Trade = Trade;
		H.Key = KeyOf(bFish ? TEXT("Fish") : RDJ24Trades[Trade]);
		if (H.Key.IsNone()) continue;
		H.At = FVector(Sp.At.X, Sp.At.Y, S->CrowdGroundZ24(FVector2D(Sp.At))) - RDJ24Dir(Sp.Yaw) * 160.f + FVector(0, 0, 160.f);
		H.Front = FVector(Sp.At.X, Sp.At.Y, S->CrowdGroundZ24(FVector2D(Sp.At))) + RDJ24Dir(Sp.Yaw) * 215.f;
		H.Pitch = FMath::Lerp(0.94f, 1.07f, RDJ24Unit(RDJ24Hash(TownSeed ^ 0x4A3u, (uint32)I)));
		H.Next = Now + SndR.FRandRange(1.f, FMath::Max(G->HawkEvery24.Y, 2.f));
		Hawks.Add(H);
	}
	// (the fishmonger at his table (PR 9): his cries while he stands there)
	for (const ARDSection::FWork24Place& P : S->Work24Places)
		if (P.Where == TEXT("fish table") && P.Kind == TEXT("Talk"))
		{
			FHawk H; H.Key = KeyOf(TEXT("Fish")); H.bWorker = true;
			if (H.Key.IsNone()) break;
			H.At = P.At + FVector(0, 0, 160.f); H.Pitch = 1.f; H.Next = Now + SndR.FRandRange(2.f, 8.f);
			Hawks.Add(H);
		}
	// (the smithy nearest the square: its door)
	{
		const FVector Mid = S->LocalToWorld((S->TownSquare.Min + S->TownSquare.Max) / 2);
		float Best = MAX_flt;          // (v25: none within 60 m of the square's middle: the nearest, wherever it is (heard within 40 m of it))
		for (const ARDSection::FTownBld& B : S->TownBlds)
		{
			if ((B.Kind != TK_Smithy && B.Kind != TK_Workshop && B.Kind != TK_Foundry) || B.State != 0 || B.DoorSide < 0 || B.DoorSide > 3) continue;
			const FIntPoint Od = RDJ24Dir4[B.DoorSide];
			const FVector Door = S->LocalToWorld(B.DoorTile) + FVector(Od.X, Od.Y, 0.f) * (M * 0.5f);
			const float D = FVector::Dist2D(Door, Mid);
			if (D < Best) { Best = D; Smithy = FVector(Door.X, Door.Y, S->CrowdGroundZ24(FVector2D(Door)) + 120.f) - FVector(Od.X, Od.Y, 0.f) * 150.f; bSmithy = true; }
		}
	}
	// (the bell at the well, or the square's middle)
	Bell = S->LocalToWorld((S->TownSquare.Min + S->TownSquare.Max) / 2);
	for (const ARDSection::FTownSpot& Sp : S->TownSpots) if ((Sp.Kind == TS_Well || Sp.Kind == TS_Fountain) && S->TownSquare.Contains(S->WorldToLocal(Sp.At))) { Bell = Sp.At; break; }
	Bell.Z = S->CrowdGroundZ24(FVector2D(Bell)) + 300.f;
	BellHour = FMath::FloorToInt(G->CrowdHour24());
	HammerNext = Now + SndR.FRandRange(1.f, 4.f);
	CartNext = Now + SndR.FRandRange(10.f, 40.f); BarkNext = Now + SndR.FRandRange(5.f, 20.f);
	LaughNext = Now + SndR.FRandRange(4.f, 12.f); ArgueNext = Now + SndR.FRandRange(15.f, 40.f);
}

bool ARDSquareLife24::Play(FName Key, const FVector& At, float Pitch)
{
	ARDDungeonGenerator* G = Gen.Get();
	if (!G || !GetWorld() || !GetWorld()->IsGameWorld()) return false;
	const FRDSoundSet* S = G->Sounds.Find(Key);
	if (!S || S->Sounds.Num() == 0) return false;
	USoundBase* Snd = S->Sounds[SndR.RandRange(0, S->Sounds.Num() - 1)];
	if (!Snd) return false;
	const float Vol = S->Volume * G->SoundVolume * G->UserVolumeOf(TEXT("Env.SquareLife24"));
	const float P = S->Pitch * Pitch * (1.f + SndR.FRandRange(-S->PitchVariation, S->PitchVariation));
	if (S->b2D) UGameplayStatics::PlaySound2D(this, Snd, Vol, P);
	else UGameplayStatics::PlaySoundAtLocation(this, Snd, At, FRotator::ZeroRotator, Vol, P, 0.f, G->GetAttenuation(*S));
	return true;
}

void ARDSquareLife24::TickSound(float Dt, float Now, const FVector& Her, bool bDay)
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	if (!G || !S) return;
	const bool bOn = RDSquareLifeSound24On() && !bDormant;
	// ---- the crowd's bed: the members within 20 m of her (full at 30), by day
	BedNear = 0;
	if (const ARDCrowd24* C = G->Crowd24.Get())
		for (const FRDCrowdMember24& Mb : C->Members) if (Mb.Fade >= 0.5f && FVector::Dist(Mb.Pos, Her) < G->CrowdBed24.X) ++BedNear;
	BedTarget = bOn && bDay ? FMath::Clamp((float)BedNear / FMath::Max(G->CrowdBed24.Y, 1.f), 0.f, 1.f) : 0.f;
	if (const FRDSoundSet* Set = G->Sounds.Find(TEXT("Town.Crowd24")); Set && Set->Sounds.Num() > 0)
	{
		const float Vol = BedTarget * Set->Volume * G->SoundVolume * G->UserVolumeOf(TEXT("Atmos.Explore"));
		if (Vol > 0.002f)
		{
			if (!Bed)
			{
				Bed = NewObject<UAudioComponent>(this);
				Bed->bAutoActivate = false; Bed->bAutoDestroy = false; Bed->bAllowSpatialization = false; Bed->bIsUISound = false;
				Bed->SetupAttachment(RootComponent); Bed->RegisterComponent();
				// (one of its loops by the town's seed)
				Bed->SetSound(Set->Sounds[(int32)(TownSeed % (uint32)Set->Sounds.Num())]);
			}
			if (!Bed->IsPlaying()) { Bed->FadeIn(2.f, Vol); BedVol = Vol; }
			else if (FMath::Abs(Vol - BedVol) > 0.01f) { Bed->AdjustVolume(0.5f, Vol); BedVol = Vol; }
		}
		else if (Bed && Bed->IsPlaying() && BedVol > 0.f) { Bed->FadeOut(2.f, 0.f); BedVol = 0.f; }
	}
	if (!bOn) return;
	// ---- the hawkers: each stand's keeper every 8 to 20 s while she is within 25 m (never two at once)
	for (FHawk& H : Hawks)
	{
		if (H.Next > Now + G->HawkEvery24.Y + 0.5f) H.Next = Now + SndR.FRandRange(0.5f, FMath::Max(G->HawkEvery24.Y, 1.f));
		if (Now < H.Next) continue;
		H.Next = Now + SndR.FRandRange(G->HawkEvery24.X, FMath::Max(G->HawkEvery24.Y, G->HawkEvery24.X + 0.1f));
		if (!bDay || FVector::Dist(H.At, Her) > G->HawkReach24) continue;
		if (LastHawkTime >= 0.f && Now - LastHawkTime < 1.5f) { H.Next = Now + SndR.FRandRange(1.f, 2.5f); continue; }
		if (H.bWorker)
		{
			bool bThere = false;
			for (const ARDTownsfolk* T : G->Work24People)
				if (IsValid(T) && T->TownRole == ERDTownRole::Fishmonger && FVector::Dist2D(T->GetActorLocation(), H.At) < 160.f) bThere = true;
			if (!bThere) continue;
		}
		if (Play(H.Key, H.At, H.Pitch)) { ++NHawk; LastHawk = H.Key; LastHawkAt = H.At; LastHawkTime = Now; }
	}
	// ---- the smith's hammer by the smithy's door: runs of strokes and a rest
	if (bSmithy && bDay && FVector::Dist(Smithy, Her) < 4000.f && Now >= HammerNext)
	{
		if (HammerLeft <= 0) { HammerLeft = 3 + SndR.RandRange(0, 5); HammerNext = Now + SndR.FRandRange(2.5f, 7.f); }
		else if (Play(TEXT("Town.Hammer24"), Smithy)) { ++NHammer; --HammerLeft; HammerNext = Now + SndR.FRandRange(0.8f, 1.2f); }
		else HammerNext = Now + 10.f;
	}
	// ---- the bell at the well on the hour (8:00 to 19:00), three strokes
	const int32 Hr = FMath::FloorToInt(G->CrowdHour24());
	if (Hr != BellHour) { BellHour = Hr; if (Hr >= 8 && Hr <= 19) { BellLeft = 3; BellNext = Now; } }
	if (BellLeft > 0 && Now >= BellNext) { if (Play(TEXT("Town.Bell"), Bell)) ++NBell; --BellLeft; BellNext = Now + 1.8f; }
	// ---- a cart rolling over the cobbles of the road through the square, now and then
	if (bDay && Now >= CartNext)
	{
		CartNext = Now + SndR.FRandRange(35.f, 80.f);
		const FVector At = Her + RDJ24Dir(SndR.FRandRange(0.f, 360.f)) * SndR.FRandRange(600.f, 1200.f);
		if (S->TownSquare.Contains(S->WorldToLocal(At)) && Play(TEXT("Town.Cart24"), FVector(At.X, At.Y, S->CrowdGroundZ24(FVector2D(At)) + 60.f))) ++NCart;
	}
	// ---- the dog barks now and then (day and night)
	if (Now >= BarkNext)
	{
		BarkNext = Now + SndR.FRandRange(15.f, 45.f);
		for (const FRDSquareAnimal24& A : Animals)
			if (A.Kind == 2 && FVector::Dist(A.Pos, Her) < 3500.f) { if (Play(TEXT("Town.Bark24"), A.Pos + FVector(0, 0, 50.f))) ++NBark; break; }
	}
	// ---- laughter and arguing from the crowd's members near her, by day
	auto Member = [&](float MinD, float MaxD, FVector& Out) -> bool
	{
		const ARDCrowd24* C = G->Crowd24.Get();
		if (!C || C->Members.Num() == 0) return false;
		const int32 K0 = SndR.RandRange(0, C->Members.Num() - 1);
		for (int32 K = 0; K < C->Members.Num(); ++K)
		{
			const FRDCrowdMember24& Mb = C->Members[(K0 + K) % C->Members.Num()];
			const float D = FVector::Dist(Mb.Pos, Her);
			if (Mb.Fade >= 0.9f && D >= MinD && D <= MaxD) { Out = Mb.Pos + FVector(0, 0, 160.f); return true; }
		}
		return false;
	};
	if (bDay && Now >= LaughNext)
	{
		LaughNext = Now + SndR.FRandRange(10.f, 25.f);
		FVector At;
		if (Member(300.f, 2000.f, At) && Play(TEXT("Town.Laugh24"), At)) ++NLaugh;
	}
	if (bDay && Now >= ArgueNext)
	{
		ArgueNext = Now + SndR.FRandRange(25.f, 60.f);
		if (Member(400.f, 2000.f, ArgueAt) && Play(TEXT("Town.Argue24"), ArgueAt)) { ++NArgue; ArgueReply = Now + SndR.FRandRange(1.4f, 2.2f); }
	}
	if (ArgueReply > 0.f && Now >= ArgueReply)
	{
		ArgueReply = -1.f;
		Play(TEXT("Town.Argue24"), ArgueAt + FVector(120.f, 60.f, 0.f), 0.93f);
	}
}

bool ARDSquareLife24::Force(FName What)
{
	ARDSection* S = Section.Get();
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!S || !P || !GetWorld()) return false;
	const FVector Her = P->GetActorLocation();
	const float Now = GetWorld()->GetTimeSeconds();
	const FString W = What.ToString();
	if (W == TEXT("bell")) { const bool b = Play(TEXT("Town.Bell"), Bell); if (b) { ++NBell; BellLeft = 2; BellNext = Now + 1.8f; } return b; }
	if (W.StartsWith(TEXT("hawk")))
	{
		const FHawk* Best = nullptr; float Bd = MAX_flt;
		const FString Ix = W.Mid(4);
		if (!Ix.IsEmpty() && Ix.IsNumeric() && Hawks.IsValidIndex(FCString::Atoi(*Ix))) Best = &Hawks[FCString::Atoi(*Ix)];
		else for (const FHawk& H : Hawks) if (!H.bWorker) { const float D = FVector::Dist(H.At, Her); if (D < Bd) { Bd = D; Best = &H; } }
		if (!Best || !Play(Best->Key, Best->At, Best->Pitch)) return false;
		++NHawk; LastHawk = Best->Key; LastHawkAt = Best->At; LastHawkTime = Now;
		return true;
	}
	if (W == TEXT("hammer")) { const bool b = bSmithy && Play(TEXT("Town.Hammer24"), Smithy); if (b) ++NHammer; return b; }
	const FVector Before = Her + P->GetActorForwardVector() * 600.f + FVector(0, 0, 60.f);
	if (W == TEXT("cart")) { const bool b = Play(TEXT("Town.Cart24"), Before); if (b) ++NCart; return b; }
	if (W == TEXT("bark"))
	{
		FVector At = Before;
		for (const FRDSquareAnimal24& A : Animals) if (A.Kind == 2) { At = A.Pos + FVector(0, 0, 50.f); break; }
		const bool b = Play(TEXT("Town.Bark24"), At); if (b) ++NBark; return b;
	}
	if (W == TEXT("laugh")) { const bool b = Play(TEXT("Town.Laugh24"), Before + FVector(0, 0, 100.f)); if (b) ++NLaugh; return b; }
	if (W == TEXT("argue")) { const bool b = Play(TEXT("Town.Argue24"), Before + FVector(0, 0, 100.f)); if (b) { ++NArgue; ArgueAt = Before + FVector(0, 0, 100.f); ArgueReply = Now + 1.6f; } return b; }
	return false;
}

// ------------------------------------------------------------------------------------------------ a frame
void ARDSquareLife24::Step(float Dt)
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	if (!G || !S || !GetWorld()) return;
	const float Now = GetWorld()->GetTimeSeconds();
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector Her = P ? P->GetActorLocation() : FVector::ZeroVector;
	// (how fast she goes: her movement's speed, or how far she was moved this frame (a test's push))
	{
		const double Real = GetWorld()->GetRealTimeSeconds();
		if (bHerLast && FVector::Dist2D(Her, HerLast) > 2000.f) HerTrail.Reset();          // (a teleport is no run)
		HerTrail.Add(TPair<double, FVector>(Real, Her));
		while (HerTrail.Num() > 2 && Real - HerTrail[1].Key >= 0.5) HerTrail.RemoveAt(0);
		const double Span = HerTrail.Num() >= 2 ? Real - HerTrail[0].Key : 0.0;
		const float Moved = Span > 0.05 ? (float)(FVector::Dist2D(Her, HerTrail[0].Value) / Span) : 0.f;
		HerSpeed = FMath::Max(P ? (float)P->GetVelocity().Size2D() : 0.f, Moved);
		HerLast = Her; bHerLast = true;
	}
	const FVector Mid = S->LocalToWorld((S->TownSquare.Min + S->TownSquare.Max) / 2);
	const bool bFar = FVector::Dist2D(Her, Mid) > RDJ24Dormant || FMath::Abs(Her.Z - Mid.Z) > 5000.f;
	if (bFar != bDormant)
	{
		bDormant = bFar;
		for (FRDSquareAnimal24& A : Animals) if (A.Body) { A.Body->SetComponentTickEnabled(!bFar); A.Body->SetVisibility(!bFar); }
		UE_LOG(LogRDList24j, Log, TEXT("RDSQUARELIFE24 %s %s"), *G->TownName, bFar ? TEXT("dormant") : TEXT("awake"));
	}
	const double RealNow = GetWorld()->GetRealTimeSeconds();
	const int32 Key = G->CrowdChoice24() * 4 + (G->IsMarketDay24() ? 2 : 0) + (RDClutter24On() ? 1 : 0);
	const bool bSlow = RealNow >= SlowAt;
	if (bSlow) SlowAt = RealNow + 0.25;
	{
		// (laid again when the Crowd line, the market day or the switch changed (asked every step), or the town's footprints were made anew under
		// it (four times a second of real time, at most every 5 s))
		const bool bLost = bSlow && Laid.ContainsByPredicate([](const FRDClutter24& C) { return C.bSolid && C.R > 0.f; }) && S->CountClutter24Feet() == 0;
		const bool bRound = bSlow && RDClutter24On() && LaidRound >= 0 && (uint32)LaidRound != S->TownRound24() && RealNow - LaidReal >= 5.0;
		if (Key != LaidKey || bLost || bRound)
		{
			ClearClutter(); LayClutter(); LaidReal = RealNow;
			if (RDAnimals24On()) MakeAnimals();
			if (G->Crowd24) G->RebuildCrowd24();
		}
	}
	if (bSlow)
	{
		if (RDAnimals24On() != bAnimalsMade) { if (RDAnimals24On()) MakeAnimals(); else ClearAnimals(); }
		else if (bAnimalsMade && Animals25Key != Animals25KeyNow()) MakeAnimals();          // (list 25, PR 5: rd.Animals25 or its shift changed)
		const float H = G->CrowdHour24();
		TickSound(0.25f, Now, Her, H >= 7.f && H < 20.f);
	}
	if (!bDormant) TickAnimals(Dt, Now, Her);
}

// ------------------------------------------------------------------------------------------------ the tests' lines
TArray<FString> ARDSquareLife24::ClutterLines() const
{
	TArray<FString> Out;
	const ARDDungeonGenerator* G = Gen.Get(); const ARDSection* S = Section.Get();
	for (int32 I = 0; I < Laid.Num(); ++I)
	{
		const FRDClutter24& C = Laid[I];
		Out.Add(FString::Printf(TEXT("piece|%d|%s|%s|%.0f|%.0f|%.0f|%.0f|%.0f|%d|%d|%.0f"), I, *C.Kind.ToString(), *C.Piece.ToString(), C.At.X, C.At.Y, C.At.Z, C.Yaw, C.R, C.Place, C.bSolid ? 1 : 0, C.Top));
	}
	for (const TPair<FName, TObjectPtr<UHierarchicalInstancedStaticMeshComponent>>& Kv : Hisms)
		if (const UHierarchicalInstancedStaticMeshComponent* C = Kv.Value.Get())
			Out.Add(FString::Printf(TEXT("hism|%s|%d|%d"), *Kv.Key.ToString(), C->GetInstanceCount(), C->GetCollisionEnabled() != ECollisionEnabled::NoCollision ? 1 : 0));
	for (const TPair<FVector, FVector>& L : Lines)
		Out.Add(FString::Printf(TEXT("line|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f"), L.Key.X, L.Key.Y, L.Key.Z, L.Value.X, L.Value.Y, L.Value.Z));
	Out.Add(FString::Printf(TEXT("state|%d|%d|%d|%.2f|%d|%d|%d|%.2f|%d|%d"), Laid.Num(), CandidatesSeen, Refused, G ? G->ClutterShareNow24() : 0.f, G && G->IsMarketDay24() ? 1 : 0, Hisms.Num(),
		S ? S->CountClutter24Feet() : 0, LaidShare, Lays, LaidKey));
	for (const TPair<FName, int32>& Kv : RefusedWhy) Out.Add(FString::Printf(TEXT("refused|%s|%d"), *Kv.Key.ToString(), Kv.Value));
	return Out;
}

TArray<FString> ARDSquareLife24::AnimalLines() const
{
	TArray<FString> Out;
	for (int32 I = 0; I < Animals.Num(); ++I)
	{
		const FRDSquareAnimal24& A = Animals[I];
		const UAnimationAsset* C = A.Playing ? A.Playing.Get() : A.Clip == 1 ? (A.Eat ? A.Eat.Get() : A.Idle.Get()) : A.Clip == 2 || A.Clip == 3 ? A.Walk.Get() : A.Idle.Get();
		Out.Add(FString::Printf(TEXT("%d|%d|%d|%.0f|%.0f|%.0f|%d|%d|%d|%s|%d|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f"), I, A.Kind, A.State, A.Pos.X, A.Pos.Y, A.Pos.Z, A.Scatters, A.Seen.Num(), A.Stall,
			C ? *C->GetName() : TEXT("-"), A.Body && A.Body->IsVisible() ? 0 : 1, A.Home.X, A.Home.Y, A.Post.X, A.Post.Y, A.PeakRise, HerSpeed));
	}
	return Out;
}

FString ARDSquareLife24::SoundState() const
{
	return FString::Printf(TEXT("%d|%.3f|%.3f|%d|%d|%d|%d|%d|%d|%d|%d|%s|%.0f|%.0f|%.0f|%d|%d|%d"), RDSquareLifeSound24On() ? 1 : 0, BedVol, BedTarget, BedNear, NHawk, NHammer, NBell, NCart, NBark, NLaugh, NArgue,
		LastHawk.IsNone() ? TEXT("-") : *LastHawk.ToString(), LastHawkAt.X, LastHawkAt.Y, LastHawkAt.Z, Hawks.Num(), bSmithy ? 1 : 0, bDormant ? 1 : 0) + FString::Printf(TEXT("|%.0f|%.0f|%.0f"), Bell.X, Bell.Y, Bell.Z);
}
