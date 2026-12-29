// The list of 2026-12-28, PR 8: "at 12-16 seconds in this video, dinosaur movement stutters". Four causes, each read in the code and measured by the recorder below:
//   - past 37 m a body took a new pose 20, 8 or 3 times a second (rd.FarPose32) while it moved every frame: the legs stepped, the body slid between them. A body that walks
//     takes a pose every frame to 90 m, 30 a second to 200 m, 15 beyond; one that stands keeps list 32's rates;
//   - the walking clip went on and off at one speed (25 cm/s): a slow walker at it switched clips over and over. It starts at 25 and ends at 10;
//   - a herd's steering sent each body to its place anew five times a second, at its own full walk: it caught its moving place up, stood, fell behind and walked again. It
//     walks at the herd's own pace now, led by it, and a way already given is left alone (a body held up by a trunk could never tell that it was).
//   - thinking only every third or fourth frame far off, it was given its input in that frame alone (see Repeat34): it started and braked to a stand each time.
// rd.Gait34 0: as before.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDMonster.h"
#include "RD/RDSection.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarRDGait34(TEXT("rd.Gait34"), 1, TEXT("A walking monster far off posed as often as it moves, its walk not flickering, a herd walking at its own pace (1), or as before (0)"));

bool RDGait34On() { return CVarRDGait34.GetValueOnGameThread() != 0; }

bool ARDMonster::Walks34(float Speed) const { return Speed > (bWalkingAnim && RDGait34On() ? 10.f : 25.f); }

float ARDMonster::FarInterval34(int32 Mode, float Interval) const
{
	if (Mode == 0 || !RDGait34On() || GetVelocity().Size2D() < 10.f) return Interval;
	return Mode == 1 ? 0.f : Mode == 2 ? 1.f / 30.f : 1.f / 15.f;
}

void ARDMonster::HerdGo34(const FVector& Place, const FVector& Drift, bool bFar)
{
	const float Now = GetWorld()->GetTimeSeconds(), Vh = Drift.Size2D();
	if (Now < HoldUntil34) return;          // (it was held up: its own pause first)
	FVector Aim = Place;
	if (Vh > 10.f)
	{
		// (how far behind its place it is, along the herd's way: a little faster behind, a little slower ahead)
		const float Behind = FVector::DotProduct((Place - GetActorLocation()) * FVector(1, 1, 0), Drift / Vh);
		HerdSpeed34 = FMath::Clamp(Vh + Behind * 0.25f, FMath::Min(ClipSpeed * 0.4f, WalkSpeed), WalkSpeed);
		if (Behind < -400.f) { HerdSpeed34 = 0.f; Path.Reset(); WaitTime = 0.5f; return; }          // (well ahead: it stands till its place comes; its old way kept, it walked it at full speed)
		Aim += Drift * 8.f;
	}
	else
	{
		HerdSpeed34 = 0.f;
		if (!bFar) return;
	}
	if (Path.Num() > 0 && FVector::Dist2D(Goal, Aim) < (Vh > 10.f ? 150.f : 50.f)) return;
	Path.Reset(); Path.Add(Aim); Goal = Aim; WaitTime = 0.f;
}

void ARDMonster::AddMovementInput(FVector WorldDirection, float ScaleValue, bool bForce)
{
	// (the headless runs' logs: an input that is no number, once in some hours, and its body turned to no way at all from then on. Not taken; where it stood and where it was going are said, once a monster)
	if (WorldDirection.ContainsNaN() || !FMath::IsFinite(ScaleValue))
	{
		if (!bNan34)
		{
			bNan34 = true; const FVector L = GetActorLocation();
			UE_LOG(LogTemp, Warning, TEXT("RDNAN34 %s %u: branch %s, input %s x %f, at %s, to %s (%d left), stuck %f, repaths %d, speed %s, walk %f"), *MonsterName.ToString(), SimId, *CombatBranch.ToString(), *WorldDirection.ToString(), ScaleValue,
				*L.ToString(), Path.Num() > 0 ? *Path[0].ToString() : TEXT("nowhere"), Path.Num(), StuckTime, Repaths, *GetVelocity().ToString(), GetCharacterMovement()->MaxWalkSpeed);
		}
		Path.Reset(); StuckTime = 0.f; return;
	}
	// (the first of a new thought: what was given again for the last one is taken back)
	if (GivenAt34 != SigTicks25) { GivenAt34 = SigTicks25; Given34 = FVector::ZeroVector; if (RDGait34On()) ConsumeMovementInputVector(); }
	Given34 += WorldDirection * ScaleValue;
	Super::AddMovementInput(WorldDirection, ScaleValue, bForce);
}

void ARDMonster::Repeat34()
{
	// (its movement after the generator, which gives the input: else it is a frame late, and that frame it brakes)
	if (ARDDungeonGenerator* G = Section ? Section->Generator : nullptr; G && RepeatAfter34.Get() != G) { GetCharacterMovement()->AddTickPrerequisiteActor(G); RepeatAfter34 = G; }
	if (GivenAt34 == SigTicks25 && !Given34.IsNearlyZero() && GetPendingMovementInputVector().IsNearlyZero()) Super::AddMovementInput(Given34, 1.f);
}

/** the recorder's: its herd's pace, how far its place and its way's end are, how long it still waits or is held up */
FString ARDMonster::HerdSay34() const
{
	const FVector L = GetActorLocation();
	return FString::Printf(TEXT("%.0f:%.0f:%.0f:%.1f:%.1f:%d"), HerdSpeed34, FVector::Dist2D(HomeAt, L), Path.Num() > 0 ? FVector::Dist2D(Path[0], L) : -1.f, WaitTime, HoldUntil34 - GetWorld()->GetTimeSeconds(), Repaths);
}

// ------------------------------------------------------------------------------------------------ the recorder
void ARDDungeonGenerator::ArmGait34(bool bOn, float RadiusM)
{
	Gait34R = bOn ? FMath::Max(RadiusM, 1.f) * 100.f : 0.f;
	if (bOn) Gait34.Reset();
}

void ARDDungeonGenerator::TickGait34(float Dt, const FVector& Her)
{
	if (Gait34R <= 0.f || Gait34.Num() >= 60000) return;
	const double T = GetWorld()->GetTimeSeconds();
	for (TActorIterator<ARDMonster> It(GetWorld()); It; ++It)
	{
		const FVector L = It->GetActorLocation(); const float D = FVector::Dist2D(L, Her);
		if (It->IsDead() || D > Gait34R) continue;
		// (the pose itself: a few bones where the drawn pose has them, in the body's own frame)
		FVector P = FVector::ZeroVector; const TArray<FTransform>& Cs = It->GetMesh()->GetComponentSpaceTransforms();
		for (int32 I = 1; I < Cs.Num(); I += FMath::Max(1, Cs.Num() / 12)) P += Cs[I].GetLocation();
		Gait34.Add(FString::Printf(TEXT("%.4f|%.4f|%u|%s|%.1f|%.2f|%.2f|%.1f|%d|%d|%d|%.3f|%s|%d"), T, Dt, It->GetUniqueID(), *It->MonsterName.ToString(), D / 100.f, L.X, L.Y, It->GetVelocity().Size2D(), (int32)It->IsWalkingAnim34(), It->FarMode32, It->IsAggro() ? 1 : 0, P.X + P.Y * 3.0 + P.Z * 7.0, *It->HerdSay34(), It->GetMesh()->WasRecentlyRendered(0.25f) ? 1 : 0));
	}
}
