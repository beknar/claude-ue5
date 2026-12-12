// The user's list of 2026-12-11 (docs/improvements27.txt, its plan docs/improvements27_plan.md), PR 7: Heaven's hotel and the city's noise.
//  - "a toilet in every hotel bathroom" (rd.HotelToilet27, RDList23g.cpp's Enclose): a hotel's bath enclosure takes its toilet first, the sink
//    and the tub only where they then fit; where no corner of the room takes a toilet at the enclosure's size it is tried again larger, taken
//    from its room (the bath is laid before the room's bed and desk), then as a small bath of a toilet and a sink
//  - "hotel rooms locked" (rd.HotelLocks27): every guest room's door (a leaf made in play, RDList25g.cpp, or the town's own on the ground floor)
//    stays shut for her from the hallway; F says how this hero opens it: the heroes of LockBreakers and HotelBreakers27 (the Warrior, the Martial
//    Artist) break it (a kick: the lock broken, the door left open), those of LockPickers (the Rogue) pick it (she stays by it WildPickSeconds14,
//    as in the wilds), those of LockCasters27 (the Mage, the Warlock, the Summoner) open it by a held cast that costs HotelCastMana27, a small
//    glow at the lock while it lasts. Guests and staff still open them as they walk through. The hotel's people on her storey who see a lock
//    broken or picked, or hear one broken, are alarmed: they turn to her and cry out (the town's people cannot turn on her as the wilds' do).
//    The doors opened are kept for the session by the game instance (the town's save keeps no door)
//  - "the city's noise fading on upper floors whatever the front door" (rd.HushUp27, RDList22d.cpp's CityHushTarget22): 0.5 on the first floor
//    up, 0.25 on the second, the full hush (rd.CityHush22) from the third and on any storey of a tower; the ground floor keeps the door's rule
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "RD/RDCombat.h"
#include "RD/RDGameInstance.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "CollisionQueryParams.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList27g, Log, All);

static TAutoConsoleVariable<int32> CVarRDHotelToilet27(TEXT("rd.HotelToilet27"), 1,
	TEXT("The list of 2026-12-11, PR 7: 1 = a hotel's bath takes its toilet first (the sink and tub where they then fit; a bath too small made larger, then small); 0 = the tub first as before (a town built after it changes)"));
static TAutoConsoleVariable<int32> CVarRDHotelLocks27(TEXT("rd.HotelLocks27"), 1,
	TEXT("PR 7: 1 = Heaven's hotel's guest rooms locked for her (broken, picked or opened by magic by hero); 0 = they open as she comes near, as before"));
static TAutoConsoleVariable<int32> CVarRDHushUp27(TEXT("rd.HushUp27"), 1,
	TEXT("PR 7: 1 = the city's sound lowered by the storey she stands on whatever the front door (0.5, 0.25, then rd.CityHush22's share; a tower's upper storeys that share); 0 = the door's rule alone"));

bool RDHotelToilet27On() { return CVarRDHotelToilet27.GetValueOnGameThread() != 0; }
bool RDHotelLocks27On() { return CVarRDHotelLocks27.GetValueOnGameThread() != 0; }
bool RDHushUp27On() { return CVarRDHushUp27.GetValueOnGameThread() != 0; }

namespace RDL27g
{
	/** a guest room's lock is sought this far from her (the town's doors are reached by F's door rule from 260 cm) */
	constexpr float Reach = 260.f;
	/** a pick or a cast slips when she goes this far from where she began it */
	constexpr float Slip = 120.f;
	/** a room's number from its name ("room 203": "room 203" is said as it is) */
	FString Said(const FString& Label) { return Label.IsEmpty() ? FString(TEXT("the room")) : Label; }
	/** the lock's place: by the latch, 100 cm up, on the hallway's side */
	FVector LockAt(const ARDSection::FHotelLockAt27& L)
	{
		const FVector Along = L.Along.IsNearlyZero() ? FVector(-L.In.Y, L.In.X, 0.f) : L.Along;
		return L.Mid + Along * 45.f - L.In * 8.f + FVector(0.f, 0.f, 100.f);
	}
}

// ================================================================================================ the section's locks
FString ARDSection::HotelLockKey27(int32 BI, int32 K, const FString& Label) const
{
	return FString::Printf(TEXT("%s|%d|%d|%d|%s"), Generator ? *Generator->TownName : TEXT("-"), Seed, BI, K, *Label);
}

void ARDSection::NoteHotelLock27(int32 BI, int32 K, const FString& Label, int32 Door25, int32 TownDoor, const FVector& Mid, const FVector& In)
{
	const FString Key = HotelLockKey27(BI, K, Label);
	if (Doors25g.IsValidIndex(Door25)) { Doors25g[Door25].Lock27 = Key; return; }
	if (!Doors.IsValidIndex(TownDoor)) return;
	FHotelTownLock27 L;
	L.Bld = BI; L.K = K; L.Door = TownDoor; L.Key = Key; L.Label = Label; L.Mid = Mid; L.In = In.GetSafeNormal2D();
	HotelTownLocks27.Add(L);
}

uint8 ARDSection::HotelLockState27(const FString& Key) const
{
	const URDGameInstance* GI = URDGameInstance::Of(this);
	const uint8* V = GI ? GI->HotelLocks27.Find(Key) : nullptr;
	const uint8 St = V ? *V : 0;
	return (St == 0 && !RDHotelLocks27On()) ? 1 : St;
}

bool ARDSection::HotelLockNear27(const FVector& P, float Reach, FHotelLockAt27& Out) const
{
	float Best = Reach;
	bool bAny = false;
	auto Try = [&](int32 D25, int32 TL, const FString& Key, const FString& Label, const FVector& Mid, const FVector& In, const FVector& Along, bool bShut)
	{
		const float D = FVector::Dist2D(P, Mid);
		if (D >= Best || FMath::Abs(P.Z - Mid.Z - 92.f) > 160.f) return;
		// (from the hallway's side or the doorway only: from inside the room it opens as before)
		if (FVector::DotProduct(FVector(P.X - Mid.X, P.Y - Mid.Y, 0.f), In) > 10.f) return;
		Best = D; bAny = true;
		Out.Door25 = D25; Out.TownLock = TL; Out.Key = Key; Out.Label = Label; Out.Mid = Mid; Out.In = In; Out.Along = Along; Out.bShut = bShut;
	};
	for (int32 I = 0; I < Doors25g.Num(); ++I)
	{
		const FDoor25g& D = Doors25g[I];
		const USceneComponent* Pv = D.Pivot.Get();
		if (D.Lock27.IsEmpty() || !Pv) continue;
		Try(I, -1, D.Lock27, D.Label, Pv->GetComponentLocation() - FVector(0.f, 0.f, 1.f) + D.Along * (D.W * 0.5f), D.In, D.Along, D.Alpha < 0.5f);
	}
	for (int32 I = 0; I < HotelTownLocks27.Num(); ++I)
	{
		const FHotelTownLock27& L = HotelTownLocks27[I];
		if (!Doors.IsValidIndex(L.Door)) continue;
		Try(-1, I, L.Key, L.Label, L.Mid, L.In, FVector(-L.In.Y, L.In.X, 0.f), !IsTargetOpen(true, L.Door) && GetDoorOpenAlpha(L.Door) < 0.5f);
	}
	return bAny;
}

bool ARDSection::HotelLockByKey27(const FString& Key, FHotelLockAt27& Out) const
{
	for (int32 I = 0; I < Doors25g.Num(); ++I)
	{
		const FDoor25g& D = Doors25g[I];
		const USceneComponent* Pv = D.Pivot.Get();
		if (D.Lock27 != Key || !Pv) continue;
		Out.Door25 = I; Out.TownLock = -1; Out.Key = Key; Out.Label = D.Label; Out.In = D.In; Out.Along = D.Along; Out.bShut = D.Alpha < 0.5f;
		Out.Mid = Pv->GetComponentLocation() - FVector(0.f, 0.f, 1.f) + D.Along * (D.W * 0.5f);
		return true;
	}
	for (int32 I = 0; I < HotelTownLocks27.Num(); ++I)
	{
		const FHotelTownLock27& L = HotelTownLocks27[I];
		if (L.Key != Key || !Doors.IsValidIndex(L.Door)) continue;
		Out.Door25 = -1; Out.TownLock = I; Out.Key = Key; Out.Label = L.Label; Out.Mid = L.Mid; Out.In = L.In; Out.Along = FVector(-L.In.Y, L.In.X, 0.f);
		Out.bShut = !IsTargetOpen(true, L.Door);
		return true;
	}
	return false;
}

void ARDSection::OpenHotelLock27(const FHotelLockAt27& L, const FVector& From)
{
	if (HotelTownLocks27.IsValidIndex(L.TownLock))
	{
		const int32 Di = HotelTownLocks27[L.TownLock].Door;
		if (Doors.IsValidIndex(Di) && !IsTargetOpen(true, Di)) ToggleDoor(Di, From);
		return;
	}
	if (Doors25g.IsValidIndex(L.Door25))
	{
		Doors25g[L.Door25].Hold = 1.5f;
		if (Generator) Generator->PlaySoundAt(TEXT("Env.DoorOpen"), L.Mid + FVector(0.f, 0.f, 100.f));
	}
}

void ARDSection::HotelLines27(TArray<FString>& Out) const
{
	// (each guest room's lock: its key, building, storey, room, whether a leaf made in play (25g) or the town's door, its state (0 locked, 1
	// opened, 2 broken), shut now, the leaf's openness, the doorway's middle and its way in)
	for (int32 I = 0; I < Doors25g.Num(); ++I)
	{
		const FDoor25g& D = Doors25g[I];
		const USceneComponent* Pv = D.Pivot.Get();
		if (D.Lock27.IsEmpty() || !Pv) continue;
		const FVector Mid = Pv->GetComponentLocation() - FVector(0.f, 0.f, 1.f) + D.Along * (D.W * 0.5f);
		Out.Add(FString::Printf(TEXT("lock27|%s|%d|%d|%s|25g|%d|%d|%.2f|%.0f|%.0f|%.0f|%.3f|%.3f|%d"), *D.Lock27.Replace(TEXT("|"), TEXT("/")), D.Bld, D.K, *D.Label,
			HotelLockState27(D.Lock27), D.Alpha < 0.5f ? 1 : 0, D.Alpha, Mid.X, Mid.Y, Mid.Z, D.In.X, D.In.Y, I));
	}
	for (int32 I = 0; I < HotelTownLocks27.Num(); ++I)
	{
		const FHotelTownLock27& L = HotelTownLocks27[I];
		const float A = Doors.IsValidIndex(L.Door) ? GetDoorOpenAlpha(L.Door) : -1.f;
		Out.Add(FString::Printf(TEXT("lock27|%s|%d|%d|%s|town|%d|%d|%.2f|%.0f|%.0f|%.0f|%.3f|%.3f|%d"), *L.Key.Replace(TEXT("|"), TEXT("/")), L.Bld, L.K, *L.Label,
			HotelLockState27(L.Key), Doors.IsValidIndex(L.Door) && !IsTargetOpen(true, L.Door) ? 1 : 0, A, L.Mid.X, L.Mid.Y, L.Mid.Z, L.In.X, L.In.Y, L.Door));
	}
}

// ================================================================================================ F at a locked door
static bool RDL27Find(const ARDDungeonGenerator* G, const FVector& From, ARDSection*& OutS, ARDSection::FHotelLockAt27& Out)
{
	OutS = nullptr;
	if (!G || !G->bTown || G->TownPlan != 5 || !RDHotelLocks27On() || !G->InHeaven21()) return false;
	ARDSection* S = G->GetSection(FIntPoint::ZeroValue);
	if (!S || S->IsBuilding() || !S->HotelLockNear27(From, RDL27g::Reach, Out)) return false;
	// (only a shut, locked door: an open one (a guest went through) and an opened lock do as before)
	if (!Out.bShut || S->HotelLockState27(Out.Key) != 0) return false;
	// (a person nearer than the door within F's reach of people is spoken to first, as every town target yields to a nearer one)
	const float Dd = FVector::Dist2D(From, Out.Mid);
	for (const ARDTownsfolk* T : G->TownPeople)
		if (IsValid(T) && !T->IsHidden() && T->Work24Away != 3)          // (3: gone)
		{
			const float D = FVector::Dist2D(T->GetActorLocation(), From);
			if (D < FMath::Min(160.f, Dd) && FMath::Abs(T->GetActorLocation().Z - From.Z) < 200.f) return false;
		}
	OutS = S;
	return true;
}

FString ARDDungeonGenerator::HotelLockDescribe27(const FVector& From) const
{
	ARDSection* S = nullptr;
	ARDSection::FHotelLockAt27 L;
	if (!RDL27Find(this, From, S, L)) return FString();
	const FString Room = RDL27g::Said(L.Label);
	if (HotelPendUntil27 > 0.f && HotelPendKey27 == L.Key) return HotelPendKind27 == 1 ? FString::Printf(TEXT("picking the lock of %s..."), *Room) : FString::Printf(TEXT("opening the lock of %s by magic..."), *Room);
	if (LockBreakers.Contains(CurrentHero) || HotelBreakers27.Contains(CurrentHero)) return FString::Printf(TEXT("break the lock of %s (a kick)"), *Room);
	if (LockPickers.Contains(CurrentHero)) return FString::Printf(TEXT("pick the lock of %s"), *Room);
	if (LockCasters27.Contains(CurrentHero)) return FString::Printf(TEXT("open the lock of %s by magic (%.0f mana)"), *Room, HotelCastMana27);
	return FString::Printf(TEXT("%s is locked"), *Room);
}

FString ARDDungeonGenerator::HotelLockInteract27(const FVector& From)
{
	ARDSection* S = nullptr;
	ARDSection::FHotelLockAt27 L;
	if (!RDL27Find(this, From, S, L) || !PlayerCombat || !GetWorld()) return FString();
	const FString Room = RDL27g::Said(L.Label);
	URDGameInstance* GI = URDGameInstance::Of(this);
	const int32 Bld = S->TownBuildingAt(L.Mid + L.In * 100.f + FVector(0.f, 0.f, 50.f));
	if (HotelPendUntil27 > 0.f && HotelPendKey27 == L.Key) return HotelPendKind27 == 1 ? TEXT("picking27") : TEXT("casting27");
	if (LockBreakers.Contains(CurrentHero) || HotelBreakers27.Contains(CurrentHero))
	{
		// (a kick: the lock broken for good, the door left open)
		if (GI) GI->HotelLocks27.Add(L.Key, 2);
		++HotelBreaks27;
		PlaySoundAt(TEXT("Player.Hit.Axe"), L.Mid + FVector(0.f, 0.f, 100.f));
		PlaySoundAt(TEXT("Env.DoorOpen"), L.Mid + FVector(0.f, 0.f, 100.f));
		S->OpenHotelLock27(L, From);
		PlayerCombat->ShowMessage(FString::Printf(TEXT("You kick the door of %s open: its lock is broken"), *Room));
		TownCount(TEXT("hotel27:break"));
		HotelAlarm27(L.Mid, Bld, true, Room);
		UE_LOG(LogRDList27g, Log, TEXT("RDLOCK27 broken %s by the %s"), *L.Key, *CurrentHero.ToString());
		return TEXT("break27");
	}
	const bool bPick = LockPickers.Contains(CurrentHero), bCast = !bPick && LockCasters27.Contains(CurrentHero);
	if (bPick || bCast)
	{
		if (bCast && PlayerCombat->GetMana() < HotelCastMana27)
		{
			++HotelNoMana27;
			PlaySoundAt(TEXT("Player.NoMana"), From);
			PlayerCombat->ShowMessage(FString::Printf(TEXT("The lock of %s needs %.0f mana to open by magic: you have %.0f"), *Room, HotelCastMana27, PlayerCombat->GetMana()));
			return TEXT("nomana27");
		}
		// (held: she stays by the lock its time (TickHotelLocks27), as a wild lock is picked)
		const float Now = GetWorld()->GetTimeSeconds();
		HotelPendKey27 = L.Key; HotelPendKind27 = bPick ? 1 : 2;
		HotelPendBegan27 = Now;
		HotelPendUntil27 = Now + FMath::Max(0.2f, bPick ? WildPickSeconds14 : HotelCastSeconds27);
		HotelPendAt27 = PlayerCombat->GetOwner() ? PlayerCombat->GetOwner()->GetActorLocation() : From;
		HotelPendLock27 = RDL27g::LockAt(L);
		if (bCast)
		{
			// (a small glow at the lock while the cast lasts)
			UPointLightComponent* Gl = HotelGlow27.Get();
			if (!Gl)
			{
				Gl = NewObject<UPointLightComponent>(this, NAME_None, RF_Transient);
				Gl->SetMobility(EComponentMobility::Movable);
				Gl->SetupAttachment(RootComponent);
				Gl->SetIntensityUnits(ELightUnits::Candelas);
				Gl->SetIntensity(30.f);
				Gl->SetAttenuationRadius(140.f);
				Gl->SetCastShadows(false);
				Gl->SetSourceRadius(3.f);
				Gl->RegisterComponent();
				HotelGlow27 = Gl;
			}
			Gl->SetLightColor(CurrentHero == FName(TEXT("Warlock")) ? FLinearColor(0.7f, 0.25f, 1.f) : FLinearColor(0.45f, 0.7f, 1.f));
			Gl->SetWorldLocation(HotelPendLock27);
			Gl->SetVisibility(true);
		}
		PlaySoundAt(bPick ? FName(TEXT("Env.ChestOpen")) : FName(TEXT("Player.Charge.Fire")), HotelPendLock27);
		PlayerCombat->ShowMessage(bPick ? FString::Printf(TEXT("Picking the lock of %s..."), *Room) : FString::Printf(TEXT("Opening the lock of %s by magic..."), *Room));
		return bPick ? TEXT("pick27") : TEXT("cast27");
	}
	++HotelRefused27;
	auto Names = [](const TArray<FName>& A, const TArray<FName>& B)
	{
		TArray<FName> N = A; for (const FName& X : B) N.AddUnique(X);
		return N.Num() ? FString::JoinBy(N, TEXT(" or "), [](const FName& X) { return FString(TEXT("a ")) + X.ToString(); }) : FString(TEXT("no one"));
	};
	PlayerCombat->ShowMessage(FString::Printf(TEXT("%s is locked: %s could break it, %s pick it, %s open it by magic"), *Room, *Names(LockBreakers, HotelBreakers27),
		*Names(LockPickers, {}), *Names(LockCasters27, {})));
	return TEXT("locked27");
}

void ARDDungeonGenerator::TickHotelLocks27()
{
	if (HotelPendUntil27 <= 0.f) return;
	auto End = [&]()
	{
		HotelPendUntil27 = -1.f; HotelPendKey27.Reset(); HotelPendKind27 = 0;
		if (UPointLightComponent* Gl = HotelGlow27.Get()) Gl->SetVisibility(false);
	};
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	const AActor* Her = PlayerCombat ? PlayerCombat->GetOwner() : nullptr;
	ARDSection::FHotelLockAt27 L;
	if (!GetWorld() || !S || !Her || PlayerCombat->IsDead() || !S->HotelLockByKey27(HotelPendKey27, L))
	{
		End();
		return;
	}
	const FString Room = RDL27g::Said(L.Label);
	// (measured in 3D: b27f's Rogue went a storey down, 0 cm off the lock in plan, and her pick went on and opened it from there)
	if (FVector::Dist(Her->GetActorLocation(), HotelPendAt27) > RDL27g::Slip)
	{
		++HotelSlips27;
		PlayerCombat->ShowMessage(HotelPendKind27 == 1 ? TEXT("The pick slips: stay by the lock to pick it") : TEXT("The spell fades: stay by the lock to open it"));
		End();
		return;
	}
	if (GetWorld()->GetTimeSeconds() < HotelPendUntil27) return;
	const uint8 Kind = HotelPendKind27;
	if (Kind == 2)
	{
		if (PlayerCombat->GetMana() < HotelCastMana27)
		{
			++HotelNoMana27;
			PlayerCombat->ShowMessage(TEXT("The spell fades: not enough mana"));
			End();
			return;
		}
		PlayerCombat->SetMana(PlayerCombat->GetMana() - HotelCastMana27);
		HotelManaSpent27 += HotelCastMana27;
	}
	End();
	if (URDGameInstance* GI = URDGameInstance::Of(this)) GI->HotelLocks27.Add(L.Key, 1);
	S->OpenHotelLock27(L, Her->GetActorLocation());
	const int32 Bld = S->TownBuildingAt(L.Mid + L.In * 100.f + FVector(0.f, 0.f, 50.f));
	if (Kind == 1)
	{
		++HotelPicks27;
		PlayerCombat->ShowMessage(FString::Printf(TEXT("You pick the lock of %s"), *Room));
		TownCount(TEXT("hotel27:pick"));
		HotelAlarm27(L.Mid, Bld, false, Room);
	}
	else
	{
		++HotelCasts27;
		PlayerCombat->ShowMessage(FString::Printf(TEXT("The lock of %s turns by itself"), *Room));
		TownCount(TEXT("hotel27:cast"));
	}
	UE_LOG(LogRDList27g, Log, TEXT("RDLOCK27 %s %s by the %s"), Kind == 1 ? TEXT("picked") : TEXT("opened by magic"), *L.Key, *CurrentHero.ToString());
}

int32 ARDDungeonGenerator::HotelAlarm27(const FVector& At, int32 Bld, bool bLoud, const FString& Label)
{
	// (the hotel's people on her storey: a lock broken is heard within HotelHearCm27; broken or picked, it is seen by one with a clear line to her
	// within HotelSeeCm27, not while she is in stealth (the wilds' rule, RDList14i.cpp's AlertWildFolk14); asleep, they notice nothing)
	HotelAlarmed27.Reset(); HotelHeard27 = 0; HotelSeen27 = 0;
	AActor* Her = PlayerCombat ? PlayerCombat->GetOwner() : nullptr;
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!Her || !S || !GetWorld()) return 0;
	const FVector Hc = Her->GetActorLocation() + FVector(0.f, 0.f, 40.f);
	const bool bStealth27 = PlayerCombat->IsStealthed();
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RDHotelAlarm27), false, Her);
	for (ARDTownsfolk* T : TownPeople) if (IsValid(T)) Q.AddIgnoredActor(T);
	FString Who;
	for (int32 I = 0; I < TownPeople.Num(); ++I)
	{
		ARDTownsfolk* T = TownPeople[I];
		if (!IsValid(T) || T->IsHidden() || T->IsSleeping() || T->IsInBed()) continue;
		const FVector P = T->GetActorLocation();
		if (FMath::Abs(P.Z - At.Z - 92.f) > 250.f) continue;
		if (Bld >= 0 && S->TownBuildingAt(P) != Bld) continue;
		const bool bHeard = bLoud && FVector::Dist(P, At + FVector(0.f, 0.f, 92.f)) <= HotelHearCm27;
		const bool bSeen = !bHeard && !bStealth27 && FVector::Dist(P, Hc) <= HotelSeeCm27
			&& !GetWorld()->LineTraceTestByChannel(P + FVector(0.f, 0.f, 70.f), Hc, ECC_Visibility, Q);
		if (!bHeard && !bSeen) continue;
		T->FaceToward(Her->GetActorLocation(), 10.f);
		if (bHeard) ++HotelHeard27; else ++HotelSeen27;
		HotelAlarmed27.Add(I);
		if (Who.IsEmpty()) Who = T->Title;
	}
	if (HotelAlarmed27.Num() > 0)
	{
		++HotelAlarms27;
		TownCount(TEXT("hotel27:alarm"));
		PlayerCombat->ShowMessage(HotelAlarmed27.Num() == 1 ? FString::Printf(TEXT("%s:  \"Thief! Someone is breaking into %s!\""), *Who, *Label)
			: FString::Printf(TEXT("%d people saw you at %s:  \"Thief! Call the guard!\""), HotelAlarmed27.Num(), *Label));
	}
	UE_LOG(LogRDList27g, Log, TEXT("RDALARM27 %s at (%.0f, %.0f, %.0f): %d heard, %d saw%s"), *Label, At.X, At.Y, At.Z, HotelHeard27, HotelSeen27, bStealth27 ? TEXT(" (she was hidden)") : TEXT(""));
	return HotelAlarmed27.Num();
}

// ================================================================================================ the city's noise upstairs
float ARDDungeonGenerator::HushUp27(const FVector& Her, ARDSection* S, float Full, int32* OutK, int32* OutBld) const
{
	if (OutK) *OutK = -1;
	if (OutBld) *OutBld = -1;
	if (!S || TownPlan != 5) return 1.f;
	const int32 BI = S->TownBuildingAt(Her);
	if (!S->TownBlds.IsValidIndex(BI)) return 1.f;
	const ARDSection::FTownBld& B = S->TownBlds[BI];
	// (her storey by her feet (her capsule's middle 92 cm over them), Heaven's storeys 300 cm (RDHeaven20.cpp's floors at 4 + 300 k))
	const int32 K = FMath::FloorToInt((Her.Z - S->GetActorLocation().Z - 92.f + 40.f) / 300.f);
	if (OutK) *OutK = K;
	if (OutBld) *OutBld = BI;
	if (!RDHushUp27On() || K <= 0 || K >= FMath::Max(1, B.Storeys)) return 1.f;          // (the ground floor keeps the door's rule; a roof is outdoors)
	if (B.Kind == TK_SkyTower) return Full;
	return K == 1 ? FMath::Max(0.5f, Full) : K == 2 ? FMath::Max(0.25f, Full) : Full;
}

// ================================================================================================ for the tests
TArray<FString> ARDDungeonGenerator::GetHotelLocks27() const
{
	TArray<FString> Out;
	Out.Add(FString::Printf(TEXT("switches27|%d|%d|%d"), RDHotelToilet27On() ? 1 : 0, RDHotelLocks27On() ? 1 : 0, RDHushUp27On() ? 1 : 0));
	Out.Add(FString::Printf(TEXT("hero27|%s|%d|%d|%d|%.0f|%.1f"), *CurrentHero.ToString(), LockBreakers.Contains(CurrentHero) || HotelBreakers27.Contains(CurrentHero) ? 1 : 0,
		LockPickers.Contains(CurrentHero) ? 1 : 0, LockCasters27.Contains(CurrentHero) ? 1 : 0, HotelCastMana27, PlayerCombat ? PlayerCombat->GetMana() : -1.f));
	if (const ARDSection* S = GetSection(FIntPoint::ZeroValue)) S->HotelLines27(Out);
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const UPointLightComponent* Gl = HotelGlow27.Get();
	Out.Add(FString::Printf(TEXT("pend27|%d|%s|%.2f|%d|%.0f|%.0f|%.0f"), (int32)HotelPendKind27, *HotelPendKey27.Replace(TEXT("|"), TEXT("/")), HotelPendUntil27 > 0.f ? HotelPendUntil27 - Now : -1.f,
		Gl && Gl->IsVisible() ? 1 : 0, HotelPendLock27.X, HotelPendLock27.Y, HotelPendLock27.Z));
	Out.Add(FString::Printf(TEXT("count27|%d|%d|%d|%d|%d|%d|%d|%.0f"), HotelBreaks27, HotelPicks27, HotelCasts27, HotelRefused27, HotelSlips27, HotelNoMana27, HotelAlarms27, HotelManaSpent27));
	FString Ix;
	for (const int32 I : HotelAlarmed27) Ix += FString::Printf(TEXT("%s%d"), Ix.IsEmpty() ? TEXT("") : TEXT(","), I);
	Out.Add(FString::Printf(TEXT("alarm27|%d|%d|%d|%s"), HotelAlarmed27.Num(), HotelHeard27, HotelSeen27, *Ix));
	return Out;
}

void ARDDungeonGenerator::ResetHotelLocks27()
{
	if (URDGameInstance* GI = URDGameInstance::Of(this)) GI->HotelLocks27.Reset();
	HotelPendUntil27 = -1.f; HotelPendKey27.Reset(); HotelPendKind27 = 0;
	if (UPointLightComponent* Gl = HotelGlow27.Get()) Gl->SetVisibility(false);
	HotelAlarmed27.Reset(); HotelHeard27 = HotelSeen27 = 0;
}

bool ARDDungeonGenerator::WalkPerson27(int32 Index, FVector From, FVector To)
{
	ARDTownsfolk* T = TownPeople.IsValidIndex(Index) ? TownPeople[Index].Get() : nullptr;
	if (!IsValid(T)) return false;
	const FVector L = T->GetActorLocation();
	T->SetActorLocation(FVector(From.X, From.Y, L.Z), false, nullptr, ETeleportType::TeleportPhysics);
	T->SetActorRotation(FRotator(0.f, (To - From).Rotation().Yaw, 0.f));
	return T->ForceWalk25(To);
}

void ARDDungeonGenerator::ReleasePerson27(int32 Index)
{
	ARDTownsfolk* T = TownPeople.IsValidIndex(Index) ? TownPeople[Index].Get() : nullptr;
	if (IsValid(T) && T->bForced25) T->EndForced25();
}

TArray<FString> ARDDungeonGenerator::GetHushUp27() const
{
	TArray<FString> Out;
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	if (S && P)
	{
		const FVector Her = P->GetActorLocation();
		int32 K = -1, BI = -1;
		const float Up = HushUp27(Her, S, 0.15f, &K, &BI);
		const int32 Door = S->OuterDoorOpen22(BI);
		Out.Add(FString::Printf(TEXT("hushup27|%d|%d|%d|%s|%d|%.2f|%d|%.2f|%.2f|%.3f|%d"), RDHushUp27On() ? 1 : 0, K, BI,
			S->TownBlds.IsValidIndex(BI) ? *RDTownKindName(S->TownBlds[BI].Kind) : TEXT("-"), S->TownBlds.IsValidIndex(BI) ? S->TownBlds[BI].Storeys : 0,
			Up, Door, CityHushTarget22(Her, S), Hush22, CityVol22, InBuilding17));
	}
	else Out.Add(FString::Printf(TEXT("hushup27|%d|-1|-1|-|0|1.00|-1|1.00|%.2f|%.3f|%d"), RDHushUp27On() ? 1 : 0, Hush22, CityVol22, InBuilding17));
	if (!S || TownPlan != 5) return Out;
	// (Heaven's buildings of two storeys or more: their kind, storeys, middle, door; on each planned storey a tile to stand on: a way kept
	// clear, nearest the plan's middle (not the core's, not a desk's))
	for (int32 BI2 = 0; BI2 < S->TownBlds.Num(); ++BI2)
	{
		const ARDSection::FTownBld& B = S->TownBlds[BI2];
		if (B.Storeys < 2) continue;
		const FVector C = S->LocalToWorld(FIntPoint((B.Min.X + B.Max.X) / 2, (B.Min.Y + B.Max.Y) / 2));
		const FVector Dt = S->LocalToWorld(B.DoorTile);
		const FRDBldPlan23* Pp = S->Plans23.Find(BI2);
		Out.Add(FString::Printf(TEXT("hbld27|%d|%s|%d|%d|%.0f|%.0f|%.0f|%.0f|%d|%d"), BI2, *RDTownKindName(B.Kind), B.Storeys, (int32)B.State, C.X, C.Y, Dt.X, Dt.Y, B.Door, Pp ? Pp->Storeys.Num() : 0));
		if (!Pp) continue;
		const float M = TileSize;
		for (int32 K = 0; K < Pp->Storeys.Num(); ++K)
		{
			const FRDPlanStorey23& St = Pp->Storeys[K];
			FIntPoint Best(-1, -1); float BestD = 1e9f;
			for (int32 A = 0; A < Pp->D; ++A)
				for (int32 Bb = 0; Bb < Pp->W; ++Bb)
				{
					if (!St.Grid.IsValidIndex(A * Pp->W + Bb) || St.Grid[A * Pp->W + Bb] < 0 || FIntPoint(A, Bb) == St.Desk || (Pp->bCore && A < Pp->CoreA && Bb < Pp->CoreB)) continue;
					// (a tile of a way kept clear first (nothing laid on it), the nearest to the plan's middle)
					const float D = FMath::Abs(A + 0.5f - Pp->D * 0.5f) + FMath::Abs(Bb + 0.5f - Pp->W * 0.5f) + (St.Keep.Contains(FIntPoint(A, Bb)) ? 0.f : 100.f);
					if (D < BestD) { BestD = D; Best = FIntPoint(A, Bb); }
				}
			if (Best.X < 0) continue;
			const FVector W = S->PlanPoint23(B, *Pp, (Best.X + 0.5f) * M, (Best.Y + 0.5f) * M, 4.f + 300.f * K);
			Out.Add(FString::Printf(TEXT("hstand27|%d|%d|%.0f|%.0f|%.0f"), BI2, K, W.X, W.Y, W.Z));
		}
	}
	return Out;
}
