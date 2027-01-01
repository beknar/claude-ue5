// The user's of 2027-01-01, with the list of 2026-12-31: what armour costs her in place of her speed (RDList35d.cpp).
#pragma once
#include "CoreMinimal.h"
#include "RD/RDDamage29.h"
#include "RD/RDTypes.h"

class ARDDungeonGenerator;

/** rd.ArmourCost35: 1 armour does not slow her, medium and heavy have the two costs below; 0 it slows her by its speed rating as before */
bool RDArmourCost35On();
/** the share more she takes of this type in the armour she wears (fire, cold and lightning; by the armour's weight) */
float RDArmourWeak35(const ARDDungeonGenerator* G, FName Worn, ERDDamageType T);
/** from how much farther a monster notices her in the armour she wears (1: as far as ever) */
float RDArmourNotice35(const ARDDungeonGenerator* G, FName Worn);
/** the two in words, for the inventory and the line as she puts it on ("" : no cost) */
FString RDArmourCostWords35(const FRDItemDef& It, bool bShort);
