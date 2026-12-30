#include "DrawLotsSimulationFeedback.h"
#include "DrawLotsProbabilityPreview.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrawLotsSimulationFeedbackTest, "DrawLots.Editor.SimulationFeedback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDrawLotsSimulationFeedbackTest::RunTest(const FString&)
{
	DrawLotsEditor::FSuggestionTextCache Cache;
	DrawLotsEditor::FSuggestionInputs Inputs{0, 0, 10, false};
	int32 Computes = 0;
	auto Compute = [&]()
	{
		++Computes;
		return FText::AsNumber(Computes);
	};
	for (int32 i = 0; i < 100; ++i)
		Cache.Get(Inputs, Compute);
	TestEqual(TEXT("Layout reuses calculation"), Computes, 1);

	DrawLotsEditor::FProbabilityPreviewCache Preview;
	const uint64 Before = Preview.GetRevision();
	Preview.Invalidate();
	TestTrue(TEXT("Property invalidation advances the shared revision"), Preview.GetRevision() != Before);
	Inputs.WeightRevision = Preview.GetRevision();
	Cache.Get(Inputs, Compute);
	++Inputs.Target;
	Cache.Get(Inputs, Compute);
	++Inputs.Draws;
	Cache.Get(Inputs, Compute);
	Inputs.bExcludePrevious = true;
	Cache.Get(Inputs, Compute);
	TestEqual(TEXT("Every input change recomputes once"), Computes, 5);
	for (int32 i = 0; i < 100; ++i)
		Cache.Get(Inputs, Compute);
	TestEqual(TEXT("Stable controls avoid recomputation"), Computes, 5);

	TestFalse(TEXT("10,000 entries times 10 draws exceeds layout limit"),
		DrawLotsEditor::IsWithinEntryWorkLimit(10000, 10, 20000, 1));
	TestTrue(TEXT("At the limit"), DrawLotsEditor::IsWithinEntryWorkLimit(2000, 10, 20000, 1999));
	TestFalse(TEXT("Invalid target"), DrawLotsEditor::IsWithinEntryWorkLimit(2000, 10, 20000, 2000));
	TestFalse(TEXT("Oversized count rejected safely"), DrawLotsEditor::IsWithinEntryWorkLimit(MAX_uint32, MAX_int32, 20000, 0));

	DrawLotsEditor::FSimulationFeedback Feedback;
	Feedback.Status = FText::FromString(TEXT("Initial"));
	Feedback.RecordSuccessfulRun(FText::FromString(TEXT("Run A")));
	TestTrue(TEXT("No previous successful run yet"), Feedback.Previous.IsEmpty());
	Feedback.Status = FText::FromString(TEXT("Applied suggested weight"));
	Feedback.Status = FText::FromString(TEXT("Rejected simulation"));
	TestEqual(TEXT("Status cannot overwrite last run"), Feedback.Current.ToString(), FString(TEXT("Run A")));
	Feedback.RecordSuccessfulRun(FText::FromString(TEXT("Run B")));
	TestEqual(TEXT("Previous is actual successful run"), Feedback.Previous.ToString(), FString(TEXT("Run A")));
	TestEqual(TEXT("Current is new run"), Feedback.Current.ToString(), FString(TEXT("Run B")));
	TestTrue(TEXT("Successful simulation clears status"), Feedback.Status.IsEmpty());
	return true;
}
#endif
