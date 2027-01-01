// The user's of 2027-01-01, with the list of 2026-12-31 (docs/improvements35_plan.md): "the armor from medium on can feel like they slow down the characters
// too much ... replace the speed penalty".
//   Armour slowed her by 3 % for each point of its speed rating under 10: 12 to 18 % in medium, 9 to 27 % in heavy, up to 12 % in light. None slows her now
//   (a shield on her arm still does, as its own card says). In its place, for every hero who can wear them (the Warrior, the Warlock; level 5's Summoner):
//     - the metal carries fire, cold and lightning to her: 10 % more of each in medium, 20 % in heavy. It is one of her vulnerabilities (RDList29n.cpp's
//       ResistSum29), so a potion's or a ward's resistance still does its whole work, and the armour's flat share is still taken first;
//     - it is heard: a monster notices her from 15 % farther in medium, 35 % in heavy (the three places that ask GetNoticeMul16).
//   Light armour and the Martial Artist's wraps cost nothing.
// rd.ArmourCost35 0: as before, by the speed rating. The numbers are rd.ArmourWeak35Medium / Heavy and rd.ArmourNotice35Medium / Heavy.
#include "RD/RDArmour35.h"
#include "RD/RDDungeonGenerator.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarRDArmourCost35(TEXT("rd.ArmourCost35"), 1,
	TEXT("medium and heavy armour: fire, cold and lightning hurt her more and monsters hear her from farther, and no armour slows her (1); or armour slows her by its speed rating as before (0)"));
static TAutoConsoleVariable<float> CVarRDArmourWeakM35(TEXT("rd.ArmourWeak35Medium"), 0.10f, TEXT("the share more fire, cold and lightning do to her in medium armour (rd.ArmourCost35)"));
static TAutoConsoleVariable<float> CVarRDArmourWeakH35(TEXT("rd.ArmourWeak35Heavy"), 0.20f, TEXT("the share more fire, cold and lightning do to her in heavy armour (rd.ArmourCost35)"));
static TAutoConsoleVariable<float> CVarRDArmourNoticeM35(TEXT("rd.ArmourNotice35Medium"), 1.15f, TEXT("how many times as far she is noticed from in medium armour (rd.ArmourCost35)"));
static TAutoConsoleVariable<float> CVarRDArmourNoticeH35(TEXT("rd.ArmourNotice35Heavy"), 1.35f, TEXT("how many times as far she is noticed from in heavy armour (rd.ArmourCost35)"));

bool RDArmourCost35On() { return CVarRDArmourCost35.GetValueOnGameThread() != 0; }

static float RDL35dWeak(ERDArmourWeight W)
{
	return W == ERDArmourWeight::Light ? 0.f : FMath::Clamp((W == ERDArmourWeight::Medium ? CVarRDArmourWeakM35 : CVarRDArmourWeakH35).GetValueOnGameThread(), 0.f, 0.75f);
}
static float RDL35dNotice(ERDArmourWeight W)
{
	return W == ERDArmourWeight::Light ? 1.f : FMath::Clamp((W == ERDArmourWeight::Medium ? CVarRDArmourNoticeM35 : CVarRDArmourNoticeH35).GetValueOnGameThread(), 1.f, 2.f);
}
static const FRDItemDef* RDL35dWorn(const ARDDungeonGenerator* G, FName Worn)
{
	if (!G || Worn.IsNone() || !RDArmourCost35On()) return nullptr;
	const int32 Ix = G->FindItem(Worn);
	return Ix >= 0 && G->Items[Ix].Kind == ERDItemKind::Armour ? &G->Items[Ix] : nullptr;
}

float RDArmourWeak35(const ARDDungeonGenerator* G, FName Worn, ERDDamageType T)
{
	if (T != ERDDamageType::Fire && T != ERDDamageType::Cold && T != ERDDamageType::Lightning) return 0.f;
	const FRDItemDef* It = RDL35dWorn(G, Worn);
	return It ? RDL35dWeak(It->ArmourWeight) : 0.f;
}

float RDArmourNotice35(const ARDDungeonGenerator* G, FName Worn)
{
	const FRDItemDef* It = RDL35dWorn(G, Worn);
	return It ? RDL35dNotice(It->ArmourWeight) : 1.f;
}

FString RDArmourCostWords35(const FRDItemDef& It, bool bShort)
{
	if (!RDArmourCost35On()) return FString();
	const float W = RDL35dWeak(It.ArmourWeight) * 100.f, N = (RDL35dNotice(It.ArmourWeight) - 1.f) * 100.f;
	if (W < 0.5f && N < 0.5f) return FString();
	return bShort ? FString::Printf(TEXT(",  fire, cold and lightning %.0f%% more,  heard %.0f%% farther"), W, N)
	              : FString::Printf(TEXT("  Fire, cold and lightning do %.0f%% more to you in it, and monsters hear you from %.0f%% farther."), W, N);
}
