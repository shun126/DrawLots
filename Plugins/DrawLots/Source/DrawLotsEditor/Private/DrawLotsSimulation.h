#pragma once
#include "CoreMinimal.h"
#include "DrawLotsSimulationFeedback.h"
#include "Widgets/SCompoundWidget.h"

class IPropertyHandle;

namespace DrawLotsEditor
{
	class FProbabilityPreviewCache;
	bool ReadWeights(const TSharedRef<IPropertyHandle>& Handle, bool bObject, TArray<uint8>& Out);
	double HitProbability(const TArray<uint8>& Weights, int32 Target, int32 Draws, bool bExcludePrevious);
}

class SDrawLotsSimulation : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDrawLotsSimulation) {}
		SLATE_ARGUMENT(TSharedPtr<IPropertyHandle>, Property)
		SLATE_ARGUMENT(bool, Object)
		SLATE_ARGUMENT(TSharedPtr<bool>, Exclude)
		SLATE_ARGUMENT(TSharedPtr<DrawLotsEditor::FProbabilityPreviewCache>, PreviewCache)
	SLATE_END_ARGS()
	void Construct(const FArguments& Args);
private:
	TSharedPtr<IPropertyHandle> Property;
	TSharedPtr<bool> Exclude;
	TSharedPtr<DrawLotsEditor::FProbabilityPreviewCache> PreviewCache;
	mutable DrawLotsEditor::FSuggestionTextCache SuggestionCache;
	bool bObject = false;
	int32 Trials = 10000;
	int32 Seed = 12345;
	int32 Target = 0;
	int32 Draws = 10;
	float Goal = 50;
	DrawLotsEditor::FSimulationFeedback Feedback;
	FReply Simulate();
	FReply PreviewSuggestion();
	FReply ApplySuggestion();
	FText Suggestion() const;
	bool CanReadWeights(int32 Steps, int64 Limit, bool bRequireTarget) const;
	int32 FindWeight(double& Chance) const;
};
