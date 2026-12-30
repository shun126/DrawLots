#include "DrawLotsTable.h"
#include "DrawLotsRandom.h"

DEFINE_LOG_CATEGORY_STATIC(LogDrawLotsTrace, Log, All);

namespace
{
int32 DrawInternal(const FDrawLotsTable& Table, FDrawLotsState& State, FRandomStream& Stream,
	const TMap<FName, float>* Multipliers, FDrawLotsTrace* Trace, int32 ForceIndex)
{
	const int32 Count = Table.Entries.Num();
#if UE_BUILD_SHIPPING || UE_BUILD_TEST
	ForceIndex = INDEX_NONE;
#endif
	if (Trace)
	{
		*Trace = FDrawLotsTrace();
		Trace->SeedBefore = Stream.GetCurrentSeed();
		Trace->Entries.SetNum(Count);
	}
	auto AdjustedWeight = [&](int32 Index) -> int32
	{
		const auto& Entry = Table.Entries[Index];
		const float* Multiplier = Multipliers ? Multipliers->Find(Entry.Name) : nullptr;
		if (!Multiplier)
			return FMath::Max(0, Entry.Weight);
		if (!FMath::IsFinite(*Multiplier) || *Multiplier <= 0 || Entry.Weight <= 0)
			return 0;
		const double Product = double(Entry.Weight) * *Multiplier;
		return int32(FMath::RoundToInt64(FMath::Min(Product, double(MAX_int32))));
	};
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
			bHasUnused |= AdjustedWeight(i) > 0 && State.BagUsed[i] == 0;
		if (!bHasUnused)
			State.BagUsed.Init(0, Count);
	}
	auto Reason = [&](int32 Index, int32 Weight) -> EDrawLotsExclusion
	{
		if (Weight <= 0) return EDrawLotsExclusion::ZeroWeight;
		if (State.RemainingCooldown[Index] > 0) return EDrawLotsExclusion::Cooldown;
		if (bBag && State.BagUsed[Index]) return EDrawLotsExclusion::AlreadyInBag;
		if (Table.bExcludePrevious && State.LastIndex == Index) return EDrawLotsExclusion::PreviousEntry;
		return EDrawLotsExclusion::Eligible;
	};
	auto EligibleWeight = [&](int32 Index) -> uint64
	{
		const int32 Weight = AdjustedWeight(Index);
		return Reason(Index, Weight) == EDrawLotsExclusion::Eligible ? uint64(Weight) : 0;
	};
	uint64 Total = 0;
	for (int32 i = 0; i < Count; ++i)
	{
		const int32 Weight = AdjustedWeight(i);
		const EDrawLotsExclusion Exclusion = Reason(i, Weight);
		if (Exclusion == EDrawLotsExclusion::Eligible)
			Total += Weight;
		if (Trace)
		{
			auto& Entry = Trace->Entries[i];
			Entry.Name = Table.Entries[i].Name;
			Entry.BaseWeight = Table.Entries[i].Weight;
			Entry.AdjustedWeight = Weight;
			Entry.RemainingCooldown = State.RemainingCooldown[i];
			Entry.Exclusion = Exclusion;
		}
	}
	int32 Result = INDEX_NONE;
	if (ForceIndex != INDEX_NONE)
	{
		if (Table.Entries.IsValidIndex(ForceIndex) && EligibleWeight(ForceIndex) > 0)
			Result = ForceIndex;
		else if (Trace)
			Trace->Failure = TEXT("Forced entry is invalid or excluded.");
	}
	else if (Total > 0)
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
	if (Trace)
	{
		Trace->SelectedIndex = Result;
		Trace->EligibleTotal = int64(Total);
		Trace->bForced = ForceIndex != INDEX_NONE && Result != INDEX_NONE;
		if (Result == INDEX_NONE && Trace->Failure.IsEmpty())
			Trace->Failure = TEXT("No eligible positive weight.");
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

}

int32 UDrawLotsTableLibrary::DrawTable(const FDrawLotsTable& Table, FDrawLotsState& State, FRandomStream& Stream)
{
	return DrawInternal(Table, State, Stream, nullptr, nullptr, INDEX_NONE);
}

int32 UDrawLotsTableLibrary::DrawTableDetailed(const FDrawLotsTable& Table, FDrawLotsState& State,
	FRandomStream& Stream, const TMap<FName, float>& WeightMultipliers, FDrawLotsTrace& Trace, int32 ForceIndex)
{
	return DrawInternal(Table, State, Stream, &WeightMultipliers, &Trace, ForceIndex);
}

void UDrawLotsTableLibrary::LogTrace(const FDrawLotsTrace& Trace)
{
#if !UE_BUILD_SHIPPING
	UE_LOG(LogDrawLotsTrace, Log, TEXT("%s seed=%d index=%d eligible=%lld forced=%d %s"),
		*Trace.TablePath, Trace.SeedBefore, Trace.SelectedIndex, (long long)Trace.EligibleTotal, Trace.bForced, *Trace.Failure);
	for (int32 i = 0; i < Trace.Entries.Num(); ++i)
	{
		const auto& Entry = Trace.Entries[i];
		UE_LOG(LogDrawLotsTrace, Log, TEXT("  [%d] %s base=%d adjusted=%d cooldown=%d reason=%s"), i,
			*Entry.Name.ToString(), Entry.BaseWeight, Entry.AdjustedWeight, Entry.RemainingCooldown,
			*StaticEnum<EDrawLotsExclusion>()->GetNameStringByValue(int64(Entry.Exclusion)));
	}
#endif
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
