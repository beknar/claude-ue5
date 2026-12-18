// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 17: the blunt weapons.
//
// The data (979 blunt): fourteen rows of the weapons table, maces, clubs, warhammers, a maul, staffs and two flails, are found weapons on
// every map of the game, wielded with the sword's clips (the Warrior's and the Warlock's one-handed sword for the one-handed kinds, their
// two-handed sword's for the maul and the staffs; the Rogue's daggers' for her clubs and the Footman's Flail), each mesh put where the
// like's measured frame is in her hand. Their blows are Blunt (PR 14's types) and sound as Player.Hit.Blunt.
// Here:
//   - rd.Blunt29 (1): 0 takes every one of them (FRDItemDef::bBlunt29, their quality bands' copies too) out of every draw: their weight 0
//     (ARDDungeonGenerator::ApplyBlunt29, at BeginPlay and whenever the switch changes, the weights kept to put back) and out of the
//     stores, armories and the final reward (CaveItemAllowed16, PickFinalReward). What she already carries stays hers.
//   - a flail (FRDWeaponDef::FlailHead29): its haft is the weapon's static mesh in her hand, as every found weapon's (its grip, holster,
//     drop and anvil unchanged: the plan's review, its decision 26); its chain and spiked head are URDFlail29Component's, swung by Verlet
//     steps under gravity from the haft's tip each frame after her animation. rd.Flail29 0 holds the chain rigid, straight on from the
//     haft (the test's unswung case).
#include "RD/RDList29w.h"
#include "RD/RDCombat.h"
#include "RD/RDDungeonGenerator.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList29w, Log, All);

static TAutoConsoleVariable<int32> CVarRDBlunt29(TEXT("rd.Blunt29"), 1,
	TEXT("The list of 2026-12-17, PR 17: the blunt weapons (maces, clubs, warhammers, the maul, staffs, flails) found, sold and laid ")
	TEXT("(1), or in no draw, store or armory (0: their weight 0, the game's loot as before the list; what she carries stays)"));
static TAutoConsoleVariable<int32> CVarRDFlail29(TEXT("rd.Flail29"), 1,
	TEXT("PR 17: a flail's chain and head swung under gravity from the haft's tip (1), or held rigid, straight on from the haft (0)"));

bool ARDDungeonGenerator::Blunt29On() { return CVarRDBlunt29.GetValueOnGameThread() != 0; }

namespace
{
	void RDL29wBluntChanged(IConsoleVariable*)
	{
		if (!GEngine) return;
		for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
		{
			UWorld* W = Ctx.World();
			if (!W || !W->IsGameWorld()) continue;
			for (TActorIterator<ARDDungeonGenerator> It(W); It; ++It) It->ApplyBlunt29();
		}
	}

	struct FRDL29wHook
	{
		FRDL29wHook() { CVarRDBlunt29->SetOnChangedCallback(FConsoleVariableDelegate::CreateStatic(&RDL29wBluntChanged)); }
	};
	FRDL29wHook GRDL29wHook;

	/** a link's or the head's turn: its +X along Dir, every other link a quarter about its length */
	FQuat RDL29wAlong(const FVector& Dir, bool bQuarter)
	{
		FQuat Q = FRotationMatrix::MakeFromX(Dir.IsNearlyZero() ? FVector(0, 0, -1) : Dir).ToQuat();
		if (bQuarter) Q = Q * FQuat(FVector::XAxisVector, UE_HALF_PI);
		return Q;
	}
}

// ------------------------------------------------------------------------------------------------ the draws
void ARDDungeonGenerator::ApplyBlunt29()
{
	const bool bOn = Blunt29On();
	int32 NFlag = 0, NOut = 0;
	for (FRDItemDef& It : Items)
	{
		if (!It.bBlunt29) continue;
		++NFlag;
		if (!bOn)
		{
			if (!Blunt29Weights.Contains(It.Name)) Blunt29Weights.Add(It.Name, It.Weight);
			It.Weight = 0.f; ++NOut;
		}
		else if (const float* W0 = Blunt29Weights.Find(It.Name)) It.Weight = *W0;
	}
	if (bOn) Blunt29Weights.Reset();
	if (NFlag > 0) UE_LOG(LogRDList29w, Log, TEXT("RDBLUNT29 %s: %d blunt weapons, %d out of the draws (rd.Blunt29 %d)"), *GetName(), NFlag, NOut, bOn ? 1 : 0);
}

TArray<int32> ARDDungeonGenerator::TestDrawBlunt29(int32 Tier, int32 N, int32 Seed)
{
	// (LootListOf's own rule and weights: the items of the tier, no recipes, none locked, CaveItemAllowed16)
	auto InTier = [this, Tier](const FRDItemDef& It) { return ItemOfTier(It, Tier) && It.Kind != ERDItemKind::Recipe && !(bRecipes14 && IsLockedRecipe14(It.Name)) && CaveItemAllowed16(It); };
	float Sum = 0.f; int32 Pool = 0;
	for (const FRDItemDef& It : Items)
		if (InTier(It)) { Sum += FMath::Max(It.Weight, 0.f); if (It.bBlunt29 && It.Weight > 0.f) ++Pool; }
	int32 Got = 0, Draws = 0;
	FRandomStream R(Seed);
	if (Sum > 0.f)
		for (int32 K = 0; K < N; ++K)
		{
			float U = R.FRand() * Sum;
			const FRDItemDef* Last = nullptr;
			for (const FRDItemDef& It : Items)
			{
				if (!InTier(It) || It.Weight <= 0.f) continue;
				Last = &It; U -= It.Weight;
				if (U < 0.f) break;
			}
			++Draws;
			if (Last && Last->bBlunt29) ++Got;
		}
	return { Got, Draws, Pool };
}

// ------------------------------------------------------------------------------------------------ the flail
URDFlail29Component::URDFlail29Component()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	// (after her animation and movement: the haft's tip is where her hand left it this frame)
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

UStaticMeshComponent* URDFlail29Component::MakePart(const TCHAR* Name)
{
	AActor* O = GetOwner();
	if (!O) return nullptr;
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(O, MakeUniqueObjectName(O, UStaticMeshComponent::StaticClass(), FName(Name)));
	C->SetMobility(EComponentMobility::Movable);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetGenerateOverlapEvents(false);
	C->SetCanEverAffectNavigation(false);
	C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true);
	if (USceneComponent* Root = O->GetRootComponent()) C->SetupAttachment(Root);
	C->SetVisibility(false);
	C->RegisterComponent();
	return C;
}

void URDFlail29Component::Setup(UStaticMeshComponent* InHandle, UStaticMesh* InHaft, UStaticMesh* InHead, UStaticMesh* InLink, int32 InLinks, float InPitch, const FVector& InTip)
{
	Handle = InHandle; Haft = InHead ? InHaft : nullptr;
	Links = InHead ? FMath::Clamp(InLinks, 1, 32) : 0;
	Pitch = FMath::Max(InPitch, 0.5f); Tip = InTip;
	bSettled = false;
	if (!InHead || !InHaft || !InHandle) { Haft = nullptr; Place(false); return; }
	if (!HeadComp) HeadComp = MakePart(TEXT("RDFlail29Head"));
	if (HeadComp) HeadComp->SetStaticMesh(InHead);
	while (LinkComps.Num() < Links) LinkComps.Add(MakePart(TEXT("RDFlail29Link")));
	for (int32 I = 0; I < LinkComps.Num(); ++I)
		if (UStaticMeshComponent* C = LinkComps[I]) { C->SetStaticMesh(I < Links ? InLink : nullptr); if (I >= Links || !InLink) C->SetVisibility(false); }
	P.Init(FVector::ZeroVector, Links + 1); P0 = P;
	bShown = false;
	Mark();
}

bool URDFlail29Component::IsShown29() const
{
	const UStaticMeshComponent* H = Handle.Get();
	const AActor* O = GetOwner();
	return H && Haft && HeadComp && Links > 0 && H->GetStaticMesh() == Haft && H->IsVisible() && O && !O->IsHidden();          // (IsVisible: hidden in game too)
}

void URDFlail29Component::Hang(const FVector& TipW, const FVector& DownW)
{
	const float S = Handle.IsValid() ? (float)Handle->GetComponentTransform().GetMaximumAxisScale() : 1.f;
	for (int32 I = 0; I < P.Num(); ++I) P[I] = TipW + DownW * (Pitch * S * I);
	P0 = P;
}

void URDFlail29Component::Place(bool bShow)
{
	const bool bLinks = bShow && LinkComps.Num() > 0;
	if (bShow && P.Num() == Links + 1)
	{
		const float S = Handle.IsValid() ? (float)Handle->GetComponentTransform().GetMaximumAxisScale() : 1.f;
		for (int32 I = 0; I < Links && I < LinkComps.Num(); ++I)
			if (UStaticMeshComponent* C = LinkComps[I])
				C->SetWorldTransform(FTransform(RDL29wAlong(P[I + 1] - P[I], (I & 1) != 0), (P[I] + P[I + 1]) * 0.5f, FVector(S)));
		if (HeadComp) HeadComp->SetWorldTransform(FTransform(RDL29wAlong(P[Links] - P[Links - 1], false), P[Links], FVector(S)));
	}
	if (bShow != bShown || !bShow)
	{
		if (HeadComp && HeadComp->IsVisible() != bShow) HeadComp->SetVisibility(bShow);
		for (int32 I = 0; I < LinkComps.Num(); ++I)
			if (UStaticMeshComponent* C = LinkComps[I])
			{
				const bool bV = bLinks && I < Links && C->GetStaticMesh() != nullptr;
				if (C->IsVisible() != bV) C->SetVisibility(bV);
			}
		bShown = bShow;
	}
}

void URDFlail29Component::TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(Dt, TickType, ThisTickFunction);
	if (!IsShown29() || P.Num() != Links + 1) { Place(false); bSettled = false; return; }
	const FTransform HT = Handle->GetComponentTransform();
	const float S = (float)HT.GetMaximumAxisScale();
	const float L = Pitch * S;
	const FVector TipW = HT.TransformPosition(Tip);
	const FVector Axis = HT.GetUnitAxis(EAxis::Z);          // (the haft's length: +Z from its butt in its mesh)
	if (CVarRDFlail29.GetValueOnGameThread() == 0)
	{
		for (int32 I = 0; I < P.Num(); ++I) P[I] = TipW + Axis * (L * I);
		P0 = P;
	}
	else if (!bSettled || FVector::Dist(TipW, P[0]) > 300.f)
	{
		Hang(TipW, FVector(0, 0, -1)); bSettled = true;
	}
	else
	{
		// (Verlet steps of at most 1/120 s, the tip carried from where it was to where it is; a light drag; the head twice a link's weight)
		const float Step = FMath::Clamp(Dt, 0.f, 0.1f);
		const int32 K = FMath::Clamp(FMath::CeilToInt(Step * 120.f), 1, 12);
		const float H = Step / K;
		const FVector From = P[0];
		const FVector Grav(0, 0, -980.f * S);
		const float Keep = FMath::Exp(-1.2f * H);
		for (int32 Sb = 0; Sb < K; ++Sb)
		{
			P[0] = FMath::Lerp(From, TipW, (Sb + 1) / (float)K); P0[0] = P[0];
			for (int32 I = 1; I < P.Num(); ++I)
			{
				const FVector V = (P[I] - P0[I]) * Keep;
				P0[I] = P[I];
				P[I] += V + Grav * (H * H);
			}
			for (int32 It = 0; It < 8; ++It)
				for (int32 I = 0; I < Links; ++I)
				{
					const FVector D = P[I + 1] - P[I];
					const float Len = (float)D.Size();
					if (Len < KINDA_SMALL_NUMBER) continue;
					const FVector Fix = D * ((Len - L) / Len);
					if (I == 0) P[1] -= Fix;
					else if (I + 1 == Links) { P[I] += Fix * (2.f / 3.f); P[I + 1] -= Fix * (1.f / 3.f); }
					else { P[I] += Fix * 0.5f; P[I + 1] -= Fix * 0.5f; }
				}
			// (a last pass from the haft out puts every link at its length: 8 relaxations left a fast swing's chain 2.75 cm long (h29h);
			//  each point moved along its link only, so the swing's shape is kept)
			for (int32 I = 0; I < Links; ++I)
			{
				const FVector D = P[I + 1] - P[I];
				const float Len = (float)D.Size();
				if (Len < KINDA_SMALL_NUMBER) continue;
				P[I + 1] = P[I] + D * (L / Len);
			}
		}
	}
	// (the records for the test)
	const FVector Rigid = TipW + Axis * (L * Links);
	LagMax = FMath::Max(LagMax, (float)FVector::Dist(P[Links], Rigid));
	for (int32 I = 0; I < Links; ++I) StretchMax = FMath::Max(StretchMax, FMath::Abs((float)FVector::Dist(P[I], P[I + 1]) - L));
	const FVector Ch = (P[Links] - P[0]).GetSafeNormal();
	if (!Ch.IsNearlyZero())
	{
		const float A = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp((float)FVector::DotProduct(Ch, Axis), -1.f, 1.f)));
		AngleMin = FMath::Min(AngleMin, A); AngleMax = FMath::Max(AngleMax, A);
	}
	Place(true);
}

void URDFlail29Component::Mark()
{
	LagMax = 0.f; StretchMax = 0.f; AngleMin = 180.f; AngleMax = 0.f;
}

TArray<float> URDFlail29Component::Stats() const
{
	if (!Haft || Links <= 0 || P.Num() != Links + 1) return {};
	return { (float)Links, LagMax, StretchMax, (float)(P[0].Z - P[Links].Z), IsShown29() ? 1.f : 0.f, CVarRDFlail29.GetValueOnGameThread() != 0 ? 1.f : 0.f, AngleMin, AngleMax };
}

FVector URDFlail29Component::HeadLocation() const
{
	return Haft && P.Num() == Links + 1 && Links > 0 ? P[Links] : FVector::ZeroVector;
}

// ------------------------------------------------------------------------------------------------ her side
void URDCombatComponent::UpdateFlail29(const FRDWeaponDef& W)
{
	AActor* O = GetOwner();
	if (!O) return;
	URDFlail29Component* F = O->FindComponentByClass<URDFlail29Component>();
	if (!W.FlailHead29 || W.FlailLinks29 <= 0 || !W.Mesh)
	{
		if (F) F->Setup(nullptr, nullptr, nullptr, nullptr, 0, 0.f, FVector::ZeroVector);
		return;
	}
	if (!F)
	{
		F = NewObject<URDFlail29Component>(O, MakeUniqueObjectName(O, URDFlail29Component::StaticClass(), FName(TEXT("RDFlail29"))));
		F->RegisterComponent();
	}
	F->Setup(WeaponComp, W.Mesh, W.FlailHead29, W.FlailLink29, W.FlailLinks29, W.FlailPitch29, W.FlailTip29);
	UE_LOG(LogRDList29w, Log, TEXT("RDFLAIL29 %s: %d links of %.1f cm from (%.1f, %.1f, %.1f)"), *W.Name.ToString(), W.FlailLinks29, W.FlailPitch29, W.FlailTip29.X, W.FlailTip29.Y, W.FlailTip29.Z);
}

void URDCombatComponent::MarkFlail29()
{
	if (URDFlail29Component* F = GetOwner() ? GetOwner()->FindComponentByClass<URDFlail29Component>() : nullptr) F->Mark();
}

TArray<float> URDCombatComponent::GetFlail29Stats() const
{
	const URDFlail29Component* F = GetOwner() ? GetOwner()->FindComponentByClass<URDFlail29Component>() : nullptr;
	return F ? F->Stats() : TArray<float>();
}

FVector URDCombatComponent::GetFlailHead29() const
{
	const URDFlail29Component* F = GetOwner() ? GetOwner()->FindComponentByClass<URDFlail29Component>() : nullptr;
	return F ? F->HeadLocation() : FVector::ZeroVector;
}
