// The user's list of 2026-12-19 (docs/improvements30.txt; the plan docs/improvements30_plan.md), PR 8: the squares' frame rate.
// -RDCvars=<name>=<value>;<name>=<value>... sets console variables as the engine starts, in any package (in Shipping only the game's own
// rd.* variables: the engine's are compiled out of a Shipping build's console), so a switch's cost is measured in the same Shipping or
// Development package as its default. Each value is read back and logged (RDCVARS30), and written to the -RDPerf file as a
// "cvars30|<name>|<asked>|<read>|<ok>" line; a variable not found, refused in Shipping or read back different ends the run (exit 3), so
// perf_mistward.ps1 counts its leg as not done and no measure is taken under a switch that was not set.
#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Misc/DelayedAutoRegister.h"
#include "Misc/CoreDelegates.h"
#include "GenericPlatform/GenericPlatformMisc.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList30f, Log, All);

namespace
{
	bool RDCv30Same(const FString& Asked, const FString& Read)
	{
		if (Asked == Read) return true;
		if (Asked.IsNumeric() && Read.IsNumeric()) return FMath::IsNearlyEqual(FCString::Atod(*Asked), FCString::Atod(*Read), 1e-4);
		return Asked.Equals(Read, ESearchCase::IgnoreCase);
	}

	void RDCv30Apply()
	{
		FString Spec;
		if (!FParse::Value(FCommandLine::Get(), TEXT("RDCvars="), Spec, false)) return;
		Spec.TrimQuotesInline();
		FString PerfFile; FParse::Value(FCommandLine::Get(), TEXT("RDPerf="), PerfFile);
		PerfFile.TrimQuotesInline();
		TArray<FString> Items; Spec.ParseIntoArray(Items, TEXT(";"), true);
		FString Lines; int32 Bad = 0;
		for (FString It : Items)
		{
			It.TrimStartAndEndInline();
			FString Name, Value;
			if (!It.Split(TEXT("="), &Name, &Value)) { ++Bad; UE_LOG(LogRDList30f, Error, TEXT("RDCVARS30 not <name>=<value>: '%s'"), *It); Lines += FString::Printf(TEXT("cvars30|%s|||0\n"), *It); continue; }
			Name.TrimStartAndEndInline(); Value.TrimStartAndEndInline();
#if UE_BUILD_SHIPPING
			if (!Name.StartsWith(TEXT("rd."), ESearchCase::IgnoreCase))
			{
				++Bad; UE_LOG(LogRDList30f, Error, TEXT("RDCVARS30 %s: only rd.* in a Shipping package"), *Name);
				Lines += FString::Printf(TEXT("cvars30|%s|%s|shipping|0\n"), *Name, *Value); continue;
			}
#endif
			IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(*Name);
			if (!V) { ++Bad; UE_LOG(LogRDList30f, Error, TEXT("RDCVARS30 %s: no such variable"), *Name); Lines += FString::Printf(TEXT("cvars30|%s|%s|missing|0\n"), *Name, *Value); continue; }
			V->Set(*Value, ECVF_SetByCommandline);
			const FString Read = V->GetString(); const bool bOk = RDCv30Same(Value, Read);
			if (!bOk) ++Bad;
			UE_LOG(LogRDList30f, Log, TEXT("RDCVARS30 %s asked %s read %s%s"), *Name, *Value, *Read, bOk ? TEXT("") : TEXT(" MISMATCH"));
			Lines += FString::Printf(TEXT("cvars30|%s|%s|%s|%d\n"), *Name, *Value, *Read, bOk ? 1 : 0);
		}
		if (!PerfFile.IsEmpty())
			FFileHelper::SaveStringToFile(Lines, *PerfFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
		if (Bad)
		{
			UE_LOG(LogRDList30f, Error, TEXT("RDCVARS30 %d of %d not set: the run ends (exit 3)"), Bad, Items.Num());
			FPlatformMisc::RequestExitWithStatus(false, 3);
		}
	}
}

// (at the engine's init's end every module's variables are registered; the game's own rules read theirs as play starts)
static FDelayedAutoRegisterHelper GRDCv30Register(EDelayedRegisterRunPhase::EndOfEngineInit, []() { RDCv30Apply(); });
