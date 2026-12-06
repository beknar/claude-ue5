// The user's list of 2026-12-03b (docs/improvements23_plan.md), PR 11: Heaven's keepers sleep at home.
//   "in heaven, there are often shops with sleeping bags inside the shop. instead of sleeping inside the shop when it's dark, the vendor should
//   walk to a house, apartment, or hotel and sleep inside one of the rooms there."
// In Heaven (rd.KeeperHome23 1) a keeper whose work is no home and not the hotel (the market's trader, a shop's clerk, the bank's keeper, the gear
// shop's smith, the clinic's healer, the square's twelve kiosk keepers) is given a night home: a free bed of PR 8's apartment buildings' upper
// units first (planned for no household: theirs), then a ground-floor unit no household lives in, a house nobody lives in, a lived-in house,
// a guest room of the hotel; the nearest of the first kind that has one. No bed and no bedroll is made at its work or its kiosk (AssignTownBeds
// takes its turn after everyone else's and never makes one for it). It is no resident (bResident drives the residents' rounds): its day is its
// own (TickNight23): at 19 o'clock it leaves its post for its night home's bed (the town's path; tried again every 3 s, put inside the door the
// fourth time, as a resident), sleeps from 21 in its bed (an upper storey's put into it as every sleeper is), and at half past six walks back to
// its post (its last steps straight, or put there when something stands between); an hour that jumps past the walk (a night at the hotel,
// the camp's rest) puts it where the walk would have. From 19 o'clock until it stands at its post again its shop,
// service or kiosk is shut: F at its counter says so, and F at the keeper wakes it without serving. The hotel's innkeeper stays at its desk
// awake all night and serves.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "HAL/IConsoleManager.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList23k, Log, All);

static TAutoConsoleVariable<int32> CVarRDKeeperHome23(TEXT("rd.KeeperHome23"), 1,
	TEXT("The list of 2026-12-03b, PR 11: Heaven's shop, service and kiosk keepers sleep in an apartment's, a house's or the hotel's bed and their work is shut at night (1), or sleep at their work as before (0); read as the town's people are given beds"));

bool RDKeeperHome23On() { return CVarRDKeeperHome23.GetValueOnGameThread() != 0; }

/** a building's door side's way out (side 0 -X, 1 +X, 2 -Y, 3 +Y), as the town's */
static const FIntPoint RDK23Dir4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };

/** the kinds of building whose keeper goes home at night */
// (the list of 2026-12-05, PR 5: "office workers appear with sleeping bags": the offices', the skyscrapers' and the research facility's workers
// too (rd.OfficeHome24, RDList24e.cpp); the barracks' soldiers keep their bunks)
extern bool RDOfficeHome24On();
static bool RDK23WorkKind(uint8 Kind)
{
	if (Kind == TK_Store || Kind == TK_Shop || Kind == TK_Storehouse || Kind == TK_Smithy || Kind == TK_Healer) return true;
	return RDOfficeHome24On() && (Kind == TK_Office || Kind == TK_SkyTower || Kind == TK_Research);
}

// ================================================================================================ who, and their beds
bool ARDDungeonGenerator::IsNightKeeper23(const ARDSection* S, const ARDTownsfolk* T) const
{
	if (!RDKeeperHome23On() || !S || !T || TownPlan != 5 || S->Theme != FName(TEXT("Heaven"))) return false;
	if (T->IsResident() || T->bPave22 || T->bRoadWalker) return false;
	if (T->Stall17 >= 0) return true;          // (a square's kiosk keeper)
	const int32 Hb = T->GetHomeBuilding();
	if (!S->TownBlds.IsValidIndex(Hb) || !RDK23WorkKind(S->TownBlds[Hb].Kind)) return false;
	const ERDTownRole Ro = T->TownRole;
	return Ro == ERDTownRole::Trader || Ro == ERDTownRole::Worker || Ro == ERDTownRole::Keeper || Ro == ERDTownRole::Smith || Ro == ERDTownRole::Healer;
}

void ARDDungeonGenerator::MarkNightKeepers23(ARDSection* S)
{
	for (ARDTownsfolk* T : TownPeople) if (IsValid(T) && !T->bNightKeeper23 && IsNightKeeper23(S, T)) T->bNightKeeper23 = true;
	// (the hotel's innkeeper stays at its desk awake all night: the hotel serves at night, and F before the desk reaches him; asleep he lay in a
	// guest room's bed, upstairs as like as not, out of F's reach from the lobby)
	if (!RDKeeperHome23On() || !S || TownPlan != 5 || S->Theme != FName(TEXT("Heaven"))) return;
	for (ARDTownsfolk* T : TownPeople)
		if (IsValid(T) && T->TownRole == ERDTownRole::Innkeeper && S->TownBlds.IsValidIndex(T->GetHomeBuilding()) && S->TownBlds[T->GetHomeBuilding()].Kind == TK_Tavern) T->bNightDesk23 = true;
}

int32 ARDDungeonGenerator::NightBedKind23(const ARDSection* S, int32 Bi, int32* Storey, bool* bChild) const
{
	if (!S || !S->TownBeds.IsValidIndex(Bi)) return -1;
	const ARDSection::FTownBed& Bd = S->TownBeds[Bi];
	if (!S->TownBlds.IsValidIndex(Bd.Bld)) return -1;
	const ARDSection::FTownBld& B = S->TownBlds[Bd.Bld];
	int32 K = 0, House = -1; bool bCh = false;
	const FRDHome23* Hm = S->Homes23.Find(Bd.Bld);
	if (Hm) for (const FRDHomeBed23& Hb : Hm->Beds) if (FVector::Dist(Hb.At, Bd.At) < 2.f) { K = Hb.K; House = Hb.House; bCh = Hb.bChild; break; }
	if (Storey) *Storey = K;
	if (bChild) *bChild = bCh;
	// (0 an apartment's upper unit, 1 a ground-floor unit no household has, 2 a house nobody lives in, 3 a lived-in house, 4 the hotel; a
	// household's own unit -1)
	if (B.Kind == TK_Home && B.Home23 == 2)
	{
		if (K > 0) return 0;
		const int32 Households = Hm ? Hm->Spots.Num() : 0;
		return House >= 0 && House < Households ? -1 : 1;
	}
	if (B.Kind == TK_Home && B.Home23 == 1)
	{
		const bool bLived = S->TownPosts.ContainsByPredicate([&](const ARDSection::FTownPost& Po) { return Po.Bld == Bd.Bld && (Po.Role == ERDTownRole::Townsfolk || Po.Role == ERDTownRole::Child); });
		return bLived ? 3 : 2;
	}
	if (B.Kind == TK_Tavern) return 4;
	return -1;
}

bool ARDDungeonGenerator::NightHome23(ARDSection* S, ARDTownsfolk* T, int32 Who, bool bClip)
{
	if (!S || !T || !GetWorld()) return false;
	int32 Best = -1; double BestK = 1e30;
	for (int32 Bi = 0; Bi < S->TownBeds.Num(); ++Bi)
	{
		const ARDSection::FTownBed& Bd = S->TownBeds[Bi];
		if (Bd.Taken >= 0 || Bd.bMade || !S->TownBlds.IsValidIndex(Bd.Bld)) continue;
		const ARDSection::FTownBld& B = S->TownBlds[Bd.Bld];
		if (B.State != 0 || B.bBoarded) continue;
		bool bCh = false;
		const int32 Tier = NightBedKind23(S, Bi, nullptr, &bCh);
		if (Tier < 0) continue;
		// (the first kind that has a free bed, a grown-up's before a child's, the nearest to its post)
		const double Key = (Tier * 2 + (bCh ? 1 : 0)) * 1e8 + FVector::Dist2D(Bd.At, T->Post);
		if (Key < BestK) { BestK = Key; Best = Bi; }
	}
	if (Best < 0) { UE_LOG(LogRDList23k, Warning, TEXT("RDKEEPER23 %s (%s): no free bed in Heaven's homes or hotel"), *T->Title, *T->GetRoleName()); return false; }
	ARDSection::FTownBed& Bd = S->TownBeds[Best];
	Bd.Taken = Who;
	const ARDSection::FTownBld& B = S->TownBlds[Bd.Bld];
	const FVector Out(RDK23Dir4[B.DoorSide].X, RDK23Dir4[B.DoorSide].Y, 0.f);
	T->NightBld23 = Bd.Bld; T->NightBedI23 = Best;
	// (in at its door, as a resident goes in; its way's goal the bed's own place on the ground floor (its walk ends among the rooms))
	T->NightDoor23 = S->LocalToWorld(B.DoorTile) - Out * 230.f + FVector(0.f, 0.f, 92.f);
	T->NightIn23 = FVector(Bd.At.X, Bd.At.Y, T->NightDoor23.Z);
	if (!bClip) return true;          // (no Sleep clip: it sleeps standing in its night home, as one with no clip does)
	// (its bed's top under its middle, as AssignTownBeds traces it: the mattress, the townsfolk left out; a recorded bed keeps its height)
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RDTownBed23), true);
	for (ARDTownsfolk* P : TownPeople) if (IsValid(P)) Q.AddIgnoredActor(P);
	FHitResult Hit;
	float Top = Bd.At.Z + 55.f;
	const bool bRec = S->HasRecord17(Bd.Bld);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Bd.At + FVector(0, 0, 200.f), Bd.At - FVector(0, 0, 20.f), ECC_Visibility, Q) && (!bRec || Hit.ImpactPoint.Z > Bd.At.Z + 20.f)) Top = Hit.ImpactPoint.Z;
	const FVector Lie = Bd.At + FRotator(0.f, Bd.Yaw, 0.f).Vector() * 15.f;
	T->SetBed(FVector(Lie.X, Lie.Y, Top), Bd.Yaw);
	return true;
}

// ================================================================================================ its day
bool ARDTownsfolk::TickNight23(float Now)
{
	if (!Gen || !Gen->bDayNight || !Section) return false;
	const float H = Gen->GetTownHour();
	const FVector L = bInBed ? PreBed : GetActorLocation();
	if (NightBld23 < 0)
	{
		// (no night home found: asleep at its work as before, and its work open)
		bAway23 = false; bWentHome = false;
		bSleeping = (H >= 22.f || H < 6.f) && HomeBld >= 0 && Section->TownBuildingAt(L) == HomeBld;
		return false;
	}
	const bool bWant = H >= 19.f || H < 6.5f;
	auto PathTo = [&](const FVector& To) -> bool
	{
		TArray<FVector> P = Section->FindPathWorld(L, To);
		if (P.Num() < 2) return false;
		P.RemoveAt(0);
		for (FVector& Q : P) Q.Z = L.Z;
		Path = P; ++Walks;
		return true;
	};
	auto Back = [&](int32 How)
	{
		// (at its post: its shop open again)
		bAway23 = false; bWentHome = false; BackHow23 = How; BackDist23 = FVector::Dist2D(GetActorLocation(), Post);
		SetActorRotation(FRotator(0.f, HomeYaw, 0.f)); SetClip(false);
	};
	if (bWant != bNightWant23)
	{
		// (its hour turned: its work left (the gear shop's bench), its way to its night home or back to its post)
		if (Act != 0) EndWork();
		bNightWant23 = bWant; NightFails23 = 0; NightRetryAt23 = Now + 3.f;
		if (bWant) { bAway23 = true; bWentHome = true; BackDist23 = -1.f; BackHow23 = 0; ++Nights23; }
		Path.Reset();
		// (an hour that jumped past its walk (a night at the hotel, the camp's rest, the town made at night, a test's hour): put where the walk
		// would have taken it by then, its work open at once in the morning (a walk across the city takes over a game hour))
		const bool bLate = bWant ? (H >= 21.5f || H < 6.f) : (H >= 8.f && H < 19.f);
		if (bWant)
		{
			if (bLate) { SetActorLocation(FVector(NightDoor23.X, NightDoor23.Y, L.Z)); ++NightPuts23; }
			else if (!PathTo(NightIn23)) PathTo(NightDoor23);
		}
		else if (bAway23)
		{
			if (bLate) { if (bInBed) bInBed = false; SetActorLocation(FVector(Post.X, Post.Y, L.Z)); Back(3); }
			else PathTo(Post);
		}
		NextTrip = Now + R.FRandRange(5.f, 12.f);
	}
	// (the hour moved on past its walk while it was still on its way: the night at the hotel ends at 7 o'clock and they set out walking, then
	// the hour was set to noon, and three of the shops were still shut with their clerks in the street (884 d23c's heaven21_shops). Put where
	// the walk would have taken it by then, at any tick, not only when its hour turns)
	if (bWant && Path.Num() > 0 && (H >= 21.5f || H < 6.f) && !bInBed && Section->TownBuildingAt(L) != NightBld23)
	{
		Path.Reset(); SetActorLocation(FVector(NightDoor23.X, NightDoor23.Y, L.Z)); ++NightPuts23; SetClip(false);
	}
	else if (!bWant && bAway23 && H >= 8.f && H < 19.f)
	{
		Path.Reset(); if (bInBed) bInBed = false;
		SetActorLocation(FVector(Post.X, Post.Y, L.Z)); Back(3);
		return false;
	}
	if (bWant && Path.Num() == 0 && Act == 0 && !bInBed && Now >= NightRetryAt23)
	{
		// (stopped on its way (a door, another at the door): tried again every 3 s, put inside its door the fourth time)
		NightRetryAt23 = Now + 3.f;
		if (Section->TownBuildingAt(L) != NightBld23)
		{
			const bool bPath = ++NightFails23 <= 3 && (PathTo(NightFails23 >= 2 ? NightDoor23 : NightIn23) || PathTo(NightDoor23));
			if (!bPath) { SetActorLocation(FVector(NightDoor23.X, NightDoor23.Y, L.Z)); NightFails23 = 0; ++NightPuts23; }
		}
	}
	else if (!bWant && bAway23 && Path.Num() == 0 && Act == 0 && !bInBed)
	{
		// (the morning: its way back ended on the walkable tile nearest its post (a clerk's behind his counter is none); the last steps
		// straight, or put there when something stands between; a way stopped further off tried again every 3 s, put there the fourth time)
		const FVector At = GetActorLocation();
		FVector D = Post - At; D.Z = 0.f;
		const float Dd = D.Size();
		if (Dd <= 40.f) Back(1);
		else if (Dd < 350.f)
		{
			FHitResult Hit;
			const float Step = FMath::Min(Speed * GetWorld()->GetDeltaSeconds(), Dd);
			SetActorLocation(At + D.GetSafeNormal() * Step, true, &Hit);
			SetActorRotation(FRotator(0.f, D.Rotation().Yaw, 0.f)); SetClip(true);
			if (Hit.bBlockingHit) { SetActorLocation(FVector(Post.X, Post.Y, At.Z)); Back(2); }
		}
		else if (Now >= NightRetryAt23)
		{
			NightRetryAt23 = Now + 3.f;
			if (++NightFails23 > 3 || !PathTo(Post)) { SetActorLocation(FVector(Post.X, Post.Y, At.Z)); Back(2); }
		}
	}
	// (asleep from 21 o'clock to half past six in its night home; in its bed if it has one (Tick lays it there, an upper storey's too))
	bSleeping = (H >= 21.f || H < 6.5f) && bNightWant23 && Path.Num() == 0 && Section->TownBuildingAt(L) == NightBld23;
	return Path.Num() > 0;
}

// ================================================================================================ its work shut
FString ARDDungeonGenerator::ShutSays23(uint8 SpotKind, int32 SpotBld) const
{
	if (!RDKeeperHome23On() || SpotBld < 0) return FString();
	if (SpotKind != TS_Counter && SpotKind != TS_Stall && SpotKind != TS_Basin && SpotKind != TS_Stash && SpotKind != TS_Smith) return FString();
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S) return FString();
	const int32 Stall = SpotKind == TS_Stall ? (SpotBld & 15) : -1;
	for (const ARDTownsfolk* T : TownPeople)
	{
		if (!IsValid(T) || !T->bNightKeeper23 || !T->bAway23) continue;
		if (Stall >= 0 ? T->Stall17 != Stall : (T->Stall17 >= 0 || T->GetHomeBuilding() != SpotBld)) continue;
		if (Stall >= 0) return StallTitle21(Stall);
		if (!S->TownBlds.IsValidIndex(SpotBld)) return FString(TEXT("The shop"));
		switch (S->TownBlds[SpotBld].Kind)
		{
		case TK_Shop: return StoreTitle17(-1, S->ShopKind21(SpotBld), true);
		case TK_Store: return TEXT("The market");
		case TK_Storehouse: return TEXT("The bank");
		case TK_Smithy: return TEXT("The gear shop");
		case TK_Healer: return TEXT("The clinic");
		case TK_Office: return TEXT("The offices");          // (PR 5 of 2026-12-05: an office's spot, should one serve)
		case TK_SkyTower: return TEXT("The tower's offices");
		case TK_Research: return TEXT("The research facility");
		default: return TEXT("The shop");
		}
	}
	return FString();
}

// ================================================================================================ the tests
TArray<FString> ARDDungeonGenerator::GetKeeperNights23() const
{
	TArray<FString> Out;
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S) return Out;
	int32 N = 0, Homed = 0, ByKind[5] = { 0, 0, 0, 0, 0 };
	for (int32 I = 0; I < TownPeople.Num(); ++I)
	{
		const ARDTownsfolk* T = TownPeople[I];
		if (!IsValid(T) || !T->bNightKeeper23) continue;
		++N;
		int32 Storey = -1, Kind = -1;
		if (T->NightBld23 >= 0) { ++Homed; Kind = NightBedKind23(S, T->NightBedI23, &Storey, nullptr); if (Kind >= 0 && Kind < 5) ++ByKind[Kind]; }
		const int32 Wb = T->GetHomeBuilding();
		const FVector L = T->GetActorLocation(), B = T->GetBedAt();
		Out.Add(FString::Printf(TEXT("keeper|%d|%s|%s|%d|%s|%d|%d|%s|%d|%d|%d|%d|%d|%d|%d|%d|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%d|%d|%d"),
			I, *T->GetRoleName(), *T->Title.Replace(TEXT("|"), TEXT("/")), Wb, S->TownBlds.IsValidIndex(Wb) ? *RDTownKindName(S->TownBlds[Wb].Kind) : TEXT("-"), T->Stall17,
			T->NightBld23, S->TownBlds.IsValidIndex(T->NightBld23) ? *RDTownKindName(S->TownBlds[T->NightBld23].Kind) : TEXT("-"), Kind, T->NightBedI23, Storey,
			T->bAway23 ? 1 : 0, T->IsSleeping() ? 1 : 0, T->IsInBed() ? 1 : 0, S->TownBuildingAt(T->IsInBed() ? B : L), T->IsWalking() ? 1 : 0,
			L.X, L.Y, L.Z, T->Post.X, T->Post.Y, T->Post.Z, B.X, B.Y, B.Z, T->BackDist23, T->BackHow23, T->HasBed() ? 1 : 0, T->NightPuts23));
	}
	Out.Insert(FString::Printf(TEXT("keeperhome23|%d|%d|%d|%d|%d|%d|%d|%d|%d"), RDKeeperHome23On() ? 1 : 0, N, Homed, ByKind[0], ByKind[1], ByKind[2], ByKind[3], ByKind[4], N - Homed), 0);
	// (every bed and bedroll of the town: where, its building (recorded and where it stands), made in play or not, who has it)
	for (int32 Bi = 0; Bi < S->TownBeds.Num(); ++Bi)
	{
		const ARDSection::FTownBed& Bd = S->TownBeds[Bi];
		const int32 At = S->TownBuildingAt(Bd.At);
		Out.Add(FString::Printf(TEXT("bed|%d|%d|%s|%d|%d|%d|%.0f|%.0f|%.0f"), Bi, Bd.Bld, S->TownBlds.IsValidIndex(Bd.Bld) ? *RDTownKindName(S->TownBlds[Bd.Bld].Kind) : TEXT("-"),
			At, Bd.bMade ? 1 : 0, Bd.Taken, Bd.At.X, Bd.At.Y, Bd.At.Z));
	}
	return Out;
}
