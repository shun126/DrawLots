#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DrawLotsTable.h"
#include "DrawLotsDataAsset.generated.h"

class UDrawLotsDataAsset;

USTRUCT(BlueprintType)
struct DRAWLOTS_API FDrawLotsHierarchyState
{
	GENERATED_BODY()
	UPROPERTY()
	TSoftObjectPtr<UDrawLotsDataAsset> Root;
	UPROPERTY()
	TMap<FString, FDrawLotsState> States;
	void Reset() { *this = FDrawLotsHierarchyState(); }
};

USTRUCT(BlueprintType)
struct DRAWLOTS_API FDrawLotsHierarchyResult
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly, Category="DrawLots")
	TSoftObjectPtr<UDrawLotsDataAsset> LeafTable;
	UPROPERTY(BlueprintReadOnly, Category="DrawLots")
	int32 LeafIndex = INDEX_NONE;
	UPROPERTY(BlueprintReadOnly, Category="DrawLots")
	TSoftObjectPtr<UObject> Item;
	UPROPERTY(BlueprintReadOnly, Category="DrawLots")
	TArray<FDrawLotsTrace> Steps;
	UPROPERTY(BlueprintReadOnly, Category="DrawLots")
	FString Failure;
};

UCLASS(BlueprintType)
class DRAWLOTS_API UDrawLotsDataAsset : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="DrawLots")
	FDrawLotsTable Table;

	// Entry index -> child table; entries without child tables are leaves.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="DrawLots")
	TMap<int32, TObjectPtr<UDrawLotsDataAsset>> ChildTables;

	// Traversal advances the state and stream, so Blueprint must execute it explicitly.
	UFUNCTION(BlueprintCallable, BlueprintPure=false, Category="DrawLots|Hierarchy")
	bool DrawHierarchy(UPARAM(ref) FDrawLotsHierarchyState& State,
		UPARAM(ref) FRandomStream& Stream, const TMap<FName, float>& WeightMultipliers,
		FDrawLotsHierarchyResult& Result) const;

	UFUNCTION(BlueprintCallable, Category="DrawLots|Hierarchy")
	bool ValidateHierarchy(TArray<FString>& Errors) const;

	UFUNCTION(BlueprintCallable, Category="DrawLots|Hierarchy")
	static void ResetHierarchy(UPARAM(ref) FDrawLotsHierarchyState& State) { State.Reset(); }
	UFUNCTION(BlueprintPure, Category="DrawLots")
	TSoftObjectPtr<UObject> GetItem(int32 Index) const
	{
		return Table.Entries.IsValidIndex(Index) ? Table.Entries[Index].Item : TSoftObjectPtr<UObject>();
	}

	// Keep State and Stream external and distinct for each source.
	// The asset is read-only, but the caller-owned state and stream are mutated.
	UFUNCTION(BlueprintCallable, BlueprintPure=false, Category="DrawLots")
	int32 Draw(UPARAM(ref) FDrawLotsState& State, UPARAM(ref) FRandomStream& Stream) const
	{
		return UDrawLotsTableLibrary::DrawTable(Table, State, Stream);
	}
};
