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
