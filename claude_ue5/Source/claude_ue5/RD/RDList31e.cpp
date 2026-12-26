// The user's list of 2026-12-24 (docs/improvements31.txt; the plan docs/improvements31_plan.md), PR 12: a port's goods, and PR 13's first half,
// the fog-cough.
//   "graymourne: items": the fishmonger (list 21) was the one stand of Graymourne that sold the sea's things. The rest of the port's stands
//   have goods of their own now, by data (984 goods writes PortStands31 from SourceArt/list31/port_goods31.json): a town and a trade, the
//   things, whether they stand before the trade's own goods or in their place, and how many of them a day. The fishmonger's list and its
//   code (RDList21s.cpp) are as they were: a sea stand never asks here.
//   Captain Vey's finds change with the game day: the pool in an order of the world's own (its seed), a window of it a day, so a day's finds
//   are none of the day before's (while the pool holds twice a day's), the same all day long and after a load (the day and the seed are saved).
//   The breath draught is a potion with a buff "breath" (her breath under water 1 + its amount times as long: URDCombatComponent::
//   GetBreathMax16), the tonic one with a buff "lungs" (it ends the fog-cough, and none takes hold while it lasts).
//   The fog-cough: four minutes outdoors in the port's thick fog, a cough now and then that monsters near her come to look for, her speed 5 %
//   lower on foot; gone by the tonic, a healer, the Dispel spell, a rest at a camp or an inn, or an hour of clear air (2.5 minutes of play: a building's inside is
//   clear air). It never begins in a fight and is never heard in one; nothing else of hers is touched.
// rd.PortGoods31 0: every stand as before (what she carries stays hers). rd.FogCough31 0: no cough (one she has is gone).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDCombat.h"
#include "RD/RDMonster.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Crc.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList31e, Log, All);

static TAutoConsoleVariable<int32> CVarRDPortGoods31(TEXT("rd.PortGoods31"), 1,
	TEXT("Graymourne's stands sell the port's own goods (pearls, sea herbs, tar and sailcloth, the tonic, ships' logs, salvage) (1), or their trades' goods alone as before (0)"));
static TAutoConsoleVariable<int32> CVarRDFogCough31(TEXT("rd.FogCough31"), 1,
	TEXT("a long stay in Graymourne's thick fog gives the hero a cough: monsters near her hear it, she is 5 % slower (1), or no cough (0)"));

// ================================================================================================ the stands
bool ARDDungeonGenerator::PortStandLine31(int32 Trade, TArray<FString>& Fields) const
{
	if (CVarRDPortGoods31.GetValueOnGameThread() == 0 || TownName.IsEmpty()) return false;
	for (const FString& Ln : PortStands31)
	{
		Fields.Reset(); Ln.ParseIntoArray(Fields, TEXT("|"), false);
		if (Fields.Num() >= 5 && Fields[0] == TownName && FCString::Atoi(*Fields[1]) == Trade) return true;
	}
	Fields.Reset();
	return false;
}

TArray<FName> ARDDungeonGenerator::PortToday31(const TArray<FString>& Fields, TArray<FName>* Pool) const
{
	// (the stand's things the map has and she could use, in the table's order)
	TArray<FString> Ns; Fields[4].ParseIntoArray(Ns, TEXT(";"), true);
	TArray<FName> All;
	for (const FString& Nm : Ns)
	{
		// (a ring that gives this hero nothing (mana to a warrior) is left out: a charm is every hero's)
		const int32 Ix = FindItem(FName(*Nm.TrimStartAndEnd()));
		if (Ix < 0 || (Items[Ix].Kind == ERDItemKind::Ring && Items[Ix].RingKind < ERDRingKind::Echo && !HeroWearsRing(Items[Ix].RingKind))) continue;
		All.AddUnique(Items[Ix].Name);
	}
	if (Pool) *Pool = All;
	const int32 ADay = FCString::Atoi(*Fields[3]);
	if (ADay <= 0 || ADay >= All.Num()) return All;
	// (a day's few: the pool in the world's own order, the day's window of it)
	const uint32 Ws = Wild ? (uint32)Wild->Seed : 0u;
	FRandomStream Rs((int32)HashCombine(HashCombine(FCrc::StrCrc32(*Fields[0]), (uint32)FCString::Atoi(*Fields[1])), Ws));
	for (int32 K = All.Num() - 1; K > 0; --K) All.Swap(K, Rs.RandRange(0, K));
	TArray<FName> Out;
	const int32 From = (int32)(((int64)FMath::Max(TownDay, 0) * ADay) % All.Num());
	for (int32 K = 0; K < ADay; ++K) Out.Add(All[(From + K) % All.Num()]);
	return Out;
}

TArray<FName> ARDDungeonGenerator::PortStock31(int32 Trade, const TArray<FName>& Was, bool* bAllFit) const
{
	TArray<FString> F;
	if (!PortStandLine31(Trade, F)) return Was;
	TArray<FName> Out;
	for (const FName& Fn : PortToday31(F)) if (PriceOf(Fn) > 0) Out.Add(Fn);
	if (Out.Num() == 0) return Was;
	if (F[2] == TEXT("replace") || Was.Num() == 0) { if (bAllFit) *bAllFit = true; return Out; }
	for (const FName& Fn : Was) Out.AddUnique(Fn);
	return Out;
}

int32 ARDDungeonGenerator::PortPrice31(FName Item) const
{
	if (PortPrices31.Num() == 0 || CVarRDPortGoods31.GetValueOnGameThread() == 0) return -1;
	if (PortPricesRead31 != PortPrices31.Num())
	{
		PortPriceOf31.Reset(); PortPricesRead31 = PortPrices31.Num();
		for (const FString& Ln : PortPrices31)
		{
			FString Nm, Gp;
			if (Ln.Split(TEXT("|"), &Nm, &Gp)) PortPriceOf31.Add(FName(*Nm), FCString::Atoi(*Gp));
		}
	}
	const int32* Gp = PortPriceOf31.Find(Item);
	if (!Gp || *Gp <= 0) return -1;
	// (never under what a trader gives for it: the ship's rope is a trade good too, dearer with the game's tier and twice as dear here)
	const int32 Sold = TradeValue16(Item);
	return Sold > 0 ? FMath::Max(*Gp, FMath::CeilToInt(Sold * 1.25f)) : *Gp;
}

FString ARDDungeonGenerator::GetPortStand31(int32 Trade) const
{
	TArray<FString> F;
	if (!PortStandLine31(Trade, F)) return FString::Printf(TEXT("0|||%d||"), TownDay);
	TArray<FName> Pool; const TArray<FName> Today = PortToday31(F, &Pool);
	return FString::Printf(TEXT("1|%s|%s|%d|%s|%s"), *F[2], *F[3], TownDay,
		*FString::JoinBy(Today, TEXT(";"), [this](const FName& N) { return FString::Printf(TEXT("%s:%d"), *N.ToString(), PriceOf(N)); }),
		*FString::JoinBy(Pool, TEXT(";"), [](const FName& N) { return N.ToString(); }));
}

// ================================================================================================ the draughts
void URDCombatComponent::OnPortBuff31(ERDItemKind Kind, float Amount)
{
	if (Kind == ERDItemKind::Lungs31) { CoughStay31 = 0.f; EndCough31(TEXT("tonic")); return; }
	if (Kind != ERDItemKind::Breath31) return;
	// (drunk under water: the breath she has left grows as her whole breath does (above it, TickBreath16 fills it to the new measure))
	const float Old = 1.f + GetEffectMax16(ERDItemKind::Breath31), New = 1.f + Amount;
	if (bUnder16 && Breath16 > 0.f && New > Old) { Breath16 *= New / Old; LastBreathMax16 *= New / Old; }
}

// ================================================================================================ the fog-cough
bool ARDDungeonGenerator::IsInPortFog31() const
{
	if (!bWild || WildTownIdx < 0 || TownPlan != 3 || PortFog < CoughFogMin31) return false;
	// (the port's own fog, not a scenery's mist that stands in the same number)
	if (1.f - FMath::Clamp((LoadedTownDistM - 700.f) / 900.f, 0.f, 1.f) < CoughFogMin31) return false;
	return !IsHerIndoors19();
}

bool URDCombatComponent::InFight31() const
{
	const UWorld* W = GetWorld();
	if (!W || !Generator || !GetOwner()) return false;
	const float T = W->GetTimeSeconds();
	if (T - LastHurtTime < 6.f || T - LastHitTime < 6.f) return true;
	const FVector At = GetOwner()->GetActorLocation();
	for (const ARDMonster* M : Generator->GetMonsters())
		if (IsValid(M) && !M->IsDead() && !M->IsAlly() && M->IsAggro() && !M->IsBusyElsewhere32() && FVector::DistSquared(M->GetActorLocation(), At) < FMath::Square(4000.f)) return true;
	return false;
}

float URDCombatComponent::CoughSpeed31() const
{
	return CoughClear31 > 0.f && Generator && MountFactor <= 1.f ? 1.f - FMath::Clamp(Generator->CoughSlow31, 0.f, 0.5f) : 1.f;
}

void URDCombatComponent::BeginCough31()
{
	if (!Generator || CoughClear31 > 0.f) return;
	CoughClear31 = FMath::Max(Generator->CoughClearSeconds31, 1.f); CoughNext31 = 2.f; CoughStay31 = 0.f; ++CoughsCaught31; CoughEnded31.Reset();
	UpdateWalkSpeed();
	SetMessage(TEXT("The fog has settled on your lungs: a tonic, a rest or an hour of clear air will ease the cough"));
	UE_LOG(LogRDList31e, Log, TEXT("RDCOUGH31 caught (%d)"), CoughsCaught31);
}

void URDCombatComponent::EndCough31(const TCHAR* Why)
{
	if (CoughClear31 <= 0.f) return;
	CoughClear31 = 0.f; CoughNext31 = 0.f; CoughStay31 = 0.f; CoughEnded31 = Why;
	UpdateWalkSpeed();
	if (!bDead && CoughEnded31 == TEXT("clear air")) SetMessage(TEXT("The clear air has eased your cough"));
	UE_LOG(LogRDList31e, Log, TEXT("RDCOUGH31 gone: %s"), Why);
}

void URDCombatComponent::CoughOnce31()
{
	const UWorld* W = GetWorld();
	if (!W || !Generator || !GetOwner()) return;
	const FVector At = GetOwner()->GetActorLocation();
	const bool bPlayed = Generator->PlaySoundAt(TEXT("Player.Cough31"), At + FVector(0.f, 0.f, 60.f));
	++CoughsMade31;
	int32 Heard = 0;
	for (ARDMonster* M : Generator->GetMonsters())
	{
		if (!IsValid(M) || M->IsDead() || M->IsAlly() || M->bCaged || M->bPassive18 || M->IsAggro()) continue;
		const FVector D = M->GetActorLocation() - At;
		if (D.Size2D() > Generator->CoughHearM31 * 100.f || FMath::Abs(D.Z) > 500.f) continue;
		M->bHunting = true; M->HuntUntil = FMath::Max(M->HuntUntil, (float)W->GetTimeSeconds() + 12.f); ++Heard;
	}
	CoughHeard31 += Heard;
	if (Heard > 0) SetMessage(TEXT("Your cough has been heard"));
	UE_LOG(LogRDList31e, Log, TEXT("RDCOUGH31 cough %d (%s): %d heard it"), CoughsMade31, bPlayed ? TEXT("heard") : TEXT("no sound set"), Heard);
}

void URDCombatComponent::TickFogCough31(float Dt)
{
	if (!Generator || bDead) return;
	CoughAcc31 += Dt;
	if (CoughAcc31 < 0.25f) return;          // (four times a second: the question whether she is indoors, the monsters near her)
	const float Step = CoughAcc31; CoughAcc31 = 0.f;
	if (CVarRDFogCough31.GetValueOnGameThread() == 0) { CoughStay31 = 0.f; EndCough31(TEXT("off")); return; }
	const bool bFog = Generator->IsInPortFog31();
	if (CoughClear31 <= 0.f)
	{
		if (GetEffectMax16(ERDItemKind::Lungs31) > 0.f) { CoughStay31 = 0.f; return; }
		// (the clear air takes the fog out of her lungs as fast as it came)
		CoughStay31 = bFog ? CoughStay31 + Step : FMath::Max(0.f, CoughStay31 - Step);
		if (bFog && CoughStay31 >= Generator->CoughStaySeconds31 && !InFight31()) BeginCough31();
		return;
	}
	if (bFog) CoughClear31 = FMath::Max(Generator->CoughClearSeconds31, 1.f);
	else if ((CoughClear31 -= Step) <= 0.f) { CoughClear31 = 0.01f; EndCough31(TEXT("clear air")); return; }
	CoughNext31 -= Step;
	if (CoughNext31 > 0.f) return;
	// (due in a fight: held till a while after it)
	if (InFight31()) { CoughNext31 = 4.f; return; }
	CoughOnce31();
	CoughNext31 = FMath::FRandRange((float)Generator->CoughEvery31.X, (float)Generator->CoughEvery31.Y);
}

FString URDCombatComponent::GetFogCough31() const
{
	float Guard = 0.f;
	for (const FEffect& Ef : Effects) if (Ef.Kind == ERDItemKind::Lungs31) Guard = FMath::Max(Guard, Ef.Left);
	return FString::Printf(TEXT("cough|%d|%.1f|%.1f|%.1f|%d|%d|%d|%s|%d|%d|%.3f|%.1f"), CoughClear31 > 0.f ? 1 : 0, CoughStay31, CoughClear31, CoughNext31, CoughsMade31, CoughHeard31,
		CoughsCaught31, *CoughEnded31, Generator && Generator->IsInPortFog31() ? 1 : 0, InFight31() ? 1 : 0, CoughSpeed31(), Guard);
}

void URDCombatComponent::SetFogCough31(float Breathed, float ClearLeft, float NextIn)
{
	if (Breathed >= 0.f) CoughStay31 = Breathed;
	if (ClearLeft == 0.f) EndCough31(TEXT("test"));
	else if (ClearLeft > 0.f) { BeginCough31(); CoughClear31 = ClearLeft; }
	if (NextIn >= 0.f) CoughNext31 = NextIn;
}
