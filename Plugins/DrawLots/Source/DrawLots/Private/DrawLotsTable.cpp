#include "DrawLotsTable.h"
#include "DrawLotsRandom.h"

int32 UDrawLotsTableLibrary::DrawTable(const FDrawLotsTable& Table, FDrawLotsState& State, FRandomStream& Stream)
{
	const int32 Count = Table.Entries.Num();
	if (State.EntryCount != Count || State.Mode != Table.Mode ||
		State.RemainingCooldown.Num() != Count || State.BagUsed.Num() != Count)
	{
		State.Reset();
		State.EntryCount = Count;
		State.Mode = Table.Mode;
		State.RemainingCooldown.Init(0, Count);
		State.BagUsed.Init(0, Count);
	}
	const bool bBag = Table.Mode == EDrawLotsMode::ShuffleBag;
	if (bBag)
	{
		bool bHasUnused = false;
		for (int32 i = 0; i < Count; ++i)
			bHasUnused |= Table.Entries[i].Weight > 0 && State.BagUsed[i] == 0;
		if (!bHasUnused)
			State.BagUsed.Init(0, Count);
	}
	auto EligibleWeight = [&](int32 Index) -> uint64
	{
		if (State.RemainingCooldown[Index] > 0 || (bBag && State.BagUsed[Index]) ||
			(Table.bExcludePrevious && State.LastIndex == Index))
			return 0;
		return uint64(FMath::Max(0, Table.Entries[Index].Weight));
	};
	uint64 Total = 0;
	for (int32 i = 0; i < Count; ++i)
		Total += EligibleWeight(i);
	int32 Result = INDEX_NONE;
	if (Total > 0)
	{
		uint64 Ticket = DrawLotsPrivate::RandomBelow(Total, &Stream);
		for (int32 i = 0; i < Count; ++i)
		{
			const uint64 Weight = EligibleWeight(i);
			if (Ticket < Weight)
			{
				Result = i;
				break;
			}
			Ticket -= Weight;
		}
	}
	// Every attempt advances the cooldown, even when no entry is eligible.
	for (int32& Remaining : State.RemainingCooldown)
		if (Remaining > 0)
			--Remaining;
	if (Result != INDEX_NONE)
	{
		State.LastIndex = Result;
		State.BagUsed[Result] = 1;
		State.RemainingCooldown[Result] = FMath::Max(0, Table.Entries[Result].Cooldown);
	}
	return Result;
}

TArray<int32> UDrawLotsTableLibrary::DrawWithoutReplacement(const FDrawLotsTable& Table, int32 Count, FRandomStream& Stream)
{
	FDrawLotsTable Batch = Table;
	Batch.Mode = EDrawLotsMode::ShuffleBag;
	Batch.bExcludePrevious = false;
	int32 Positive = 0;
	for (FDrawLotsEntry& Entry : Batch.Entries)
	{
		Positive += Entry.Weight > 0 ? 1 : 0;
		Entry.Cooldown = 0;
	}
	FDrawLotsState State;
	TArray<int32> Results;
	Count = FMath::Clamp(Count, 0, Positive);
	Results.Reserve(Count);
	for (int32 i = 0; i < Count; ++i)
	{
		const int32 Result = DrawTable(Batch, State, Stream);
		if (Result == INDEX_NONE)
			break;
		Results.Add(Result);
	}
	return Results;
}
