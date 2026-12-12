// The user's list of 2026-12-11 (docs/improvements27.txt, its plan docs/improvements27_plan.md), PR 6: Heaven's shops' products with
// labels and pictures. 976 products makes brokenspire's pieces Heaven.Gondola27_<kind>_<variant> (946's gondola's frame with rows of
// textured goods by the kind's categories, their labels toward the aisles); a shop's gondola takes one of them, a variant by its building,
// row and place, while rd.Products27 is 1 and the pieces are there. rd.Products27 0 (or a level without them) lays 946's Gondola21.
#include "RD/RDDungeonGenerator.h"
#include "HAL/IConsoleManager.h"

namespace
{
	TAutoConsoleVariable<int32> CVarRDProducts27(TEXT("rd.Products27"), 1,
		TEXT("Heaven's shop gondolas with textured goods (976 products: Heaven.Gondola27_<kind>_<variant>) (1), or 946's gondolas of flat-coloured boxes (0). Read when a town is built"));
}

bool RDProducts27On() { return CVarRDProducts27.GetValueOnGameThread() != 0; }

// The piece a gondola of kind Kind (0 grocery, 1 pharmacy, 2 hardware) is laid as: Heaven.Gondola27_<Kind>_<v>, v = Pick modulo the
// variants the level has (counted from 0 while the pieces exist), or Heaven.Gondola21_<Kind> when the switch is off or there are none.
FName RDGondolaPiece27(const ARDDungeonGenerator* G, int32 Kind, int32 Pick)
{
	const FName Old(*FString::Printf(TEXT("Heaven.Gondola21_%d"), Kind));
	if (!G || !RDProducts27On()) return Old;
	int32 N = 0;
	while (N < 8 && G->Piece(FName(*FString::Printf(TEXT("Heaven.Gondola27_%d_%d"), Kind, N)))) ++N;
	if (N == 0) return Old;
	return FName(*FString::Printf(TEXT("Heaven.Gondola27_%d_%d"), Kind, ((Pick % N) + N) % N));
}

// Round c27: the squares' modern stands of list 18 (SourceArt/list18/stalls18.json: the sporting goods kiosk h08 and one more design take
// 946's gondolas as parts, Stall18.<design>.<n>, scaled to the stand by their PartXf) laid one of each Heaven.Gondola21_<k> outside every
// building. Any piece whose mesh is one of 946's three gondolas is laid, while rd.Products27 is 1 and 976's pieces exist, as the same piece
// (its Adjust, collision, material and the caller's transform) with the mesh of a Gondola27 of that kind: 976 builds its gondolas in 946's
// frame (the same boxes about the same origin), so a part stands where it stood. The variant by the place it is laid.
const FRDPiece* RDGondolaSwap27(const ARDDungeonGenerator* G, FName Name, const FRDPiece* P, const FVector& At)
{
	if (!G || !P || !P->Mesh || !RDProducts27On()) return nullptr;
	// (the three old meshes known by their pieces, not by a mesh's name; a copy for each piece name and mesh, kept while its generator lives)
	static TWeakObjectPtr<const ARDDungeonGenerator> RDGondolaOf27;
	static TMap<FName, FRDPiece> RDGondolaCopies27;
	if (RDGondolaOf27.Get() != G) { RDGondolaOf27 = G; RDGondolaCopies27.Reset(); }
	int32 Kind = -1;
	for (int32 K = 0; K < 3 && Kind < 0; ++K)
	{
		const FRDPiece* O = G->Pieces.Find(FName(*FString::Printf(TEXT("Heaven.Gondola21_%d"), K)));
		if (O && O->Mesh == P->Mesh) Kind = K;
	}
	if (Kind < 0) return nullptr;
	TArray<const FRDPiece*> Vs;
	for (int32 V = 0; V < 8; ++V)
	{
		const FRDPiece* N = G->Piece(FName(*FString::Printf(TEXT("Heaven.Gondola27_%d_%d"), Kind, V)));
		if (!N || !N->Mesh) break;
		Vs.Add(N);
	}
	if (Vs.Num() == 0) return nullptr;
	const uint32 H = HashCombine(GetTypeHash(FMath::RoundToInt(At.X / 10.0)), GetTypeHash(FMath::RoundToInt(At.Y / 10.0)));
	const FRDPiece* New = Vs[H % (uint32)Vs.Num()];
	const FName Key(*FString::Printf(TEXT("%s|%s"), *Name.ToString(), *New->Mesh->GetName()));
	if (const FRDPiece* C = RDGondolaCopies27.Find(Key)) return C;
	FRDPiece& C = RDGondolaCopies27.Add(Key, *P);
	C.Mesh = New->Mesh;
	return &C;
}
