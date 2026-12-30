#pragma once

#include "CoreMinimal.h"

namespace DrawLotsEditor
{
	// Compute distribution totals once; each subsequent rate lookup is constant time.
	struct FProbabilityDistribution
	{
		explicit FProbabilityDistribution(const TArray<uint8>& Weights)
		{
			for (uint8 Weight : Weights)
			{
				Total += Weight;
				PositiveCount += Weight > 0 ? 1 : 0;
			}

			// The no-repeat Markov chain has stationary mass w * (S - w).
			for (uint8 Weight : Weights)
				Mass += double(Weight) * (Total - Weight);
		}

		double GetRate(uint8 Weight, bool bExcludePrevious) const
		{
			if (bExcludePrevious)
				return Mass > 0 ? double(Weight) * (Total - Weight) / Mass : 0.0;
			return Total > 0 ? double(Weight) / Total : 0.0;
		}

		int32 GetPositiveCount() const { return PositiveCount; }

	private:
		int64 Total = 0;
		double Mass = 0;
		int32 PositiveCount = 0;
	};
}
