// The list of 2026-12-01 (PR 6): a procedural mesh whose collision is its own.
//   UE 5.9 (Preview 2) derives a body setup's GUID, the change key of its cooked collision, from its simple shapes and flags only
//   (UBodySetup::InvalidatePhysicsData: "the complex (triangle-mesh) source geometry is deliberately NOT hashed here ... already
//   represented in the physics DDC key via CDP->GetMeshId()"). UProceduralMeshComponent gives no mesh id, so every procedural mesh cooked
//   with complex collision on the game thread (bUseAsyncCooking false) and the same flags had one key, and the editor's derived data
//   cache handed each the first one's triangles: every town's walked ground (TownWalk) was one shape, 20 cm to 3.9 m off its own drawn
//   ground at about 45 % of the points (884 walk21, walk21b: the same heights at the same local places in Graymourne and Vel Morrath; the
//   collision switched off and on read the same). This one names its triangles: a hash of every collision section's positions and indices.
#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "RDProcMesh21.generated.h"

UCLASS(ClassGroup = (RandomDungeon), meta = (BlueprintSpawnableComponent))
class URDProcMesh21 : public UProceduralMeshComponent
{
	GENERATED_BODY()
public:
	virtual void GetMeshId(FString& OutMeshId) override;
};

/** rd.ProcMeshId21 (1, the default): the procedural meshes made in play name their triangles (URDProcMesh21); 0 the engine's way (one key
 *  for all, as since the move to 5.9), for measuring */
bool RDProcMeshId21On();

/** a procedural mesh for the outer: URDProcMesh21 (or the engine's own with rd.ProcMeshId21 0) */
UProceduralMeshComponent* RDNewProcMesh21(UObject* Outer, FName Name = NAME_None, EObjectFlags Flags = RF_NoFlags);
