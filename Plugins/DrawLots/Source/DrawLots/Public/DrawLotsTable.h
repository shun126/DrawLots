#pragma once
#include "CoreMinimal.h"
#include "UObject/SoftObjectPtr.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Math/RandomStream.h"
#include "DrawLotsTable.generated.h"

USTRUCT(BlueprintType)
struct DRAWLOTS_API FDrawLotsEntry
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DrawLots")
	FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DrawLots")
	TSoftObjectPtr<UObject> Item;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DrawLots", meta=(ClampMin="0"))
	int32 Weight = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DrawLots", meta=(ClampMin="0"))
	int32 Cooldown = 0;
};

UENUM(BlueprintType)
enum class EDrawLotsMode : uint8
{
	Weighted,
	ShuffleBag
};

USTRUCT(BlueprintType)
struct DRAWLOTS_API FDrawLotsTable
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DrawLots")
	TArray<FDrawLotsEntry> Entries;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DrawLots")
	EDrawLotsMode Mode = EDrawLotsMode::Weighted;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="DrawLots")
	bool bExcludePrevious = false;
};

// Keep one state per independent source/player. Tables are configuration only.
USTRUCT(BlueprintType)
struct DRAWLOTS_API FDrawLotsState
{
	GENERATED_BODY()
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="DrawLots")
	int32 LastIndex = INDEX_NONE;
	UPROPERTY()
	TArray<int32> RemainingCooldown;
	UPROPERTY()
	TArray<int32> BagUsed;
	UPROPERTY()
	int32 EntryCount = INDEX_NONE;
	UPROPERTY()
	EDrawLotsMode Mode = EDrawLotsMode::Weighted;
	void Reset() { *this = FDrawLotsState(); }
};

UENUM(BlueprintType)
enum class EDrawLotsExclusion : uint8
{
	Eligible,
	ZeroWeight,
	Cooldown,
	AlreadyInBag,
	PreviousEntry
};

USTRUCT(BlueprintType)
struct DRAWLOTS_API FDrawLotsTraceEntry
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly, Category="DrawLots")
	FName Name;
	UPROPERTY(BlueprintReadOnly, Category="DrawLots")
	int32 BaseWeight = 0;
	UPROPERTY(BlueprintReadOnly, Category="DrawLots")
	int32 AdjustedWeight = 0;
	UPROPERTY(BlueprintReadOnly, Category="DrawLots")
	int32 RemainingCooldown = 0;
	UPROPERTY(BlueprintReadOnly, Category="DrawLots")
	EDrawLotsExclusion Exclusion = EDrawLotsExclusion::ZeroWeight;
};

USTRUCT(BlueprintType)
struct DRAWLOTS_API FDrawLotsTrace
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly, Category="DrawLots")
	FString TablePath;
	UPROPERTY(BlueprintReadOnly, Category="DrawLots")
	TArray<FDrawLotsTraceEntry> Entries;
	UPROPERTY(BlueprintReadOnly, Category="DrawLots")
	int32 SelectedIndex = INDEX_NONE;
	UPROPERTY(BlueprintReadOnly, Category="DrawLots")
	int64 EligibleTotal = 0;
	UPROPERTY(BlueprintReadOnly, Category="DrawLots")
	int32 SeedBefore = 0;
	UPROPERTY(BlueprintReadOnly, Category="DrawLots")
	bool bForced = false;
	UPROPERTY(BlueprintReadOnly, Category="DrawLots")
	FString Failure;
};

UCLASS()
class DRAWLOTS_API UDrawLotsTableLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category="DrawLots|Table")
	static int32 DrawTable(const FDrawLotsTable& Table, UPARAM(ref) FDrawLotsState& State,
		UPARAM(ref) FRandomStream& Stream);

	// WeightMultipliers are keyed by entry name; absent entries use 1.0.
	// Nonfinite or nonpositive multipliers disable an entry for this attempt.
	// ForceIndex is a development-only override and must still be eligible.
	UFUNCTION(BlueprintCallable, Category="DrawLots|Table")
	static int32 DrawTableDetailed(const FDrawLotsTable& Table, UPARAM(ref) FDrawLotsState& State,
		UPARAM(ref) FRandomStream& Stream, const TMap<FName, float>& WeightMultipliers,
		FDrawLotsTrace& Trace, int32 ForceIndex = -1);

	UFUNCTION(BlueprintCallable, Category="DrawLots|Debug")
	static void LogTrace(const FDrawLotsTrace& Trace);

	// Independent batch selection. No repeated entry within the returned batch.
	// Stops early if fewer positive candidates exist than requested.
	UFUNCTION(BlueprintCallable, Category="DrawLots|Table")
	static TArray<int32> DrawWithoutReplacement(const FDrawLotsTable& Table, int32 Count,
		UPARAM(ref) FRandomStream& Stream);

	UFUNCTION(BlueprintCallable, Category="DrawLots|Table")
	static void ResetTableState(UPARAM(ref) FDrawLotsState& State) { State.Reset(); }
};
