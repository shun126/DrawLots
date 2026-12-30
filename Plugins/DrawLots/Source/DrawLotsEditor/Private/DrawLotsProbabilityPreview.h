#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

namespace DrawLotsEditor
{
	// One snapshot for the entire Details preview, shared by status, bars and labels.
	class FProbabilityPreviewCache
	{
	public:
		void Invalidate() { bDirty = true; }

		void Refresh(TFunctionRef<bool(TArray<uint8>&)> Read)
		{
			if (!bDirty)
				return;

			bDirty = false;
			bAvailable = Read(Weights);
			Rates.Reset();
			ExcludedRates.Reset();
			PositiveCount = 0;
			if (!bAvailable)
			{
				Weights.Reset();
				return;
			}

			int64 Total = 0;
			for (uint8 Weight : Weights)
			{
				Total += Weight;
				PositiveCount += Weight > 0 ? 1 : 0;
			}

			// For the no-repeat Markov chain, the stationary mass is w * (S - w).
			double Mass = 0;
			for (uint8 Weight : Weights)
				Mass += double(Weight) * (Total - Weight);

			Rates.Reserve(Weights.Num());
			ExcludedRates.Reserve(Weights.Num());
			for (uint8 Weight : Weights)
			{
				Rates.Add(Total > 0 ? double(Weight) / Total : 0.0);
				ExcludedRates.Add(Mass > 0 ? double(Weight) * (Total - Weight) / Mass : 0.0);
			}
		}

		bool IsAvailable() const { return bAvailable; }
		int32 GetPositiveCount() const { return PositiveCount; }

		double GetRate(int32 Index, bool bExcludePrevious) const
		{
			const TArray<double>& SelectedRates = bExcludePrevious ? ExcludedRates : Rates;
			return SelectedRates.IsValidIndex(Index) ? SelectedRates[Index] : 0.0;
		}

	private:
		TArray<uint8> Weights;
		TArray<double> Rates;
		TArray<double> ExcludedRates;
		int32 PositiveCount = 0;
		bool bDirty = true;
		bool bAvailable = false;
	};
}
