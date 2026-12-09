// The user's list of 2026-11-10 (docs/improvements10.txt), its fourth phase, the towns' life:
//   - "if an NPC is supposed to be sleeping at night, have them sleep in their beds with a new animation or clip in blender":
//     every sleeper (a resident, a home's child, a keeper, a soldier: whoever has a building) is given a bed of its building, the
//     town's beds where they stand (ARDSection::TownBeds, recorded as the furniture is laid) and, where a building has fewer than
//     its sleepers, one put on a free tile of its rooms (no random draw, so nothing else moves); asleep it lies in it on its def's
//     work clip "Sleep" (blender_numpy/town_work_clips.py's make_sleep; RDTownGame.cpp's tick);
//   - "there should be more children in town, and they are supposed to be asleep at night" and "the town should be 25% more
//     populated with more children as the population increases. leave the number of buildings the same": a lived-in home with
//     a resident has a second grown-up one time in HomeSecondShare and a child one time in HomeChildShare, each from a draw of its
//     own (the home's seed): the children live at home, in at evening and asleep at night; the square's three are left out when
//     homes have children.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Animation/AnimationAsset.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList10d, Log, All);

namespace
{
	const FIntPoint RDHouseDir4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };
}

void ARDSection::PlanHouseholds()
{
	if (!Generator || !Generator->bMorePeople) { if (Generator) UnitHouseholds23(); return; }          // (PR 8: RDList23g.cpp)
	TArray<FTownPost> More;
	for (int32 BI = 0; BI < TownBlds.Num(); ++BI)
	{
		const FTownBld& B = TownBlds[BI];
		if (B.Kind != TK_Home || B.State != 0) continue;
		if (!TownPosts.ContainsByPredicate([BI](const FTownPost& P) { return P.Bld == BI && P.Role == ERDTownRole::Townsfolk; })) continue;
		const FVector In_ = -FVector(RDHouseDir4[B.DoorSide].X, RDHouseDir4[B.DoorSide].Y, 0.f);
		const FVector Rt(In_.Y, -In_.X, 0.f);
		const FVector Door = TileWorld(B.DoorTile);
		// (a draw of the home's own: the plan's streams are not touched)
		FRandomStream Rh((int32)(B.Seed ^ 0x5E2Du));
		if (Rh.FRand() < Generator->HomeSecondShare)
		{
			// (the other side of the door from the first)
			FTownPost P_; P_.Role = ERDTownRole::Townsfolk; P_.At = Door - In_ * 260.f - Rt * 230.f; P_.Bld = BI; P_.Wander = 350.f; P_.Index = 2000 + BI; P_.Yaw = (-In_).Rotation().Yaw;
			More.Add(P_); ++TownAdults2;
		}
		if (Rh.FRand() < Generator->HomeChildShare)
		{
			FTownPost P_; P_.Role = ERDTownRole::Child; P_.At = Door - In_ * 430.f + Rt * 90.f; P_.Bld = BI; P_.Wander = 1500.f; P_.Index = 3000 + BI; P_.Yaw = (-In_).Rotation().Yaw;
			More.Add(P_); ++TownHomeKids;
		}
	}
	// (the square's children, who never went home: the homes have their own now)
	if (TownHomeKids > 0) TownSquareKidsDropped = TownPosts.RemoveAll([](const FTownPost& P) { return P.Role == ERDTownRole::Child && P.Bld < 0; });
	TownPosts.Append(More);
	UnitHouseholds23();          // (PR 8: Heaven's apartment buildings a household a unit, RDList23g.cpp)
	UE_LOG(LogRDList10d, Log, TEXT("RDHOUSEHOLDS %d second grown-ups, %d children at home (%d of the square's left out): %d posts"), TownAdults2, TownHomeKids, TownSquareKidsDropped, TownPosts.Num());
}

int32 ARDSection::AddTownBed(int32 Bld)
{
	const FRDPiece* P = Pc(TEXT("Bed"));
	if (!P || !P->Mesh || !TownBlds.IsValidIndex(Bld)) return -1;
	const FTownBld& B = TownBlds[Bld];
	const float S = Generator->TileSize;
	// (a free tile of the building's rooms, not the door's nor beside it, nor by a bed, nor on its room's lane row or column (the
	// lane is kept walkable: MarkBlocked leaves it so, and a bed there stood in the townsfolk's way): the one nearest a wall, then
	// farthest from the door; the bed's head against that wall; its footprint on its room's floor and clear of every footprint and
	// container's way in the furnishing laid (TownFeet: PR #41's review)
	struct FCand { FIntPoint T; float Score; int32 Side; };
	TArray<FCand> Cands;
	for (int32 X = B.Min.X; X < B.Max.X; ++X)
		for (int32 Y = B.Min.Y; Y < B.Max.Y; ++Y)
		{
			const FIntPoint T(X, Y);
			if (!In(T) || Type[Idx(T)] != 1 || Blocked[Idx(T)] || !B.Rooms.Contains(RoomAtLocal(T))) continue;
			if (KeptLocal23.Contains(T)) continue;          // (the list of 2026-12-03 (the second), PR 6: never on a planned floor's way (e23b))
			const int32 RI = RoomAtLocal(T);
			if (Rooms.IsValidIndex(RI) && (X == Rooms[RI].Lane.X || Y == Rooms[RI].Lane.Y)) continue;
			if (FMath::Max(FMath::Abs(X - B.DoorTile.X), FMath::Abs(Y - B.DoorTile.Y)) <= 1) continue;
			const FVector W = TileWorld(T);
			if (TownBeds.ContainsByPredicate([&](const FTownBed& Bd) { return FVector::Dist2D(Bd.At, W) < 200.f; })) continue;
			const int32 E[4] = { X - B.Min.X, B.Max.X - 1 - X, Y - B.Min.Y, B.Max.Y - 1 - Y };
			int32 Side = 0; for (int32 K = 1; K < 4; ++K) if (E[K] < E[Side]) Side = K;
			Cands.Add({ T, (float)(E[Side] * 1000.0 - FVector::Dist2D(W, TileWorld(B.DoorTile))), Side });
		}
	Cands.Sort([](const FCand& A_, const FCand& B_) { return A_.Score < B_.Score; });
	// (its foot into the room: away from the wall it lies against; its middle moved toward that wall, its head against it)
	static const float RDBedYaw[4] = { 0.f, 180.f, 90.f, -90.f };
	float Yaw = 0.f; FVector At = FVector::ZeroVector; FVector Fc; FVector2D Sz; bool bFound = false;
	for (const FCand& C : Cands)
	{
		Yaw = RDBedYaw[C.Side];
		const FVector Fwd = FRotator(0.f, Yaw, 0.f).Vector();
		At = TileWorld(C.T) - Fwd * FMath::Max(0.f, (S - P->Size.X) * 0.5f - 15.f);
		float Front; FootOf(P, FTransform(FRotator(0.f, Yaw, 0.f), At), Fc, Sz, Front);
		if (!OnRoomFloor(Fc, Yaw, Sz, RoomAtLocal(C.T))) continue;
		// (FootFree reads Feet, the room being furnished: the town's every footprint for it, then the room's put back)
		TArray<FFoot> RoomFeet = MoveTemp(Feet); Feet = TownFeet;
		const bool bClear = FootFree(Fc, Yaw, Sz, false);
		Feet = MoveTemp(RoomFeet);
		if (!bClear) continue;
		bFound = true; break;
	}
	if (!bFound) return -1;
	// (the user's of 2026-11-30: in a town of empty shells the bed is made up there, where the building's inside is (RDList30.cpp))
	if (BldFar30 && Empties30(Bld) && !IsUp30(At)) At.Z += Far30Up;
	const FTransform World = P->Adjust * FTransform(FRotator(0.f, Yaw, 0.f), At);
	UStaticMeshComponent* M = AddMesh(RootComponent, P->Mesh, World.GetRelativeTransform(GetActorTransform()), true);
	if (!M) return -1;
	if (P->Material) M->SetMaterial(0, P->Material);
	TownBedMeshes.Add(M);
	TArray<uint8> Before = Blocked;
	MarkBlocked(At, Yaw, FVector2D(P->Size.X, P->Size.Y));
	TArray<int32> Blocks; for (int32 I = 0; I < Blocked.Num(); ++I) if (Blocked[I] && !Before[I]) Blocks.Add(I);
	AddFoot(Fc, Yaw, Sz, false, TEXT("Bed"));          // (into TownFeet: the next bed keeps off it)
	FTownBed Bd; Bd.At = At; Bd.Yaw = Yaw; Bd.Bld = Bld; Bd.bMade = true; Bd.Blocks = MoveTemp(Blocks);
	return TownBeds.Add(Bd);
}

int32 ARDSection::AddTownBedroll21(const FVector& At, float Yaw, int32 Bld)
{
	const FRDPiece* P = Pc(TEXT("Town.Bedroll21"));
	if (!P || !P->Mesh) return -1;
	const FTransform World = P->Adjust * FTransform(FRotator(0.f, Yaw, 0.f), At);
	UStaticMeshComponent* M = AddMesh(RootComponent, P->Mesh, World.GetRelativeTransform(GetActorTransform()), false);
	if (!M) return -1;
	if (P->Material) M->SetMaterial(0, P->Material);
	TownBedMeshes.Add(M);
	FTownBed Bd; Bd.At = At; Bd.Yaw = Yaw; Bd.Bld = Bld; Bd.bMade = true;
	return TownBeds.Add(Bd);
}

void ARDSection::ClearMadeTownBeds()
{
	for (UStaticMeshComponent* Bm : TownBedMeshes) if (IsValid(Bm)) Bm->DestroyComponent();
	TownBedMeshes.Reset();
	for (const FTownBed& Bd : TownBeds) if (Bd.bMade) for (const int32 I : Bd.Blocks) if (Blocked.IsValidIndex(I)) Blocked[I] = 0;
	TownBeds.RemoveAll([](const FTownBed& Bd) { return Bd.bMade; });
	TownFeet.RemoveAll([](const FFoot& F) { return F.Name == TEXT("Bed"); });
	for (FTownBed& Bd : TownBeds) Bd.Taken = -1;
}

void ARDDungeonGenerator::AssignTownBeds(ARDSection* S)
{
	if (!S || !GetWorld()) return;
	int32 Sleepers = 0, Given = 0, Made = 0, Rolls = 0;
	extern bool RDBedrolls21On(); auto bRollsOn21 = [] { return RDBedrolls21On(); };
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RDTownBed), true);          // (the mattress itself: Heaven's beds' simple collision stood over it (the list of 2026-11-22: "floating above the bed"))
	for (ARDTownsfolk* T : TownPeople) if (IsValid(T)) Q.AddIgnoredActor(T);
	// (the list of 2026-12-03b, PR 11: Heaven's keepers of shops, services and kiosks sleep in a home's or the hotel's bed, chosen after everyone
	// else's (a household's beds first its own); never a bed or a bedroll made at their work (RDList23k.cpp, rd.KeeperHome23))
	MarkNightKeepers23(S);
	TArray<int32> Order23;
	for (int32 I = 0; I < TownPeople.Num(); ++I) if (!(IsValid(TownPeople[I]) && TownPeople[I]->bNightKeeper23)) Order23.Add(I);
	for (int32 I = 0; I < TownPeople.Num(); ++I) if (IsValid(TownPeople[I]) && TownPeople[I]->bNightKeeper23) Order23.Add(I);
	for (const int32 I : Order23)
	{
		ARDTownsfolk* T = TownPeople[I];
		if (!IsValid(T) || T->HasBed()) continue;          // (a second pass gives beds to those made since (the list of 2026-12-01))
		if (T->bNightKeeper23)
		{
			// (PR 11: its night home once; one with no Sleep clip sleeps standing there)
			const bool bClip23 = Townsfolk.IsValidIndex(T->Def) && Townsfolk[T->Def].WorkClips.Contains(TEXT("Sleep"));
			// (the list of 2026-12-07, PR 9: "the vendors should not be sleeping in the hotel's lobby": one with no Sleep clip stood asleep at its night
			// home's door (the hotel's lobby), one with no free bed at its work; both fade away at night instead (RDList25g.cpp, rd.HotelSleep25))
			extern bool RDHotelSleep25On();
			const bool bFadeOn25 = RDHotelSleep25On() && TownPlan == 5;
			if (T->NightBld23 < 0 && bFadeOn25 && !bClip23) { T->bFade25 = true; continue; }
			if (T->NightBld23 < 0) { if (bClip23) ++Sleepers; if (NightHome23(S, T, I, bClip23) && bClip23) ++Given; }
			T->bFade25 = bFadeOn25 && T->NightBld23 < 0;
			continue;
		}
		const int32 Hb = T->GetHomeBuilding();
		// (the list of 2026-12-03b, PR 11's round e23: one with no building never sleeps (TickDay: no building, no night: the watch, the elder,
		// the preacher, the square's people); list 21's bedroll lay unused at its post all night, and 30 of Brokenspire's 139 "sleepers" stood
		// awake by their beds (884 e23d's sleep10))
		if (Hb < 0) continue;
		// (a resident sleeps at home; a keeper where it works if its post is inside (the trader at a stall outside never goes in))
		const bool bIndoors = Hb >= 0 && (T->IsResident() || S->TownBuildingAt(T->Post) == Hb);
		// (the list of 2026-12-07, PR 9: "a sleeping bag in the hotel's lobby": in Heaven the hotel's people (its drunk by the bar too) sleep in a free
		// guest room's bed, never a bedroll or a bed made in the lobby; with none free, or no Sleep clip, they fade away at night (RDList25g.cpp))
		if (bIndoors && !T->bNightDesk23 && S->HotelSleep25(Hb))
		{
			const bool bClip25 = Townsfolk.IsValidIndex(T->Def) && Townsfolk[T->Def].WorkClips.Contains(TEXT("Sleep"));
			if (bClip25) ++Sleepers;
			if (bClip25 && HotelBed25(S, T, I)) ++Given;
			else T->bFade25 = true;
			continue;
		}
		// (one with no Sleep clip sleeps where it stands, as before: put in a bed it stood upright on it (954's drunk's clip: 956 life))
		if (!Townsfolk.IsValidIndex(T->Def) || !Townsfolk[T->Def].WorkClips.Contains(TEXT("Sleep"))) continue;
		++Sleepers;
		// (PR 8: a planned home's resident in its household's bed, a grown-up's double bed first (RDList23g.cpp))
		int32 Bi = bIndoors && T->IsResident() ? S->HouseholdBed23(Hb, T->Post, T->TownRole == ERDTownRole::Child) : -1;
		const bool bNoBed23 = bIndoors && S->NoBed23(Hb, T->TownRole);          // (PR 8: the planned hotel's drunk on a bedroll by the bar)
		if (Bi < 0 && !bNoBed23) Bi = bIndoors ? S->TownBeds.IndexOfByPredicate([Hb](const ARDSection::FTownBed& Bd) { return Bd.Bld == Hb && Bd.Taken < 0; }) : -1;
		if (Bi < 0 && bIndoors && !bNoBed23) { Bi = S->AddTownBed(Hb); if (Bi >= 0) ++Made; }
		// (the list of 2026-12-01: "in every city, there are sleeping citizens that are still standing. they should be laying down": one
		// with no bed (no building of its own: the square's traders, the drunks, the square's children; or no room left for a bed) lies on
		// a bedroll where it sleeps, at its post (884 sleep21: 27 to 53 a city stood, nearly all with no bed))
		if (Bi < 0 && bRollsOn21())
		{
			// (PR #174's review: a resident whose home has no room for another bed sleeps at home, not at its day's post; and the mat lies on the
			// floor: the post and the home's inside point are the capsule's middle, 92 cm up. Traced down to what is under it (the townsfolk left
			// out); with nothing under it (a home's inside lifted away by Closed Structures: the bed lifts itself with its building), 92 cm down)
			FVector At = (bIndoors && T->IsResident() && !T->GetHomeIn().IsNearlyZero()) ? T->GetHomeIn() : T->Post;
			FHitResult Gh;
			if (GetWorld()->LineTraceSingleByChannel(Gh, At + FVector(0, 0, 20.f), At - FVector(0, 0, 300.f), ECC_Visibility, Q)) At.Z = Gh.ImpactPoint.Z;
			else At.Z -= 92.f;
			Bi = S->AddTownBedroll21(At, T->GetActorRotation().Yaw, bIndoors ? Hb : -1);
			if (Bi >= 0) { ++Made; ++Rolls; }
		}
		if (Bi < 0) continue;
		ARDSection::FTownBed& Bd = S->TownBeds[Bi];
		Bd.Taken = I;
		// (the bed's top under its middle, traced: the mattress, not its frame's foot)
		FHitResult Hit;
		float Top = Bd.At.Z + 55.f;
		// (a bed only recorded (a closed building's furnishing, laid in its level while she is in it) traces its floor: its mattress's height kept
		// (the user's of 2026-11-30))
		const bool bRec = S->HasRecord17(Bd.Bld);          // (only there: a low mattress elsewhere keeps its traced top (PR #163's review))
		if (GetWorld()->LineTraceSingleByChannel(Hit, Bd.At + FVector(0, 0, 200.f), Bd.At - FVector(0, 0, 20.f), ECC_Visibility, Q) && (!bRec || Hit.ImpactPoint.Z > Bd.At.Z + 20.f)) Top = Hit.ImpactPoint.Z;
		const FVector Fwd = FRotator(0.f, Bd.Yaw, 0.f).Vector();
		// (her hips a little toward the foot: the head lies on the pillow, the feet in the bed)
		const FVector Lie = Bd.At + Fwd * 15.f;
		// (PR 8's rounds: the drunk pack's lying clip (956 drunk's Sleep) lies higher than the townsfolk's own Sleep clip: heaven16_sleep read the
		// hotel's drunk's hips 31.9, 32.0 and 28.9 cm over his mattress or bedroll against 7.5 to 12.5 for every other sleeper; lowered by the
		// difference (18 cm). He came to sleep in the hotel once PR 8 posted him at its bar)
		const TObjectPtr<UAnimationAsset>* SlClip = Townsfolk[T->Def].WorkClips.Find(TEXT("Sleep"));
		if (SlClip && *SlClip && (*SlClip)->GetPathName().Contains(TEXT("Drunk_Man_Animations"))) Top -= 18.f;
		T->SetBed(FVector(Lie.X, Lie.Y, Top), Bd.Yaw);
		++Given;
	}
	UE_LOG(LogRDList10d, Log, TEXT("RDTOWNBEDS %d sleepers, %d given beds (%d of the town's beds, %d put for them, %d of them bedrolls)"), Sleepers, Given, S->TownBeds.Num() - Made, Made, Rolls);
}

TArray<FString> ARDDungeonGenerator::GetTownSleepLines() const
{
	TArray<FString> Out;
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S) return Out;
	int32 Made = 0, Given = 0, Sleepers = 0;
	for (const ARDSection::FTownBed& Bd : S->TownBeds) { if (Bd.bMade) ++Made; if (Bd.Taken >= 0) ++Given; }
	for (const ARDTownsfolk* T : TownPeople) if (IsValid(T) && T->HasBed()) ++Sleepers;
	Out.Add(FString::Printf(TEXT("posts|%d"), S->TownPosts.Num()));
	Out.Add(FString::Printf(TEXT("adults2|%d"), S->TownAdults2));
	Out.Add(FString::Printf(TEXT("homekids|%d"), S->TownHomeKids));
	Out.Add(FString::Printf(TEXT("squarekids|%d"), S->TownSquareKidsDropped));
	Out.Add(FString::Printf(TEXT("beds|%d|%d|%d|%d"), S->TownBeds.Num() - Made, Made, Sleepers, Given));
	for (int32 I = 0; I < TownPeople.Num(); ++I)
	{
		const ARDTownsfolk* T = TownPeople[I];
		if (!IsValid(T)) continue;
		const FVector B = T->GetBedAt();
		// (the list of 2026-12-01: whether its def has a Sleep clip, and its def's name: why one sleeps standing)
		const bool bClip = Townsfolk.IsValidIndex(T->Def) && Townsfolk[T->Def].WorkClips.Contains(TEXT("Sleep"));
		Out.Add(FString::Printf(TEXT("folk|%d|%s|%d|%d|%.0f|%.0f|%.0f|%s|%d|%d|%d|%d|%d|%d|%s"), I, *T->GetRoleName(), T->IsSleeping() ? 1 : 0, T->IsInBed() ? 1 : 0, B.X, B.Y, B.Z, *T->GetClipName(), T->GetHomeBuilding(),
			T->HasBed() ? 1 : 0, S->TownBuildingAt(T->GetActorLocation()), T->IsWalking() ? 1 : 0, T->Act, bClip ? 1 : 0, Townsfolk.IsValidIndex(T->Def) ? *Townsfolk[T->Def].Name.ToString() : TEXT("-")));
	}
	return Out;
}
