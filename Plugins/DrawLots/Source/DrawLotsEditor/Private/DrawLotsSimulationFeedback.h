#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

namespace DrawLotsEditor
{
	// All inputs that affect the currently displayed cumulative hit probability.
	struct FSuggestionInputs
	{
		uint64 WeightRevision = 0;
		int32 Target = 0;
		int32 Draws = 0;
		bool bExcludePrevious = false;

		bool operator==(const FSuggestionInputs& Other) const
		{
			return WeightRevision == Other.WeightRevision && Target == Other.Target &&
				Draws == Other.Draws && bExcludePrevious == Other.bExcludePrevious;
		}
	};

	class FSuggestionTextCache
	{
	public:
		FText Get(const FSuggestionInputs& Inputs, TFunctionRef<FText()> Compute)
		{
			if (!bCached || !(Inputs == CachedInputs))
			{
				CachedText = Compute();
				CachedInputs = Inputs;
				bCached = true;
			}
			return CachedText;
		}
	private:
		FSuggestionInputs CachedInputs;
		FText CachedText;
		bool bCached = false;
	};

	inline bool IsWithinEntryWorkLimit(uint32 Count, int32 Steps, int64 Limit, int32 Target = INDEX_NONE)
	{
		return Steps > 0 && int64(Count) * Steps <= Limit &&
			(Target == INDEX_NONE || (Target >= 0 && uint32(Target) < Count));
	}

	// Only successful simulations rotate the two report snapshots.
	struct FSimulationFeedback
	{
		FText Status;
		FText Current;
		FText Previous;

		void RecordSuccessfulRun(const FText& Report)
		{
			Previous = Current;
			Current = Report;
			Status = FText::GetEmpty();
		}
	};
}
