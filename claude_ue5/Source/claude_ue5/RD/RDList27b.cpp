// The user's list of 2026-12-11 (docs/improvements27.txt, its plan docs/improvements27_plan.md), PR 2: Graymourne's docks solid.
//  "In graymourne, the player walks through the clutter and the bodies by the docks."
//
// The port's own scenery (RDPort.cpp) lays the drowned dead (Port.Body, Port.Body2), the wrecks, the fish racks' fish and rope and the nets
// with no collision (896's pieces), and list 26's dock clutter (RDClutter26Docks.cpp, clutter26_docks.json) lays its ropes, nets, planks,
// debris and rack bits non-solid, and every small piece (buckets, the doors' sacks) with none: a HISM a piece, its collision decided by the
// first record laid with it. This file gives each of them she would walk into a hidden box over its mesh's bounds (through the piece's
// Adjust: the instance's own world transform), in play only:
//  - the bodies always; every box reaches at least 1 m over the ground (a lying body, or a sack just over her step: she climbed a box its height);
//  - every other piece only when it stands more than her step (45 cm) over the ground, on land (half its footprint or more off the harbour's
//    water; its box cut to the part over land), and not over her head (its bottom 1.8 m or more up: a hung net, a rack's top, a chimney);
//  - flat things (the wet planks, stains, mud: marks with no piece) and the roofs' chimneys never; the pilings, the quay's face, the ships and
//    boats stand in the water and the sewer gate is indoors: listed by kind below, never boxed;
//  - a box whose footprint would reach a pier's middle, a doorway's way out, a ramp's head, a gangplank's landing, a pier's root or the
//    quay's way (Clutter26Lanes' kinds 2 to 5, each by its half width) is left out and logged (RDDOCK27 refused ...);
//  - the box blocks her and the monsters (the Pawn channel), never the camera, and no line trace on Visibility (the ground probes, the
//    decals' surface, F's reach, 884 port's ground traces) meets it.
// The boxes are made once the town's clutter is laid (the docks' layer lays over frames): a clutter layer of its own (order 1, before the
// docks' 10) takes the old boxes away at the start of every laying, so the clutter is laid as before, and waits until the clutter's records
// have stood still 1.5 s to make them again. ApplyDockSolid27 makes them again at once (the tests; rd.DockSolid27 changed).
// rd.DockSolid27 (1 the boxes, 0 none: the old rule; the lines still list where each would be, "off").
#include "RD/RDSection.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDClutter26.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/CollisionProfile.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Containers/Ticker.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList27b, Log, All);

static TAutoConsoleVariable<int32> CVarRDDockSolid27(TEXT("rd.DockSolid27"), 1,
	TEXT("The list of 2026-12-11, PR 2 (RDList27b.cpp): 1 = Graymourne's bodies by the docks and every dock piece taller than her step on land "
	     "have a hidden box over their bounds (she and the monsters cannot walk through them); 0 = none, as before. Laid again with the town's "
	     "clutter, or at once by the section's ApplyDockSolid27"), ECVF_Default);

static const FName RDDock27Tag(TEXT("RDDock27"));

namespace
{
	/** her step (the character's MaxStepHeight): a piece lower than this over the ground is walked onto, not into */
	constexpr float RDDock27Step = 45.f;
	/** a piece whose bottom is this high over the ground is over her head */
	constexpr float RDDock27Head = 180.f;
	/** every box (a body's, or a piece just over her step) reaches at least this high over the ground */
	constexpr float RDDock27BodyTop = 100.f;
	/** the footprint's samples, at most this far apart (cm) */
	constexpr float RDDock27Sample = 25.f;

	enum class ERDDock27Rule : uint8 { Body, Tall, Water, Indoors, Flat, Roof };
	struct FRDDock27Kind { const TCHAR* Name; ERDDock27Rule Rule; };

	/** the port's own pieces laid with no collision (896_graymourne_city.py's collision=False) and what is done with each */
	const FRDDock27Kind RDDock27PortPieces[] = {
		{ TEXT("Port.Body"), ERDDock27Rule::Body }, { TEXT("Port.Body2"), ERDDock27Rule::Body },
		{ TEXT("Port.Wreck"), ERDDock27Rule::Tall }, { TEXT("Port.Net"), ERDDock27Rule::Tall },
		{ TEXT("Port.FishRack2"), ERDDock27Rule::Tall }, { TEXT("Port.FishRack3"), ERDDock27Rule::Tall },
		{ TEXT("Port.Piling"), ERDDock27Rule::Water }, { TEXT("Port.Quay"), ERDDock27Rule::Water },
		{ TEXT("Port.Ship"), ERDDock27Rule::Water }, { TEXT("Port.Boat"), ERDDock27Rule::Water },
		{ TEXT("Port.SewerArch"), ERDDock27Rule::Indoors } };

	/** list 26's dock kinds (SourceArt/list26/clutter26_docks.json's "kinds", and the chimneys the docks' layer lays itself) */
	const FRDDock27Kind RDDock27ClutterKinds[] = {
		{ TEXT("DkPosts"), ERDDock27Rule::Tall }, { TEXT("DkFrames"), ERDDock27Rule::Tall }, { TEXT("DkNets"), ERDDock27Rule::Tall },
		{ TEXT("DkCrates"), ERDDock27Rule::Tall }, { TEXT("DkBarrels"), ERDDock27Rule::Tall }, { TEXT("DkSacks"), ERDDock27Rule::Tall },
		{ TEXT("DkFish"), ERDDock27Rule::Tall }, { TEXT("DkGear"), ERDDock27Rule::Tall }, { TEXT("DkRopes"), ERDDock27Rule::Tall },
		{ TEXT("DkBuckets"), ERDDock27Rule::Tall }, { TEXT("DkPlanks"), ERDDock27Rule::Tall }, { TEXT("DkDebris"), ERDDock27Rule::Tall },
		{ TEXT("DkWetEdge"), ERDDock27Rule::Flat }, { TEXT("DkEdgeStain"), ERDDock27Rule::Flat }, { TEXT("DkWhPiles"), ERDDock27Rule::Tall },
		{ TEXT("DkWhDoor"), ERDDock27Rule::Tall }, { TEXT("DkRackBits"), ERDDock27Rule::Tall }, { TEXT("DkMud"), ERDDock27Rule::Flat },
		{ TEXT("DkChimney"), ERDDock27Rule::Roof } };

	const TCHAR* RDDock27RuleName(ERDDock27Rule R)
	{
		switch (R)
		{
		case ERDDock27Rule::Body: return TEXT("body");
		case ERDDock27Rule::Tall: return TEXT("tall");
		case ERDDock27Rule::Water: return TEXT("water");
		case ERDDock27Rule::Indoors: return TEXT("indoors");
		case ERDDock27Rule::Flat: return TEXT("flat");
		case ERDDock27Rule::Roof: return TEXT("roof");
		default: return TEXT("?");
		}
	}

	ERDDock27Rule RDDock27ClutterRule(const FName& Kind)
	{
		for (const FRDDock27Kind& K : RDDock27ClutterKinds) if (Kind == FName(K.Name)) return K.Rule;
		return ERDDock27Rule::Tall;          // (a dock kind not in the table: measured as any other)
	}

	float RDDock27SegDist(const FVector& P, const FVector& A, const FVector& B)
	{
		const FVector2D Q(P.X, P.Y), A2(A.X, A.Y), Ab = FVector2D(B.X, B.Y) - A2;
		const double L2 = Ab.SizeSquared();
		const double T = L2 > 1e-4 ? FMath::Clamp(FVector2D::DotProduct(Q - A2, Ab) / L2, 0.0, 1.0) : 0.0;
		return (float)FVector2D::Distance(Q, A2 + Ab * T);
	}

	const TCHAR* RDDock27WayName(uint8 Kind)
	{
		switch (Kind)
		{
		case 2: return TEXT("door");
		case 3: return TEXT("pier");
		case 4: return TEXT("landing");          // (a ramp's head, a gangplank's landing, a pier's root)
		case 5: return TEXT("quay");
		default: return TEXT("way");
		}
	}

	/** a piece to measure: where it came from (port / clutter), its kind and piece, its world transform (its Adjust in it) and mesh box */
	struct FRDDock27Cand
	{
		const TCHAR* Src = TEXT("port");
		FName Kind, Piece;
		FTransform W;
		FBox B;
		ERDDock27Rule Rule = ERDDock27Rule::Tall;
	};
}

void ARDSection::ClearDockSolid27()
{
	TInlineComponentArray<UBoxComponent*> Old(this);
	for (UBoxComponent* B : Old) if (B && B->ComponentHasTag(RDDock27Tag)) B->DestroyComponent();
	DockSolid27Lines.Reset();
}

int32 ARDSection::ApplyDockSolid27()
{
	ClearDockSolid27();
	UWorld* W = GetWorld();
	if (!Generator || bCensus || !W || !W->IsGameWorld() || !RootComponent) return 0;
	if (Generator->TownPlan != 3 || !HasHarbour() || Type.Num() != N * N)
	{
		DockSolid27Lines.Add(TEXT("docksolid27|0|0|0|0|0|0|0|0|0|0|0|0|0|not the port"));
		return 0;
	}
	const double T0 = FPlatformTime::Seconds();
	const bool bOn = CVarRDDockSolid27.GetValueOnGameThread() != 0;
	for (const FRDDock27Kind& K : RDDock27PortPieces) DockSolid27Lines.Add(FString::Printf(TEXT("kind27|port|%s|%s"), K.Name, RDDock27RuleName(K.Rule)));
	for (const FRDDock27Kind& K : RDDock27ClutterKinds) DockSolid27Lines.Add(FString::Printf(TEXT("kind27|clutter|%s|%s"), K.Name, RDDock27RuleName(K.Rule)));

	// ---- the candidates: the port's pieces from the section's instanced components laid with no collision
	TArray<FRDDock27Cand> Cands;
	{
		TMap<const UStaticMesh*, int32> Mine;          // (mesh -> index in RDDock27PortPieces)
		for (int32 I = 0; I < (int32)UE_ARRAY_COUNT(RDDock27PortPieces); ++I)
		{
			const ERDDock27Rule R = RDDock27PortPieces[I].Rule;
			if (R != ERDDock27Rule::Body && R != ERDDock27Rule::Tall) continue;
			if (const FRDPiece* P = Generator->Piece(FName(RDDock27PortPieces[I].Name))) if (P->Mesh && !P->bHidden) Mine.Add(P->Mesh, I);
		}
		TInlineComponentArray<UInstancedStaticMeshComponent*> Is(this);
		for (UInstancedStaticMeshComponent* H : Is)
		{
			// (the see-through's hidden copies park their slots 10 km under the town; a component hidden by distance is still the piece's)
			if (!H || H->ComponentHasTag(FName(TEXT("RDSeeProxy")))) continue;
			if (H->GetCollisionEnabled() != ECollisionEnabled::NoCollision) continue;          // (laid solid already)
			const UStaticMesh* M = H->GetStaticMesh();
			const int32* Ki = M ? Mine.Find(M) : nullptr;
			if (!Ki) continue;
			const FBox Bx = M->GetBoundingBox();
			for (int32 I = 0; I < H->GetInstanceCount(); ++I)
			{
				FRDDock27Cand C; C.Src = TEXT("port"); C.Piece = FName(RDDock27PortPieces[*Ki].Name); C.Rule = RDDock27PortPieces[*Ki].Rule;
				C.Kind = C.Rule == ERDDock27Rule::Body ? FName(TEXT("body")) : C.Piece; C.B = Bx;
				if (!H->GetInstanceTransform(I, C.W, true)) continue;
				Cands.Add(C);
			}
		}
	}
	// ---- the dock clutter's instances in components with no collision (each instance's record: the k-th of its piece's records)
	int32 NSolidClutter = 0;
	const ARDClutter26* Cl = Generator->Clutter26.Get();
	if (Cl && Cl->Section.Get() == this)
	{
		TMap<FName, TArray<int32>> RecsByPiece;
		for (int32 I = 0; I < Cl->Laid.Num(); ++I) RecsByPiece.FindOrAdd(Cl->Laid[I].Piece).Add(I);
		for (const auto& Kv : Cl->Hisms)
		{
			const UHierarchicalInstancedStaticMeshComponent* H = Kv.Value.Get();
			const UStaticMesh* M = H ? H->GetStaticMesh() : nullptr;
			if (!M) continue;
			const TArray<int32>* Rs = RecsByPiece.Find(Kv.Key);
			const bool bMap = Rs && Rs->Num() == H->GetInstanceCount();
			const bool bSolid = H->GetCollisionEnabled() != ECollisionEnabled::NoCollision;
			const FBox Bx = M->GetBoundingBox();
			for (int32 I = 0; I < H->GetInstanceCount(); ++I)
			{
				FTransform Xf;
				if (!H->GetInstanceTransform(I, Xf, true)) continue;
				FName Kind;
				if (bMap) Kind = Cl->Laid[(*Rs)[I]].Kind;
				// (a piece whose records do not match its instances: the docks' only near the water)
				if (Kind.IsNone()) { if (Clutter26WaterDist(Xf.GetLocation()) > 1500.f) continue; Kind = FName(TEXT("Dk?")); }
				if (!Kind.ToString().StartsWith(TEXT("Dk")) || Kind == FName(TEXT("DkKeep"))) continue;
				if (bSolid) { ++NSolidClutter; continue; }
				FRDDock27Cand C; C.Src = TEXT("clutter"); C.Kind = Kind; C.Piece = Kv.Key; C.W = Xf; C.B = Bx; C.Rule = RDDock27ClutterRule(Kind);
				Cands.Add(C);
			}
		}
	}

	// ---- the ways kept: the doors' ways out (2), the piers' middles (3), the ramps' heads, gangplanks' landings and piers' roots (4), the quay's way (5)
	TArray<FVector> La, Lb; TArray<float> Lh; TArray<uint8> Lk;
	{
		TArray<FVector> A, B; TArray<float> Hf; TArray<uint8> K;
		Clutter26Lanes(A, B, Hf, K);
		for (int32 I = 0; I < A.Num(); ++I)
			if (K[I] >= 2 && K[I] <= 5) { La.Add(A[I]); Lb.Add(B[I]); Lh.Add(Hf[I]); Lk.Add(K[I]); }
	}

	int32 NBoxed = 0, NBodies = 0, NBodiesBoxed = 0, NLow = 0, NWater = 0, NOver = 0, NFlat = 0, NWay = 0;
	const FTransform RootXf = RootComponent->GetComponentTransform();
	for (const FRDDock27Cand& C : Cands)
	{
		const bool bBody = C.Rule == ERDDock27Rule::Body;
		NBodies += bBody ? 1 : 0;
		// ---- its box in its own yaw's frame: the mesh's eight corners through its transform (a wreck's pitch and roll included)
		const float Yaw = C.W.Rotator().Yaw;
		const FQuat Qy = FRotator(0.f, Yaw, 0.f).Quaternion();
		const FVector O = C.W.GetLocation();
		FVector Lo(1e9), Hi(-1e9);
		for (int32 K = 0; K < 8; ++K)
		{
			const FVector Cn((K & 1) ? C.B.Max.X : C.B.Min.X, (K & 2) ? C.B.Max.Y : C.B.Min.Y, (K & 4) ? C.B.Max.Z : C.B.Min.Z);
			const FVector L = Qy.UnrotateVector(C.W.TransformPosition(Cn) - O);
			Lo = Lo.ComponentMin(L); Hi = Hi.ComponentMax(L);
		}
		const FVector Mid0 = O + Qy.RotateVector((Lo + Hi) * 0.5f);
		const float Gz = CrowdGroundZ24(FVector2D(Mid0.X, Mid0.Y));
		const float Bottom = O.Z + Lo.Z, Top = O.Z + Hi.Z;
		FString Why;
		if (C.Rule == ERDDock27Rule::Flat) { Why = TEXT("flat"); ++NFlat; }
		else if (C.Rule == ERDDock27Rule::Roof || Bottom > Gz + RDDock27Head) { Why = TEXT("overhead"); ++NOver; }
		else if (Top < Gz - 20.f) { Why = TEXT("water"); ++NWater; }          // (sunk under the quay: in the harbour)
		else if (!bBody && Top - Gz <= RDDock27Step) { Why = TEXT("low"); ++NLow; }
		// ---- its footprint over land: the samples off the harbour's water (a pier is land), the box cut to the land's part
		FVector2D LandLo(1e9, 1e9), LandHi(-1e9, -1e9);
		const int32 Nx = FMath::Clamp(FMath::CeilToInt((Hi.X - Lo.X) / RDDock27Sample), 1, 200), Ny = FMath::Clamp(FMath::CeilToInt((Hi.Y - Lo.Y) / RDDock27Sample), 1, 200);
		const float Sx = (Hi.X - Lo.X) / Nx, Sy = (Hi.Y - Lo.Y) / Ny;
		if (Why.IsEmpty())
		{
			int32 NAll = 0, NLand = 0;
			for (int32 A = 0; A <= Nx; ++A)
				for (int32 B = 0; B <= Ny; ++B)
				{
					const FVector Lp(Lo.X + Sx * A, Lo.Y + Sy * B, 0.f);
					const FIntPoint T = WorldToLocal(O + Qy.RotateVector(Lp));
					++NAll;
					if (!In(T) || InHarbourWater(T)) continue;
					++NLand;
					LandLo.X = FMath::Min(LandLo.X, Lp.X); LandLo.Y = FMath::Min(LandLo.Y, Lp.Y);
					LandHi.X = FMath::Max(LandHi.X, Lp.X); LandHi.Y = FMath::Max(LandHi.Y, Lp.Y);
				}
			if (NLand * 2 < NAll) { Why = TEXT("water"); ++NWater; }
		}
		// ---- the box: the land's part (half a sample's step round the last land sample, within the mesh's own box), from the ground (or its
		// bottom) to its top (a body's to 1 m at least)
		FVector BLo = Lo, BHi = Hi;
		if (LandLo.X <= LandHi.X)
		{
			BLo.X = FMath::Max(Lo.X, LandLo.X - Sx * 0.5f); BHi.X = FMath::Min(Hi.X, LandHi.X + Sx * 0.5f);
			BLo.Y = FMath::Max(Lo.Y, LandLo.Y - Sy * 0.5f); BHi.Y = FMath::Min(Hi.Y, LandHi.Y + Sy * 0.5f);
		}
		BLo.Z = FMath::Max(Lo.Z, Gz - 10.f - O.Z);
		// (every box at least 1 m over the ground: a sack 46 cm high boxed at its own height was climbed (a27b: her step and the floor's
		// tolerance took her over it))
		BHi.Z = FMath::Max(Hi.Z, Gz + RDDock27BodyTop - O.Z);
		if (BHi.Z - BLo.Z < 2.f) BHi.Z = BLo.Z + 2.f;
		const FVector BC = O + Qy.RotateVector((BLo + BHi) * 0.5f), BE = (BHi - BLo) * 0.5f;
		// ---- never on a way: every sample of the box's footprint off each way's core by the way's half width
		if (Why.IsEmpty() && La.Num() > 0)
		{
			const float Rad = FVector2D(BE.X, BE.Y).Size();
			for (int32 Li = 0; Li < La.Num() && Why.IsEmpty(); ++Li)
			{
				if (RDDock27SegDist(BC, La[Li], Lb[Li]) - Rad > Lh[Li]) continue;
				const int32 Mx = FMath::Max(1, FMath::CeilToInt(BE.X * 2.f / RDDock27Sample)), My = FMath::Max(1, FMath::CeilToInt(BE.Y * 2.f / RDDock27Sample));
				for (int32 A = 0; A <= Mx && Why.IsEmpty(); ++A)
					for (int32 B = 0; B <= My && Why.IsEmpty(); ++B)
					{
						const FVector P = BC + Qy.RotateVector(FVector(-BE.X + 2.f * BE.X * A / Mx, -BE.Y + 2.f * BE.Y * B / My, 0.f));
						if (RDDock27SegDist(P, La[Li], Lb[Li]) < Lh[Li]) Why = RDDock27WayName(Lk[Li]);
					}
			}
			if (!Why.IsEmpty())
			{
				++NWay;
				UE_LOG(LogRDList27b, Log, TEXT("RDDOCK27 refused %s (%s) at (%.0f, %.0f), %.0f x %.0f x %.0f cm: it would stand on a %s's way"),
					*C.Piece.ToString(), *C.Kind.ToString(), BC.X, BC.Y, BE.X * 2.f, BE.Y * 2.f, BE.Z * 2.f, *Why);
			}
		}
		const bool bWould = Why.IsEmpty();
		const bool bBox = bOn && bWould;
		if (bWould && !bOn) Why = TEXT("off");
		if (bBox)
		{
			UBoxComponent* Bc = NewObject<UBoxComponent>(this);
			Bc->SetMobility(RootComponent->Mobility);
			Bc->SetupAttachment(RootComponent);
			Bc->SetRelativeTransform(FTransform(Qy, BC).GetRelativeTransform(RootXf));
			Bc->SetBoxExtent(BE, false);
			Bc->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			Bc->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			Bc->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
			Bc->SetGenerateOverlapEvents(false);
			Bc->SetCanEverAffectNavigation(false);
			Bc->SetHiddenInGame(true);
			Bc->SetVisibility(false);
			Bc->ComponentTags.Add(RDDock27Tag);
			Bc->RegisterComponent();
			++NBoxed; NBodiesBoxed += bBody ? 1 : 0;
		}
		// (for the tests: the box laid (or where it would be), else the piece's own measured box; its ground and its height over it)
		const FVector LC = bWould ? BC : Mid0, LE = bWould ? BE : (Hi - Lo) * 0.5f;
		DockSolid27Lines.Add(FString::Printf(TEXT("dock27|%s|%s|%s|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.1f|%d|%s|%.0f|%.1f"), C.Src, *C.Kind.ToString(), *C.Piece.ToString(),
			LC.X, LC.Y, LC.Z, LE.X, LE.Y, LE.Z, Yaw, bBox ? 1 : 0, *Why, Gz, Top - Gz));
	}
	const double Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
	DockSolid27Lines.Insert(FString::Printf(TEXT("docksolid27|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%.2f|%d|"), bOn ? 1 : 0, Cands.Num(), NBoxed, NBodies, NBodiesBoxed,
		NLow, NWater, NOver, NFlat, NWay, NSolidClutter, Ms, Cl ? 1 : 0), 0);
	UE_LOG(LogRDList27b, Log, TEXT("RDDOCK27 %s: %d pieces measured, %d boxed (%d of %d bodies), %d low, %d in the water, %d over her head, %d flat, %d refused on a way, %d of the clutter solid already, %.1f ms%s"),
		*Generator->TownName, Cands.Num(), NBoxed, NBodiesBoxed, NBodies, NLow, NWater, NOver, NFlat, NWay, NSolidClutter, Ms, bOn ? TEXT("") : TEXT(" (rd.DockSolid27 0: none laid)"));
	return NBoxed;
}

// ================================================================================================ laid with the town's clutter
namespace
{
	uint32 GRDDock27Gen = 0;
	struct FRDDock27Wait { int32 Last = -1; double Since = 0.0; };
}

static void RDDock27Layer(ARDClutter26& C)
{
	ARDSection* S = C.Section.Get();
	ARDDungeonGenerator* G = C.Gen.Get();
	const uint32 Gn = ++GRDDock27Gen;          // (a wait of an earlier laying stops at the new number)
	if (!S || !G) return;
	// (the old boxes away before anything is laid: the clutter's "something stands there" test reads the world's static things)
	S->ClearDockSolid27();
	if (G->TownPlan != 3 || !S->HasHarbour() || C.bModern) return;
	const TWeakObjectPtr<ARDClutter26> Wc(&C);
	const TWeakObjectPtr<ARDSection> Ws(S);
	const double T0 = FPlatformTime::Seconds();
	TSharedRef<FRDDock27Wait> St = MakeShared<FRDDock27Wait>();
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Wc, Ws, Gn, T0, St](float) -> bool
	{
		if (GRDDock27Gen != Gn) return false;
		ARDSection* Sp = Ws.Get();
		if (!Sp || !Sp->GetWorld()) return false;
		ARDClutter26* Cp = Wc.Get();
		const double Now = FPlatformTime::Seconds();
		// (the clutter gone (rd.Clutter26 0): the port's own pieces boxed alone)
		if (!Cp) { Sp->ApplyDockSolid27(); return false; }
		if (Now - T0 < 180.0)
		{
			if (Cp->IsBusy()) { St->Last = -1; return true; }
			if (Cp->Laid.Num() != St->Last) { St->Last = Cp->Laid.Num(); St->Since = Now; return true; }
			if (Now - St->Since < 1.5) return true;
		}
		Sp->ApplyDockSolid27();
		return false;
	}), 0.25f);
}

namespace
{
	FRDClutterLayer26 GRDDock27Layer(TEXT("docksolid27"), 1, &RDDock27Layer);
}
