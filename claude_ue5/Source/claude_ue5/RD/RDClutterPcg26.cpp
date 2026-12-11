// The user's list of 2026-12-09, PR 5: the clutter's two PCG nodes (RDClutterPcg26.h).
#include "RD/RDClutterPcg26.h"
#include "RD/RDClutter26.h"
#include "PCGContext.h"
#include "PCGPin.h"
#include "PCGCommon.h"
#include "Data/PCGBasePointData.h"
#include "Data/PCGSpatialData.h"
#include "Metadata/PCGMetadata.h"
#include "Metadata/PCGMetadataAttributeTpl.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDClutterPcg26, Log, All);

namespace
{
	const FName RDCl26AttrWater(TEXT("DWater")), RDCl26AttrPath(TEXT("DPath")), RDCl26AttrStall(TEXT("DStall")), RDCl26AttrDoor(TEXT("DDoor"));
	const FName RDCl26AttrZone(TEXT("Zone")), RDCl26AttrBld(TEXT("BldKind")), RDCl26AttrBldI(TEXT("Bld"));
}

// ================================================================================================ the zone's points
TArray<FPCGPinProperties> URDClutterPoints26Settings::InputPinProperties() const
{
	return TArray<FPCGPinProperties>();
}

TArray<FPCGPinProperties> URDClutterPoints26Settings::OutputPinProperties() const
{
	TArray<FPCGPinProperties> P;
	P.Emplace(PCGPinConstants::DefaultOutputLabel, FPCGDataTypeIdentifier{ EPCGDataType::Point });
	return P;
}

FPCGElementPtr URDClutterPoints26Settings::CreateElement() const
{
	return MakeShared<FRDClutterPoints26Element>();
}

bool FRDClutterPoints26Element::ExecuteInternal(FPCGContext* Context) const
{
	ARDClutter26* C = ARDClutter26::Running26();
	TArray<FRDClutterPoint26> Pts; TArray<float> Dens; FName Kind;
	if (C) C->PcgPoints(Pts, Dens, Kind);
	else UE_LOG(LogRDClutterPcg26, Warning, TEXT("RDCLUTTER26 pcg: the points node ran with no clutter job (a graph run outside ARDClutter26?)"));
	const FRDClutterKind26* K = C ? C->FindKind(Kind) : nullptr;

	UPCGBasePointData* Out = FPCGContext::NewPointData_AnyThread(Context);
	const int32 N = Pts.Num();
	Out->SetNumPoints(N);
	Out->AllocateProperties(EPCGPointNativeProperties::Transform | EPCGPointNativeProperties::Density | EPCGPointNativeProperties::BoundsMin
		| EPCGPointNativeProperties::BoundsMax | EPCGPointNativeProperties::Seed | EPCGPointNativeProperties::MetadataEntry);
	UPCGMetadata* Md = Out->MutableMetadata();
	FPCGMetadataAttribute<float>* AW = Md ? Md->CreateAttribute<float>(RDCl26AttrWater, 1e5f, true, false) : nullptr;
	FPCGMetadataAttribute<float>* AP = Md ? Md->CreateAttribute<float>(RDCl26AttrPath, 1e5f, true, false) : nullptr;
	FPCGMetadataAttribute<float>* AS = Md ? Md->CreateAttribute<float>(RDCl26AttrStall, 1e5f, true, false) : nullptr;
	FPCGMetadataAttribute<float>* AD = Md ? Md->CreateAttribute<float>(RDCl26AttrDoor, 1e5f, true, false) : nullptr;
	FPCGMetadataAttribute<int32>* AZ = Md ? Md->CreateAttribute<int32>(RDCl26AttrZone, 0, false, false) : nullptr;
	FPCGMetadataAttribute<int32>* AB = Md ? Md->CreateAttribute<int32>(RDCl26AttrBld, 255, false, false) : nullptr;
	FPCGMetadataAttribute<int32>* AI = Md ? Md->CreateAttribute<int32>(RDCl26AttrBldI, -1, false, false) : nullptr;
	{
		auto Tr = Out->GetTransformValueRange(true);
		auto De = Out->GetDensityValueRange(true);
		auto B0 = Out->GetBoundsMinValueRange(true);
		auto B1 = Out->GetBoundsMaxValueRange(true);
		auto Se = Out->GetSeedValueRange(true);
		auto Me = Out->GetMetadataEntryValueRange(true);
		const float Half = K ? FMath::Max(K->Prune * 0.5f, 1.f) : 50.f;
		for (int32 I = 0; I < N; ++I)
		{
			const FRDClutterPoint26& P = Pts[I];
			Tr[I] = (K && C) ? C->PointXf(*K, P) : FTransform(P.At);
			De[I] = Dens.IsValidIndex(I) ? Dens[I] : 0.f;
			// (the footprint self-pruning compares: the kind's pruning distance across, so two points closer than it overlap)
			B0[I] = FVector(-Half, -Half, 0.f); B1[I] = FVector(Half, Half, 2.f * Half);
			Se[I] = (int32)(P.Hash & 0x7fffffffu);
			if (Md)
			{
				Me[I] = Md->AddEntry();
				if (AW) AW->SetValue(Me[I], P.DWater);
				if (AP) AP->SetValue(Me[I], P.DPath);
				if (AS) AS->SetValue(Me[I], P.DStall);
				if (AD) AD->SetValue(Me[I], P.DDoor);
				if (AZ) AZ->SetValue(Me[I], (int32)P.Zone);
				if (AB) AB->SetValue(Me[I], (int32)P.BldKind);
				if (AI) AI->SetValue(Me[I], P.Bld);
			}
		}
	}
	FPCGTaggedData& O = Context->OutputData.TaggedData.Emplace_GetRef();
	O.Data = Out;
	O.Pin = PCGPinConstants::DefaultOutputLabel;
	UE_LOG(LogRDClutterPcg26, Verbose, TEXT("RDCLUTTER26 pcg points %s: %d"), *Kind.ToString(), N);
	return true;
}

// ================================================================================================ the spawner
TArray<FPCGPinProperties> URDClutterSpawn26Settings::InputPinProperties() const
{
	TArray<FPCGPinProperties> P;
	P.Emplace(PCGPinConstants::DefaultInputLabel, FPCGDataTypeIdentifier{ EPCGDataType::Point });
	return P;
}

TArray<FPCGPinProperties> URDClutterSpawn26Settings::OutputPinProperties() const
{
	TArray<FPCGPinProperties> P;
	P.Emplace(PCGPinConstants::DefaultOutputLabel, FPCGDataTypeIdentifier{ EPCGDataType::Point });
	return P;
}

FPCGElementPtr URDClutterSpawn26Settings::CreateElement() const
{
	return MakeShared<FRDClutterSpawn26Element>();
}

bool FRDClutterSpawn26Element::ExecuteInternal(FPCGContext* Context) const
{
	ARDClutter26* C = ARDClutter26::Running26();
	TArray<FRDClutterLayIn26> In;
	const FName Kind = C ? C->PcgKindNow() : NAME_None;

	const TArray<FPCGTaggedData> Inputs = Context->InputData.GetInputsByPin(PCGPinConstants::DefaultInputLabel);
	for (const FPCGTaggedData& Input : Inputs)
	{
		Context->OutputData.TaggedData.Add(Input);
		const UPCGSpatialData* Sd = Cast<UPCGSpatialData>(Input.Data);
		const UPCGBasePointData* Pd = Sd ? Sd->ToBasePointData(Context) : nullptr;
		if (!Pd) continue;
		const UPCGMetadata* Md = Pd->ConstMetadata();
		const FPCGMetadataAttribute<float>* AW = Md ? Md->GetConstTypedAttribute<float>(RDCl26AttrWater) : nullptr;
		const FPCGMetadataAttribute<int32>* AZ = Md ? Md->GetConstTypedAttribute<int32>(RDCl26AttrZone) : nullptr;
		const FPCGMetadataAttribute<int32>* AI = Md ? Md->GetConstTypedAttribute<int32>(RDCl26AttrBldI) : nullptr;
		const auto Tr = Pd->GetConstTransformValueRange();
		const auto Se = Pd->GetConstSeedValueRange();
		const auto Me = Pd->GetConstMetadataEntryValueRange();
		const int32 N = Pd->GetNumPoints();
		for (int32 I = 0; I < N; ++I)
		{
			FRDClutterLayIn26 L;
			L.Xf = Tr[I];
			L.Hash = (uint32)Se[I];
			const PCGMetadataEntryKey Key = Me.Num() > I ? Me[I] : PCGInvalidEntryKey;
			if (AW) L.DWater = AW->GetValueFromItemKey(Key);
			if (AZ) L.Zone = (ERDClutterZone26)FMath::Clamp(AZ->GetValueFromItemKey(Key), 0, (int32)ERDClutterZone26::Count - 1);
			if (AI) L.Bld = AI->GetValueFromItemKey(Key);
			In.Add(L);
		}
	}
	const int32 Laid = C ? C->PcgLay(Kind, In) : 0;
	UE_LOG(LogRDClutterPcg26, Verbose, TEXT("RDCLUTTER26 pcg spawn %s: %d points, %d laid"), *Kind.ToString(), In.Num(), Laid);
	return true;
}
