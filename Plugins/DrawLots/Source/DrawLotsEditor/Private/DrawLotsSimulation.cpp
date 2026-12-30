#include "DrawLotsSimulation.h"
#include "DrawLotsProbabilityDistribution.h"
#include "DrawLotsProbabilityPreview.h"
#include "DrawLots.h"
#include "PropertyHandle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "DrawLotsSimulation"

double DrawLotsEditor::HitProbability(const TArray<uint8>& Weights, int32 Target, int32 Draws, bool bExcludePrevious)
{
	if (!Weights.IsValidIndex(Target) || Weights[Target] == 0 || Draws <= 0)
		return 0;
	double Total = 0;
	for (auto Weight : Weights)
		Total += Weight;
	if (!bExcludePrevious)
		return 1.0 - FMath::Pow(1.0 - Weights[Target] / Total, double(Draws));

	// State probability for paths that have never selected Target.
	TArray<double> Miss;
	Miss.Init(0, Weights.Num());
	for (int32 i = 0; i < Weights.Num(); ++i)
		if (i != Target)
			Miss[i] = Weights[i] / Total;
	double Hit = Weights[Target] / Total;
	for (int32 Step = 1; Step < Draws; ++Step)
	{
		double Transition = 0;
		for (int32 i = 0; i < Weights.Num(); ++i)
			if (i != Target && Total > Weights[i])
				Transition += Miss[i] / (Total - Weights[i]);
		Hit += Weights[Target] * Transition;
		for (int32 i = 0; i < Weights.Num(); ++i)
		{
			if (i == Target)
				continue;
			const double Self = Total > Weights[i] ? Miss[i] / (Total - Weights[i]) : 0;
			Miss[i] = Weights[i] * FMath::Max(0.0, Transition - Self);
		}
	}
	return FMath::Clamp(Hit, 0.0, 1.0);
}

void SDrawLotsSimulation::Construct(const FArguments& Args)
{
	Property = Args._Property;
	Exclude = Args._Exclude;
	PreviewCache = Args._PreviewCache;
	bObject = Args._Object;
	Feedback.Status = LOCTEXT("Initial", "Run a seeded simulation. Results are snapshots.");
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(LOCTEXT("Trials", "Draws"))]
			+ SHorizontalBox::Slot().FillWidth(1).Padding(4,0)
			[
				SNew(SSpinBox<int32>).MinValue(1).MaxValue(1000000).Value(Trials)
				.OnValueChanged_Lambda([this](int32 V) { Trials = V; })
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(LOCTEXT("Seed", "Seed"))]
			+ SHorizontalBox::Slot().FillWidth(1).Padding(4,0)
			[
				SNew(SSpinBox<int32>).MinValue(0).MaxValue(MAX_int32).Value(Seed)
				.OnValueChanged_Lambda([this](int32 V) { Seed = V; })
			]
			+ SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(LOCTEXT("Run", "Simulate")).OnClicked(this, &SDrawLotsSimulation::Simulate)]
		]
		+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).AutoWrapText(true).Text_Lambda([this](){return Feedback.Status;})]
		+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).AutoWrapText(true).Text_Lambda([this](){return Feedback.Current;})]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).Text(LOCTEXT("PreviousLabel", "Previous snapshot:"))
			.Visibility_Lambda([this]() { return Feedback.Previous.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; })
		]
		+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).AutoWrapText(true).Text_Lambda([this](){return Feedback.Previous;})]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 6)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(LOCTEXT("Target", "Entry #"))]
			+ SHorizontalBox::Slot().FillWidth(1).Padding(4,0)
			[
				SNew(SSpinBox<int32>).MinValue(0).MaxValue(1000000).Value(Target)
				.OnValueChanged_Lambda([this](int32 V) { Target = V; })
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(LOCTEXT("Within", "Within draws"))]
			+ SHorizontalBox::Slot().FillWidth(1).Padding(4,0)
			[
				SNew(SSpinBox<int32>).MinValue(1).MaxValue(1000).Value(Draws)
				.OnValueChanged_Lambda([this](int32 V) { Draws = V; })
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Text(LOCTEXT("Goal", "Goal %"))]
			+ SHorizontalBox::Slot().FillWidth(1).Padding(4,0)
			[
				SNew(SSpinBox<float>).MinValue(0).MaxValue(100).Value(Goal)
				.OnValueChanged_Lambda([this](float V) { Goal = V; })
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0,0,4,0)
			[SNew(SButton).Text(LOCTEXT("PreviewWeight", "Find closest weight")).OnClicked(this, &SDrawLotsSimulation::PreviewSuggestion)]
			+ SHorizontalBox::Slot().AutoWidth()
			[SNew(SButton).Text(LOCTEXT("Apply", "Apply closest weight")).OnClicked(this, &SDrawLotsSimulation::ApplySuggestion)]
		]
		+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).AutoWrapText(true).Text(this, &SDrawLotsSimulation::Suggestion)]
	];
}

FReply SDrawLotsSimulation::Simulate()
{
	FDrawLotsIndex Lottery;
	if (!CanReadWeights(Trials, 20000000, false) || !DrawLotsEditor::ReadWeights(Property.ToSharedRef(), bObject, Lottery.Odds) ||
		int64(Trials) * Lottery.Odds.Num() > 20000000)
	{
		Feedback.Status = LOCTEXT("Limit", "Mixed values or simulation exceeds 20 million entry visits. Reduce draw count.");
		return FReply::Handled();
	}
	const bool bNoRepeat = Exclude.IsValid() && *Exclude;
	FRandomStream Stream(Seed);
	const int32 Num = Lottery.Odds.Num();
	TArray<int32> Hits, LastHit, MaxMiss, MaxRun;
	Hits.Init(0, Num); LastHit.Init(-1, Num); MaxMiss.Init(0, Num); MaxRun.Init(0, Num);
	int32 Run = 0, Last = INDEX_NONE, Failed = 0;
	for (int32 Step = 0; Step < Trials; ++Step)
	{
		const int32 Result = Lottery.DrawFromStream(Stream, !bNoRepeat);
		if (!Hits.IsValidIndex(Result))
		{
			++Failed; Last = INDEX_NONE; Run = 0; continue;
		}
		++Hits[Result];
		MaxMiss[Result] = FMath::Max(MaxMiss[Result], Step - LastHit[Result] - 1);
		LastHit[Result] = Step;
		Run = Last == Result ? Run + 1 : 1;
		Last = Result;
		MaxRun[Result] = FMath::Max(MaxRun[Result], Run);
	}
	const DrawLotsEditor::FProbabilityDistribution Distribution(Lottery.Odds);
	FString Text = FString::Printf(TEXT("%d draws, seed %d, %d failed, exclude previous: %s"), Trials, Seed, Failed, bNoRepeat ? TEXT("yes") : TEXT("no"));
	for (int32 i = 0; i < Num; ++i)
	{
		MaxMiss[i] = FMath::Max(MaxMiss[i], Trials - LastHit[i] - 1);
		const double Expected = Distribution.GetRate(Lottery.Odds[i], bNoRepeat);
		const FString Gap = Hits[i] ? FString::Printf(TEXT("%.2f"), double(Trials) / Hits[i]) : TEXT("n/a");
		Text += FString::Printf(TEXT("\n[%d] w=%d actual %.2f%% / long-run %.2f%% | hit streak %d | miss streak %d | draws/hit %s"),
			i, Lottery.Odds[i], 100.0 * Hits[i] / Trials, Expected * 100, MaxRun[i], MaxMiss[i], *Gap);
	}
	Feedback.RecordSuccessfulRun(FText::FromString(Text));
	return FReply::Handled();
}

int32 SDrawLotsSimulation::FindWeight(double& Chance) const
{
	TArray<uint8> Weights;
	Chance = 0;
	if (!CanReadWeights(Draws * 256, 2000000, true) || !DrawLotsEditor::ReadWeights(Property.ToSharedRef(), bObject, Weights) ||
		!Weights.IsValidIndex(Target) || int64(Weights.Num()) * Draws * 256 > 2000000)
		return INDEX_NONE;
	const bool bNoRepeat = Exclude.IsValid() && *Exclude;
	double Best = 2;
	int32 Result = Weights[Target];
	Chance = DrawLotsEditor::HitProbability(Weights, Target, Draws, bNoRepeat);
	Best = FMath::Abs(Chance - Goal / 100.0);
	for (int32 Weight = 0; Weight <= 255; ++Weight)
	{
		Weights[Target] = uint8(Weight);
		const double Hit = DrawLotsEditor::HitProbability(Weights, Target, Draws, bNoRepeat);
		const double Error = FMath::Abs(Hit - Goal / 100.0);
		if (Error + 1.e-12 < Best)
		{
			Best = Error; Result = Weight; Chance = Hit;
		}
	}
	return Result;
}

bool SDrawLotsSimulation::CanReadWeights(int32 Steps, int64 Limit, bool bRequireTarget) const
{
	if (!Property || (bRequireTarget && Target < 0))
		return false;
	const TSharedPtr<IPropertyHandleArray> Array = Property->AsArray();
	uint32 Count = 0;
	return Array && Array->GetNumElements(Count) == FPropertyAccess::Success &&
		DrawLotsEditor::IsWithinEntryWorkLimit(Count, Steps, Limit, bRequireTarget ? Target : INDEX_NONE);
}

FText SDrawLotsSimulation::Suggestion() const
{
	if (!PreviewCache.IsValid())
		return LOCTEXT("NoTarget", "Choose a valid entry index.");
	const bool bNoRepeat = Exclude.IsValid() && *Exclude;
	const DrawLotsEditor::FSuggestionInputs Inputs{PreviewCache->GetRevision(), Target, Draws, bNoRepeat};
	return SuggestionCache.Get(Inputs, [this, bNoRepeat]()
	{
		// Check the count before touching any entry property handles.
		if (!CanReadWeights(Draws, 20000, true))
			return LOCTEXT("SuggestionLimit", "Choose a valid entry or reduce the number of draws.");
		PreviewCache->Refresh([this](TArray<uint8>& Weights)
		{
			return DrawLotsEditor::ReadWeights(Property.ToSharedRef(), bObject, Weights);
		});
		const TArray<uint8>& Weights = PreviewCache->GetWeights();
		if (!PreviewCache->IsAvailable() || !Weights.IsValidIndex(Target))
			return LOCTEXT("NoValues", "Preview unavailable for mixed values.");
		return FText::Format(LOCTEXT("Chance", "Current chance of at least one hit: {0}. Apply computes the closest integer weight (0–255), keeping other weights fixed."),
			FText::AsPercent(DrawLotsEditor::HitProbability(Weights, Target, Draws, bNoRepeat)));
	});
}

FReply SDrawLotsSimulation::PreviewSuggestion()
{
	double Chance;
	const int32 Weight = FindWeight(Chance);
	Feedback.Status = Weight == INDEX_NONE ? LOCTEXT("NoSuggestion", "Invalid entry or search too large.")
		: FText::Format(LOCTEXT("Proposed", "Suggested weight: {0}; resulting chance: {1}."),
			FText::AsNumber(Weight), FText::AsPercent(Chance));
	return FReply::Handled();
}

FReply SDrawLotsSimulation::ApplySuggestion()
{
	double Chance;
	const int32 Weight = FindWeight(Chance);
	if (Weight == INDEX_NONE)
	{
		Feedback.Status = LOCTEXT("SearchLimit", "Invalid entry or search exceeds work limit. Reduce draw count.");
		return FReply::Handled();
	}
	TSharedPtr<IPropertyHandle> Entry = Property->AsArray()->GetElement(Target);
	if (bObject)
		Entry = Entry->GetChildHandle(TEXT("Odds"));
	if (Entry && Entry->SetValue(uint8(Weight)) == FPropertyAccess::Success)
		Feedback.Status = FText::Format(LOCTEXT("Applied", "Applied weight {0}; chance {1}. Undo is available in the editor."),
			FText::AsNumber(Weight), FText::AsPercent(Chance));
	else
		Feedback.Status = LOCTEXT("ApplyFailed", "Unable to edit the weight.");
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
