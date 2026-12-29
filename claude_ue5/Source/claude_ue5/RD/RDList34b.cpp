// The user's list of 2026-12-28 (docs/improvements34.txt; the plan docs/improvements34_plan.md), PR 3: "in heaven, in the bank, there are objects
// floating in the air with no support. go through the code to find out what's causing this and remediate it for all cases".
//   - The cause: twenty places in the town's, the towers' and the dungeon's furnishing lay a thing "on" a piece at the top of the piece's BOX
//     (Size.Z). The bank's desk has a ledge for the customer 40 cm over its work top, so its box's top is the ledge's, and the monitor, the
//     keyboard and the computer hung 40 cm over the work top.
//   - The cure, one rule in one place (AddPiece, TowerPiece24, the food and the weapons laid on tables): a thing laid at the height of a standing
//     piece's box top, over that piece, is set down on the piece's own faces under it (its complex collision's triangles). Where there is no
//     flat place under it, it goes to the nearest one on the same piece that has room; where there is none, it is left out. A flame or a light
//     set over it follows. Things laid right already (within 1 cm) are not moved.
//   - GetRests34: the check. Every small drawn thing whose foot lies within a piece's box and over it, measured against the highest face under it.
// rd.Rest34 0: as before.
#include "RD/RDList34b.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDClutter26.h"
#include "RD/RDWild.h"
#include "Chaos/TriangleMeshImplicitObject.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "PhysicsEngine/BodySetup.h"
#include "UObject/ObjectKey.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList34b, Log, All);

static TAutoConsoleVariable<int32> CVarRDRest34(TEXT("rd.Rest34"), 1,
	TEXT("The list of 2026-12-28, PR 3: 1 what is laid on furniture stands on the furniture's own faces; 0 at the top of its box, as before. Read as a set or a tower is built; the dungeons' first sets and Brokenspire's town are saved with their maps as 1 lays them"));
static TAutoConsoleVariable<FString> CVarRDRest34Excuse(TEXT("rd.Rest34Excuse"), TEXT("Chandelier,Banner,Curtain,Rope,Chain,Painting,Picture,Cork_Board,FlowerBox,Flower_Boxes,Hanging_Fabric,_lid,ChestLid,_Door,CityWall,Stone_Wall,SM_Shield_1,SM_FlowerPot_01,Planters_Dead,ToolBoard,SM_Castle_Wooden_Beam_1m,Sphere,SM_RoofShort"),
	TEXT("The list of 2026-12-28, PR 3: things that hang on a wall or from above, a container's own moving part, a wall's own stones, a lever's arm on its post and its plaque's pips, a fallen roof on its rubble, by a part of their mesh's name (GetRests34 leaves them out)"));
// (what lies strewn over the land, the piers' and rooms' decks, and what grows out of a pot: no furniture; a thing beside or among them stands on the ground, which this check does not know)
static TAutoConsoleVariable<FString> CVarRDRest34Ground(TEXT("rd.Rest34Ground"), TEXT("Branch,Skeleton,Boulder,Large_Rock,Gangway,Stone_Floor_01a,Bush,Pot_Ground,Grass,flower,Sledge,CoveredBoxes,SM_Sack"),
	TEXT("The list of 2026-12-28, PR 3: meshes GetRests34 does not take for furniture, by a part of their name"));
bool RDRest34On() { return CVarRDRest34.GetValueOnGameThread() != 0; }

namespace
{
	/** the first face of the mesh met going straight down from A by Len (both in the world); its height, false when none is met */
	bool RDL34Down(const UStaticMesh* M, const FTransform& X, const FVector& A, double Len, double& OutZ)
	{
		UBodySetup* Bs = M ? const_cast<UStaticMesh*>(M)->GetBodySetup() : nullptr;
		if (!Bs) return false;
		if (Bs->TriMeshGeometries.Num() == 0 && !Bs->bCreatedPhysicsMeshes) Bs->CreatePhysicsMeshes();
		const FVector La = X.InverseTransformPosition(A), Lb = X.InverseTransformPosition(A - FVector(0, 0, Len));
		const double L = (Lb - La).Size();
		if (L < 0.01) return false;
		const FVector Dir = (Lb - La) / L;
		bool bHit = false; double Best = L;
		for (const Chaos::FTriangleMeshImplicitObjectPtr& G : Bs->TriMeshGeometries)
		{
			if (!G) continue;
			Chaos::FReal Time = 0; Chaos::FVec3 P, N; int32 Face = INDEX_NONE;
			if (G->Raycast(La, Dir, Best, 0, Time, P, N, Face) && Time <= Best) { Best = Time; bHit = true; }
		}
		if (bHit) OutZ = X.TransformPosition(La + Dir * Best).Z;
		return bHit;
	}
	bool RDL34HasFaces(const UStaticMesh* M)
	{
		UBodySetup* Bs = M ? const_cast<UStaticMesh*>(M)->GetBodySetup() : nullptr;
		if (!Bs) return false;
		if (Bs->TriMeshGeometries.Num() == 0 && !Bs->bCreatedPhysicsMeshes) Bs->CreatePhysicsMeshes();
		return Bs->TriMeshGeometries.Num() > 0;
	}
	FORCEINLINE FIntPoint RDL34Cell(const FVector& P) { return FIntPoint(FMath::FloorToInt32(P.X / 400.0), FMath::FloorToInt32(P.Y / 400.0)); }
}

void FRDRest34::Reset() { Pieces.Reset(); Grid.Reset(); LastDelta = FVector::ZeroVector; bLast = bGone = false; }

void FRDRest34::Note(const UStaticMesh* Mesh, const FTransform& Adjust, const FVector& Size, const FTransform& T)
{
	const FVector Sc = T.GetScale3D();
	const float H = (float)(Size.Z * Sc.Z);
	if (!Mesh || H < 20.f || H > 220.f || Size.X * Sc.X < 25.f || Size.Y * Sc.Y < 25.f || Size.X * Sc.X > 900.f || Size.Y * Sc.Y > 900.f) return;          // (no wall, no floor, no roof)
	FPiece P; P.Mesh = Mesh; P.Xf = Adjust * T; P.T = T; P.H = H;
	// (its box in its own frame: the larger of the mesh's and the nominal size, as FootOf's)
	const FBox B = Mesh->GetBoundingBox().TransformBy(Adjust);
	P.Lo = FVector2D(FMath::Min(-Size.X * 0.5, B.Min.X) * Sc.X, FMath::Min(-Size.Y * 0.5, B.Min.Y) * Sc.Y);
	P.Hi = FVector2D(FMath::Max(Size.X * 0.5, B.Max.X) * Sc.X, FMath::Max(Size.Y * 0.5, B.Max.Y) * Sc.Y);
	const int32 I = Pieces.Add(P);
	Grid.FindOrAdd(RDL34Cell(T.GetLocation())).Add(I);
}

double RDFloorLift34(const UStaticMesh* Mesh, const FTransform& Adjust, const FVector& Size)
{
	// (a floor is laid with the top of its box at the floor's height: one high stone's corner, and what stands in the room hung 7 to 9 cm over the others)
	if (!Mesh || Size.X < 150.0 || Size.Y < 150.0) return 0.0;
	static TMap<TPair<TObjectKey<UStaticMesh>, int32>, double> Known;          // (by the object, not its address: another mesh may come to lie there)
	const TPair<TObjectKey<UStaticMesh>, int32> Key(TObjectKey<UStaticMesh>(Mesh), (int32)HashCombine(GetTypeHash(FMath::RoundToInt(Adjust.GetTranslation().Z * 10)), GetTypeHash(FMath::RoundToInt(Adjust.GetScale3D().Z * 1000))));
	if (const double* K = Known.Find(Key)) return *K;
	TArray<double> Zs; double At[13][13];
	for (int32 I = 0; I < 13; ++I) for (int32 J = 0; J < 13; ++J)
	{
		double Z = 0; At[I][J] = -1e9;
		if (RDL34Down(Mesh, Adjust, FVector(Size.X * (I / 12.0 - 0.5) * 0.9, Size.Y * (J / 12.0 - 0.5) * 0.9, 100.0), 200.0, Z)) { Zs.Add(Z); At[I][J] = Z; }
	}
	double Lift = 0.0;
	if (Zs.Num() >= 60) { Zs.Sort(); const double Z = Zs[Zs.Num() * 9 / 10]; if (Z < -2.0 && Z > -14.0) Lift = -Z; }
	// (a floor of uneven stones: a few at the top, the most 5 to 8 cm lower, and a chest between the high ones hung over them. What a small foot (four of the points, 22 cm apart) stands on: all but one place in eight
	// within 3 cm of what is laid there)
	TArray<double> Feet;
	for (int32 I = 0; I < 12; ++I) for (int32 J = 0; J < 12; ++J) if (const double M = FMath::Max(FMath::Max(At[I][J], At[I + 1][J]), FMath::Max(At[I][J + 1], At[I + 1][J + 1])); M > -1e8) Feet.Add(M);
	double Low = 0.0;
	if (Feet.Num() >= 60) { Feet.Sort(); Low = Feet[Feet.Num() / 8]; if (Low > -20.0) Lift = FMath::Max(Lift, FMath::Min(-Low - 3.0, 14.0)); }
	Known.Add(Key, Lift);
	UE_LOG(LogRDList34b, Log, TEXT("RDREST34 the floor %s is laid %.1f cm higher (%d points: a tenth over %.1f, half over %.1f; a foot's low place %.1f)"), *Mesh->GetName(), Lift, Zs.Num(), Zs.Num() ? Zs[Zs.Num() * 9 / 10] : 0.0, Zs.Num() ? Zs[Zs.Num() / 2] : 0.0, Low);
	return Lift;
}

bool FRDRest34::Stand(FTransform& T, const UStaticMesh* Mesh, const FTransform& Adjust, const TCHAR* What)
{
	if (!Mesh) return true;
	const FBox B = Mesh->GetBoundingBox().TransformBy(Adjust); const FVector S = B.GetSize(), Ct = B.GetCenter(), Sc = T.GetScale3D(); const FString Mn = Mesh->GetName();
	if (B.Min.Z > 45.0 && B.Min.Z < 190.0 && S.X < 110.0 && S.Y < 110.0 && !Mn.Contains(TEXT("Fabric")) && !Mn.Contains(TEXT("Cloth")))
	{
		const FVector Foot = T.TransformPosition(FVector(Ct.X, Ct.Y, B.Min.Z)); FTransform F(T.GetRotation(), Foot);
		const int32 Got = Set(F, FVector2D(S.X * Sc.X, S.Y * Sc.Y), What, true);
		if (Got == 2) return false;
		const FVector D = F.GetLocation() - Foot;
		if (D.Size() > 0.5) UE_LOG(LogRDList34b, Log, TEXT("RDREST34 a stand's %s (%s) set down by (%.0f, %.0f, %.0f)"), *Mn, What, D.X, D.Y, D.Z);
		T.AddToTranslation(D);
	}
	const float H = (float)(B.Max.Z * Sc.Z);
	if (H < 20.f || H > 220.f || S.X < 25.0 || S.Y < 25.0) return true;
	FPiece P; P.Mesh = Mesh; P.Xf = Adjust * T; P.T = T; P.H = H; P.Lo = FVector2D(B.Min.X * Sc.X, B.Min.Y * Sc.Y); P.Hi = FVector2D(B.Max.X * Sc.X, B.Max.Y * Sc.Y);
	Grid.FindOrAdd(RDL34Cell(T.GetLocation())).Add(Pieces.Add(P));
	return true;
}

int32 FRDRest34::Set(FTransform& T, const FVector2D& Size, const TCHAR* What, bool bLoose)
{
	bGone = false;
	if (Pieces.Num() == 0 || Size.X > 250.0 || Size.Y > 250.0) return 0;          // (a thing for a table, not a wall or a roof laid at one's height)
	const FVector At = T.GetLocation();
	// ---- the piece it was laid on: the one whose box's top is at its height (2 cm under it for the statues) and whose box it is over
	int32 On = -1; double Near = 1e18;
	const FIntPoint C = RDL34Cell(At);
	for (int32 X = -2; X <= 2; ++X) for (int32 Y = -2; Y <= 2; ++Y)
		if (const TArray<int32>* L = Grid.Find(C + FIntPoint(X, Y)))
			for (const int32 I : *L)
			{
				const FPiece& P = Pieces[I]; const double Up = At.Z - P.T.GetLocation().Z;
				if (bLoose ? (Up < P.H * 0.35 || Up > P.H + 2.6) : FMath::Abs(Up - P.H) > 2.6) continue;
				const FVector Lq = P.T.GetRotation().UnrotateVector(At - P.T.GetLocation());
				if (Lq.X < P.Lo.X - 1 || Lq.X > P.Hi.X + 1 || Lq.Y < P.Lo.Y - 1 || Lq.Y > P.Hi.Y + 1) continue;
				double Zt = 0;
				if (bLoose && RDL34Down(P.Mesh, P.Xf, At + FVector(0, 0, 3.0), 6.0, Zt)) return 0;          // (a stand's thing that touches one of its parts: right as it is)
				const double D = bLoose ? (P.Hi.X - P.Lo.X) * (P.Hi.Y - P.Lo.Y) : FVector::DistSquared2D(At, P.T.GetLocation());
				if (D < Near) { Near = D; On = I; }
			}
	if (On < 0) return 0;
	FPiece& P = Pieces[On];
	if (!RDL34HasFaces(P.Mesh)) return 0;          // (no faces to ask: as it was)
	const FVector O = P.T.GetLocation();
	const FQuat Q = P.T.GetRotation();
	const FVector La = Q.UnrotateVector(At - O);
	const double Turn = FMath::DegreesToRadians((T.GetRotation().Rotator().Yaw - Q.Rotator().Yaw));
	const FVector2D Ax(FMath::Cos(Turn), FMath::Sin(Turn)), Ay(-Ax.Y, Ax.X);
	// ---- a flat place for it with its middle at (X, Y) of the piece's frame: nine points of its foot within 1.5 cm of each other
	auto Flat = [&](double X, double Y, double Hx, double Hy, double& OutZ) -> bool
	{
		double Lo = 1e18, Hi = -1e18;
		for (int32 I = -1; I <= 1; ++I) for (int32 J = -1; J <= 1; ++J)
		{
			const double Px = X + Ax.X * I * Hx + Ay.X * J * Hy, Py = Y + Ax.Y * I * Hx + Ay.Y * J * Hy;
			double Z = 0;
			if (!RDL34Down(P.Mesh, P.Xf, O + Q.RotateVector(FVector(Px, Py, 0)) + FVector(0, 0, P.H + 8.0), P.H + 6.0, Z)) return false;
			Lo = FMath::Min(Lo, Z); Hi = FMath::Max(Hi, Z);
			if (Hi - Lo > (bLoose ? 4.0 : 1.5)) return false;          // (a stand's old planks lie unevenly)
		}
		OutZ = Hi;
		return Hi > O.Z + P.H * 0.4;          // (not the shelf under the top, nor the floor through its frame)
	};
	const double Fx = FMath::Clamp(Size.X * 0.4, 3.0, 60.0), Fy = FMath::Clamp(Size.Y * 0.4, 3.0, 60.0);
	const double Sx = FMath::Min(Fx, 8.0), Sy = FMath::Min(Fy, 8.0);
	double Bx = La.X, By = La.Y, Bz = 0; bool bOk = Flat(La.X, La.Y, Sx, Sy, Bz);
	if (!bOk)
	{
		// ---- the nearest flat place on it with room for it: its whole foot first, its stand's then; off what was moved there already
		const uint32 Key = HashCombine(HashCombine(HashCombine(GetTypeHash(TObjectKey<UStaticMesh>(P.Mesh)), GetTypeHash(FIntPoint(FMath::RoundToInt(Fx * 4), FMath::RoundToInt(Fy * 4)))), GetTypeHash(FString(What))), HashCombine(GetTypeHash(FIntVector(FMath::RoundToInt(La.X * 2), FMath::RoundToInt(La.Y * 2), FMath::RoundToInt(FMath::RadiansToDegrees(Turn)))), HashCombine((uint32)P.Moved.Num(), GetTypeHash(FMath::RoundToInt(P.H * 2)))));
		static TMap<uint32, FVector> Known;          // (the same desk stands a hundred times: found once; Z the height over the piece's foot, below 0: none)
		auto Free = [&](double X, double Y, double R) { for (const FVector& M : P.Moved) if (FMath::Square(M.X - X) + FMath::Square(M.Y - Y) < FMath::Square(M.Z + R)) return false; return true; };
		if (const FVector* K = Known.Find(Key); K && (K->Z < 0 || Free(K->X, K->Y, FMath::Min(Sx, Sy)))) { bOk = K->Z >= 0; Bx = K->X; By = K->Y; Bz = O.Z + K->Z; }
		else
		{
			for (int32 Pass = 0; Pass < 2 && !bOk; ++Pass)
			{
				const double Hx = Pass ? Sx : Fx, Hy = Pass ? Sy : Fy; double Best = 1e18;
				for (double X = P.Lo.X + 4; X <= P.Hi.X - 4; X += 5.0) for (double Y = P.Lo.Y + 4; Y <= P.Hi.Y - 4; Y += 5.0)
				{
					const double D = FMath::Square(X - La.X) + FMath::Square(Y - La.Y);
					if (D >= Best) continue;
					double Z = 0;
					if (Free(X, Y, FMath::Min(Hx, Hy)) && Flat(X, Y, Hx, Hy, Z)) { Best = D; Bx = X; By = Y; Bz = Z; bOk = true; }
				}
			}
			Known.Add(Key, FVector(Bx, By, bOk ? Bz - O.Z : -1.0));
		}
	}
	if (!bOk)
	{
		// ---- no flat place on it at all (a plinth with a moulded top, a planter's earth): where it was laid, on the highest of what is under it
		int32 Met = 0; double Hi = -1e18;
		for (int32 I = -1; I <= 1; ++I) for (int32 J = -1; J <= 1; ++J)
		{
			double Z = 0;
			if (RDL34Down(P.Mesh, P.Xf, O + Q.RotateVector(FVector(La.X + Ax.X * I * Sx + Ay.X * J * Sy, La.Y + Ax.Y * I * Sx + Ay.Y * J * Sy, 0)) + FVector(0, 0, P.H + 8.0), P.H + 6.0, Z) && Z > O.Z + P.H * 0.4) { ++Met; Hi = FMath::Max(Hi, Z); }
		}
		if (Met >= 3) { bOk = true; Bx = La.X; By = La.Y; Bz = Hi; }
	}
	if (!bOk)
	{
		bGone = true; bLast = false; LastFrom = At; ++Left;
		UE_LOG(LogRDList34b, Log, TEXT("RDREST34 no flat place for %s on %s (%.0f x %.0f): left out"), What, *P.Mesh->GetName(), P.Hi.X - P.Lo.X, P.Hi.Y - P.Lo.Y);
		return 2;
	}
	const FVector To = O + Q.RotateVector(FVector(Bx, By, 0)), New(To.X, To.Y, Bz);
	P.Moved.Add(FVector(Bx, By, FMath::Min(Fx, Fy)));
	bLast = true; LastFrom = At; LastDelta = FVector::ZeroVector;
	if ((New - At).Size() < 1.0) return 1;          // (it was right)
	LastDelta = New - At; T.SetLocation(New); ++Set_;
	return 1;
}

FVector FRDRest34::Follow(const FVector& P) const
{
	// (a flame, a light or a glow laid over the thing just set down)
	return bLast && FVector::DistSquared2D(P, LastFrom) < 25.0 && P.Z > LastFrom.Z - 1.0 && P.Z < LastFrom.Z + 160.0 ? P + LastDelta : P;
}

bool ARDSection::PcOnFloor34(FName Name, const FVector& At, const FVector& Fw, const FVector& Rt, float HalfD, float HalfW, float Yaw)
{
	const FRDPiece* P = Pc(Name);
	if (!P) return false;
	// (at the desk's ends, the keeper's side of its middle, 2 cm off it; else behind it at the ends)
	const float Hx = (float)P->Size.X * 0.5f, Hy = (float)P->Size.Y * 0.5f;
	for (const FVector2D& O : { FVector2D(-HalfD + Hx, HalfW + Hy + 2.f), FVector2D(-HalfD + Hx, -HalfW - Hy - 2.f), FVector2D(-HalfD - Hx - 2.f, HalfW - Hy), FVector2D(-HalfD - Hx - 2.f, -HalfW + Hy) })
	{
		const FVector Q = At + Fw * O.X + Rt * O.Y;
		if (FootFree(Q, Yaw, FVector2D(Hx * 2.f, Hy * 2.f), false)) return AddPiece(Name, FTransform(FRotator(0.f, Yaw, 0.f), Q));
	}
	UE_LOG(LogRDList34b, Log, TEXT("RDREST34 no floor for %s by its desk: left out"), *Name.ToString());
	return false;
}

// ------------------------------------------------------------------------------------------------ the check
TArray<FString> ARDDungeonGenerator::GetRests34(float TolCm, int32 MaxLines) const
{
	TArray<FString> Out, Excuse; CVarRDRest34Excuse.GetValueOnGameThread().ParseIntoArray(Excuse, TEXT(","), true);
	TArray<FString> Ground; CVarRDRest34Ground.GetValueOnGameThread().ParseIntoArray(Ground, TEXT(","), true); TMap<const UStaticMesh*, bool> IsGround;
	auto OfGround = [&](const UStaticMesh* M) { if (const bool* K = IsGround.Find(M)) return *K; const FString Nm = M->GetName(); return IsGround.Add(M, Ground.ContainsByPredicate([&](const FString& E) { return Nm.Contains(E); })); };
	struct FNode { FBox Box; FTransform X; const UStaticMesh* M; const UStaticMeshComponent* C; bool bLand; };
	TArray<FNode> N; TMap<FIntPoint, TArray<int32>> G;
	auto Cell = [](double X, double Y) { return FIntPoint(FMath::FloorToInt32(X / 300.0), FMath::FloorToInt32(Y / 300.0)); };
	auto Take = [&](const AActor* A)
	{
		if (!A) return;
		TInlineComponentArray<UStaticMeshComponent*> Cs(A);
		for (const UStaticMeshComponent* C : Cs)
		{
			const UStaticMesh* M = C ? C->GetStaticMesh() : nullptr;
			if (!M || !C->IsVisible() || C->bHiddenInGame) continue;
			if (const ARDWildChunk* Wc = Cast<ARDWildChunk>(A))
				if (auto Same = [C](const TObjectPtr<UHierarchicalInstancedStaticMeshComponent>& X) { return X.Get() == C; }; Wc->Foliage.ContainsByPredicate(Same) || Wc->NearFoliage.ContainsByPredicate(Same)) continue;          // (plants, branches and bones strewn over the land)
			auto Add = [&](const FTransform& X)
			{
				if (X.GetScale3D().GetAbsMin() < 1e-3) return;
				const FBox B = M->GetBoundingBox().TransformBy(X); const FVector S = B.GetSize();
				if (S.X > 900 || S.Y > 900 || S.Z < 2.0 || S.Z > 260) return;          // (neither a thing nor a piece of furniture)
				const int32 I = N.Add({ B, X, M, C, A->IsA<ARDWildChunk>() });
				for (int32 Cx = Cell(B.Min.X, 0).X; Cx <= Cell(B.Max.X, 0).X; ++Cx) for (int32 Cy = Cell(0, B.Min.Y).Y; Cy <= Cell(0, B.Max.Y).Y; ++Cy) G.FindOrAdd(FIntPoint(Cx, Cy)).Add(I);
			};
			if (const UInstancedStaticMeshComponent* Im = Cast<UInstancedStaticMeshComponent>(C)) { for (int32 K = 0; K < Im->GetInstanceCount(); ++K) { FTransform X; if (Im->GetInstanceTransform(K, X, true)) Add(X); } }
			else Add(C->GetComponentTransform());
		}
	};
	for (const auto& Kv : Sections) Take(Kv.Value);
	Take(Clutter26.Get()); if (bTower24) Take(this);
	if (const UWorld* W = GetWorld()) for (TActorIterator<ARDWildChunk> It(W); It; ++It) Take(*It);          // (the wilds' houses and camps)
	int32 Pairs = 0, Floats = 0, Sunk = 0, NoFaces = 0; TMap<FString, int32> By, None;
	for (int32 I = 0; I < N.Num(); ++I)
	{
		const FNode& T = N[I]; const FVector S = T.Box.GetSize(), Ct = T.Box.GetCenter(); const double Foot = T.Box.Min.Z;
		if (FMath::Max3(S.X, S.Y, S.Z) > 160.0) continue;
		const FString Mn = T.M->GetName(); bool bEx = false; for (const FString& E : Excuse) if (Mn.Contains(E)) { bEx = true; break; }
		if (bEx || (bTower24 && Mn == TEXT("Cube"))) continue;          // (a tower's cubes are its building: a lintel over a partition)
		const TArray<int32>* L = G.Find(Cell(Ct.X, Ct.Y)); if (!L) continue;
		// (the piece it is on: over it, larger than it, 20 to 220 cm high, its foot in the piece's upper part or at its top)
		int32 On = -1;
		for (const int32 J : *L)
		{
			if (J == I) continue;
			const FNode& P = N[J]; const FVector Ps = P.Box.GetSize();
			if (Ps.Z < 20 || Ps.Z > 220 || Ps.X * Ps.Y < S.X * S.Y * 1.3 || Ct.X < P.Box.Min.X || Ct.X > P.Box.Max.X || Ct.Y < P.Box.Min.Y || Ct.Y > P.Box.Max.Y) continue;
			if (Foot < P.Box.Min.Z + Ps.Z * 0.35 || Foot > P.Box.Max.Z + 5.0) continue;
			if ((On < 0 || Ps.X * Ps.Y < N[On].Box.GetSize().X * N[On].Box.GetSize().Y) && !OfGround(P.M)) On = J;
		}
		if (On < 0) continue;
		if (N[On].M->GetName().Contains(TEXT("Wardrobe")) && Foot < N[On].Box.Max.Z - 3.0) continue;          // (a weapon hung on the wall behind a wardrobe is no thing standing on it)
		if (!RDL34HasFaces(N[On].M)) { ++NoFaces; None.FindOrAdd(Mn + TEXT(" on ") + N[On].M->GetName())++; continue; }
		++Pairs;
		// (the highest face of anything under five points of its foot; and its own body against a face over its foot)
		double Best = -1e18, Over = -1e18;
		const double Rx = FMath::Min(S.X * 0.3, 10.0), Ry = FMath::Min(S.Y * 0.3, 10.0);
		for (int32 K = 0; K < 5; ++K)
		{
			const FVector Pt(Ct.X + (K == 1 ? Rx : K == 2 ? -Rx : 0), Ct.Y + (K == 3 ? Ry : K == 4 ? -Ry : 0), 0);
			for (const int32 J : *L)
			{
				if (J == I || N[J].Box.Max.Z < Foot - 200 || N[J].Box.Min.Z > Foot + 3) continue;
				if (Pt.X < N[J].Box.Min.X || Pt.X > N[J].Box.Max.X || Pt.Y < N[J].Box.Min.Y || Pt.Y > N[J].Box.Max.Y) continue;
				double Z = 0;
				if (RDL34Down(N[J].M, N[J].X, FVector(Pt.X, Pt.Y, Foot + 3.0), 200.0, Z)) Best = FMath::Max(Best, Z);
				if (J == On && K == 0 && RDL34Down(N[J].M, N[J].X, FVector(Pt.X, Pt.Y, Foot + S.Z * 0.6), S.Z * 0.6 - 3.0, Z)) Over = FMath::Max(Over, Z);
			}
		}
		// (out in the wilds the land carries it too)
		if (T.bLand && Foot - Best > TolCm) if (const double Lz = WildGroundZ(Ct); Lz > Foot - 200.0) Best = FMath::Max(Best, Lz);
		// (no face under its foot, but its piece's own over it: it lies in the piece, not over nothing. In a heap of hay or rubble that is how it lies)
		if (double Z = 0; Foot - Best > 200.0 && RDL34Down(N[On].M, N[On].X, FVector(Ct.X, Ct.Y, N[On].Box.Max.Z + 5.0), N[On].Box.Max.Z + 5.0 - Foot, Z))
		{
			if (const FString Pn = N[On].M->GetName(); Pn.Contains(TEXT("Hay")) || Pn.Contains(TEXT("Rubble"))) continue;
			Best = Foot; Over = FMath::Max(Over, Z);
		}
		// (a floor of uneven stones: what stands there rests on the high ones round its foot, up to 6 cm over the low one under its middle, and a column's base is set in among them)
		const bool bStones = N[On].M->GetName().Contains(TEXT("Floor"));
		// (a broad thing over a hollow of the floor (an anvil on a drain) stands on the hollow's rim)
		if (bStones && Foot - Best > 5.0)
			for (int32 K = 0; K < 4; ++K)
			{
				const FVector Pt(Ct.X + S.X * (K & 1 ? 0.4 : -0.4), Ct.Y + S.Y * (K & 2 ? 0.4 : -0.4), Foot + 3.0); double Z = 0;
				for (const int32 J : *L) if (J != I && RDL34Down(N[J].M, N[J].X, Pt, 200.0, Z)) Best = FMath::Max(Best, Z);
			}
		const double Gap = Foot - Best; const bool bSunk = Over > Foot + (bStones ? FMath::Max(TolCm, 12.f) : TolCm);
		if (Gap <= (bStones ? FMath::Max(TolCm, 6.f) : TolCm) && !bSunk) continue;
		(bSunk ? Sunk : Floats)++;
		By.FindOrAdd(Mn + TEXT(" on ") + N[On].M->GetName())++;
		if (Out.Num() < MaxLines)
			Out.Add(FString::Printf(TEXT("%s|%s|%s|%.1f|%.0f|%.0f|%.0f|%s"), bSunk ? TEXT("sunk") : TEXT("float"), *Mn, *N[On].M->GetName(), bSunk ? Over - Foot : FMath::Min(Gap, 999.0), Ct.X, Ct.Y, Foot, *T.C->GetName()));
	}
	By.ValueSort(TGreater<int32>());
	int32 K = 0; for (const auto& Kv : By) { if (K++ >= 40) break; Out.Add(FString::Printf(TEXT("by|%s|%d"), *Kv.Key, Kv.Value)); }
	None.ValueSort(TGreater<int32>()); K = 0; for (const auto& Kv : None) { if (K++ >= 20) break; Out.Add(FString::Printf(TEXT("none|%s|%d"), *Kv.Key, Kv.Value)); }
	int32 Lost = TowerRest34.Left; for (const auto& Kv : Sections) if (Kv.Value) Lost += Kv.Value->GetRestLeft34();
	int32 Moved = TowerRest34.Set_; for (const auto& Kv : Sections) if (Kv.Value) Moved += Kv.Value->GetRestSet34();
	Out.Insert(FString::Printf(TEXT("sum|%d|%d|%d|%d|%d|%d|%d"), N.Num(), Pairs, Floats, Sunk, NoFaces, Moved, Lost), 0);
	UE_LOG(LogRDList34b, Log, TEXT("RDREST34 %s: %d things on furniture, %d floating, %d sunk, %d on pieces without faces, %d set down by the rule"), *TownName, Pairs, Floats, Sunk, NoFaces, Moved);
	return Out;
}
