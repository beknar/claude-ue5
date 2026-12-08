// The user's list of 2026-12-07 (docs/improvements25.txt, its plan docs/improvements25_plan.md), PR 7: "create different meshes for the
// datacenter racks in blender, then texture them".
//   - pipeline/blender_numpy/racks25.py models and textures six designs (ServerA, ServerB, Storage, Network, Power, Cooling) at the size of
//     the Data_Center pack's rack; 971 racks writes eight pieces a level, Heaven.ServerRack25_<n> (brokenspire) and Tower.ServerRack25_<n>
//     (heaven_tower), a design each by racks25.json's slots (compute racks in more of them).
//   - Under rd.Racks25 the datacentres' racks are one of those pieces (RDList24e.cpp's RackPiece24 / TowerRackPiece24) by a hash of their row
//     stepped one slot a rack along it (RDRackHash25), so a row shows the designs in turn; rd.Racks25 0 lays list 24's blinking copies of the
//     pack's rack as before. Their faces and aisles are list 24's (rd.Racks24, rd.RackFront24).
#include "RD/RDSection.h"
#include "RD/RDDungeonGenerator.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarRDRacks25(TEXT("rd.Racks25"), 1,
	TEXT("The list of 2026-12-07, PR 7: the datacentres' racks one of racks25.py's designs (971's Heaven.ServerRack25_<n> / Tower.ServerRack25_<n>) stepped along each row (1), or list 24's copies of the pack's rack (0); read as a town or tower is built"));

bool RDRacks25On() { return CVarRDRacks25.GetValueOnGameThread() != 0; }

static const int32 RDL25kSlots = 8;

/** a rack's hash under rd.Racks25: its row's hash stepped by its place along the row (one slot a rack: every design in a row of eight) */
uint32 RDRackHash25(uint32 RowHash, int32 Along) { return RowHash + (uint32)Along; }

/** the piece of racks25's slot H (Prefix "<theme>.ServerRack25_" / "Tower.ServerRack25_") among those the table has with a mesh; NAME_None if none */
FName RDRackPick25(const TCHAR* Prefix, uint32 H, TFunctionRef<bool(FName)> Has)
{
	if (!RDRacks25On()) return NAME_None;
	TArray<FName, TInlineAllocator<RDL25kSlots>> Have;
	for (int32 I = 0; I < RDL25kSlots; ++I)
	{
		const FName Nm(*FString::Printf(TEXT("%s%d"), Prefix, I));
		if (Has(Nm)) Have.Add(Nm);
	}
	return Have.Num() ? Have[H % (uint32)Have.Num()] : NAME_None;
}
