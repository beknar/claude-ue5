// The user's list of 2026-12-03b (docs/improvements23_plan.md), PR 5: the shimmer.
//   "in heaven, the asphalt shines and shimmers. can this be remedied?", "many textures on the outside of buildings in heaven shimmer or
//   move back and forth", "some outside of building textures in ashenreach shimmer with particle effects when they're not supposed to".
// Each suspect behind a switch, so one session measures it on and off (884 shimmer23):
//  - rd.HvOrigin23: M_HV_Surface22 lays its textures by the world's position, and Heaven stands about 110 km out: the material subtracts a
//    town origin (MPC_HV23's Origin, 960 shimmer) from the large-world position before it becomes a float. Set here from the modern-themed
//    section's place, rounded to 156 m (a multiple of every TileCm of heaven_kit's SURF22: the pattern is the same with it or without it, and
//    a float holds every such multiple exactly). 0: the origin 0, the old sampling.
//  - rd.HvAsphalt23: the asphalt's normal with plain mips and its roughness floored at 0.75 (960 shimmer's MI_HV_Asphalt); 0: every piece that
//    wears it wears MI_HV_Asphalt23Old (the pack's sharpened normal, the packed roughness as it is) instead, at once.
//  - rd.HvGround23 (a town built after it changes: RebuildHere23): the drawn ground sunk under Heaven's streets and paving (RDTownPlan.cpp's
//    TownGround), the markings 0.5 cm clear of the asphalt (RDHeaven19.cpp).
//  - rd.ForgeLights23: Ashenreach's open forges' and fire baskets' lights within rd.ForgeNear23 cm of a building's wall cast no shadow and
//    flicker at rd.ForgeFlicker23 of their amount (their light's 7 and 19 Hz flicker swept the walls by up to 40 %, shadows and all).
//  - rd.ForgeFx23: the forges' sparks hidden where the forge stands within rd.ForgeNear23 of a building's wall (the second run's map of
//    blinking pixels: the sparks' streaks over the walls and roofs round the square's forge, besides its flame; NS_sparks has no collision
//    module, they fly through the walls); 0: shown as before.
//    Round e23: with rd.ForgeNear23 (6 m) only the casting hall's ten forges (indoors) lost theirs, the square's four kept them and their
//    streaks crossed the whole side view: the sparks take rd.ForgeSparkNear23 (25 m), every forge in the city.
//  - rd.HvPool23 (round e23: every wild town, not Heaven alone: Ashenreach was 209 MB over its 1000 MB, Brokenspire 84): while a town's
//    section stands, the texture streaming pool raised to rd.HvPoolMB23 (r.Streaming.PoolSize was 1000 MB, Heaven
//    asked 1347 and up to 1993: 347 MB over budget, the engine's "pool exhausted" over the pictures; mips dropped and loaded again as the view
//    turns are textures moving back and forth), put back as it was when the section goes or play ends.
// The measure: StartPan23 turns a camera of its own 2 degrees a second and reads the game's own frames back (the game viewport after it is
// drawn, TSR's output), aligns each frame on the next (the pan's shift found to a quarter pixel, both frames sampled half way so both are
// blurred alike) and reads what changes in the fine detail (the frame less its 5 x 5 mean) against how much fine detail there is.
#include "RD/RDSection.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDCombat.h"
#include "RD/RDGameInstance.h"
#include "RD/RDList25c.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialInterface.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ContentStreaming.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList23e, Log, All);

static TAutoConsoleVariable<int32> CVarRDHvOrigin23(TEXT("rd.HvOrigin23"), 1,
	TEXT("The list of 2026-12-03b (PR 5): 1 = Heaven's textured surfaces sampled about a town origin (MPC_HV23); 0 = about the world's origin, as before"));
static TAutoConsoleVariable<int32> CVarRDHvGround23(TEXT("rd.HvGround23"), 1,
	TEXT("The list of 2026-12-03b (PR 5): 1 = the drawn ground sunk under Heaven's streets and paving, the markings 0.5 cm over the asphalt (a town built after it changes); 0 = as before"));
static TAutoConsoleVariable<int32> CVarRDHvAsphalt23(TEXT("rd.HvAsphalt23"), 1,
	TEXT("The list of 2026-12-03b (PR 5): 1 = Heaven's asphalt as 960 shimmer made it (plain mips, roughness 0.75 at least); 0 = MI_HV_Asphalt23Old on its pieces (the pack's sharpened normal, its own roughness)"));
static TAutoConsoleVariable<int32> CVarRDForgeLights23(TEXT("rd.ForgeLights23"), 1,
	TEXT("The list of 2026-12-03b (PR 5): 1 = Ashenreach's forges' and fire baskets' lights near a building's wall without shadows and with little flicker; 0 = as before"));
static TAutoConsoleVariable<float> CVarRDForgeNear23(TEXT("rd.ForgeNear23"), 600.f,
	TEXT("The list of 2026-12-03b (PR 5): how near a building's wall (cm) an Ashenreach forge's or fire basket's light is taken by rd.ForgeLights23"));
static TAutoConsoleVariable<float> CVarRDForgeFlicker23(TEXT("rd.ForgeFlicker23"), 0.25f,
	TEXT("The list of 2026-12-03b (PR 5): the share of its flicker such a light keeps under rd.ForgeLights23 1"));
static TAutoConsoleVariable<int32> CVarRDForgeFx23(TEXT("rd.ForgeFx23"), 1,
	TEXT("The list of 2026-12-03b (PR 5): 1 = Ashenreach's forges' sparks hidden where the forge stands within rd.ForgeNear23 of a building's wall; 0 = every forge's sparks shown, as before"));
static TAutoConsoleVariable<int32> CVarRDHvPool23(TEXT("rd.HvPool23"), 1,
	TEXT("The list of 2026-12-03b (PR 5): 1 = while a town's section stands (Heaven, the other cities, Brokenspire), the texture streaming pool (r.Streaming.PoolSize) raised to rd.HvPoolMB23 if smaller, put back after; 0 = as set"));
static TAutoConsoleVariable<int32> CVarRDHvPoolMB23(TEXT("rd.HvPoolMB23"), 2400,
	TEXT("The list of 2026-12-03b (PR 5): the streaming pool (MB) a town is given under rd.HvPool23 (Heaven asked up to 2216 MB in round e23)"));
static TAutoConsoleVariable<float> CVarRDForgeSparkNear23(TEXT("rd.ForgeSparkNear23"), 2500.f,
	TEXT("The list of 2026-12-03b (PR 5): how near a building's wall (cm) a forge's sparks are hidden under rd.ForgeFx23 1 (their streaks reach 20 m and more)"));
bool RDHvGround23() { return CVarRDHvGround23.GetValueOnGameThread() != 0; }

static const FName RDL23eForgeTag(TEXT("RDForge23"));
static const TCHAR* RDL23eMpcPath = TEXT("/Game/RandomDungeon/Heaven/MPC_HV23.MPC_HV23");
static const TCHAR* RDL23eAsphaltPath = TEXT("/Game/RandomDungeon/Heaven/MI_HV_Asphalt.MI_HV_Asphalt");
static const TCHAR* RDL23eAsphaltOldPath = TEXT("/Game/RandomDungeon/Heaven/MI_HV_Asphalt23Old.MI_HV_Asphalt23Old");
// (a multiple of every tile of SURF22: 240, 200, 400, 260, 300, 150 cm)
static constexpr double RDL23eOriginStep = 15600.0;

template <class T>
static T* RDL23eLoad(const TCHAR* Path)
{
	// (loaded once; a missing asset (960 shimmer not run) is asked for again only every 200th time)
	static TMap<FString, TWeakObjectPtr<UObject>> Cache;
	static TMap<FString, int32> Misses;
	if (TWeakObjectPtr<UObject>* W = Cache.Find(Path); W && W->IsValid()) return Cast<T>(W->Get());
	int32& Miss = Misses.FindOrAdd(Path);
	if (Miss > 0 && (Miss++ % 200) != 0) return nullptr;
	T* O = LoadObject<T>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (O) { Cache.Add(Path, O); Miss = 0; } else if (Miss == 0) Miss = 1;
	return O;
}

static float RDL23eTagNum(const UActorComponent* C, const TCHAR* Prefix, float Default)
{
	for (const FName& Tg : C->ComponentTags)
	{
		const FString S = Tg.ToString();
		if (S.StartsWith(Prefix, ESearchCase::CaseSensitive)) { const FString V = S.Mid(FCString::Strlen(Prefix)); if (V.IsNumeric()) return FCString::Atof(*V); }
	}
	return Default;
}

// ------------------------------------------------------------------------------------------------ Heaven's streaming pool
struct FRDPool23 { int32 Saved = -1; TWeakObjectPtr<ARDSection> Owner; bool bHooked = false; };
static FRDPool23 GRDPool23;

static IConsoleVariable* RDL23ePoolVar() { return IConsoleManager::Get().FindConsoleVariable(TEXT("r.Streaming.PoolSize")); }

static void RDL23ePoolRestore(const TCHAR* Why)
{
	FRDPool23& P = GRDPool23;
	if (P.Saved < 0) return;
	if (IConsoleVariable* V = RDL23ePoolVar()) V->Set(P.Saved, ECVF_SetByCode);
	UE_LOG(LogRDList23e, Log, TEXT("RDPOOL23 streaming pool back to %d MB (%s)"), P.Saved, Why);
	P.Saved = -1; P.Owner.Reset();
}

void RDHvPoolRelease23(const ARDSection* S)
{
	if (GRDPool23.Saved >= 0 && (!GRDPool23.Owner.IsValid() || GRDPool23.Owner.Get() == S)) RDL23ePoolRestore(TEXT("Heaven's section gone"));
}

static void RDL23ePoolTick(ARDSection* S, bool bHeaven)
{
	FRDPool23& P = GRDPool23;
	if (!P.bHooked)
	{
		// (play ended, a level closed: the editor keeps the console's values)
		FWorldDelegates::OnWorldCleanup.AddLambda([](UWorld*, bool, bool) { RDL23ePoolRestore(TEXT("world cleanup")); });
		P.bHooked = true;
	}
	if (P.Saved >= 0 && !P.Owner.IsValid()) RDL23ePoolRestore(TEXT("its section went"));
	const bool bWant = bHeaven && CVarRDHvPool23.GetValueOnGameThread() != 0;
	IConsoleVariable* V = RDL23ePoolVar();
	if (!V) return;
	if (bWant && P.Saved < 0)
	{
		const int32 Cur = V->GetInt(), Want = CVarRDHvPoolMB23.GetValueOnGameThread();
		if (Cur >= Want) return;
		P.Saved = Cur; P.Owner = S;
		V->Set(Want, ECVF_SetByCode);
		UE_LOG(LogRDList23e, Log, TEXT("RDPOOL23 Heaven: streaming pool %d MB -> %d MB (now reads %d)"), Cur, Want, V->GetInt());
	}
	else if (!bWant && P.Saved >= 0 && P.Owner.Get() == S) RDL23ePoolRestore(TEXT("rd.HvPool23 0"));
}

float ARDSection::WallDist23(const FVector& World) const
{
	// (the distance to the nearest building tile (a room's) within 25 m: its tile box, in the section's frame)
	if (!Generator) return 1e9f;
	const float Ts = Generator->TileSize;
	const FVector3f Loc = FVector3f(World - GetActorLocation());
	const int32 Cx = FMath::FloorToInt(Loc.X / Ts), Cy = FMath::FloorToInt(Loc.Y / Ts);
	const int32 Reach = FMath::CeilToInt(2500.f / Ts);
	float Best = 1e9f;
	for (int32 Dx = -Reach; Dx <= Reach; ++Dx)
		for (int32 Dy = -Reach; Dy <= Reach; ++Dy)
		{
			const FIntPoint T(Cx + Dx, Cy + Dy);
			if (!In(T) || Type[Idx(T)] != 1) continue;
			const float Ex = FMath::Max3(T.X * Ts - Loc.X, 0.f, Loc.X - (T.X + 1) * Ts), Ey = FMath::Max3(T.Y * Ts - Loc.Y, 0.f, Loc.Y - (T.Y + 1) * Ts);
			Best = FMath::Min(Best, FMath::Sqrt(Ex * Ex + Ey * Ey));
		}
	return Best;
}

void ARDSection::ForgeLight23(UPointLightComponent* L)
{
	if (!L || !Generator || Generator->TownPlan != 2) return;
	const float Best = WallDist23(L->GetComponentLocation());
	L->ComponentTags.Add(RDL23eForgeTag);
	L->ComponentTags.Add(FName(*FString::Printf(TEXT("W%d"), FMath::Min(FMath::RoundToInt(Best), 99999))));
	L->ComponentTags.Add(FName(*FString::Printf(TEXT("S%d"), L->CastShadows ? 1 : 0)));
}

void ARDSection::Shimmer23Tick(float Now)
{
	if (!Generator) return;
	UWorld* Wd = GetWorld();
	// ---- Heaven's (and the Office's) textures' origin: every frame, set only when it differs
	if (IsModernTheme26() && Wd)
		if (UMaterialParameterCollection* Mpc = RDL23eLoad<UMaterialParameterCollection>(RDL23eMpcPath))
		{
			FLinearColor Want(0.f, 0.f, 0.f, 0.f);
			if (CVarRDHvOrigin23.GetValueOnGameThread() != 0)
			{
				const FVector P = GetActorLocation();
				Want = FLinearColor((float)(FMath::RoundToDouble(P.X / RDL23eOriginStep) * RDL23eOriginStep), (float)(FMath::RoundToDouble(P.Y / RDL23eOriginStep) * RDL23eOriginStep),
					(float)(FMath::RoundToDouble(P.Z / RDL23eOriginStep) * RDL23eOriginStep), 0.f);
			}
			if (!UKismetMaterialLibrary::GetVectorParameterValue(this, Mpc, TEXT("Origin")).Equals(Want, 0.5f))
			{
				UKismetMaterialLibrary::SetVectorParameterValue(this, Mpc, TEXT("Origin"), Want);
				UE_LOG(LogRDList23e, Log, TEXT("RDSHIMMER23 textures' origin (%.0f, %.0f, %.0f)"), Want.R, Want.G, Want.B);
			}
		}
	if (Now < Shimmer23Next) return;
	Shimmer23Next = Now + 0.5f;
	// ---- Heaven's streaming pool (raised while its section stands: RDHvPoolRelease23 in Destroyed, the world's cleanup)
	if (Wd && Wd->IsGameWorld()) RDL23ePoolTick(this, Generator->bTown && Generator->GetSection(FIntPoint::ZeroValue) == this);
	// ---- Heaven's asphalt: the old material on every slot that wears the new one, or none
	if (Theme == FName(TEXT("Heaven")))
	{
		UMaterialInterface* New = RDL23eLoad<UMaterialInterface>(RDL23eAsphaltPath);
		UMaterialInterface* Old = RDL23eLoad<UMaterialInterface>(RDL23eAsphaltOldPath);
		if (New && Old)
		{
			const bool bOld = CVarRDHvAsphalt23.GetValueOnGameThread() == 0;
			TInlineComponentArray<UStaticMeshComponent*> Cs(this);
			for (UStaticMeshComponent* C : Cs)
			{
				const UStaticMesh* Sm = C ? C->GetStaticMesh() : nullptr;
				if (!Sm) continue;
				for (int32 I = 0; I < Sm->GetStaticMaterials().Num(); ++I)
				{
					if (Sm->GetMaterial(I) != New) continue;
					UMaterialInterface* Cur = C->OverrideMaterials.IsValidIndex(I) ? C->OverrideMaterials[I].Get() : nullptr;
					UMaterialInterface* WantM = bOld ? Old : nullptr;
					if (Cur != WantM) C->SetMaterial(I, WantM);
				}
			}
		}
	}
	// ---- Ashenreach's forges and fire baskets
	if (Generator->TownPlan == 2)
	{
		const bool bOn = CVarRDForgeLights23.GetValueOnGameThread() != 0;
		const float Near = CVarRDForgeNear23.GetValueOnGameThread(), Keep = FMath::Clamp(CVarRDForgeFlicker23.GetValueOnGameThread(), 0.f, 1.f);
		for (FFlicker& F : Flickers)
		{
			UPointLightComponent* L = F.Light;
			if (!L || !L->ComponentHasTag(RDL23eForgeTag)) continue;
			const bool bTake = bOn && RDL23eTagNum(L, TEXT("W"), 1e9f) <= Near;
			const float Orig = RDL23eTagNum(L, TEXT("F"), 0.15f);
			F.Amount = bTake ? Orig * Keep : Orig;
			// (the list of 2026-12-07, PR 3 (884 dist16 u25b: Ashenreach 10 lights casting past 20 m): a shadow's distance is the town's rule's
			// (RDList16d.cpp, every 0.25 s); this pass set every untaken light built to cast back on every 0.5 s, whatever its distance. Here a
			// taken light is only turned off and marked, and 16d leaves it off)
			static const FName RDL23eTakenTag(TEXT("RDForgeTaken23"));
			if (!RDForgeShadow25On())          // (rd.ForgeShadow25 0: as list 23 made it)
			{
				L->ComponentTags.Remove(RDL23eTakenTag);
				const bool bShadow = !bTake && RDL23eTagNum(L, TEXT("S"), 1.f) > 0.5f;
				if (L->CastShadows != bShadow) L->SetCastShadows(bShadow);
			}
			else if (bTake) { L->ComponentTags.AddUnique(RDL23eTakenTag); if (L->CastShadows) L->SetCastShadows(false); }
			else L->ComponentTags.Remove(RDL23eTakenTag);
			if (bTake && FMath::Abs(Keep) < KINDA_SMALL_NUMBER) L->SetIntensity(F.Base);
		}
		const TObjectPtr<UNiagaraSystem>* Sp = Generator->Effects.Find(TEXT("ForgeSparks"));
		if (Sp && *Sp)
		{
			const bool bHideNear = CVarRDForgeFx23.GetValueOnGameThread() != 0;
			TInlineComponentArray<UNiagaraComponent*> Ns(this);
			for (UNiagaraComponent* Nc : Ns)
			{
				if (!Nc || Nc->GetAsset() != Sp->Get()) continue;
				const bool bShow = !bHideNear || WallDist23(Nc->GetComponentLocation()) > CVarRDForgeSparkNear23.GetValueOnGameThread();
				if (Nc->IsVisible() != bShow) Nc->SetVisibility(bShow);
			}
		}
	}
}

FString ARDSection::GetShimmer23() const
{
	FLinearColor O(0, 0, 0, 0);
	if (UMaterialParameterCollection* Mpc = RDL23eLoad<UMaterialParameterCollection>(RDL23eMpcPath)) O = UKismetMaterialLibrary::GetVectorParameterValue(const_cast<ARDSection*>(this), Mpc, TEXT("Origin"));
	int32 AsOld = 0, As = 0, Lights = 0, NearN = 0, Shadowless = 0, SparksShown = 0, Sparks = 0;
	const UMaterialInterface* New = RDL23eLoad<UMaterialInterface>(RDL23eAsphaltPath);
	const UMaterialInterface* Old = RDL23eLoad<UMaterialInterface>(RDL23eAsphaltOldPath);
	TInlineComponentArray<UStaticMeshComponent*> Cs(this);
	for (const UStaticMeshComponent* C : Cs)
	{
		const UStaticMesh* Sm = C ? C->GetStaticMesh() : nullptr;
		if (!Sm || !New) continue;
		for (int32 I = 0; I < Sm->GetStaticMaterials().Num(); ++I)
			if (Sm->GetMaterial(I) == New) { ++As; if (Old && C->GetMaterial(I) == Old) ++AsOld; }
	}
	const float Near = CVarRDForgeNear23.GetValueOnGameThread();
	TInlineComponentArray<UPointLightComponent*> Ls(this);
	for (const UPointLightComponent* L : Ls)
	{
		if (!L || !L->ComponentHasTag(RDL23eForgeTag)) continue;
		++Lights;
		if (RDL23eTagNum(L, TEXT("W"), 1e9f) <= Near) { ++NearN; if (!L->CastShadows) ++Shadowless; }
	}
	if (Generator)
		if (const TObjectPtr<UNiagaraSystem>* Sp = Generator->Effects.Find(TEXT("ForgeSparks")); Sp && *Sp)
		{
			TInlineComponentArray<UNiagaraComponent*> Ns(const_cast<ARDSection*>(this));
			for (const UNiagaraComponent* Nc : Ns) if (Nc && Nc->GetAsset() == Sp->Get()) { ++Sparks; if (Nc->IsVisible()) ++SparksShown; }
		}
	return FString::Printf(TEXT("shimmer23|%.0f|%.0f|%d|%d|%d|%d|%d|%d|%d"), O.R, O.G, AsOld, As, Lights, NearN, Shadowless, SparksShown, Sparks);
}

// ------------------------------------------------------------------------------------------------ the pan's measure
struct FRDPan23
{
	TWeakObjectPtr<ARDDungeonGenerator> Gen;
	TWeakObjectPtr<ACameraActor> Cam;
	TWeakObjectPtr<AActor> OldTarget;
	TWeakObjectPtr<APlayerController> Pc;
	FViewport* Vp = nullptr;
	FDelegateHandle Handle;
	FRotator Rot = FRotator::ZeroRotator;
	float Rate = 2.f;
	int32 Frames = 30, Warm = 12, Seen = 0;
	double LastT = 0.0, FirstT = 0.0, LastRecT = 0.0;
	FIntRect Roi;
	FString Dir, File, Result;
	TArray<TArray<float>> Lum;
	TArray<FColor> First;
	bool bRunning = false;
};
static FRDPan23 GRDPan23;

static void RDL23eFinish(const FString& Result)
{
	FRDPan23& P = GRDPan23;
	if (P.Handle.IsValid()) { UGameViewportClient::OnViewportRendered().Remove(P.Handle); P.Handle.Reset(); }
	if (APlayerController* Pc = P.Pc.Get())
	{
		AActor* Back = P.OldTarget.IsValid() ? P.OldTarget.Get() : Pc->GetPawn();
		if (Back) Pc->SetViewTarget(Back);
	}
	if (ACameraActor* C = P.Cam.Get()) C->Destroy();
	P.Cam.Reset(); P.Vp = nullptr; P.bRunning = false;
	P.Result = Result;
	P.Lum.Empty(); P.First.Empty();
	UE_LOG(LogRDList23e, Log, TEXT("RDPAN23 %s: %s"), *P.File, *Result);
}

static float RDL23eBil(const TArray<float>& Im, int32 W, int32 H, float X, float Y)
{
	X = FMath::Clamp(X, 0.f, W - 1.001f); Y = FMath::Clamp(Y, 0.f, H - 1.001f);
	const int32 X0 = (int32)X, Y0 = (int32)Y;
	const float Fx = X - X0, Fy = Y - Y0;
	const float* R0 = Im.GetData() + Y0 * W + X0;
	const float* R1 = R0 + W;
	return (R0[0] * (1.f - Fx) + R0[1] * Fx) * (1.f - Fy) + (R1[0] * (1.f - Fx) + R1[1] * Fx) * Fy;
}

/** the image less its mean over 5 x 5 (its fine detail) */
static void RDL23eHighPass(const TArray<float>& Im, int32 W, int32 H, TArray<float>& Out)
{
	TArray<float> Tmp; Tmp.SetNumZeroed(W * H); Out.SetNumZeroed(W * H);
	for (int32 Y = 0; Y < H; ++Y)
		for (int32 X = 0; X < W; ++X)
		{
			float S = 0.f; int32 C = 0;
			for (int32 K = -2; K <= 2; ++K) { const int32 Xx = X + K; if (Xx < 0 || Xx >= W) continue; S += Im[Y * W + Xx]; ++C; }
			Tmp[Y * W + X] = S / C;
		}
	for (int32 Y = 0; Y < H; ++Y)
		for (int32 X = 0; X < W; ++X)
		{
			float S = 0.f; int32 C = 0;
			for (int32 K = -2; K <= 2; ++K) { const int32 Yy = Y + K; if (Yy < 0 || Yy >= H) continue; S += Tmp[Yy * W + X]; ++C; }
			Out[Y * W + X] = Im[Y * W + X] - S / C;
		}
}

static FString RDL23eMeasure(const TArray<TArray<float>>& L, int32 W, int32 H, float Fps, TArray<FColor>& Heat)
{
	const int32 N = L.Num();
	if (N < 3 || W < 96 || H < 64) return TEXT("fail|too few frames or too small a box");
	TArray<TArray<float>> Hp; Hp.SetNum(N);
	for (int32 K = 0; K < N; ++K) RDL23eHighPass(L[K], W, H, Hp[K]);
	// (half size, for the whole-pixel search)
	const int32 Wh = W / 2, Hh = H / 2;
	TArray<TArray<float>> Half; Half.SetNum(N);
	for (int32 K = 0; K < N; ++K)
	{
		Half[K].SetNumZeroed(Wh * Hh);
		for (int32 Y = 0; Y < Hh; ++Y)
			for (int32 X = 0; X < Wh; ++X)
				Half[K][Y * Wh + X] = 0.25f * (L[K][(2 * Y) * W + 2 * X] + L[K][(2 * Y) * W + 2 * X + 1] + L[K][(2 * Y + 1) * W + 2 * X] + L[K][(2 * Y + 1) * W + 2 * X + 1]);
	}
	const int32 Rx = 8, Ry = 4, Mg = 24;
	TArray<double> HeatAcc; HeatAcc.SetNumZeroed(W * H);
	TArray<float> Ratios, Dfull, Dhp, Ehp, PSx, PSy;
	double Sx = 0.0, Sy = 0.0;
	for (int32 K = 0; K + 1 < N; ++K)
	{
		const TArray<float>& Ah = Half[K]; const TArray<float>& Bh = Half[K + 1];
		// (B(x) = A(x + s): the whole-pixel shift on the half-size frames)
		int32 Bx = 0, By = 0; double BestC = 1e30;
		for (int32 Sy_ = -Ry; Sy_ <= Ry; ++Sy_)
			for (int32 Sx_ = -Rx; Sx_ <= Rx; ++Sx_)
			{
				double C = 0.0; int32 Nn = 0;
				for (int32 Y = Ry + 1; Y < Hh - Ry - 1; Y += 2)
					for (int32 X = Rx + 1; X < Wh - Rx - 1; X += 2) { C += FMath::Abs(Bh[Y * Wh + X] - Ah[(Y + Sy_) * Wh + X + Sx_]); ++Nn; }
				C /= FMath::Max(Nn, 1);
				if (C < BestC) { BestC = C; Bx = Sx_; By = Sy_; }
			}
		// (a quarter pixel at full size, both frames sampled half way: A(x + s/2) against B(x - s/2), blurred alike)
		const TArray<float>& A = L[K]; const TArray<float>& B = L[K + 1];
		float Fx = 2.f * Bx, Fy = 2.f * By; BestC = 1e30;
		const float Cx0 = 2.f * Bx, Cy0 = 2.f * By;
		for (int32 J = -5; J <= 5; ++J)
			for (int32 I = -5; I <= 5; ++I)
			{
				const float Tx = Cx0 + I * 0.25f, Ty = Cy0 + J * 0.25f;
				double C = 0.0; int32 Nn = 0;
				for (int32 Y = Mg; Y < H - Mg; Y += 3)
					for (int32 X = Mg; X < W - Mg; X += 3)
					{
						C += FMath::Abs(RDL23eBil(A, W, H, X + Tx * 0.5f, Y + Ty * 0.5f) - RDL23eBil(B, W, H, X - Tx * 0.5f, Y - Ty * 0.5f)); ++Nn;
					}
				C /= FMath::Max(Nn, 1);
				if (C < BestC) { BestC = C; Fx = Tx; Fy = Ty; }
			}
		Sx += Fx; Sy += Fy; PSx.Add(Fx); PSy.Add(Fy);
		const TArray<float>& HA = Hp[K]; const TArray<float>& HB = Hp[K + 1];
		double Df = 0.0, Dh = 0.0, Eh = 0.0; int32 Nn = 0;
		for (int32 Y = Mg; Y < H - Mg; ++Y)
			for (int32 X = Mg; X < W - Mg; ++X)
			{
				Df += FMath::Abs(RDL23eBil(A, W, H, X + Fx * 0.5f, Y + Fy * 0.5f) - RDL23eBil(B, W, H, X - Fx * 0.5f, Y - Fy * 0.5f));
				const float D = FMath::Abs(RDL23eBil(HA, W, H, X + Fx * 0.5f, Y + Fy * 0.5f) - RDL23eBil(HB, W, H, X - Fx * 0.5f, Y - Fy * 0.5f));
				Dh += D; HeatAcc[Y * W + X] += D;
				Eh += 0.5f * (FMath::Abs(HA[Y * W + X]) + FMath::Abs(HB[Y * W + X]));
				++Nn;
			}
		Df /= FMath::Max(Nn, 1); Dh /= FMath::Max(Nn, 1); Eh /= FMath::Max(Nn, 1);
		Dfull.Add((float)Df); Dhp.Add((float)Dh); Ehp.Add((float)Eh); Ratios.Add((float)(Dh / FMath::Max(Eh, 0.05)));
	}
	// (the blinks (the coordinator's review of the first run: the pair's change read the resampling and TSR's smear as much as any shimmer, and
	// every asphalt read 0.48 whatever was changed): a pixel of the middle frame of three that stands apart from both its neighbours, aligned
	// on it, by more than 12 grey levels and half its own edge's step (an edge's resampling is no blink), the same way from both, while the
	// two neighbours agree with each other: what a player sees as a texel flashing. Their share of the box, and the flicker: the second
	// difference against the first (1: the frames alternate, 0: every change is smooth))
	TArray<double> BlinkAcc; BlinkAcc.SetNumZeroed(W * H);
	TArray<float> Blinks;
	double D2Sum = 0.0, D1Sum = 0.0;
	const float BlinkT = 12.f;
	for (int32 K = 1; K + 1 < N; ++K)
	{
		const TArray<float>& Pv = L[K - 1]; const TArray<float>& Md = L[K]; const TArray<float>& Nx = L[K + 1];
		const float S1x = PSx[K - 1], S1y = PSy[K - 1], S2x = PSx[K], S2y = PSy[K];
		int64 Nb = 0, Nn = 0;
		for (int32 Y = Mg; Y < H - Mg; ++Y)
			for (int32 X = Mg; X < W - Mg; ++X)
			{
				const int32 I = Y * W + X;
				const float M0 = Md[I];
				const float A0 = RDL23eBil(Pv, W, H, X + S1x, Y + S1y), B0 = RDL23eBil(Nx, W, H, X - S2x, Y - S2y);
				const float Gr = FMath::Max(FMath::Max(FMath::Abs(M0 - Md[I - 1]), FMath::Abs(M0 - Md[I + 1])), FMath::Max(FMath::Abs(M0 - Md[I - W]), FMath::Abs(M0 - Md[I + W])));
				const float Da = M0 - A0, Db = M0 - B0;
				D2Sum += FMath::Abs(Da + Db); D1Sum += FMath::Abs(Da) + FMath::Abs(Db);
				const float Tt = BlinkT + 0.5f * Gr;
				if (FMath::Abs(Da) > Tt && FMath::Abs(Db) > Tt && Da * Db > 0.f && FMath::Abs(A0 - B0) < 0.5f * FMath::Min(FMath::Abs(Da), FMath::Abs(Db))) { ++Nb; BlinkAcc[I] += 1.0; }
				++Nn;
			}
		Blinks.Add((float)((double)Nb / FMath::Max<int64>(Nn, 1)));
	}
	float BlinkMax = 0.f; for (const float B_ : Blinks) BlinkMax = FMath::Max(BlinkMax, B_);
	const float Flicker = D1Sum > 0.0 ? (float)(D2Sum / D1Sum) : 0.f;
	// (the sparkle: how the fine detail's amount itself changes from frame to frame (shift-free), and the brightness's)
	TArray<float> En, Lu;          // (and the sparkle's fast part below: what is left of each frame's fine detail after its neighbours' mean)
	for (int32 K = 0; K < N; ++K)
	{
		double E = 0.0, Lm = 0.0; int32 Nn = 0;
		for (int32 Y = Mg; Y < H - Mg; ++Y) for (int32 X = Mg; X < W - Mg; ++X) { E += FMath::Abs(Hp[K][Y * W + X]); Lm += L[K][Y * W + X]; ++Nn; }
		En.Add((float)(E / FMath::Max(Nn, 1))); Lu.Add((float)(Lm / FMath::Max(Nn, 1)));
	}
	auto Mean = [](const TArray<float>& V) { double S = 0.0; for (const float X : V) S += X; return V.Num() ? (float)(S / V.Num()) : 0.f; };
	// (the sparkle's fast part (round f23): a frame's fine detail against the mean of its two neighbours, over the mean: a window's edge
	// coming into the box changes the detail slowly and leaves this alone; a texture flickering from frame to frame does not)
	float SparkHf = 0.f;
	{
		double Sh = 0.0, Se = 0.0;
		for (int32 K = 1; K + 1 < En.Num(); ++K) { Sh += FMath::Abs(En[K] - 0.5f * (En[K - 1] + En[K + 1])); Se += En[K]; }
		SparkHf = Se > 1e-6 ? (float)(Sh / Se) : 0.f;
	}
	auto Cov = [&](const TArray<float>& V) { const float M = Mean(V); double S = 0.0; for (const float X : V) S += FMath::Square(X - M); return V.Num() > 1 && M > 1e-3f ? (float)(FMath::Sqrt(S / (V.Num() - 1)) / M) : 0.f; };
	TArray<float> Sorted = Ratios; Sorted.Sort();
	const float Median = Sorted[Sorted.Num() / 2], Max = Sorted.Last();
	Heat.SetNumUninitialized(W * H);
	// (the map: where the pixels blinked (red, by how often) over the fine detail's change (grey))
	for (int32 I = 0; I < W * H; ++I)
	{
		const uint8 G = (uint8)FMath::Clamp(HeatAcc[I] / FMath::Max(N - 1, 1) * 12.0, 0.0, 160.0);
		const uint8 Rr = BlinkAcc[I] > 0.0 ? (uint8)FMath::Clamp(120.0 + BlinkAcc[I] * 45.0, 0.0, 255.0) : G;
		Heat[I] = FColor(Rr, BlinkAcc[I] > 0.0 ? 0 : G, BlinkAcc[I] > 0.0 ? 0 : G, 255);
	}
	TArray<float> BS = Blinks; BS.Sort();
	return FString::Printf(TEXT("done|%d|%d|%d|%.1f|%.3f|%.3f|%.3f|%.4f|%.4f|%.4f|%.4f|%.4f|%.2f|%.2f|%.1f|%.6f|%.6f|%.6f|%.4f|%.5f"), N, W, H, Fps, Mean(Dfull), Mean(Dhp), Mean(Ehp), Mean(Ratios), Median, Max,
		Cov(En), Cov(Lu), (float)(Sx / FMath::Max(N - 1, 1)), (float)(Sy / FMath::Max(N - 1, 1)), Mean(Lu), Mean(Blinks), BS.Num() ? BS[BS.Num() / 2] : 0.f, BlinkMax, Flicker, SparkHf);
}

static void RDL23eSavePng(const FString& Path, int32 W, int32 H, const TArray<FColor>& Px)
{
	if (Px.Num() != W * H) return;
	TArray64<uint8> Png;
	FImageUtils::PNGCompressImageArray(W, H, TArrayView64<const FColor>(Px.GetData(), Px.Num()), Png);
	FFileHelper::SaveArrayToFile(Png, *Path);
}

static void RDL23eFrame(FViewport* Vp)
{
	FRDPan23& P = GRDPan23;
	if (!P.bRunning || Vp != P.Vp) return;
	if (!P.Gen.IsValid() || !P.Cam.IsValid()) { RDL23eFinish(TEXT("fail|the world or the camera went away")); return; }
	const double T = FPlatformTime::Seconds();
	const double Dt = FMath::Clamp(T - P.LastT, 0.0, 0.5);
	P.LastT = T;
	if (P.Seen < P.Warm) ++P.Seen;
	else
	{
		TArray<FColor> Px;
		if (!Vp->ReadPixels(Px, FReadSurfaceDataFlags(RCM_UNorm, CubeFace_MAX), P.Roi) || Px.Num() != P.Roi.Area()) { RDL23eFinish(TEXT("fail|the frame was not read")); return; }
		if (P.Lum.Num() == 0) { P.First = Px; for (FColor& C_ : P.First) C_.A = 255; P.FirstT = T; }          // (alpha 0 as read: the PNG looked white)
		P.LastRecT = T;
		TArray<float>& Lm = P.Lum.AddDefaulted_GetRef();
		Lm.SetNumUninitialized(Px.Num());
		for (int32 I = 0; I < Px.Num(); ++I) Lm[I] = 0.2126f * Px[I].R + 0.7152f * Px[I].G + 0.0722f * Px[I].B;
		if (P.Lum.Num() >= P.Frames)
		{
			const int32 W = P.Roi.Width(), H = P.Roi.Height();
			const float Fps = P.LastRecT > P.FirstT ? (float)((P.Lum.Num() - 1) / (P.LastRecT - P.FirstT)) : 0.f;
			TArray<FColor> Heat;
			const FString R = RDL23eMeasure(P.Lum, W, H, Fps, Heat);
			if (!P.Dir.IsEmpty())
			{
				RDL23eSavePng(FPaths::Combine(P.Dir, P.File + TEXT("_first.png")), W, H, P.First);
				RDL23eSavePng(FPaths::Combine(P.Dir, P.File + TEXT("_heat.png")), W, H, Heat);
			}
			RDL23eFinish(R);
			return;
		}
	}
	// (the turn for the next frame: DegPerSec at a nominal 20 frames a second, a frame at a time. Round f23: turned by the real time, a pan at
	// 3.9 frames a second swept 10 px a frame against 2.8 at 14.4, three times the wall; windows came into the box and left it, and the
	// sparkle read that (0.233 against 0.041). Every pan now sweeps the same view whatever the frame rate)
	(void)Dt;
	P.Rot.Yaw += P.Rate / 20.f;
	P.Cam->SetActorRotation(P.Rot);
}

bool ARDDungeonGenerator::StartPan23(FVector At, FRotator Rot, float Fov, float DegPerSec, int32 Frames, int32 Warm, float RoiX0, float RoiY0, float RoiX1, float RoiY1, const FString& Dir, const FString& File)
{
	if (GRDPan23.bRunning) RDL23eFinish(TEXT("fail|stopped by a new pan"));
	UWorld* Wd = GetWorld();
	APlayerController* Pc = UGameplayStatics::GetPlayerController(this, 0);
	UGameViewportClient* Gvc = Wd ? Wd->GetGameViewport() : nullptr;
	if (!Wd || !Pc || !Gvc || !Gvc->Viewport) { GRDPan23.Result = TEXT("fail|no game viewport"); return false; }
	const FIntPoint Sz = Gvc->Viewport->GetSizeXY();
	FRDPan23& P = GRDPan23;
	P = FRDPan23();
	P.Roi = FIntRect(FMath::Clamp(FMath::RoundToInt32(RoiX0 * Sz.X), 0, Sz.X - 1), FMath::Clamp(FMath::RoundToInt32(RoiY0 * Sz.Y), 0, Sz.Y - 1),
		FMath::Clamp(FMath::RoundToInt32(RoiX1 * Sz.X), 1, Sz.X), FMath::Clamp(FMath::RoundToInt32(RoiY1 * Sz.Y), 1, Sz.Y));
	if (P.Roi.Width() < 96 || P.Roi.Height() < 64) { P.Result = TEXT("fail|the box is too small"); return false; }
	FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACameraActor* Cam = Wd->SpawnActor<ACameraActor>(At, Rot, Sp);
	if (!Cam) { P.Result = TEXT("fail|no camera"); return false; }
	Cam->GetCameraComponent()->SetFieldOfView(Fov);
	Cam->GetCameraComponent()->SetConstraintAspectRatio(false);
	P.Gen = this; P.Cam = Cam; P.Pc = Pc; P.OldTarget = Pc->GetViewTarget(); P.Vp = Gvc->Viewport;
	P.Rot = Rot; P.Rate = DegPerSec; P.Frames = FMath::Clamp(Frames, 3, 120); P.Warm = FMath::Clamp(Warm, 0, 600);
	P.Dir = Dir; P.File = File; P.LastT = FPlatformTime::Seconds(); P.bRunning = true; P.Result = TEXT("running|0");
	Pc->SetViewTarget(Cam);
	P.Handle = UGameViewportClient::OnViewportRendered().AddStatic(&RDL23eFrame);
	UE_LOG(LogRDList23e, Log, TEXT("RDPAN23 %s at (%.0f, %.0f, %.0f) yaw %.1f pitch %.1f, %.1f deg/s, box %s"), *File, At.X, At.Y, At.Z, Rot.Yaw, Rot.Pitch, DegPerSec, *P.Roi.ToString());
	return true;
}

FString ARDDungeonGenerator::GetPan23() const
{
	return GRDPan23.bRunning ? FString::Printf(TEXT("running|%d"), GRDPan23.Lum.Num()) : GRDPan23.Result;
}

void ARDDungeonGenerator::StopPan23()
{
	if (GRDPan23.bRunning) RDL23eFinish(TEXT("fail|stopped"));
}

FString ARDDungeonGenerator::GetStreaming23() const
{
	// (the coordinator's review: "Texture streaming pool exhausted (250 to 435 MB over budget)" stood over Heaven's pictures: mips dropped and
	// brought back as the view turns are textures moving back and forth. The pool, what the view asks for, and the shortfall, in MB)
	if (!IStreamingManager::Get().IsRenderAssetStreamingEnabled(EStreamableRenderAssetType::None)) return TEXT("streaming|off");
	IRenderAssetStreamingManager& Sm = IStreamingManager::Get().GetRenderAssetStreamingManager();
	const IConsoleVariable* Pv = RDL23ePoolVar();
	return FString::Printf(TEXT("streaming|%.0f|%.0f|%.0f|%.0f|%d|%d"), Sm.GetPoolSize() / 1048576.0, Sm.GetRequiredPoolSize() / 1048576.0, Sm.GetMemoryOverBudget() / 1048576.0, Sm.GetMaxEverRequired() / 1048576.0,
		Pv ? Pv->GetInt() : -1, GRDPool23.Saved);
}

bool ARDDungeonGenerator::RebuildHere23()
{
	// (as the Structures line's rebuild (RebuildForModes21): saved and loaded where she stands, the town built again with the switches as they are now)
	// (PR 6, d23b: a second rebuild in one step came back false with nothing said: every refusal says why now)
	if (bMenuDryRun || !bTown || (PlayerCombat && PlayerCombat->IsDead()))
	{
		UE_LOG(LogTemp, Warning, TEXT("RDREBUILD23 refused: dry run %d, town %d, dead %d"), bMenuDryRun ? 1 : 0, bTown ? 1 : 0, PlayerCombat && PlayerCombat->IsDead() ? 1 : 0);
		return false;
	}
	if (InBuilding17 >= 0) LeaveBuilding17();
	if (InWild17 >= 0 || PendingWild17 >= 0) UnloadWild17();
	SetMenuOpen(false);
	if (!SaveGameNow(TEXT("shimmer23"), TEXT("shimmer"), FString()))
	{
		UE_LOG(LogTemp, Warning, TEXT("RDREBUILD23 refused: the save was not written (her pawn %d, the game instance %d)"), UGameplayStatics::GetPlayerPawn(this, 0) ? 1 : 0, URDGameInstance::Of(this) ? 1 : 0);
		return false;
	}
	const bool bOk = LoadGameFrom(TEXT("shimmer23"));
	UGameplayStatics::DeleteGameInSlot(TEXT("shimmer23"), 0);
	return bOk;
}
