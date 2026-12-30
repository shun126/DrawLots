#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class IPropertyHandle;

namespace DrawLotsEditor
{
	bool ReadWeights(const TSharedRef<IPropertyHandle>& Handle, bool bObject, TArray<uint8>& Out);
	double Probability(const TArray<uint8>& Weights, int32 Index, bool bExcludePrevious);
	double HitProbability(const TArray<uint8>& Weights, int32 Target, int32 Draws, bool bExcludePrevious);
}

class SDrawLotsSimulation : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDrawLotsSimulation) {}
		SLATE_ARGUMENT(TSharedPtr<IPropertyHandle>, Property)
		SLATE_ARGUMENT(bool, Object)
		SLATE_ARGUMENT(TSharedPtr<bool>, Exclude)
	SLATE_END_ARGS()
	void Construct(const FArguments& Args);
private:
	TSharedPtr<IPropertyHandle> Property;
	TSharedPtr<bool> Exclude;
	bool bObject = false;
	int32 Trials = 10000;
	int32 Seed = 12345;
	int32 Target = 0;
	int32 Draws = 10;
	float Goal = 50;
	FText Report;
	FText Previous;
	FReply Simulate();
	FReply PreviewSuggestion();
	FReply ApplySuggestion();
	FText Suggestion() const;
	int32 FindWeight(double& Chance) const;
};
