// The user's list of 2026-12-24 (docs/improvements31.txt; the plan docs/improvements31_plan.md), PR 3: "in the volcanoes biome, there are still
// floating and moving bushes, and the dead trees are still moving at the same time with the same speed, and often in the same direction and
// motion. fix the floating bushes and vary the movement of the dead trees to at least 30 different combinations of speed, timing, direction and
// when they move".
//   - Moving: lists 29 and 30 named the masters whose plants bob (rd.Float29Masters, rd.Float30Masters). 983 plants reads the graph of every
//     material the three volcanic biomes' low plants wear (SourceArt/list31/plants31.json's "graphs") and writes the bases whose offset is not
//     held at the plant's foot into the generator's WildBobBases31; RDBobBase31 joins them to the same rule (RDFloat30BaseBobs), so their plants
//     are drawn without their offset and 977's wind does not give it back.
//   - Floating: a low plant stood by its middle alone: an aligned clump lay on the normal of the grid's nearest vertex, a bush upright was sunk
//     by its box's radius. A plant marked by the stage (FRDWildFoliage::bClump31) has its low outline (Foot31, read off its mesh) held to the
//     drawn triangles: a lying one laid on the plane fitted to the ground under its outline, then any sunk until its foot's plane is nowhere
//     over the ground there; one that would then be buried by more than half its height is not laid. Every plant takes its draws as before, so
//     no other plant moves. A bobbing base stands still at any height, so its foot is its mesh's.
//   - The dead trees: PureNature_Volcano's MM_BK_VegetationTrunk sways every tree by one clock (its MF_TreeSway). 983 plants' copy of it lerps
//     by MPC_RD_Wind's DeadTrees31 (this file sets it from rd.DeadTrees31, at once when it changes) from that sway to a Custom node of our own,
//     whose numbers come from the tree's place: speed, phase, bearing, strength, how long it moves and how long it rests, on its own clock.
//     PerInstanceRandom is not used for them: a component draws a new seed for it each time it is made (FMath::Rand), so a tree would move
//     otherwise each time she came back, and nothing outside the shader could say what it does; its place is as much its own. RDL31bTreeAt is
//     the node's rule in C++: the two must be changed together (plants31.py's DEAD_HLSL).
#include "RD/RDList31b.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDWildChunkData.h"
#include "ProceduralMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "UObject/ObjectKey.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpression.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include <atomic>
#if WITH_EDITOR
#include "MeshDescription.h"
#include "StaticMeshResources.h"
#include "Materials/MaterialExpressionGetMaterialAttributes.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionSetMaterialAttributes.h"
#include "Materials/MaterialExpressionSubstrate.h"
#endif
DEFINE_LOG_CATEGORY_STATIC(LogRDList31b, Log, All);

static TAutoConsoleVariable<int32> CVarRDClump31(TEXT("rd.Clump31"), 1,
	TEXT("The list of 2026-12-24, PR 3: 1 = the volcanic biomes' low plants held to the drawn ground by their outline (one buried by more than half its height not laid) and the bases 983 plants found bobbing drawn without their offset; 0 = as before. Chunks made after the change"));
static TAutoConsoleVariable<int32> CVarRDDeadTrees31(TEXT("rd.DeadTrees31"), 1,
	TEXT("The list of 2026-12-24, PR 3: 1 = each dead tree of the volcanic biomes sways by a speed, timing, direction, strength and rests of its own; 0 = the pack's one sway for them all. At once"));

// ================================================================================================ the bases that bob
namespace
{
	// (the names the generator holds, for RDList30b.cpp's rule, which has no generator; the game thread's)
	TArray<FString> GRDL31bBases;
	TSet<TObjectKey<UStaticMesh>> GRDL31bMeshes;
	TWeakObjectPtr<const ARDDungeonGenerator> GRDL31bBasesOf;

	std::atomic<int32> GRDL31bAsked{ 0 }, GRDL31bSunk{ 0 }, GRDL31bTurned{ 0 }, GRDL31bRefused{ 0 };

	/** the generator's scalar for the dead trees, from the switch */
	void RDL31bSetTrees(UObject* Ctx, UMaterialParameterCollection* Mpc)
	{
		if (!Ctx || !Mpc || !Mpc->GetScalarParameterByName(TEXT("DeadTrees31"))) return;
		UKismetMaterialLibrary::SetScalarParameterValue(Ctx, Mpc, TEXT("DeadTrees31"), CVarRDDeadTrees31.GetValueOnGameThread() != 0 ? 1.f : 0.f);
	}

	void RDL31bTreesChanged(IConsoleVariable*)
	{
		if (!GEngine) return;
		for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
		{
			UWorld* W = Ctx.World();
			if (!W || !W->IsGameWorld()) continue;
			for (TActorIterator<ARDDungeonGenerator> It(W); It; ++It) RDL31bSetTrees(*It, It->WindCollection);
		}
	}

	struct FRDL31bHook
	{
		FRDL31bHook() { CVarRDDeadTrees31->SetOnChangedCallback(FConsoleVariableDelegate::CreateStatic(&RDL31bTreesChanged)); }
	};
	FRDL31bHook GRDL31bHook;
}

/** RDList28f.cpp's ApplyWildWind28 calls it (four times a second, and as the switch changes): a collection without the scalar is left */
void RDDeadTrees31(UObject* Ctx, UMaterialParameterCollection* Mpc) { RDL31bSetTrees(Ctx, Mpc); }

/** RDList30b.cpp's RDFloat30BaseBobs asks it: a base 983 plants found bobbing, or 977 blend's copy of one (never 977 wind's, held at the foot) */
bool RDBobBase31(const FString& BaseName)
{
	if (CVarRDClump31.GetValueOnGameThread() == 0 || BaseName.IsEmpty()) return false;
	for (const FString& N : GRDL31bBases)
	{
		if (N.IsEmpty()) continue;
		if (BaseName.Equals(N, ESearchCase::IgnoreCase)) return true;
		if (BaseName.StartsWith(TEXT("M28B_")) && !BaseName.Contains(TEXT("M28W_")) && BaseName.Contains(TEXT("_") + N + TEXT("_"), ESearchCase::IgnoreCase)) return true;
	}
	return false;
}

/** RDList29b.cpp's rule and RDList30b.cpp's RDFloat30Keep ask it: a low plant's mesh 983 plants found lifted by its pack's own offset */
bool RDBobMesh31(const UStaticMesh* M)
{
	return M && CVarRDClump31.GetValueOnGameThread() != 0 && GRDL31bMeshes.Contains(TObjectKey<UStaticMesh>(M));
}

void ARDDungeonGenerator::SyncBob31() const
{
	// (another generator's names (another level, another play) are not this one's)
	if (GRDL31bBasesOf.Get() == this && GRDL31bBases.Num() == WildBobBases31.Num()) return;
	GRDL31bBases = WildBobBases31; GRDL31bBasesOf = this;
	GRDL31bMeshes.Reset();
	for (const TObjectPtr<UStaticMesh>& M : WildBobMeshes31) if (M) GRDL31bMeshes.Add(TObjectKey<UStaticMesh>(M.Get()));
}

// ================================================================================================ the clumps on the drawn ground
int32 RDWildClump31Switch() { return CVarRDClump31.GetValueOnAnyThread() != 0 ? 1 : 0; }

namespace
{
	/** the height (cm) of the ground a chunk draws at a point of it (cm from its corner): its grid with one vertex round it (vertex (i, j) at
	 *  Z[(i + 1) * Nb + (j + 1)]), each quad split from (i + 1, j) to (i, j + 1) */
	float RDL31bGround(const TArray<float>& Z, int32 Nb, double StCm, double X, double Y)
	{
		const double Gx = X / StCm, Gy = Y / StCm;
		const int32 I = FMath::Clamp(FMath::FloorToInt32(Gx), -1, Nb - 3), J = FMath::Clamp(FMath::FloorToInt32(Gy), -1, Nb - 3);
		const float Fx = (float)FMath::Clamp(Gx - I, 0.0, 1.0), Fy = (float)FMath::Clamp(Gy - J, 0.0, 1.0);
		const float Z00 = Z[(I + 1) * Nb + J + 1], Z10 = Z[(I + 2) * Nb + J + 1], Z01 = Z[(I + 1) * Nb + J + 2], Z11 = Z[(I + 2) * Nb + J + 2];
		return Fx + Fy <= 1.f ? Z00 + (Z10 - Z00) * Fx + (Z01 - Z00) * Fy : Z11 + (Z01 - Z11) * (1.f - Fx) + (Z10 - Z11) * (1.f - Fy);
	}

	/** the height of a plant's foot's plane in its mesh (cm at scale 1): its lowest point, or its pivot where the mesh reaches under it (a
	 *  root, a mesh hung by its middle: what is under the pivot is meant to be in the ground) */
	float RDL31bBase(const TArray<FVector>& Foot)
	{
		double Lo = 1e9;
		for (const FVector& P : Foot) Lo = FMath::Min(Lo, P.Z);
		return Foot.Num() > 0 ? (float)FMath::Max(Lo, 0.0) : 0.f;
	}
}

bool RDWildClump31(const FRDWildFoliage& F, float Sc, const TArray<float>& Z, int32 Nb, double StM, FQuat& Rq, FVector& Loc)
{
	if (!F.bClump31 || F.Foot31.Num() < 3 || F.NearWater < 0.f || Nb < 3 || Z.Num() < Nb * Nb) return true;
	const double StCm = StM * 100.0;
	const float Base = RDL31bBase(F.Foot31);
	const int32 N = F.Foot31.Num();
	GRDL31bAsked.fetch_add(1, std::memory_order_relaxed);
	auto At = [&](int32 K) { const FVector& P = F.Foot31[K]; return Loc + Rq.RotateVector(FVector(P.X, P.Y, Base) * (double)Sc); };
	// (a plant that lies along the ground: on the plane fitted to the ground under its outline, not on the grid's nearest vertex's normal)
	if (F.bAlign || RDScrub18Align(F))
	{
		double Mx = 0.0, My = 0.0, Mz = 0.0;
		TArray<FVector, TInlineAllocator<24>> G;
		for (int32 K = 0; K < N; ++K)
		{
			const FVector P = At(K);
			G.Add(FVector(P.X, P.Y, RDL31bGround(Z, Nb, StCm, P.X, P.Y)));
			Mx += G[K].X; My += G[K].Y; Mz += G[K].Z;
		}
		Mx /= N; My /= N; Mz /= N;
		double Sxx = 0.0, Sxy = 0.0, Syy = 0.0, Sxz = 0.0, Syz = 0.0;
		for (const FVector& P : G)
		{
			const double X = P.X - Mx, Y = P.Y - My, H = P.Z - Mz;
			Sxx += X * X; Sxy += X * Y; Syy += Y * Y; Sxz += X * H; Syz += Y * H;
		}
		const double Det = Sxx * Syy - Sxy * Sxy;
		// (an outline on one line fits no plane; a plane steeper than 45 degrees is no ground a plant stands on: left on its normal)
		if (Det > 1e-3 * FMath::Square(Sxx + Syy) && Sxx + Syy > 1.0)
		{
			const double A = (Sxz * Syy - Syz * Sxy) / Det, B = (Syz * Sxx - Sxz * Sxy) / Det;
			if (A * A + B * B <= 1.0)
			{
				const FVector Nf = FVector(-A, -B, 1.0).GetSafeNormal();
				Rq = (FQuat::FindBetweenNormals(Rq.GetUpVector(), Nf) * Rq).GetNormalized();
				GRDL31bTurned.fetch_add(1, std::memory_order_relaxed);
			}
		}
	}
	// (sunk until its foot's plane is nowhere over the ground: its own sink and list 18's are already in Loc, so only what they left)
	double Gap = -1e9, Bury = 0.0;
	for (int32 K = 0; K < N; ++K)
	{
		const FVector P = At(K);
		const double H = P.Z - RDL31bGround(Z, Nb, StCm, P.X, P.Y);
		Gap = FMath::Max(Gap, H); Bury -= H;
	}
	const double Down = Gap > 0.0 ? Gap + 1.0 : 0.0;
	Bury = Bury / N + Down;
	if (F.Height18 > 0.f && Bury > 0.5 * F.Height18 * Sc)
	{
		GRDL31bRefused.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	if (Down > 0.0) { Loc.Z -= Down; GRDL31bSunk.fetch_add(1, std::memory_order_relaxed); }
	return true;
}

// ================================================================================================ the dead trees' rule
namespace
{
	struct FRDL31bTree { float Speed = 1.f, Phase = 0.f, Bearing = 0.f, Strength = 1.f, Move = 3.f, Rest = 2.f, Off = 0.f; };

	/** plants31.py's DEAD_HLSL, the numbers of a tree at (X, Y) world cm (as floats, as the shader has them; a tree on the line between two
	 *  half-metre squares can fall in the other here than there) */
	FRDL31bTree RDL31bTreeAt(double X, double Y)
	{
		const int32 Cx = FMath::FloorToInt32((float)X / 50.f), Cy = FMath::FloorToInt32((float)Y / 50.f);
		uint32 H = ((uint32)Cx * 73856093u) ^ ((uint32)Cy * 19349663u);
		H ^= H >> 16; H *= 0x45d9f3bu; H ^= H >> 16;
		float R[7];
		for (int32 K = 0; K < 7; ++K)
		{
			H = H * 747796405u + 2891336453u;
			uint32 W = ((H >> ((H >> 28) + 4u)) ^ H) * 277803737u;
			W = (W >> 22) ^ W;
			R[K] = (float)(W >> 8) / 16777216.f;
		}
		FRDL31bTree T;
		T.Speed = 0.4f + 1.4f * R[0]; T.Phase = 6.2832f * R[1]; T.Bearing = 6.2832f * R[2]; T.Strength = 0.55f + 0.9f * R[3];
		T.Move = 3.f + 9.f * R[4]; T.Rest = 2.f + 13.f * R[5]; T.Off = R[6] * (T.Move + T.Rest);
		return T;
	}

	/** which combination: speed in 4 bins, the phase in 4, the bearing in 8, the time it moves in 3 and rests in 3 (1152 there are) */
	int32 RDL31bCode(const FRDL31bTree& T)
	{
		auto Bin = [](float V, float Lo, float Hi, int32 N) { return FMath::Clamp((int32)((V - Lo) / (Hi - Lo) * N), 0, N - 1); };
		return (((Bin(T.Speed, 0.4f, 1.8f, 4) * 4 + Bin(T.Phase, 0.f, 6.2832f, 4)) * 8 + Bin(T.Bearing, 0.f, 6.2832f, 8)) * 3 + Bin(T.Move, 3.f, 12.f, 3)) * 3 + Bin(T.Rest, 2.f, 15.f, 3);
	}

	FString RDL31bTreeLine(const FRDL31bTree& T)
	{
		return FString::Printf(TEXT("%.3f|%.3f|%.1f|%.3f|%.2f|%.2f|%.2f|%d"), T.Speed, T.Phase, FMath::RadiansToDegrees(T.Bearing), T.Strength, T.Move, T.Rest, T.Off, RDL31bCode(T));
	}
}

FString URDPlants31::DeadTreeRule31(double X, double Y) { return RDL31bTreeLine(RDL31bTreeAt(X, Y)); }

// ================================================================================================ the tests' readings
FString ARDDungeonGenerator::GetPlants31Info(bool bReset)
{
	float Mpc = -1.f;
	if (WindCollection && WindCollection->GetScalarParameterByName(TEXT("DeadTrees31")))
		Mpc = UKismetMaterialLibrary::GetScalarParameterValue(this, WindCollection, TEXT("DeadTrees31"));
	int32 Marked = 0;
	for (const FRDWildBiome& B : WildBiomes) for (const FRDWildFoliage& F : B.Foliage) if (F.bClump31) ++Marked;
	const FString Out = FString::Printf(TEXT("%d|%d|%.1f|%d|%d|%d|%d|%d|%d|%s"), RDWildClump31Switch(), CVarRDDeadTrees31.GetValueOnGameThread(), Mpc, Marked, WildDeadTreeMats31.Num(),
		GRDL31bAsked.load(), GRDL31bTurned.load(), GRDL31bSunk.load(), GRDL31bRefused.load(), *FString::Join(WildBobBases31, TEXT(",")));
	if (bReset) { GRDL31bAsked = 0; GRDL31bTurned = 0; GRDL31bSunk = 0; GRDL31bRefused = 0; }
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetClumps31Lines(float MaxM, int32 Worst) const
{
	TArray<FString> Out;
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!P || !IsWildReady()) return Out;
	const FVector At = P->GetActorLocation();
	const int32 Nv = FMath::RoundToInt(WildChunkM / WildStepM) + 1;
	const double StCm = WildStepM * 100.0;
	TMap<const UStaticMesh*, const FRDWildFoliage*> Of;
	for (const FRDWildBiome& B : WildBiomes) for (const FRDWildFoliage& F : B.Foliage) if (F.Mesh && F.bClump31 && !Of.Contains(F.Mesh)) Of.Add(F.Mesh, &F);
	struct FAcc { FString Kind, Base; TArray<float> Edge; float Whole = -1e9f; int32 Over5 = 0, Over10 = 0, Whole2 = 0, Buried = 0, Wpo = 0; };
	TMap<FString, FAcc> By;
	struct FBad { float E; FString Line; };
	TArray<FBad> Bad;
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		// (the ground as it is drawn: only where every vertex of the 2 m grid is, near her)
		if (!IsValid(C) || C->bMaking || !C->Ground || C->DrawEvery16 > 1) continue;
		const FProcMeshSection* S = C->Ground->GetProcMeshSection(0);
		if (!S || S->ProcVertexBuffer.Num() < Nv * Nv) continue;
		const FVector O = C->GetActorLocation();
		auto Drawn = [&](double X, double Y, float& Z) -> bool
		{
			if (X < 0.0 || Y < 0.0 || X > (Nv - 1) * StCm || Y > (Nv - 1) * StCm) return false;
			const int32 I = FMath::Clamp(FMath::FloorToInt32(X / StCm), 0, Nv - 2), J = FMath::Clamp(FMath::FloorToInt32(Y / StCm), 0, Nv - 2);
			const double Fx = X / StCm - I, Fy = Y / StCm - J;
			auto V = [&](int32 A, int32 B) { return S->ProcVertexBuffer[A * Nv + B].Position.Z; };
			const double Z00 = V(I, J), Z10 = V(I + 1, J), Z01 = V(I, J + 1), Z11 = V(I + 1, J + 1);
			Z = (float)(Fx + Fy <= 1.0 ? Z00 + (Z10 - Z00) * Fx + (Z01 - Z00) * Fy : Z11 + (Z01 - Z11) * (1.0 - Fx) + (Z10 - Z11) * (1.0 - Fy));
			return true;
		};
		for (int32 Set = 0; Set < 2; ++Set)
			for (const UHierarchicalInstancedStaticMeshComponent* H : (Set == 0 ? C->Foliage : C->NearFoliage))
			{
				if (!H || !H->GetStaticMesh()) continue;
				const FRDWildFoliage* const* Fp = Of.Find(H->GetStaticMesh());
				if (!Fp || (*Fp)->Foot31.Num() < 3) continue;
				const FRDWildFoliage& F = **Fp;
				const float Base = RDL31bBase(F.Foot31), Hm = (float)H->GetStaticMesh()->GetBoundingBox().GetSize().Z;
				for (int32 I = 0; I < H->GetInstanceCount(); ++I)
				{
					FTransform X;
					if (!H->GetInstanceTransform(I, X, true) || FVector::Dist2D(X.GetLocation(), At) > MaxM * 100.0) continue;
					// (its foot's plane at its outline: the highest over the ground (the downhill edge hanging); its real lowest vertices: the
					// nearest of them to the ground (over it: the whole plant in the air))
					float Edge = -1e9f, Near = 1e9f, Sum = 0.f; int32 N = 0;
					for (const FVector& Pt : F.Foot31)
					{
						const FVector Wp = X.TransformPosition(FVector(Pt.X, Pt.Y, Base)) - O, Wv = X.TransformPosition(Pt) - O;
						float Zp, Zv;
						if (!Drawn(Wp.X, Wp.Y, Zp) || !Drawn(Wv.X, Wv.Y, Zv)) continue;
						Edge = FMath::Max(Edge, (float)Wp.Z - Zp); Near = FMath::Min(Near, (float)Wv.Z - Zv); Sum += Zp - (float)Wp.Z; ++N;
					}
					if (N < 3) continue;
					FAcc& A = By.FindOrAdd(H->GetStaticMesh()->GetName());
					if (A.Kind.IsEmpty())
					{
						A.Kind = F.Kind;
						if (UMaterialInterface* M = H->GetMaterial(0)) if (const UMaterial* Bm = M->GetBaseMaterial()) A.Base = Bm->GetName();
					}
					A.Edge.Add(Edge); A.Whole = FMath::Max(A.Whole, Near);
					if (Edge > 5.f) ++A.Over5;
					if (Edge > 10.f) ++A.Over10;
					if (Near > 2.f) ++A.Whole2;
					if (Sum / N > 0.5f * Hm * (float)X.GetScale3D().Z + 2.f) ++A.Buried;
					if (H->bEvaluateWorldPositionOffset) ++A.Wpo;
					if (Worst > 0 && Edge > 2.f)
						Bad.Add({ Edge, FString::Printf(TEXT("w|%s|%.1f|%.1f|%.1f|%.1f|%.1f"), *H->GetStaticMesh()->GetName(), X.GetLocation().X, X.GetLocation().Y, X.GetLocation().Z, Edge, Near) });
				}
			}
	}
	for (auto& Kv : By)
	{
		FAcc& A = Kv.Value;
		A.Edge.Sort();
		Out.Add(FString::Printf(TEXT("m|%s|%s|%d|%.1f|%.1f|%d|%d|%.1f|%d|%d|%d|%s"), *Kv.Key, *A.Kind, A.Edge.Num(), A.Edge.Last(), A.Edge[FMath::Clamp(FMath::FloorToInt32(A.Edge.Num() * 0.95f), 0, A.Edge.Num() - 1)],
			A.Over5, A.Over10, A.Whole, A.Whole2, A.Buried, A.Wpo, *A.Base));
	}
	Bad.Sort([](const FBad& A, const FBad& B) { return A.E > B.E; });
	for (int32 I = 0; I < Bad.Num() && I < Worst; ++I) Out.Add(Bad[I].Line);
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetDeadTrees31Lines(float MaxM) const
{
	TArray<FString> Out;
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!P || WildDeadTreeMats31.Num() == 0) return Out;
	const FVector At = P->GetActorLocation();
	struct FTree { float M; FString Line; };
	TArray<FTree> Trees;
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C) || C->bMaking) continue;
		for (const UHierarchicalInstancedStaticMeshComponent* H : C->Foliage)
		{
			if (!H || !H->GetStaticMesh()) continue;
			bool bOurs = false;
			for (int32 S = 0; S < H->GetNumMaterials() && !bOurs; ++S) bOurs = WildDeadTreeMats31.Contains(H->GetMaterial(S));
			if (!bOurs) continue;
			const FBox Bx = H->GetStaticMesh()->GetBoundingBox();
			for (int32 I = 0; I < H->GetInstanceCount(); ++I)
			{
				FTransform X;
				if (!H->GetInstanceTransform(I, X, true)) continue;
				const FVector L = X.GetLocation();
				const float M = (float)FVector::Dist2D(L, At) / 100.f;
				if (M > MaxM) continue;
				Trees.Add({ M, FString::Printf(TEXT("%s|%.1f|%.1f|%.1f|%.1f|%.1f|%d|%d|%s"), *H->GetStaticMesh()->GetName(), L.X, L.Y, L.Z, L.Z + Bx.Max.Z * X.GetScale3D().Z, M,
					H->bEvaluateWorldPositionOffset ? 1 : 0, H->WorldPositionOffsetDisableDistance, *RDL31bTreeLine(RDL31bTreeAt(L.X, L.Y))) });
			}
		}
	}
	Trees.Sort([](const FTree& A, const FTree& B) { return A.M < B.M; });
	for (FTree& T : Trees) Out.Add(MoveTemp(T.Line));
	return Out;
}

// ================================================================================================ the stage's helpers
TArray<FVector> URDPlants31::FootPoints31(UStaticMesh* Mesh, float BandCm)
{
	TArray<FVector> Out;
#if WITH_EDITOR
	if (!Mesh || Mesh->GetNumSourceModels() == 0) return Out;
	FMeshDescription MD;
	if (!Mesh->CloneMeshDescription(0, MD) || MD.IsEmpty()) return Out;
	const FVector Bs = Mesh->GetSourceModel(0).BuildSettings.BuildScale3D;
	const auto Pos = MD.GetVertexPositions();
	TArray<FVector> Vs;
	double Lo = 1e18;
	for (const FVertexID V : MD.Vertices().GetElementIDs()) { const FVector P = FVector(Pos[V]) * Bs; Vs.Add(P); Lo = FMath::Min(Lo, P.Z); }
	FBox2D Bx(ForceInit); FVector Low = FVector::ZeroVector; double LowZ = 1e18;
	TArray<FVector> Band;
	for (const FVector& P : Vs)
		if (P.Z <= Lo + BandCm) { Band.Add(P); Bx += FVector2D(P.X, P.Y); if (P.Z < LowZ) { LowZ = P.Z; Low = P; } }
	if (Band.Num() < 3) return Out;
	const FVector2D Mid = Bx.GetCenter();
	constexpr int32 Ns = 12;
	int32 Far[Ns]; double FarD[Ns];
	for (int32 S = 0; S < Ns; ++S) { Far[S] = INDEX_NONE; FarD[S] = -1.0; }
	auto Sector = [&](const FVector& P) { return FMath::Clamp((int32)((FMath::Atan2(P.Y - Mid.Y, P.X - Mid.X) + UE_DOUBLE_PI) / (2.0 * UE_DOUBLE_PI) * Ns), 0, Ns - 1); };
	auto Dist = [&](const FVector& P) { return FVector2D::Distance(FVector2D(P.X, P.Y), Mid); };
	for (int32 K = 0; K < Band.Num(); ++K) { const int32 S = Sector(Band[K]); const double D = Dist(Band[K]); if (D > FarD[S]) { FarD[S] = D; Far[S] = K; } }
	int32 Half[Ns]; double HalfD[Ns];
	for (int32 S = 0; S < Ns; ++S) { Half[S] = INDEX_NONE; HalfD[S] = 1e18; }
	for (int32 K = 0; K < Band.Num(); ++K) { const int32 S = Sector(Band[K]); const double D = FMath::Abs(Dist(Band[K]) - 0.5 * FarD[S]); if (D < HalfD[S]) { HalfD[S] = D; Half[S] = K; } }
	Out.Add(Low);
	for (int32 S = 0; S < Ns; ++S) if (Far[S] != INDEX_NONE) Out.Add(Band[Far[S]]);
	for (int32 S = 0; S < Ns; S += 2) if (Half[S] != INDEX_NONE && Half[S] != Far[S]) Out.Add(Band[Half[S]]);
#endif
	return Out;
}

FString URDPlants31::FootColor31(UStaticMesh* Mesh, float BandCm)
{
#if WITH_EDITOR
	const FStaticMeshRenderData* Rd = Mesh ? Mesh->GetRenderData() : nullptr;
	if (!Rd || Rd->LODResources.Num() == 0) return TEXT("error|no render data");
	const FStaticMeshVertexBuffers& Vb = Rd->LODResources[0].VertexBuffers;
	const uint32 N = Vb.PositionVertexBuffer.GetNumVertices();
	if (N == 0 || !Vb.PositionVertexBuffer.GetVertexData()) return TEXT("error|no vertices on the CPU");
	// (a mesh without colours is drawn white: its every vertex takes the whole offset)
	if (Vb.ColorVertexBuffer.GetNumVertices() < N) return TEXT("0|1|1|1|1");
	float Lo = 1e18f;
	for (uint32 V = 0; V < N; ++V) Lo = FMath::Min(Lo, Vb.PositionVertexBuffer.VertexPosition(V).Z);
	double S[4] = { 0.0, 0.0, 0.0, 0.0 }; int32 C = 0;
	for (uint32 V = 0; V < N; ++V)
	{
		if (Vb.PositionVertexBuffer.VertexPosition(V).Z > Lo + BandCm) continue;
		const FColor K = Vb.ColorVertexBuffer.VertexColor(V);
		S[0] += K.R; S[1] += K.G; S[2] += K.B; S[3] += K.A; ++C;
	}
	const double D = 255.0 * FMath::Max(1, C);
	return FString::Printf(TEXT("1|%.3f|%.3f|%.3f|%.3f"), S[0] / D, S[1] / D, S[2] / D, S[3] / D);
#else
	return TEXT("error|editor only");
#endif
}

FString URDPlants31::LerpWpo31(UMaterial* Material, UMaterialExpression* New, UMaterialExpression* Alpha, UMaterialExpression* Lerp, UMaterialExpression* GetAttributes, UMaterialExpression* SetAttributes)
{
#if WITH_EDITOR
	UMaterialExpressionLinearInterpolate* L = Cast<UMaterialExpressionLinearInterpolate>(Lerp);
	if (!Material || !New || !Alpha || !L || !Material->GetEditorOnlyData()) return TEXT("error|a node missing");
	UMaterialEditorOnlyData* Ed = Material->GetEditorOnlyData();
	FString Was;
	if (Material->bUseMaterialAttributes)
	{
		UMaterialExpressionGetMaterialAttributes* Ga = Cast<UMaterialExpressionGetMaterialAttributes>(GetAttributes);
		UMaterialExpressionSetMaterialAttributes* Sa = Cast<UMaterialExpressionSetMaterialAttributes>(SetAttributes);
		FMaterialAttributesInput& Root = Ed->MaterialAttributes;
		UMaterialExpression* Old = Root.Expression;
		const int32 OldOut = Root.OutputIndex;
		if (!Ga || !Sa) return TEXT("error|no Get or Set Material Attributes node");
		if (!Old || Old == Sa) return TEXT("error|the root's attributes are empty or ours already");
		Ga->MaterialAttributes.Connect(OldOut, Old);
		const int32 WpoOut = Ga->CreateOrGetOutputAttribute(MP_WorldPositionOffset);
		if (WpoOut == INDEX_NONE) return TEXT("error|no offset read from the attributes");
		L->A.Connect(WpoOut, Ga); L->B.Connect(0, New); L->Alpha.Connect(0, Alpha);
		if (Sa->Inputs.Num() == 0) Sa->Inputs.Add(FMaterialAttributesInput());
		Sa->Inputs[0].Connect(OldOut, Old);
		if (!Sa->ConnectInputAttribute(MP_WorldPositionOffset, L, 0)) return TEXT("error|the offset not set into the attributes");
		Root.Connect(0, Sa);
		// (Substrate's conversion of the attributes reads them where they were before: given ours, as RDList28l.cpp)
		if (Ed->FrontMaterial.IsConnected())
			if (UMaterialExpressionSubstrateConvertMaterialAttributes* Cv = Cast<UMaterialExpressionSubstrateConvertMaterialAttributes>(Ed->FrontMaterial.Expression))
				Cv->MaterialAttributes.Connect(0, Sa);
		Was = Old->GetName();
	}
	else
	{
		FVectorMaterialInput& Root = Ed->WorldPositionOffset;
		if (!Root.Expression) return TEXT("error|no offset on the root");
		if (Root.Expression == L) return TEXT("error|ours already");
		Was = Root.Expression->GetName();
		L->A.Expression = Root.Expression; L->A.OutputIndex = Root.OutputIndex;
		L->A.Mask = Root.Mask; L->A.MaskR = Root.MaskR; L->A.MaskG = Root.MaskG; L->A.MaskB = Root.MaskB; L->A.MaskA = Root.MaskA;
		L->B.Connect(0, New); L->Alpha.Connect(0, Alpha);
		Root.Connect(0, L);
	}
	Material->MarkPackageDirty();
	UE_LOG(LogRDList31b, Log, TEXT("RDL31b %s: its offset (%s) lerped to %s"), *Material->GetName(), *Was, *New->GetName());
	return FString();
#else
	return TEXT("error|editor only");
#endif
}
