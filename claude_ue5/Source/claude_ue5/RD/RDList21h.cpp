// The user's list of 2026-12-01 (docs/improvements21.txt; the plan docs/improvements21_plan.md), PR 3: Heaven's looks and lifts.
//   "in the city of heaven, some corners, floors, and panels in heaven have shimmering aberrations where the texture shifts constantly"
//   and "in citizens' homes, the floor of the lift shimmers": two faces on one plane, drawn in turn as the view moves (z-fighting). The
//   measure: CaptureFlicker21 pictures one view twice in base colour (no light, no exposure, no temporal blending), the camera moved 5 mm
//   sideways between them. An ordinary surface's colour hardly changes in 5 mm, a silhouette's edge moves by a pixel at most; two faces on
//   one plane swap over whole patches. The pixels that change past a threshold and have three of their four neighbours changed too (a
//   patch, not an edge's line) are the measure. The fixes are in RDHeaven20.cpp (the lift's platform, its stair's nosing: 954 heaven's
//   Heaven.Stair21), RDHeaven.cpp (the skyscrapers' stacked storeys) and RDTower24.cpp (the tower level's walls where they meet).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "TextureResource.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList21h, Log, All);

FString ARDDungeonGenerator::CaptureFlicker21(FVector At, FRotator Rot, float Fov, int32 Width, int32 Height, const FString& Folder, const FString& File, int32 Threshold)
{
	Width = FMath::Clamp(Width, 64, 2048); Height = FMath::Clamp(Height, 64, 2048);
	USceneCaptureComponent2D* Cap = NewObject<USceneCaptureComponent2D>(this);
	UTextureRenderTarget2D* Rt = UKismetRenderingLibrary::CreateRenderTarget2D(this, Width, Height, RTF_RGBA8_SRGB);
	if (!Cap || !Rt) return TEXT("none");
	Cap->bCaptureEveryFrame = false; Cap->bCaptureOnMovement = false; Cap->FOVAngle = Fov;
	Cap->CaptureSource = ESceneCaptureSource::SCS_BaseColor;
	Cap->TextureTarget = Rt;
	Cap->RegisterComponent();
	if (APawn* Pw = UGameplayStatics::GetPlayerPawn(this, 0)) Cap->HiddenActors.Add(Pw);
	const FVector Right = FRotationMatrix(Rot).GetUnitAxis(EAxis::Y);
	TArray<FColor> Px[2];
	for (int32 I = 0; I < 2; ++I)
	{
		Cap->SetWorldLocationAndRotation(At + Right * (I * 0.5f), Rot);
		Cap->CaptureScene(); Cap->CaptureScene();
		if (FTextureRenderTargetResource* Res = Rt->GameThread_GetRenderTargetResource()) Res->ReadPixels(Px[I]);
		if (!Folder.IsEmpty()) UKismetRenderingLibrary::ExportRenderTarget(this, Rt, Folder, FString::Printf(TEXT("%s_%d.png"), *File, I));
	}
	Cap->DestroyComponent();
	if (Px[0].Num() != Width * Height || Px[1].Num() != Width * Height) return TEXT("none");
	TArray<uint8> Ch; Ch.Init(0, Width * Height);
	int32 Changed = 0;
	for (int32 I = 0; I < Width * Height; ++I)
	{
		const FColor A = Px[0][I], B = Px[1][I];
		const int32 D = FMath::Max3(FMath::Abs(A.R - B.R), FMath::Abs(A.G - B.G), FMath::Abs(A.B - B.B));
		if (D > Threshold) { Ch[I] = 1; ++Changed; }
	}
	// (a patch: three of its four neighbours changed too; an edge moved by a pixel is a line, with at most two)
	int32 Patch = 0, MinX = Width, MinY = Height, MaxX = -1, MaxY = -1;
	for (int32 Y = 1; Y < Height - 1; ++Y)
		for (int32 X = 1; X < Width - 1; ++X)
		{
			const int32 I = Y * Width + X;
			if (!Ch[I]) continue;
			if (Ch[I - 1] + Ch[I + 1] + Ch[I - Width] + Ch[I + Width] >= 3) { ++Patch; MinX = FMath::Min(MinX, X); MinY = FMath::Min(MinY, Y); MaxX = FMath::Max(MaxX, X); MaxY = FMath::Max(MaxY, Y); }
		}
	// (PR #173's review: two faces on one plane that hold still between the two pictures swap nothing, yet one picture shows the fight as a
	// comb: along the line where the faces' depths cross, single pixels of one colour between two of the other (the lift's platform flush
	// with the street's floor drew the floor's white through it in sawtoothed wedges; fixed, clean edges). A spike: a pixel unlike both
	// neighbours on a row or a column, those two alike; an anti-aliased edge steps through, it does not spike)
	int32 Comb = 0;
	{
		const TArray<FColor>& P = Px[0];
		auto Dif = [](const FColor& A, const FColor& B) { return FMath::Max3(FMath::Abs(A.R - B.R), FMath::Abs(A.G - B.G), FMath::Abs(A.B - B.B)); };
		for (int32 Y = 1; Y < Height - 1; ++Y)
			for (int32 X = 1; X < Width - 1; ++X)
			{
				const int32 I = Y * Width + X;
				const bool bRow = Dif(P[I], P[I - 1]) > Threshold && Dif(P[I], P[I + 1]) > Threshold && Dif(P[I - 1], P[I + 1]) <= Threshold / 2;
				const bool bCol = Dif(P[I], P[I - Width]) > Threshold && Dif(P[I], P[I + Width]) > Threshold && Dif(P[I - Width], P[I + Width]) <= Threshold / 2;
				Comb += (bRow || bCol) ? 1 : 0;
			}
	}
	const FString Out = FString::Printf(TEXT("%d|%d|%.5f|%d|%d|%d|%d|%d"), Changed, Patch, (float)Patch / (Width * Height), MinX, MinY, MaxX, MaxY, Comb);
	UE_LOG(LogRDList21h, Log, TEXT("RDFLICKER21 %s at (%.0f, %.0f, %.0f): %d changed, %d in patches"), *File, At.X, At.Y, At.Z, Changed, Patch);
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetLiftDoors21() const
{
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	return S ? S->GetLiftDoors21() : TArray<FString>();
}
