// The user's list of 2026-12-03 (docs/improvements22.txt, its plan docs/improvements22_plan.md), PR 4: the towns' looks.
//  - item 15: Heaven's buildings in nine facings by their kind (RDHeavenFacing22; their pieces "Modern" to "Modern9", 957 facings; their
//    surfaces textured by the world's position, heaven_kit.py's M_HV_Surface22)
//  - item 14: the houses' doors painted: the leaf takes "<piece>.D22" (957 doors: a copy of the door's mesh with its wood painted, and for the
//    thatch house the timber door's planks fitted to its box) in the town (AddTownDoor) and the wilds (WildKitBuilding)

#include "RD/RDTown.h"
#include "RD/RDList22.h"
#include "RD/RDSection.h"
#include "HAL/IConsoleManager.h"
#include "Misc/Crc.h"

static TAutoConsoleVariable<int32> CVarRDFacings22(TEXT("rd.Facings22"), 1,
	TEXT("The list of 2026-12-03 (item 15): 1 = Heaven's buildings in nine facings by their kind (a town built after it changes); 0 = the three of before by seed"));
static TAutoConsoleVariable<int32> CVarRDDoorMat22(TEXT("rd.DoorMat22"), 1,
	TEXT("The list of 2026-12-03 (item 14): 1 = a door's leaf in its piece's own material (the houses' doors stained); 0 = the mesh's own, as before"));

bool RDDoorMat22() { return CVarRDDoorMat22.GetValueOnGameThread() != 0; }

uint8 RDHeavenFacing22(uint8 Kind, uint32 Seed)
{
	if (CVarRDFacings22.GetValueOnGameThread() == 0) return 7 + (uint8)(Seed % 3u);
	// (7 concrete, 8 dark concrete, 9 brick, 10 plaster, 11 stucco, 12 painted, 13 a wall with trim, 14 wall tiles, 15 a facade's plaster)
	static const uint8 Homes[] = { 9, 10, 11, 12, 15, 9 };          // (brick houses: twice among the six)
	static const uint8 Shops[] = { 10, 12, 13, 14, 9, 15 };
	static const uint8 Blocks[] = { 7, 8, 13, 14, 7 };              // (offices, towers, the research facility: concrete above all)
	// (PR 4's run: the seed times a constant, shifted, drew only even places of the six for Heaven's 56 homes (brick, stucco, a facade's
	// plaster): a CRC of the seed draws them all)
	const uint32 H = FCrc::MemCrc32(&Seed, sizeof(Seed), 0x22F);
	// (the list of 2026-12-03, item 20: a skyscraper wears its design's facing, as its tower level its facade)
	if (Kind == TK_SkyTower) if (const FRDTowerDesign22* D = RDTowerDesignOf22(RDTowerDesign22(Seed))) return D->Facing;
	switch (Kind)
	{
	case TK_Home: return Homes[H % UE_ARRAY_COUNT(Homes)];
	case TK_Shop: case TK_Store: case TK_Tavern: case TK_Healer: case TK_Temple: case TK_Smithy: case TK_Chapel: case TK_Witch:
		return Shops[H % UE_ARRAY_COUNT(Shops)];
	default: return Blocks[H % UE_ARRAY_COUNT(Blocks)];
	}
}
TArray<FString> ARDSection::GetTownStyles22() const
{
	TArray<FString> Out;
	for (int32 I = 0; I < TownBlds.Num(); ++I) Out.Add(FString::Printf(TEXT("%d|%d|%d"), I, (int32)TownBlds[I].Style, (int32)TownBlds[I].Kind));
	return Out;
}