// The list of 2026-12-01 (PR 6): a procedural mesh whose collision is its own (RDProcMesh21.h says why).
#include "RD/RDProcMesh21.h"
#include "HAL/IConsoleManager.h"
#include "Hash/xxhash.h"

static TAutoConsoleVariable<int32> CVarRDProcMeshId21(TEXT("rd.ProcMeshId21"), 1,
	TEXT("Procedural meshes made in play name their triangles for their cooked collision (1), or share the engine's one key as since the move to 5.9 (0)"));
bool RDProcMeshId21On() { return CVarRDProcMeshId21.GetValueOnGameThread() != 0; }

void URDProcMesh21::GetMeshId(FString& OutMeshId)
{
	// (the triangles that collide, as UProceduralMeshComponent::GetPhysicsTriMeshData gathers them: each section with collision, its
	// vertices' positions and its indices)
	FXxHash64Builder H;
	int32 Nv = 0, Ns = 0;
	for (int32 S = 0; S < GetNumSections(); ++S)
	{
		const FProcMeshSection* Sec = GetProcMeshSection(S);
		if (!Sec || !Sec->bEnableCollision) continue;
		++Ns;
		H.Update(&S, sizeof(S));
		for (const FProcMeshVertex& V : Sec->ProcVertexBuffer) H.Update(&V.Position, sizeof(V.Position));
		if (Sec->ProcIndexBuffer.Num() > 0) H.Update(Sec->ProcIndexBuffer.GetData(), Sec->ProcIndexBuffer.Num() * sizeof(uint32));
		Nv += Sec->ProcVertexBuffer.Num();
	}
	OutMeshId = FString::Printf(TEXT("RDPM21_%016llx_%d_%d"), (unsigned long long)H.Finalize().Hash, Ns, Nv);
}

UProceduralMeshComponent* RDNewProcMesh21(UObject* Outer, FName Name, EObjectFlags Flags)
{
	if (RDProcMeshId21On()) return NewObject<URDProcMesh21>(Outer, Name, Flags);
	return NewObject<UProceduralMeshComponent>(Outer, Name, Flags);
}
