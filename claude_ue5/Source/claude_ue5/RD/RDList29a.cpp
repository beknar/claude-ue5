// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 2: "There is a floating wooden platform in
// the middle of the Brokenspire town square" and "weird unsupported structure" (weird-struct1.png: a timber roof on posts in mid-air against a
// wall at night). List 24's square clutter hung every wall piece at its kind's height (RDList24j.cpp's wall pass: the "Awning" 250 cm up the
// wall), and the awning's piece, the shack pack's SM_Awning_01, has posts of its own: their feet stood 2.5 m over the cobbles.
//   - a wall piece whose mesh has posts reaching its bottom (978 awning's measure on the generator's Awnings29; without it the mesh's own
//     vertices measured here, when the engine keeps them on the CPU) is laid with its posts' feet on the ground: each foot traced down where it
//     stands, the piece set on the lowest, its top kept under the building's eaves (its height squeezed to 75 % at most, else the wall is
//     refused); its feet keep off what a thing standing there would meet (a building's tile, a blocked tile, doors, footprints, stands and
//     their queues, the well, the posts, the solid pieces, anything traced over the walked ground), else the wall is refused; each laid post
//     a footprint and a record (Place 6) the later clutter keeps off. A piece without posts hangs at its height as before.
//   - rd.Awning29 0: list 24's rule unchanged (the posted pieces hung at their height).
//   - tests: GetSquareFloat29, every piece of the square and its frontages (lists 24 and 26's clutter, the events' pillory, stocks, gallows and
//     booths, the places of work, the stands' parts) measured where it is drawn: its lowest point, the ground or thing traced under it, and what
//     holds it up; GetAwning29Info, each wall piece's measure as play reads it.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDSquareLife24.h"
#include "RD/RDSquare24.h"
#include "RD/RDClutter26.h"
#include "RD/RDTown.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "CollisionQueryParams.h"
#include "UObject/ObjectKey.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList29a, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDAwning29(TEXT("rd.Awning29"), 1,
		TEXT("The square's wall pieces with posts (an awning on its own posts) stand on the ground, their top under the eaves (1), or hang at their kind's height as list 24 laid them (0); the square laid again after a change"));

	/** a wall piece's measure: posts reaching its bottom or not, their feet (the piece's frame after its Adjust), where it came from */
	struct FRDAw29
	{
		bool bPosted = false;
		float FootZ = 0.f, Share = 1.f;
		TArray<FVector2D> Feet;
		FString From = TEXT("none");
	};

	/** the meshes measured in play, once each (by mesh and piece); a mesh not ready (compiling, no vertices yet in the editor) is not kept
	 *  (the review of PR #284: a 'none' kept from play's first moment hung the piece for good), only said once */
	TMap<FString, FRDAw29> GRDAw29Measured;
	TSet<FString> GRDAw29Told;

	constexpr float RDAw29Cell = 10.f;
	/** a town building's storey (TownShellBuilding's WH) */
	constexpr float RDAw29Storey = 300.f;

	FRDAw29 RDAw29Parse(const FString& L)
	{
		// "<piece>|<posted 0/1>|<foot z>|<share>|<x>,<y>;<x>,<y>..."
		FRDAw29 R; R.From = TEXT("data");
		TArray<FString> P; L.ParseIntoArray(P, TEXT("|"), false);
		if (P.Num() < 3) return R;
		R.bPosted = P[1] == TEXT("1");
		R.FootZ = FCString::Atof(*P[2]);
		if (P.Num() > 3) R.Share = FCString::Atof(*P[3]);
		if (P.Num() > 4)
		{
			TArray<FString> Fs; P[4].ParseIntoArray(Fs, TEXT(";"));
			for (const FString& F : Fs)
			{
				FString X, Y;
				if (F.Split(TEXT(","), &X, &Y)) R.Feet.Add(FVector2D(FCString::Atof(*X), FCString::Atof(*Y)));
			}
		}
		return R;
	}

	/** the rule 978 awning writes by (its Python twin): the lowest quarter of the piece's height in 10 cm cells; posts are small clusters of
	 *  them (none wider than 50 cm) covering a fifth of the footprint or less; a piece under 60 cm high or wide has none */
	FRDAw29 RDAw29FromPoints(const TArray<FVector>& Vs)
	{
		FRDAw29 R; R.From = TEXT("mesh");
		if (Vs.Num() < 8) { R.From = TEXT("none"); return R; }
		FBox B(ForceInit);
		for (const FVector& V : Vs) B += V;
		const FVector Ext = B.GetSize();
		R.FootZ = (float)B.Min.Z;
		if (Ext.Z < 60.f || FMath::Max(Ext.X, Ext.Y) < 60.f) return R;
		const int32 Nx = FMath::Clamp(FMath::CeilToInt(Ext.X / RDAw29Cell) + 1, 1, 400), Ny = FMath::Clamp(FMath::CeilToInt(Ext.Y / RDAw29Cell) + 1, 1, 400);
		const float Band = (float)B.Min.Z + 0.25f * (float)Ext.Z;
		TArray<int32> Cell; Cell.Init(-1, Nx * Ny);
		auto CellOf = [&](const FVector& V) { return FIntPoint(FMath::Clamp(FMath::FloorToInt((V.X - B.Min.X) / RDAw29Cell), 0, Nx - 1), FMath::Clamp(FMath::FloorToInt((V.Y - B.Min.Y) / RDAw29Cell), 0, Ny - 1)); };
		int32 Marked = 0;
		for (const FVector& V : Vs)
			if (V.Z <= Band) { const FIntPoint C = CellOf(V); int32& M = Cell[C.Y * Nx + C.X]; if (M < 0) { M = 0; ++Marked; } }
		if (Marked == 0) return R;
		// (clusters: the marked cells joined by their eight neighbours)
		int32 Clusters = 0; bool bAllSmall = true;
		TArray<FIntPoint> Stack;
		TArray<FIntPoint> Lo, Hi;
		for (int32 I = 0; I < Nx * Ny; ++I)
		{
			if (Cell[I] != 0) continue;
			const int32 Id = ++Clusters;
			FIntPoint L(I % Nx, I / Nx), H = L;
			Stack.Reset(); Stack.Add(L); Cell[I] = Id;
			while (Stack.Num() > 0)
			{
				const FIntPoint C = Stack.Pop();
				L = FIntPoint(FMath::Min(L.X, C.X), FMath::Min(L.Y, C.Y)); H = FIntPoint(FMath::Max(H.X, C.X), FMath::Max(H.Y, C.Y));
				for (int32 Dx = -1; Dx <= 1; ++Dx)
					for (int32 Dy = -1; Dy <= 1; ++Dy)
					{
						const FIntPoint N(C.X + Dx, C.Y + Dy);
						if (N.X < 0 || N.Y < 0 || N.X >= Nx || N.Y >= Ny || Cell[N.Y * Nx + N.X] != 0) continue;
						Cell[N.Y * Nx + N.X] = Id; Stack.Add(N);
					}
			}
			Lo.Add(L); Hi.Add(H);
			if ((H.X - L.X + 1) * RDAw29Cell > 50.f || (H.Y - L.Y + 1) * RDAw29Cell > 50.f) bAllSmall = false;
		}
		R.Share = (float)Marked / (float)(Nx * Ny);
		R.bPosted = bAllSmall && R.Share <= 0.2f;
		if (!R.bPosted) return R;
		// (each post's foot: the middle of its cluster's own vertices)
		TArray<FVector2D> Sum; TArray<int32> Cnt; Sum.Init(FVector2D::ZeroVector, Clusters); Cnt.Init(0, Clusters);
		for (const FVector& V : Vs)
			if (V.Z <= Band) { const FIntPoint C = CellOf(V); const int32 Id = Cell[C.Y * Nx + C.X]; if (Id > 0) { Sum[Id - 1] += FVector2D(V.X, V.Y); ++Cnt[Id - 1]; } }
		for (int32 K = 0; K < Clusters; ++K) if (Cnt[K] > 0) R.Feet.Add(Sum[K] / (float)Cnt[K]);
		return R;
	}

	FRDAw29 RDAw29Of(const ARDDungeonGenerator* G, FName Name)
	{
		if (!G) return FRDAw29();
		// (only an awning or a canopy stands on posts: a banner's hems and a sign's board measured as posts would take them off the wall)
		if (!Name.ToString().Contains(TEXT("Awning")) && !Name.ToString().Contains(TEXT("Canopy"))) return FRDAw29();
		const FString Key = Name.ToString() + TEXT("|");
		for (const FString& L : G->Awnings29) if (L.StartsWith(Key)) return RDAw29Parse(L);
		const FRDPiece* P = G->Piece(Name);
		if (!P || !P->Mesh) return FRDAw29();
		const FString MKey = Name.ToString() + TEXT("@") + P->Mesh->GetPathName();
		if (const FRDAw29* Had = GRDAw29Measured.Find(MKey)) return *Had;
		// (no measure of the stage's: the mesh's own vertices, where the engine keeps them on the CPU (the editor); a cooked game keeps
		// none without "Allow CPU Access", and the piece hangs as before there until 978 awning has measured it)
		FRDAw29 R;
		bool bKeep = true;
		const FStaticMeshRenderData* RD = P->Mesh->IsCompiling() ? nullptr : P->Mesh->GetRenderData();
		if (RD && RD->LODResources.Num() > 0)
		{
			const FPositionVertexBuffer& PB = RD->LODResources[0].VertexBuffers.PositionVertexBuffer;
			const int32 Num = (int32)PB.GetNumVertices();
			// (a cooked game frees the vertices after upload unless the mesh allows CPU access: its pointer is not to be trusted there)
			if (Num > 0 && PB.GetVertexData() && (PB.GetAllowCPUAccess() || !FPlatformProperties::RequiresCookedData()))
			{
				TArray<FVector> Vs; Vs.Reserve(Num);
				for (int32 I = 0; I < Num; ++I) Vs.Add(P->Adjust.TransformPosition(FVector(PB.VertexPosition(I))));
				R = RDAw29FromPoints(Vs);
			}
			else if (!FPlatformProperties::RequiresCookedData()) bKeep = false;
		}
		else if (!FPlatformProperties::RequiresCookedData()) bKeep = false;
		if (!bKeep)
		{
			if (!GRDAw29Told.Contains(MKey))
			{
				GRDAw29Told.Add(MKey);
				UE_LOG(LogRDList29a, Log, TEXT("RDAWNING29 %s not measured yet (its mesh compiling or without vertices): hung as before, measured again at the next lay"), *Name.ToString());
			}
			return R;
		}
		UE_LOG(LogRDList29a, Log, TEXT("RDAWNING29 %s measured in play (%s): posted %d, share %.2f, %d feet%s"), *Name.ToString(), *R.From, R.bPosted ? 1 : 0, R.Share, R.Feet.Num(),
			R.From == TEXT("none") ? TEXT(" (no vertices on the CPU: run 978 awning)") : TEXT(""));
		GRDAw29Measured.Add(MKey, R);
		return R;
	}

	bool RDAw29IsPawn(const FHitResult& H)
	{
		if (Cast<APawn>(H.GetActor())) return true;
		const UPrimitiveComponent* C = H.GetComponent();
		return C && C->GetCollisionObjectType() == ECC_Pawn;
	}

	/** the first thing a line down from From meets (Visibility; no pawn, nothing the line starts in), or false */
	bool RDAw29Down(const UWorld* W, FCollisionQueryParams Qp, const FVector& From, float Len, float& OutZ)
	{
		for (int32 K = 0; K < 8; ++K)
		{
			FHitResult H;
			if (!W->LineTraceSingleByChannel(H, From, From - FVector(0, 0, Len), ECC_Visibility, Qp)) return false;
			if (RDAw29IsPawn(H) || H.bStartPenetrating || H.Distance < 0.5f) { if (H.GetComponent()) Qp.AddIgnoredComponent(H.GetComponent()); continue; }
			OutZ = (float)H.ImpactPoint.Z;
			return true;
		}
		return false;
	}

	/** a post's foot: no more than this over the walked ground is the ground (the cobbles' relief); higher is a thing it would stand on */
	constexpr float RDAw29OnGround = 15.f;

	/** the ground under a point: the first thing traced down, within RDAw29OnGround over the walked ground's height there and 60 cm under it,
	 *  else that height; false (OutWhy) where the first thing met stands higher: a crate, a counter or a pile is not the ground (the review of
	 *  PR #284: within 60 cm over it they were taken for it) */
	bool RDAw29GroundZ(const ARDSection* S, const AActor* Self, const FVector& P, float& OutZ, FString& OutWhy)
	{
		const float Walk = S->CrowdGroundZ24(FVector2D(P));
		OutZ = Walk;
		const UWorld* W = S->GetWorld();
		if (!W) return true;
		FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDAwning29), true, Self);
		FVector From(P.X, P.Y, Walk + 150.f);
		for (int32 K = 0; K < 8; ++K)
		{
			FHitResult H;
			if (!W->LineTraceSingleByChannel(H, From, FVector(P.X, P.Y, Walk - 400.f), ECC_Visibility, Qp)) break;
			if (RDAw29IsPawn(H) || H.bStartPenetrating) { if (H.GetComponent()) { Qp.AddIgnoredComponent(H.GetComponent()); continue; } break; }
			const float Dz = (float)H.ImpactPoint.Z - Walk;
			if (Dz > RDAw29OnGround)
			{
				OutWhy = TEXT("a thing over the ground");
				UE_LOG(LogRDList29a, Verbose, TEXT("RDAWNING29 a post's foot at (%.0f, %.0f) on %s, %.0f cm over the walked ground"), P.X, P.Y,
					H.GetComponent() ? *H.GetComponent()->GetPathName() : TEXT("?"), Dz);
				return false;
			}
			if (Dz >= -60.f) OutZ = (float)H.ImpactPoint.Z;
			return true;
		}
		return true;
	}
}

bool RDAwning29On() { return CVarRDAwning29.GetValueOnGameThread() != 0; }

// (a post's foot is refused only by what it would stand on or in: a blocked tile, a doorway, a thing or a stand there; the flat clutter's
// rules for the square's ways (a place of work, a road's mouth or middle, a performer's ring, off the square) are for what lies on the
// ground across a way, not for a post against a wall: with them every one of the first round's 36 tries was refused)
FString RDAwningFootWhy29(const FString& Why)
{
	// (the review of PR #284: a building's room tile, beside a door, no ground, outside the wall and off the town are hard too; Clutter24Why's
	// post mode (bPost29) asks none of the ways' rules, so none hides these)
	static const TCHAR* Hard[] = { TEXT("a blocked tile"), TEXT("before a door"), TEXT("over a door"), TEXT("beside a door"), TEXT("something stands there"),
		TEXT("a footprint"), TEXT("a stand"), TEXT("a spot"), TEXT("a post"), TEXT("not the open ground"), TEXT("no ground"), TEXT("outside the wall"),
		TEXT("off the town") };
	for (const TCHAR* H : Hard) if (Why.StartsWith(H)) return Why;
	return FString();
}

// ================================================================================================ list 24's wall pass (RDList24j.cpp)
bool RDAwningStand29(const ARDDungeonGenerator* G, const ARDSection* S, const AActor* Self, FName Piece, float Yaw, const FVector& WallAt, int32 Storeys,
	TFunctionRef<bool(const FVector&, FString&)> FootFree, FVector& InOutAt, FVector& OutScale, FString& OutWhy, TArray<FVector>* OutFeet)
{
	OutScale = FVector(1.f); OutWhy.Reset();
	if (OutFeet) OutFeet->Reset();
	if (!RDAwning29On() || !G || !S) return true;
	const FRDPiece* P = G->Piece(Piece);
	if (!P || !P->Mesh) return true;
	const FRDAw29 Ms = RDAw29Of(G, Piece);
	if (!Ms.bPosted) return true;
	const FRotator Rot(0.f, Yaw, 0.f);
	// (its feet where they stand: the measured posts', else its front corners)
	TArray<FVector2D> Feet = Ms.Feet;
	if (Feet.Num() == 0)
	{
		const float Hx = (float)P->Size.X * 0.5f - 8.f, Hy = (float)P->Size.Y * 0.5f - 8.f;
		Feet = { FVector2D(Hx, -Hy), FVector2D(Hx, Hy) };
	}
	float Low = MAX_flt, High = -MAX_flt;
	TArray<FVector> At;
	for (const FVector2D& F : Feet)
	{
		const FVector Wf = InOutAt + Rot.RotateVector(FVector(F.X, F.Y, 0.f));
		FString FootWhy;
		if (!FootFree(Wf, FootWhy)) { OutWhy = TEXT("its posts on something: ") + FootWhy; return false; }
		float Gz = 0.f;
		if (!RDAw29GroundZ(S, Self, Wf, Gz, FootWhy)) { OutWhy = TEXT("its posts on something: ") + FootWhy; return false; }
		Low = FMath::Min(Low, Gz); High = FMath::Max(High, Gz);
		At.Add(FVector(Wf.X, Wf.Y, Gz));
	}
	// (posts a step apart in height would stand one in the air or one deep in the ground)
	if (High - Low > 40.f) { OutWhy = TEXT("its posts on uneven ground"); return false; }
	// (its top under the eaves: the building's storeys over the wall's ground, 10 cm under them; its height squeezed to 75 % at most, else refused)
	const float Eave = S->CrowdGroundZ24(FVector2D(WallAt)) + FMath::Max(Storeys, 1) * RDAw29Storey - 10.f;
	const float H = (float)P->Size.Z;
	if (H > 1.f && Low + H > Eave)
	{
		// (the review of PR #284: squeezed to 75 % and still over the eaves, it would stand through the roof: the wall is refused)
		const float Fit = (Eave - Low) / H;
		if (Fit < 0.75f) { OutWhy = TEXT("too tall for its eaves"); return false; }
		OutScale.Z = FMath::Min(Fit, 1.f);
	}
	InOutAt.Z = Low - Ms.FootZ * OutScale.Z;
	if (OutFeet) *OutFeet = MoveTemp(At);
	return true;
}

// ================================================================================================ tests
TArray<FString> ARDDungeonGenerator::GetAwning29Info() const
{
	TArray<FString> Out;
	TArray<FName> Names;
	for (const TPair<FName, FRDPiece>& Kv : Pieces)
	{
		const FString N = Kv.Key.ToString();
		if ((N.Contains(TEXT("Clutter24.Awning")) || N.Contains(TEXT("Clutter24.Banner")) || N == TEXT("Town.Sign")) && Piece(Kv.Key)) Names.Add(Kv.Key);
	}
	Names.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });
	for (const FName& N : Names)
	{
		const FRDAw29 Ms = RDAw29Of(this, N);
		FString Fs;
		for (const FVector2D& F : Ms.Feet) Fs += FString::Printf(TEXT("%s%.0f,%.0f"), Fs.IsEmpty() ? TEXT("") : TEXT(";"), F.X, F.Y);
		Out.Add(FString::Printf(TEXT("%s|%d|%s|%.3f|%s|%.1f"), *N.ToString(), Ms.bPosted ? 1 : 0, *Ms.From, Ms.Share, *Fs, Ms.FootZ));
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetSquareFloat29() const
{
	TArray<FString> Out;
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	const UWorld* W = GetWorld();
	if (!S || !W || S->TownSquare.Area() <= 0) return Out;
	// (the square and its frontages: list 24's two tiles round it)
	const FIntRect Area(S->TownSquare.Min - FIntPoint(2, 2), S->TownSquare.Max + FIntPoint(2, 2));
	struct FBx { FString Name; const TCHAR* Layer; FBox Box; bool bPosted = false; bool bLine = false; };
	TArray<FBx> All;
	auto Add = [&](const FString& Name, const TCHAR* Layer, const FBox& B)
	{
		if (!B.IsValid || B.Min.Z < -1.0e6 || !Area.Contains(S->WorldToLocal(B.GetCenter()))) return;
		FBx X; X.Name = Name; X.Layer = Layer; X.Box = B;
		// (the overhead lines' parts hang between two walls; the wall pieces are measured for posts)
		X.bLine = Name.Contains(TEXT(".Rope")) || Name.Contains(TEXT(".Pennant_")) || Name.Contains(TEXT(".Cloth_"));
		if (Name.Contains(TEXT("Clutter24.Awning")) || Name.Contains(TEXT("Clutter24.Banner"))) X.bPosted = RDAw29Of(this, FName(*Name)).bPosted;
		All.Add(X);
	};
	auto AddComp = [&](const UStaticMeshComponent* C, const FString& Name, const TCHAR* Layer)
	{
		if (!C || !C->IsVisible() || !C->GetStaticMesh()) return;
		const FBox Mb = C->GetStaticMesh()->GetBoundingBox();
		const FString Nm = Name.IsEmpty() ? C->GetStaticMesh()->GetName() : Name;
		if (const UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(C))
		{
			for (int32 K = 0; K < I->GetInstanceCount(); ++K)
			{
				FTransform X;
				if (!I->GetInstanceTransform(K, X, true) || X.GetScale3D().GetAbsMin() < 0.01) continue;
				Add(Nm, Layer, Mb.TransformBy(X));
			}
		}
		else Add(Nm, Layer, Mb.TransformBy(C->GetComponentTransform()));
	};
	auto AddActor = [&](const AActor* A, const TMap<FName, TObjectPtr<UHierarchicalInstancedStaticMeshComponent>>* Names, const TCHAR* Layer)
	{
		if (!A) return;
		TInlineComponentArray<UStaticMeshComponent*> Cs(A);
		for (const UStaticMeshComponent* C : Cs)
		{
			FString Nm;
			if (Names) for (const auto& Kv : *Names) if (Kv.Value.Get() == C) { Nm = Kv.Key.ToString(); break; }
			AddComp(C, Nm, Layer);
		}
	};
	// ---- list 24's clutter, list 26's (the square's own and its frontages'), the events' spectacle and booths, the places of work
	if (const ARDSquareLife24* Q = SquareLife24.Get()) AddActor(Q, &Q->Hisms, TEXT("clutter24"));
	if (const ARDClutter26* C26 = Clutter26.Get()) AddActor(C26, &C26->Hisms, TEXT("clutter26"));
	if (const ARDSquare24* Ev = Square24.Get())
	{
		for (const TObjectPtr<UStaticMeshComponent>& C : Ev->Spectacle) AddComp(C.Get(), FString(), TEXT("event24"));
		const FRDPiece* Bp = Piece(TownPlan == 5 ? FName(TEXT("Heaven.Event24.Booth")) : FName(TEXT("Town.Event24.Booth")));
		if (!Bp) Bp = Piece(FName(TEXT("Town.Event24.Booth")));
		for (const FRDSqAct24& A : Ev->Acts)
			for (const TObjectPtr<UStaticMeshComponent>& C : A.Things)
				if (C && Bp && C->GetStaticMesh() == Bp->Mesh) AddComp(C.Get(), TEXT("Event24.Booth"), TEXT("event24"));
	}
	for (const TWeakObjectPtr<UStaticMeshComponent>& C : S->Work24Meshes) AddComp(C.Get(), FString(), TEXT("work24"));
	// ---- the stands' parts, as LayStall18 laid them (each part's piece by its Adjust in the stand's frame)
	for (const ARDSection::FTownSpot& Sp : S->TownSpots)
	{
		if (Sp.Kind != TS_Stall) continue;
		const int32 D = S->StallDesign18At(Sp.At);
		if (!StallDesigns18.IsValidIndex(D)) continue;
		const FRDStallDesign18& Ds = StallDesigns18[D];
		const FTransform St(FRotator(0, Sp.Yaw, 0), Sp.At);
		for (int32 K = 0; K < Ds.Parts.Num(); ++K)
		{
			const FRDPiece* P = Piece(Ds.Parts[K]);
			if (!P || !P->Mesh) continue;
			const FTransform X = P->Adjust * (Ds.PartXf.IsValidIndex(K) ? Ds.PartXf[K] : FTransform::Identity) * St;
			Add(Ds.Parts[K].ToString(), TEXT("stall18"), P->Mesh->GetBoundingBox().TransformBy(X));
		}
	}
	// ---- each measured: the highest thing traced under its footprint (the square's own layers left out: their boxes are asked instead)
	FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDFloat29), false);
	if (SquareLife24) Qp.AddIgnoredActor(SquareLife24.Get());
	if (Square24) Qp.AddIgnoredActor(Square24.Get());
	if (Clutter26) Qp.AddIgnoredActor(Clutter26.Get());
	for (int32 I = 0; I < All.Num(); ++I)
	{
		const FBx& X = All[I];
		const FBox& B = X.Box;
		const float Bottom = (float)B.Min.Z;
		const FVector C = B.GetCenter(), E = B.GetExtent() * 0.8;
		const float Walk = S->CrowdGroundZ24(FVector2D(C));
		float Under = -MAX_flt;
		// (the lines start over the walked ground's height at least: a tipped piece's box (a pile's sack rolled 30 degrees, a crab basket on its
		// side) reaches under the cobbles by its corners, and a line started 2 cm over that corner began under the ground's face and found only
		// what lies 3 to 6 m under the town (884 awning29, round g29f: three sacks in Brokenspire and a sack and a basket in Kethrys Spire read
		// 280 to 590 cm over "the ground", their box's bottom 4 to 18 cm under the cobbles); a piece 10 cm or more over the ground still starts
		// its lines over it, and a thing under it lower than 25 cm is a thing it stands in or on, never a gap)
		const float Start = FMath::Max(Bottom + 2.f, Walk + 25.f);
		for (const FVector2D& O : { FVector2D(0, 0), FVector2D(-1, -1), FVector2D(1, -1), FVector2D(1, 1), FVector2D(-1, 1) })
		{
			float Z;
			if (RDAw29Down(W, Qp, FVector(C.X + O.X * E.X, C.Y + O.Y * E.Y, Start), 3000.f, Z)) Under = FMath::Max(Under, Z);
		}
		const float Ground = Under > -MAX_flt ? Under : Walk;
		const float Gap = Bottom - Ground;
		FString Support = TEXT("none");
		if (X.bLine) Support = TEXT("line");
		else if (Gap <= 10.f) Support = FMath::Abs(Ground - Walk) <= 30.f ? TEXT("ground") : TEXT("thing");
		else if (!X.bPosted)
		{
			// (on another piece, or hung from one above it: their boxes over each other's footprint, a few cm apart at most)
			for (int32 J = 0; J < All.Num() && Support == TEXT("none"); ++J)
			{
				if (J == I || All[J].bLine) continue;
				const FBox& O = All[J].Box;
				if (O.Max.X < B.Min.X + 5.0 || O.Min.X > B.Max.X - 5.0 || O.Max.Y < B.Min.Y + 5.0 || O.Min.Y > B.Max.Y - 5.0) continue;
				if (O.Min.Z < Bottom && O.Max.Z >= Bottom - 10.0) Support = TEXT("piece");
				else if (O.Max.Z > B.Max.Z && O.Min.Z <= B.Max.Z + 10.0 && O.Min.Z >= B.Min.Z) Support = TEXT("hung");
			}
			// (on a wall: a building's face within 40 cm of its box at its middle's height)
			if (Support == TEXT("none"))
				for (const FVector& Dir : { FVector(1, 0, 0), FVector(-1, 0, 0), FVector(0, 1, 0), FVector(0, -1, 0) })
				{
					FHitResult H;
					const float L = (float)FMath::Abs(FVector::DotProduct(B.GetExtent(), Dir)) + 40.f;
					if (W->LineTraceSingleByChannel(H, C, C + Dir * L, ECC_Visibility, Qp) && !RDAw29IsPawn(H)) { Support = TEXT("wall"); break; }
				}
		}
		Out.Add(FString::Printf(TEXT("%s|%.1f|%.0f|%.0f|%.1f|%s|%s|%d|%.1f|%.1f"), *X.Name, Gap, C.X, C.Y, Bottom, *Support, X.Layer, X.bPosted ? 1 : 0, Ground, Walk));
	}
	return Out;
}
