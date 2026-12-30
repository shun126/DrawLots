#pragma once

#include "DrawLotsProbabilityDistribution.h"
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

			const FProbabilityDistribution Distribution(Weights);
			PositiveCount = Distribution.GetPositiveCount();

			Rates.Reserve(Weights.Num());
			ExcludedRates.Reserve(Weights.Num());
			for (uint8 Weight : Weights)
			{
				Rates.Add(Distribution.GetRate(Weight, false));
				ExcludedRates.Add(Distribution.GetRate(Weight, true));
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
