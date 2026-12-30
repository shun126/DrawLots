#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DrawLotsTable.h"
#include "DrawLotsDataAsset.generated.h"

UCLASS(BlueprintType)
class DRAWLOTS_API UDrawLotsDataAsset : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="DrawLots")
	FDrawLotsTable Table;
	UFUNCTION(BlueprintPure, Category="DrawLots")
	TSoftObjectPtr<UObject> GetItem(int32 Index) const
	{
		return Table.Entries.IsValidIndex(Index) ? Table.Entries[Index].Item : TSoftObjectPtr<UObject>();
	}

	// Keep State and Stream external and distinct for each source.
	UFUNCTION(BlueprintCallable, Category="DrawLots")
	int32 Draw(UPARAM(ref) FDrawLotsState& State, UPARAM(ref) FRandomStream& Stream) const
	{
		return UDrawLotsTableLibrary::DrawTable(Table, State, Stream);
	}
};
