// The user's list of 2026-12-14 (docs/improvements28.txt; the plan docs/improvements28_plan.md), PR 14: the grass's colour from the
// ground. Each instance of an entry 977 blend marked (FRDWildFoliage::bBlend28: the grasses, flowers and reeds whose materials it gave the
// blend) carries the ground's colour at its root in its custom data, and its material blends its lower part toward it, so a blade does not
// stand out of the ground in another colour where it meets it.
//
// The colour at the root is the drawn ground's own: the chunk's vertex colours (RDWildGroundVertex's, the 2 m grid's, kept before the
// drawn ground's levels of detail take them) interpolated on the drawn triangle under the root, split from (i+1, j) to (i, j+1) as the
// ground mesh is wound and as the plants' height is taken (RDList18.cpp). The worker does it after the scatter, for every entry's
// instances whatever laid them (the scatter, the crops, PR 9's edges, PR 10's groups), with nothing sampled anew (RDWildBlend28Chunk).
// The test's reference (GetWildBlend28) computes each vertex again from the world's functions (RDWildBlend28VertexAt: the samples, the
// normal from the neighbours' heights and PR 6's layers, through the same RDWildGroundVertex), and also reads the drawn ground's own
// vertex colours where the chunk is drawn at every vertex.
//
// The custom data, five floats (RDWildBlend28Floats): [0] PR 2's tint (0 when the entry has no colour rule), [1..3] the root's colour
// (linear, as the vertex colour the ground material reads), [4] the blend's strength (1). A component without them (every entry 977 blend
// did not mark, rd.Blend28 0) reads the material's default 0 for [4]: the material draws as before. 977 blend's material: the base
// colour lerped toward [1..3] by [4] times an eased falloff over the lowest B28Band (0.35) of the mesh's own height (B28HeightCm, the
// copy's for its meshes).
//
// rd.Blend28 (1) is read once per job (StampWildJob28 -> FRDWChunkData::Blend28); 0: no root colour stored, no component of its own
// for it: the wilds as before. Chunks asked after the change take it.
//
// RVT (a runtime virtual texture of the ground following her, read by the grass at its root) was the plan's comparison: NOT DONE in this
// PR (docs/improvements28_plan.md's PR 14 says why); rd.WildRvt28 is not made.
#include "RD/RDList28l.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDWildChunkData.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "RHIGlobals.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpression.h"
#if WITH_EDITOR
#include "Materials/MaterialExpressionSetMaterialAttributes.h"
#include "Materials/MaterialExpressionGetMaterialAttributes.h"
#include "Materials/MaterialExpressionMaterialFunctionCall.h"
#include "Materials/MaterialExpressionSubstrate.h"
#include "Materials/MaterialFunctionInterface.h"
#endif
DEFINE_LOG_CATEGORY_STATIC(LogRDList28l, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDBlend28(TEXT("rd.Blend28"), 1,
		TEXT("The grass's colour from the ground (977 blend): each marked grass, flower and reed instance carries the ground's colour at its root and its material blends its foot toward it (1); 0: none stored, the wilds as before. Chunks asked after the change"));

	const FName RDL28lTag(TEXT("rdw_blend28"));

	/** a channel's largest difference */
	float RDL28lErr(const FLinearColor& A, const FLinearColor& B)
	{
		return FMath::Max3(FMath::Abs(A.R - B.R), FMath::Abs(A.G - B.G), FMath::Abs(A.B - B.B));
	}

	FString RDL28lRgb(const FLinearColor& C) { return FString::Printf(TEXT("%.4f,%.4f,%.4f"), C.R, C.G, C.B); }

	/** an instance's custom data (Num floats from Index * Num) */
	const float* RDL28lData(const UInstancedStaticMeshComponent* H, int32 Index)
	{
		const int32 N = H->NumCustomDataFloats;
		if (N < RDWildBlend28Floats || !H->PerInstanceSMCustomData.IsValidIndex(Index * N + N - 1)) return nullptr;
		return &H->PerInstanceSMCustomData[Index * N];
	}
}

int32 RDWildBlend28Switch() { return CVarRDBlend28.GetValueOnAnyThread(); }

void RDWildBlend28Cell(double Lx, double Ly, double St, int32 Nv, int32& I0, int32& J0, float& Fx, float& Fy)
{
	// (as the plant's own height in RDWildComputeChunk: the quad's corner, clamped inside the grid, and the shares across it)
	I0 = FMath::Clamp(FMath::FloorToInt(Lx / St), 0, Nv - 2); J0 = FMath::Clamp(FMath::FloorToInt(Ly / St), 0, Nv - 2);
	Fx = (float)(Lx / St - I0); Fy = (float)(Ly / St - J0);
}

FLinearColor RDWildBlend28Tri(const FLinearColor& A, const FLinearColor& B, const FLinearColor& C, const FLinearColor& E, float Fx, float Fy)
{
	// (A (i, j), B (i+1, j), C (i, j+1), E (i+1, j+1); the ground's triangles are A C B and B C E: split from B to C)
	if (Fx + Fy <= 1.f) return A + (B - A) * Fx + (C - A) * Fy;
	return E + (C - E) * (1.f - Fx) + (B - E) * (1.f - Fy);
}

void RDWildBlend28Chunk(const FRDWildWorld& W, FRDWChunkData& D, const TArray<FLinearColor>& FineC)
{
	const double T0 = FPlatformTime::Seconds();
	const int32 Nv = D.Nv;
	const double St = D.StepM;
	if (Nv < 2 || St <= 0.0 || FineC.Num() != Nv * Nv) return;
	for (FRDWChunkData::FInst& In : D.Inst)
	{
		if (In.X.Num() == 0 || !W.Biomes.IsValidIndex(In.Biome) || !W.Biomes[In.Biome].Foliage.IsValidIndex(In.Foliage)) continue;
		if (!W.Biomes[In.Biome].Foliage[In.Foliage].bBlend28) continue;
		In.Root28.SetNumUninitialized(In.X.Num());
		for (int32 K = 0; K < In.X.Num(); ++K)
		{
			const FVector L = In.X[K].GetLocation();
			int32 I0, J0; float Fx, Fy;
			RDWildBlend28Cell(L.X / 100.0, L.Y / 100.0, St, Nv, I0, J0, Fx, Fy);
			const FLinearColor C = RDWildBlend28Tri(FineC[I0 * Nv + J0], FineC[(I0 + 1) * Nv + J0], FineC[I0 * Nv + J0 + 1], FineC[(I0 + 1) * Nv + J0 + 1], Fx, Fy);
			In.Root28[K] = FVector3f(C.R, C.G, C.B);
		}
		D.Blend28Insts += In.X.Num();
	}
	D.Blend28Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
}

FLinearColor RDWildBlend28VertexAt(const FRDWildWorld& W, double X0, double Y0, int32 I, int32 J, double St, bool bGround28)
{
	// (the chunk's sample of its border-indexed (I + 1, J + 1) is at X0 + ((I + 1) - 1) * St: the same doubles)
	FRDWSample Q, Qa, Qb, Qc, Qd;
	const double X = X0 + I * St, Y = Y0 + J * St;
	W.Sample(X, Y, Q, true);
	W.Sample(X0 + (I + 1) * St, Y, Qa, true); W.Sample(X0 + (I - 1) * St, Y, Qb, true);
	W.Sample(X, Y0 + (J + 1) * St, Qc, true); W.Sample(X, Y0 + (J - 1) * St, Qd, true);
	const float Dx = (W.ToZ(Qa.H) - W.ToZ(Qb.H)) / (float)(2.0 * St * 100.0), Dy = (W.ToZ(Qc.H) - W.ToZ(Qd.H)) / (float)(2.0 * St * 100.0);
	const FVector Nr = FVector(-Dx, -Dy, 1.f).GetSafeNormal();
	FRDWGroundLayers28 L;
	if (bGround28) L = RDWildGround28At(W, Q, X, Y);
	return RDWildGroundVertex(Q, Nr, FLinearColor::Black, 0.f, bGround28 ? &L : nullptr).C;
}

FString ARDDungeonGenerator::GetWildBlend28(float MaxM, int32 MaxN) const
{
	if (!Wild.IsValid() || !IsWildReady()) return TEXT("-1");
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!P) return TEXT("-1");
	const FRDWildWorld& W = *Wild;
	const FVector At = P->GetActorLocation();
	const double St = WildStepM, Cm = WildChunkM;
	const int32 Nv = FMath::RoundToInt(Cm / St) + 1;
	const bool bG28 = RDWildGround28Switch() != 0;
	// ---- every marked instance within MaxM of her
	struct FCand { const ARDWildChunk* C; const UHierarchicalInstancedStaticMeshComponent* H; int32 I; };
	TArray<FCand> Cands;
	int32 Comps = 0, Tinted = 0; int64 Bytes = 0;
	float SMin = 1e9f, SMax = -1e9f;
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C) || C->bMaking) continue;
		for (int32 Set = 0; Set < 2; ++Set)
			for (const UHierarchicalInstancedStaticMeshComponent* H : (Set == 0 ? C->Foliage : C->NearFoliage))
			{
				if (!H || !H->ComponentHasTag(RDL28lTag)) continue;
				++Comps; Bytes += (int64)H->PerInstanceSMCustomData.Num() * sizeof(float);
				for (int32 I = 0; I < H->GetInstanceCount(); ++I)
				{
					FTransform T;
					if (!H->GetInstanceTransform(I, T, true) || FVector::Dist2D(T.GetLocation(), At) > MaxM * 100.f) continue;
					const float* Cd = RDL28lData(H, I);
					if (!Cd) continue;
					SMin = FMath::Min(SMin, Cd[4]); SMax = FMath::Max(SMax, Cd[4]);
					if (Cd[0] != 0.f) ++Tinted;
					Cands.Add({ C, H, I });
				}
			}
	}
	// ---- MaxN of them, spread over the list, each against the world's vertices and the drawn ground's
	TMap<TTuple<int32, int32, int32, int32>, FLinearColor> VCache;
	TMap<const ARDWildChunk*, TMap<TPair<int32, int32>, int32>> Drawn;
	const int32 Step = FMath::Max(1, Cands.Num() / FMath::Max(1, MaxN));
	int32 Checked = 0, Over = 0, DChecked = 0, DOver = 0;
	double WSum = 0.0, DSum = 0.0; float WMax = 0.f, DMax = 0.f;
	struct FWorst { float E; FString Line; };
	TArray<FWorst> Worst;
	for (int32 K = 0; K < Cands.Num() && Checked < MaxN; K += Step)
	{
		const FCand& Cd = Cands[K];
		FTransform T;
		if (!Cd.H->GetInstanceTransform(Cd.I, T, false)) continue;
		const float* D = RDL28lData(Cd.H, Cd.I);
		if (!D) continue;
		const FLinearColor Stored(D[1], D[2], D[3]);
		const double Lx = T.GetLocation().X / 100.0, Ly = T.GetLocation().Y / 100.0;
		const double X0 = Cd.C->Coord.X * Cm, Y0 = Cd.C->Coord.Y * Cm;
		int32 I0, J0; float Fx, Fy;
		RDWildBlend28Cell(Lx, Ly, St, Nv, I0, J0, Fx, Fy);
		FLinearColor Cv[4];
		const int32 Off[4][2] = { { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 1 } };
		for (int32 Q = 0; Q < 4; ++Q)
		{
			const TTuple<int32, int32, int32, int32> Key(Cd.C->Coord.X, Cd.C->Coord.Y, I0 + Off[Q][0], J0 + Off[Q][1]);
			if (const FLinearColor* Found = VCache.Find(Key)) { Cv[Q] = *Found; continue; }
			Cv[Q] = VCache.Add(Key, RDWildBlend28VertexAt(W, X0, Y0, I0 + Off[Q][0], J0 + Off[Q][1], St, bG28));
		}
		const FLinearColor Ref = RDWildBlend28Tri(Cv[0], Cv[1], Cv[2], Cv[3], Fx, Fy);
		const float E = RDL28lErr(Stored, Ref);
		++Checked; WSum += E; WMax = FMath::Max(WMax, E); if (E > 0.02f) ++Over;
		// (the drawn ground's own colours: only where it is drawn at every vertex (its level of detail 1), found by their places)
		FString DrawnS = TEXT("-");
		if (Cd.C->DrawEvery16 == 1 && Cd.C->Ground)
		{
			const FProcMeshSection* Sec = Cd.C->Ground->GetProcMeshSection(0);
			TMap<TPair<int32, int32>, int32>* Map = Drawn.Find(Cd.C);
			if (!Map && Sec)
			{
				Map = &Drawn.Add(Cd.C);
				for (int32 V = 0; V < Sec->ProcVertexBuffer.Num(); ++V)
				{
					const FVector& Pv = Sec->ProcVertexBuffer[V].Position;
					Map->FindOrAdd(TPair<int32, int32>(FMath::RoundToInt(Pv.X), FMath::RoundToInt(Pv.Y)), V);
				}
			}
			if (Map && Sec)
			{
				FLinearColor Dc[4]; bool bAll = true;
				for (int32 Q = 0; Q < 4 && bAll; ++Q)
				{
					const int32* Vi = Map->Find(TPair<int32, int32>(FMath::RoundToInt((I0 + Off[Q][0]) * St * 100.0), FMath::RoundToInt((J0 + Off[Q][1]) * St * 100.0)));
					if (!Vi || !Sec->ProcVertexBuffer.IsValidIndex(*Vi)) { bAll = false; break; }
					const FColor Fc = Sec->ProcVertexBuffer[*Vi].Color;
					Dc[Q] = FLinearColor(Fc.R / 255.f, Fc.G / 255.f, Fc.B / 255.f);
				}
				if (bAll)
				{
					const FLinearColor Dr = RDWildBlend28Tri(Dc[0], Dc[1], Dc[2], Dc[3], Fx, Fy);
					const float De = RDL28lErr(Stored, Dr);
					++DChecked; DSum += De; DMax = FMath::Max(DMax, De); if (De > 0.02f) ++DOver;
					DrawnS = RDL28lRgb(Dr);
				}
			}
		}
		const FVector Wp = Cd.H->GetComponentTransform().TransformPosition(T.GetLocation());
		Worst.Add({ E, FString::Printf(TEXT("%.0f|%.0f|%s|%s|%s|%.3f"), Wp.X, Wp.Y, *RDL28lRgb(Stored), *RDL28lRgb(Ref), *DrawnS, E) });
	}
	Worst.Sort([](const FWorst& A, const FWorst& B) { return A.E > B.E; });
	TArray<FString> Lines;
	for (int32 I = 0; I < Worst.Num() && I < 5; ++I) Lines.Add(Worst[I].Line);
	return FString::Printf(TEXT("%d|%d|%d|%lld|%d|%.4f|%.4f|%d|%d|%.4f|%.4f|%d|%.3f|%.3f|%d|%d;%s"), RDWildBlend28Switch(), Comps, Cands.Num(), Bytes, Checked, WMax,
		Checked ? WSum / Checked : 0.0, Over, DChecked, DMax, DChecked ? DSum / DChecked : 0.0, DOver, Cands.Num() ? SMin : 0.f, Cands.Num() ? SMax : 0.f, Tinted, bG28 ? 1 : 0,
		*FString::Join(Lines, TEXT(";")));
}

FString ARDDungeonGenerator::GetWildBlend28Info() const
{
	int32 Flagged = 0;
	for (const FRDWildBiome& B : WildBiomes) for (const FRDWildFoliage& F : B.Foliage) if (F.bBlend28) ++Flagged;
	int32 Comps = 0, Insts = 0; int64 Bytes = 0;
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C)) continue;
		for (int32 Set = 0; Set < 2; ++Set)
			for (const UHierarchicalInstancedStaticMeshComponent* H : (Set == 0 ? C->Foliage : C->NearFoliage))
				if (H && H->ComponentHasTag(RDL28lTag)) { ++Comps; Insts += H->GetInstanceCount(); Bytes += (int64)H->PerInstanceSMCustomData.Num() * sizeof(float); }
	}
	// (the video memory the RHI counts: its buffers (the instances' data among them) and its textures)
	const double BufMb = (double)GRHIGlobals.BufferMemorySize / (1024.0 * 1024.0);
	const double TexMb = (double)(GRHIGlobals.StreamingTextureMemorySizeInKB + GRHIGlobals.NonStreamingTextureMemorySizeInKB) / 1024.0;
	return FString::Printf(TEXT("%d|%d|%d|%d|%lld|%.1f|%.1f"), RDWildBlend28Switch(), Flagged, Comps, Insts, Bytes, BufMb, TexMb);
}

TArray<FString> ARDDungeonGenerator::GetWildBlend28Roots(float MinM, float MaxM, int32 MaxN) const
{
	TArray<FString> Out;
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!P) return Out;
	const FVector At = P->GetActorLocation();
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C) || C->bMaking) continue;
		for (int32 Set = 0; Set < 2; ++Set)
			for (const UHierarchicalInstancedStaticMeshComponent* H : (Set == 0 ? C->Foliage : C->NearFoliage))
			{
				// (every grass's, flower's and reed's: the marked ones (the tag) and, with rd.Blend28 0, the same meshes unmarked, told by the
				// caller from the mesh's name)
				if (!H || !H->GetStaticMesh() || !H->IsVisible()) continue;
				const float Hz = FMath::Max(1.f, (float)H->GetStaticMesh()->GetBoundingBox().Max.Z);
				for (int32 I = 0; I < H->GetInstanceCount() && Out.Num() < MaxN; ++I)
				{
					FTransform T;
					if (!H->GetInstanceTransform(I, T, true)) continue;
					const double D = FVector::Dist2D(T.GetLocation(), At);
					if (D < MinM * 100.f || D > MaxM * 100.f) continue;
					Out.Add(FString::Printf(TEXT("%s|%.1f|%.1f|%.1f|%.1f|%d"), *H->GetStaticMesh()->GetName(), T.GetLocation().X, T.GetLocation().Y, T.GetLocation().Z,
						Hz * T.GetScale3D().Z, H->ComponentHasTag(RDL28lTag) ? 1 : 0));
				}
			}
	}
	return Out;
}

#if WITH_EDITOR
namespace
{
	/** where a material without attributes takes its base colour: the Substrate conversion's Shading Models node, the UE4 legacy function's
	 *  first input (what the editor put before the root of a material made before Substrate), or the root's own pin (Substrate's hidden
	 *  conversion reads it at compile); nullptr when the front material is another Substrate tree */
	FExpressionInput* RDL28lFeed(UMaterial* M, FString& Kind)
	{
		UMaterialEditorOnlyData* Ed = M ? M->GetEditorOnlyData() : nullptr;
		if (!Ed) { Kind = TEXT("none"); return nullptr; }
		if (Ed->FrontMaterial.IsConnected())
		{
			UMaterialExpression* Fe = Ed->FrontMaterial.Expression;
			if (UMaterialExpressionSubstrateShadingModels* Sm = Cast<UMaterialExpressionSubstrateShadingModels>(Fe)) { Kind = TEXT("substrate_models"); return &Sm->BaseColor; }
			if (UMaterialExpressionMaterialFunctionCall* Fc = Cast<UMaterialExpressionMaterialFunctionCall>(Fe))
				if (Fc->MaterialFunction && Fc->MaterialFunction->GetName().Contains(TEXT("UE4Legacy")) && Fc->FunctionInputs.Num() > 0)
				{
					Kind = TEXT("legacy_function"); return &Fc->FunctionInputs[0].Input;
				}
			Kind = FString::Printf(TEXT("front:%s"), Fe ? *Fe->GetClass()->GetName() : TEXT("-"));
			return nullptr;
		}
		Kind = TEXT("root");
		return &Ed->BaseColor;
	}
}
#endif

bool URDBlend28::BlendBaseColor28(UMaterial* Material, UMaterialExpression* Blend, UMaterialExpression* GetAttributes, UMaterialExpression* SetAttributes)
{
#if WITH_EDITOR
	if (!Material || !Blend || !Material->GetEditorOnlyData()) return false;
	UMaterialEditorOnlyData* Ed = Material->GetEditorOnlyData();
	FExpressionInput* BaseIn = Blend->GetInput(0);          // (the Custom node's first input, "Base")
	if (!BaseIn) return false;
	if (Material->bUseMaterialAttributes)
	{
		UMaterialExpressionGetMaterialAttributes* Ga = Cast<UMaterialExpressionGetMaterialAttributes>(GetAttributes);
		UMaterialExpressionSetMaterialAttributes* Sa = Cast<UMaterialExpressionSetMaterialAttributes>(SetAttributes);
		FMaterialAttributesInput& Root = Ed->MaterialAttributes;
		UMaterialExpression* Old = Root.Expression;
		const int32 OldOut = Root.OutputIndex;
		if (!Ga || !Sa || !Old || Old == Sa) return false;
		Ga->MaterialAttributes.Connect(OldOut, Old);
		const int32 BcOut = Ga->CreateOrGetOutputAttribute(MP_BaseColor);
		if (BcOut == INDEX_NONE) return false;
		BaseIn->Connect(BcOut, Ga);
		if (Sa->Inputs.Num() == 0) Sa->Inputs.Add(FMaterialAttributesInput());
		Sa->Inputs[0].Connect(OldOut, Old);
		if (!Sa->ConnectInputAttribute(MP_BaseColor, Blend, 0)) return false;
		Root.Connect(0, Sa);
		// (Substrate's conversion of the attributes reads them where they were before: given ours, the wind's offset carried in them)
		if (Ed->FrontMaterial.IsConnected())
			if (UMaterialExpressionSubstrateConvertMaterialAttributes* Cv = Cast<UMaterialExpressionSubstrateConvertMaterialAttributes>(Ed->FrontMaterial.Expression))
				Cv->MaterialAttributes.Connect(0, Sa);
		UE_LOG(LogRDList28l, Log, TEXT("RDL28l %s: its attributes (%s, output %d) through %s with the base colour of %s"), *Material->GetName(), *Old->GetName(), OldOut, *Sa->GetName(), *Blend->GetName());
	}
	else
	{
		FString Kind;
		FExpressionInput* Feed = RDL28lFeed(Material, Kind);
		if (!Feed || !Feed->Expression)
		{
			UE_LOG(LogRDList28l, Warning, TEXT("RDL28l %s: no base colour taken (%s, %s)"), *Material->GetName(), *Kind, Feed ? TEXT("a constant") : TEXT("not a feed we know"));
			return false;
		}
		UMaterialExpression* Old = Feed->Expression;
		BaseIn->Expression = Feed->Expression; BaseIn->OutputIndex = Feed->OutputIndex;
		BaseIn->Mask = Feed->Mask; BaseIn->MaskR = Feed->MaskR; BaseIn->MaskG = Feed->MaskG; BaseIn->MaskB = Feed->MaskB; BaseIn->MaskA = Feed->MaskA;
		Feed->Connect(0, Blend);          // (Connect takes the Custom node's output's mask: none)
		UE_LOG(LogRDList28l, Log, TEXT("RDL28l %s: its base colour (%s: %s, output %d) through %s"), *Material->GetName(), *Kind, *Old->GetName(), BaseIn->OutputIndex, *Blend->GetName());
	}
	Material->MarkPackageDirty();
	return true;
#else
	return false;
#endif
}

FString URDBlend28::BaseColorFeed28(UMaterial* Material)
{
#if WITH_EDITOR
	if (!Material || !Material->GetEditorOnlyData()) return FString();
	if (Material->bUseMaterialAttributes)
	{
		const FMaterialAttributesInput& Root = Material->GetEditorOnlyData()->MaterialAttributes;
		if (!Root.Expression) return FString();
		return FString::Printf(TEXT("attributes|%s|%s|%d"), *Root.Expression->GetClass()->GetName(), *Root.Expression->GetName(), Root.OutputIndex);
	}
	FString Kind;
	const FExpressionInput* Feed = RDL28lFeed(Material, Kind);
	if (!Feed) return Kind.StartsWith(TEXT("front:")) ? Kind + TEXT("|-|-|-1") : FString();
	if (!Feed->Expression) return FString();
	return FString::Printf(TEXT("%s|%s|%s|%d"), *Kind, *Feed->Expression->GetClass()->GetName(), *Feed->Expression->GetName(), Feed->OutputIndex);
#else
	return FString();
#endif
}
