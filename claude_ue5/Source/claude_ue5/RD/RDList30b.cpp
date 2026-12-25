// The user's list of 2026-12-19 (docs/improvements30.txt; the plan docs/improvements30_plan.md), PR 4: the wilds' floating plants and the
// trees that sway in step.
//   - "the bushes are still in the air in the volcanoes region" and "the bushes with violet flowers are also moving up and down": the
//     volcanoes' dead bushes, grass, deathbells and branches (PureNature_Volcano's MI_Deadbush, MI_Grass ...) and the lupins (PureNature_Meadows'
//     MI_BK_Lupin through 977 blend's copy M28B_MM_BK_Grass_3d85) are drawn by PureNature's MM_BK_Grass, whose world position offset adds
//     to the engine's SimpleGrassWind a term of its own, scaled by the vertex colour and a runtime virtual texture's sample, which the wilds
//     never draw (no RVT volume): list 29's rule (rd.Float29Wpo, RDList29b.cpp) took only MM_Foliage's plants off their offset. With
//     rd.Float30 the bases named in rd.Float30Masters (MM_BK_Grass), and 977 blend's copies of them (M28B_<name>_<crc>; never 977 wind's
//     M28W_ copies, whose offset is our own sway, held at the plant's foot), are taken by the same rule: their plants drawn still. The
//     boreal forest's violet flowers are the highland moorland's heather blended in (TheMessenger's M_HeatherFlower_Master): its offset is
//     SimpleGrassWind at a fixed weight plus a noise of the world's position and time added to x, y and z alike, the whole plant moving up
//     and down; it is in the default list too.
//   - "now the trees appear to be moving all in time with each other with the same movement": list 28's sway (977 wind) took its phase from
//     the pivot's place only (frac(dot(pivot, (0.000131, 0.000173))): 0.3 of a turn over 10 m), so a stand of trees swayed together; 981 sway
//     adds each instance's own random to the phase, its frequency within 25 %, and the gust's front (MPC_RD_Wind's Phase30, set from
//     rd.SwayPhase30: 0 the phase by place alone, as list 28). The pines are not ours: list 28 drives Wildlands' own wind (MF_Wind_01),
//     whose trunk sways by time alone (its per-instance random only scales the sway and offsets the branches by under a turn), so 981
//     sway adds the same PerInstanceRandom times Phase30 to that function's time ("Wind Global Speed"): Phase30 0 is the pack's sway again.
#include "RD/RDList30b.h"
#include "RD/RDDungeonGenerator.h"
#include "Materials/Material.h"
#include "MaterialCachedData.h"
#include "Materials/MaterialParameterCollection.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionPerInstanceRandom.h"
#include "Materials/MaterialExpressionCollectionParameter.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionAdd.h"
#include "Materials/MaterialExpressionNamedReroute.h"
#include "Materials/MaterialFunction.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList30b, Log, All);

static TAutoConsoleVariable<int32> CVarRDFloat30(TEXT("rd.Float30"), 1,
	TEXT("The list of 2026-12-19, PR 4: 1 = the plants whose base is one of rd.Float30Masters (or 977 blend's copy of one) drawn without their world position offset under list 29's rule (rd.Float29Wpo); 0 = list 29's masters only. Components made after the change"));
static TAutoConsoleVariable<FString> CVarRDFloat30Masters(TEXT("rd.Float30Masters"), TEXT("MM_BK_Grass,M_HeatherFlower_Master"),
	TEXT("PR 4: the base materials (by name, comma-separated) whose plants bob (their offset not held at the foot); 977 blend's M28B_ copies of them are taken too, 977 wind's M28W_ never"));
static TAutoConsoleVariable<int32> CVarRDSwayPhase30(TEXT("rd.SwayPhase30"), 1,
	TEXT("PR 4: 1 = list 28's sway (977 wind's copies) given each instance's own phase, frequency and gust (MPC_RD_Wind's Phase30 1); 0 = the phase by the tree's place alone, as list 28"));

// (the list of 2026-12-24's PR 3, RDList31b.cpp: the bases 983 plants read as bobbing off their graphs)
bool RDBobBase31(const FString& BaseName);
bool RDBobMesh31(const UStaticMesh* M);

/** RDList29b.cpp's master rule asks it: the base material's name bobs a plant (rd.Float30 on) */
bool RDFloat30BaseBobs(const FString& BaseName)
{
	if (CVarRDFloat30.GetValueOnGameThread() == 0 || BaseName.IsEmpty()) return false;
	if (RDBobBase31(BaseName)) return true;
	TArray<FString> Names; CVarRDFloat30Masters.GetValueOnGameThread().ParseIntoArray(Names, TEXT(","), true);
	for (FString& N : Names)
	{
		N.TrimStartAndEndInline();
		if (N.IsEmpty()) continue;
		if (BaseName.Equals(N, ESearchCase::IgnoreCase)) return true;
		// (977 blend's copy of the base: "M28B_<base>_<crc>"; a copy of 977 wind's copy carries our sway and is left as it is)
		if (BaseName.StartsWith(TEXT("M28B_")) && !BaseName.Contains(TEXT("M28W_")) && BaseName.Contains(TEXT("_") + N + TEXT("_"), ESearchCase::IgnoreCase)) return true;
	}
	return false;
}

/** RDList28f.cpp's WildWindComp28 asks it: a plant of the wind's set whose material's base bobs it stays still (list 29's rule took it off its
 *  offset first; f30d: 54 of 87 of the volcanoes' bobbing plants and all 26 of the boreal forest's, the heather, were given it back) */
bool RDFloat30Keep(const UHierarchicalInstancedStaticMeshComponent* H)
{
	// (PR #312's review: only while list 29's rule holds them still (rd.Float29, rd.Float29Wpo): with it off they keep list 28's handling)
	extern bool RDFloat29WpoOn30();
	if (!H || CVarRDFloat30.GetValueOnGameThread() == 0 || !RDFloat29WpoOn30()) return false;
	// (the list of 2026-12-24, PR 3: a low plant 983 plants found lifted, by its mesh: the bearberry's MM_Foliage was list 29's master, not
	// this list's, and the wind's set gave its mats their offset back: they hung metres over the volcanoes' slopes)
	if (RDBobMesh31(H->GetStaticMesh())) return true;
	for (int32 S = 0; S < H->GetNumMaterials(); ++S)
		if (const UMaterialInterface* M = H->GetMaterial(S))
			if (const UMaterial* B = const_cast<UMaterialInterface*>(M)->GetBaseMaterial(); B && RDFloat30BaseBobs(B->GetName())) return true;
	return false;
}

/** RDList28f.cpp's ApplyWildWind28 calls it: MPC_RD_Wind's Phase30 from rd.SwayPhase30 (a collection without it, as 890 made it, left) */
void RDSwayPhase30(UObject* Ctx, UMaterialParameterCollection* Mpc)
{
	if (!Ctx || !Mpc || !Mpc->GetScalarParameterByName(TEXT("Phase30"))) return;
	UKismetMaterialLibrary::SetScalarParameterValue(Ctx, Mpc, TEXT("Phase30"), CVarRDSwayPhase30.GetValueOnGameThread() != 0 ? 1.f : 0.f);
}

FString URDWind30::Sway30(UMaterial* Material, const FString& Desc, const FString& Code, UMaterialParameterCollection* Mpc, FName Phase)
{
#if WITH_EDITOR
	if (!Material) return TEXT("error|no material");
	if (!Mpc || !Mpc->GetScalarParameterByName(Phase)) return TEXT("error|the collection has no ") + Phase.ToString();
	int32 Customs = 0, Given = 0, Changed = 0;
	TArray<UMaterialExpressionCustom*> Found;
	for (UMaterialExpression* E : Material->GetExpressions())
		if (UMaterialExpressionCustom* C = Cast<UMaterialExpressionCustom>(E)) if (C->Description == Desc) Found.Add(C);
	for (UMaterialExpressionCustom* C : Found)
	{
		++Customs;
		if (C->Code != Code) { C->Code = Code; ++Changed; }
		int32 Ri = C->Inputs.IndexOfByPredicate([](const FCustomInput& In) { return In.InputName == TEXT("R"); });
		if (Ri == INDEX_NONE) { FCustomInput In; In.InputName = TEXT("R"); Ri = C->Inputs.Add(In); }
		if (C->Inputs[Ri].Input.Expression) continue;
		auto Make = [Material, C](UClass* Cls, int32 Dx, int32 Dy) -> UMaterialExpression*
		{
			UMaterialExpression* E = NewObject<UMaterialExpression>(Material, Cls, NAME_None, RF_Transactional);
			E->Material = Material;
			E->MaterialExpressionEditorX = C->MaterialExpressionEditorX + Dx; E->MaterialExpressionEditorY = C->MaterialExpressionEditorY + Dy;
			E->Desc = TEXT("rdw30");
			Material->GetExpressionCollection().AddExpression(E);
			return E;
		};
		UMaterialExpressionPerInstanceRandom* Pr = Cast<UMaterialExpressionPerInstanceRandom>(Make(UMaterialExpressionPerInstanceRandom::StaticClass(), -600, 1400));
		UMaterialExpressionCollectionParameter* Cp = Cast<UMaterialExpressionCollectionParameter>(Make(UMaterialExpressionCollectionParameter::StaticClass(), -600, 1520));
		Cp->Collection = Mpc; Cp->ParameterName = Phase; Cp->ParameterId = Mpc->GetParameterId(Phase);
		UMaterialExpressionMultiply* Mu = Cast<UMaterialExpressionMultiply>(Make(UMaterialExpressionMultiply::StaticClass(), -300, 1460));
		Mu->A.Connect(0, Pr); Mu->B.Connect(0, Cp);
		C->Inputs[Ri].Input.Connect(0, Mu);
		++Given;
	}
	if (Customs) Material->MarkPackageDirty();
	UE_LOG(LogRDList30b, Log, TEXT("RDW30 %s: %d Custom nodes '%s', %d given R, %d code changed"), *Material->GetName(), Customs, *Desc, Given, Changed);
	return FString::Printf(TEXT("%d|%d|%d"), Customs, Given, Changed);
#else
	return TEXT("error|editor only");
#endif
}

FString URDWind30::PhaseFn30(UMaterialFunction* Fn, FName Reroute, UMaterialParameterCollection* Mpc, FName Phase, bool bRemove)
{
#if WITH_EDITOR
	if (!Fn) return TEXT("error|no function");
	UMaterialExpressionNamedRerouteDeclaration* Decl = nullptr;
	for (UMaterialExpression* E : Fn->GetExpressions())
		if (UMaterialExpressionNamedRerouteDeclaration* D = Cast<UMaterialExpressionNamedRerouteDeclaration>(E)) if (D->Name == Reroute) { Decl = D; break; }
	if (!Decl) return TEXT("error|no reroute ") + Reroute.ToString();
	UMaterialExpressionAdd* Ours = Cast<UMaterialExpressionAdd>(Decl->Input.Expression);
	if (Ours && Ours->Desc != TEXT("rdw30")) Ours = nullptr;
	if (bRemove)
	{
		if (!Ours) return TEXT("kept");
		Decl->Input = Ours->A;
		TArray<UMaterialExpression*> Gone;
		for (UMaterialExpression* E : Fn->GetExpressions()) if (E && E->Desc == TEXT("rdw30")) Gone.Add(E);
		for (UMaterialExpression* E : Gone) Fn->GetExpressionCollection().RemoveExpression(E);
		Fn->MarkPackageDirty();
		UE_LOG(LogRDList30b, Log, TEXT("RDW30 %s: '%s' its own time again (%d nodes out)"), *Fn->GetName(), *Reroute.ToString(), Gone.Num());
		return TEXT("removed");
	}
	if (Ours) return TEXT("kept");
	if (!Mpc || !Mpc->GetScalarParameterByName(Phase)) return TEXT("error|the collection has no ") + Phase.ToString();
	if (!Decl->Input.Expression) return TEXT("error|the reroute has no input");
	auto Make = [Fn, Decl](UClass* Cls, int32 Dx, int32 Dy) -> UMaterialExpression*
	{
		UMaterialExpression* E = NewObject<UMaterialExpression>(Fn, Cls, NAME_None, RF_Transactional);
		E->Function = Fn;
		E->MaterialExpressionEditorX = Decl->MaterialExpressionEditorX + Dx; E->MaterialExpressionEditorY = Decl->MaterialExpressionEditorY + Dy;
		E->Desc = TEXT("rdw30");
		Fn->GetExpressionCollection().AddExpression(E);
		return E;
	};
	UMaterialExpressionPerInstanceRandom* Pr = Cast<UMaterialExpressionPerInstanceRandom>(Make(UMaterialExpressionPerInstanceRandom::StaticClass(), -500, 200));
	UMaterialExpressionCollectionParameter* Cp = Cast<UMaterialExpressionCollectionParameter>(Make(UMaterialExpressionCollectionParameter::StaticClass(), -500, 320));
	Cp->Collection = Mpc; Cp->ParameterName = Phase; Cp->ParameterId = Mpc->GetParameterId(Phase);
	UMaterialExpressionMultiply* Mu = Cast<UMaterialExpressionMultiply>(Make(UMaterialExpressionMultiply::StaticClass(), -300, 260));
	Mu->A.Connect(0, Pr); Mu->B.Connect(0, Cp);
	// (the function's sines have a period of 1 to 1.1 and take this time times 1.5 to 2: a random in 0..1 spreads the trees over 1.5 turns
	// and more; times the time's own scale (Global Wind Speed) it would shrink to nothing in a calm)
	UMaterialExpressionAdd* Ad = Cast<UMaterialExpressionAdd>(Make(UMaterialExpressionAdd::StaticClass(), -150, 100));
	Ad->A = Decl->Input; Ad->B.Connect(0, Mu);
	Decl->Input.Connect(0, Ad);
	Fn->MarkPackageDirty();
	UE_LOG(LogRDList30b, Log, TEXT("RDW30 %s: '%s' given each instance's phase (%s's %s)"), *Fn->GetName(), *Reroute.ToString(), *Mpc->GetName(), *Phase.ToString());
	return TEXT("added");
#else
	return TEXT("error|editor only");
#endif
}

TArray<FString> URDWind30::Collections30(UMaterialInterface* M)
{
	TArray<FString> Out;
	if (!M) return Out;
	for (const FMaterialParameterCollectionInfo& I : M->GetCachedExpressionData().ParameterCollectionInfos)
		if (I.ParameterCollection) Out.AddUnique(I.ParameterCollection->GetName());
	return Out;
}
