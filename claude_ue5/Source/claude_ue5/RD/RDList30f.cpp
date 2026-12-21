// The user's list of 2026-12-19 (docs/improvements30.txt; the plan docs/improvements30_plan.md), PR 8: the squares' frame rate.
// -RDCvars=<name>=<value>;<name>=<value>... sets console variables as the engine starts, in any package (in Shipping only the game's own
// rd.* variables: the engine's are compiled out of a Shipping build's console), so a switch's cost is measured in the same Shipping or
// Development package as its default. Each value is read back and logged (RDCVARS30), and written to the -RDPerf file as a
// "cvars30|<name>|<asked>|<read>|<ok>" line; a variable not found, refused in Shipping or read back different ends the run (exit 3), so
// perf_mistward.ps1 counts its leg as not done and no measure is taken under a switch that was not set.
// (PR #316's review) The game's own rules set some rd.* variables later (the Options page's rd.Upscaler, -RDSquareDynRes=, -RDDusk29=):
// every asked variable is read again each second for the whole run, and one set back writes "cvars30|<name>|<asked>|<read>|0|late" and
// ends the run the same way. A bool variable reads "true" / "false": asked 1 / 0, it is the same.
#include "CoreMinimal.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Misc/DelayedAutoRegister.h"
#include "Misc/CoreDelegates.h"
#include "GenericPlatform/GenericPlatformMisc.h"
#include "Containers/Ticker.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList30f, Log, All);

namespace
{
	// (a bool's "true" / "false" as 1 / 0, so an asked 1 or 0 compares as a number)
	FString RDCv30Num(const FString& S)
	{
		if (S.Equals(TEXT("true"), ESearchCase::IgnoreCase)) return TEXT("1");
		if (S.Equals(TEXT("false"), ESearchCase::IgnoreCase)) return TEXT("0");
		return S;
	}

	bool RDCv30Same(const FString& AskedIn, const FString& ReadIn)
	{
		const FString Asked = RDCv30Num(AskedIn), Read = RDCv30Num(ReadIn);
		if (Asked == Read) return true;
		if (Asked.IsNumeric() && Read.IsNumeric()) return FMath::IsNearlyEqual(FCString::Atod(*Asked), FCString::Atod(*Read), 1e-4);
		return Asked.Equals(Read, ESearchCase::IgnoreCase);
	}

	struct FRDCv30Asked { FString Name, Value; };
	TArray<FRDCv30Asked> GRDCv30Asked;
	FString GRDCv30PerfFile;
	FTSTicker::FDelegateHandle GRDCv30Tick;

	void RDCv30Write(const FString& Lines)
	{
		if (!GRDCv30PerfFile.IsEmpty() && !Lines.IsEmpty())
			FFileHelper::SaveStringToFile(Lines, *GRDCv30PerfFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
	}

	// (each second of the run: a variable the game set back after the start's read ends the run as a refused one does)
	bool RDCv30Recheck(float)
	{
		FString Lines; int32 Bad = 0;
		for (const FRDCv30Asked& A : GRDCv30Asked)
		{
			IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(*A.Name);
			const FString Read = V ? V->GetString() : FString(TEXT("missing"));
			if (V && RDCv30Same(A.Value, Read)) continue;
			++Bad;
			UE_LOG(LogRDList30f, Error, TEXT("RDCVARS30 %s asked %s read %s later in the run: set back by the game"), *A.Name, *A.Value, *Read);
			Lines += FString::Printf(TEXT("cvars30|%s|%s|%s|0|late\n"), *A.Name, *A.Value, *Read);
		}
		if (!Bad) return true;
		RDCv30Write(Lines);
		UE_LOG(LogRDList30f, Error, TEXT("RDCVARS30 %d set back: the run ends (exit 3)"), Bad);
		FPlatformMisc::RequestExitWithStatus(false, 3);
		return false;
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
			if (!bOk) ++Bad; else GRDCv30Asked.Add({ Name, Value });
			UE_LOG(LogRDList30f, Log, TEXT("RDCVARS30 %s asked %s read %s%s"), *Name, *Value, *Read, bOk ? TEXT("") : TEXT(" MISMATCH"));
			Lines += FString::Printf(TEXT("cvars30|%s|%s|%s|%d\n"), *Name, *Value, *Read, bOk ? 1 : 0);
		}
		GRDCv30PerfFile = PerfFile;
		RDCv30Write(Lines);
		if (Bad)
		{
			UE_LOG(LogRDList30f, Error, TEXT("RDCVARS30 %d of %d not set: the run ends (exit 3)"), Bad, Items.Num());
			FPlatformMisc::RequestExitWithStatus(false, 3);
			return;
		}
		if (GRDCv30Asked.Num()) GRDCv30Tick = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&RDCv30Recheck), 1.0f);
	}
}

// (at the engine's init's end every module's variables are registered; the game's own rules read theirs as play starts)
static FDelayedAutoRegisterHelper GRDCv30Register(EDelayedRegisterRunPhase::EndOfEngineInit, []() { RDCv30Apply(); });
