// The user's list of 2026-12-09 (docs/improvements26.txt; the plan docs/improvements26_plan.md), PR 4: far people walk (RDList26d.cpp).
//   "in the cities, sometimes far away townsfolk appear to move without walking, as if their animations aren't running": the square's crowd
//   froze a body's animation from 30 m (its band 2) and past 45 m drew a pre-posed copy placed four times a second, while every frame moved
//   it along its line. rd.FarWalk26 (1; 0 the bands of list 24 as they were):
//   - a member who walks (its line, or a child at play) keeps its animation in every band it is drawn in, under the budget allocator at its
//     distance's significance (a walker's floored at rd.FarWalkSig26) with interpolation forced; one standing, sitting or talking may still
//     freeze past 30 m;
//   - past 45 m the nearest rd.FarWalkers26 walkers on screen (12) stay skinned and animated; a walker on screen beyond them holds still where
//     it stands until it is among them (it does not slide); one unseen (off screen, or behind a building and not drawn) walks on; a pre-posed
//     copy that walks is placed every frame;
//   - the wanderers, shoppers, passers, porters and led horses are members of the same crowd and take the same rule (the led horse animates
//     with its leader). The townsfolk's bodies are budgeted: one that moves is given the walker's floor and interpolation too.
//   The probe (884 faranim26): every drawn NPC body's place and its bones' movement in its own frame, a second at a time; a "glider" moved
//   more than 30 cm in a second while its bones moved less than 2 cm.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RDList26d.generated.h"

class ARDDungeonGenerator;
class URDNpcMesh25;
struct FRDCrowdMember24;

/** rd.FarWalk26 */
bool RDFarWalk26On();
/** a crowd member walking now: along its line (state 0), or a child at play (state 6) */
bool RDL26dWalking(const FRDCrowdMember24& M);
/** a crowd member standing that was moved aside (by a cart, or a step aside) within its AsideUntil */
bool RDL26dMovedAside(const FRDCrowdMember24& M, float Now);
/** the budget's pass (RDList25b.cpp): a body that walks has its significance floored at rd.FarWalkSig26 and its skipped frames interpolated
 *  (true: force interpolation, the allocator's "never throttle"), and is never skipped (bInOutNever) while the budget's slowest rate is longer
 *  than rd.FarWalkGap26 at the frame rate now */
bool RDL26dWalkerSig(const URDNpcMesh25* C, float& InOutSig, bool& bInOutNever);
/** the probe's frame (the generator's town tick, after the crowd has moved) */
void RDL26dProbe(ARDDungeonGenerator* G, float Dt);

/** the tests' side (884 faranim26, faranim26h) */
UCLASS()
class CLAUDE_UE5_API URDList26dLib : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** the probe armed (its records cleared) or stopped */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List26") static bool ArmFarAnim26(ARDDungeonGenerator* Gen, bool bOn);
	/** the probe's records: "probe|<armed>|<frames>|<game s>|<bodies>|<windows>|<moving>|<moving past 30 m>|<gliders>|<rd.FarWalk26>|<rd.FarWalkers26>",
	 *  "kind|<name>|<bodies>|<windows>|<moving>|<moving past 30 m>|<gliders>|<held windows>" for each kind (crowd, inst, shopper, porter, leader,
	 *  trolley, child, wanderer, folk, horse), then each glider "glide|<key>|<kind>|<game s>|<moved cm>|<bones cm>|<dist cm>|<band>|<state>|<rule>|
	 *  <anim on>|<ticking>|<paused>|<drawn frames>|<frames>" (60 at most) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List26") static TArray<FString> GetFarAnim26(ARDDungeonGenerator* Gen);
	/** the crowd's walkers by rule now: "<rd.FarWalk26>|<cap>|<walking>|<animated>|<held>|<free unseen>|<band 2 walkers>|<band 3 walkers>|
	 *  <band 3 walkers skinned>|<band 3 walkers instanced>|<skinned bodies drawn>|<bodies ticking>|<band 3 animated of the capped kinds>|
	 *  <walkers never skipped by the frame rate (rd.FarWalkGap26)>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") static FString GetFarWalk26(ARDDungeonGenerator* Gen);
};
