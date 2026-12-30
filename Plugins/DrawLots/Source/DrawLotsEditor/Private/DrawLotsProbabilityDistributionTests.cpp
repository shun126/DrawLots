#include "DrawLotsProbabilityDistribution.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrawLotsDistributionTest, "DrawLots.Editor.ProbabilityDistribution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDrawLotsDistributionTest::RunTest(const FString&)
{
	const TArray<uint8> Mixed = {80, 15, 0, 5};
	const DrawLotsEditor::FProbabilityDistribution Distribution(Mixed);
	TestEqual(TEXT("Positive count"), Distribution.GetPositiveCount(), 3);
	TestTrue(TEXT("Normal rate"), FMath::Abs(Distribution.GetRate(80, false) - 0.8) < 1.e-12);
	TestTrue(TEXT("Excluded rate"), FMath::Abs(Distribution.GetRate(80, true) - 1600.0 / 3350.0) < 1.e-12);
	TestTrue(TEXT("Disabled candidate"), Distribution.GetRate(0, false) == 0 && Distribution.GetRate(0, true) == 0);

	const TArray<uint8> Two = {1, 99};
	const DrawLotsEditor::FProbabilityDistribution Alternating(Two);
	TestTrue(TEXT("Two candidates alternate"), Alternating.GetRate(1, true) == 0.5 && Alternating.GetRate(99, true) == 0.5);

	const TArray<uint8> Single = {0, 255, 0};
	const DrawLotsEditor::FProbabilityDistribution One(Single);
	TestTrue(TEXT("Only candidate"), One.GetRate(255, false) == 1 && One.GetRate(255, true) == 0);

	const TArray<uint8> Zero = {0, 0};
	const DrawLotsEditor::FProbabilityDistribution None(Zero);
	TestTrue(TEXT("Zero total"), None.GetRate(0, false) == 0 && None.GetRate(0, true) == 0);
	const TArray<uint8> Empty;
	const DrawLotsEditor::FProbabilityDistribution EmptyDistribution(Empty);
	TestTrue(TEXT("Empty total"), EmptyDistribution.GetRate(0, false) == 0 && EmptyDistribution.GetRate(0, true) == 0);

	TArray<uint8> Large;
	Large.Reserve(10000);
	for (int32 Index = 0; Index < 10000; ++Index)
		Large.Add(uint8(Index % 256));

	// Match the simulation report: construct one summary and look up each row.
	const DrawLotsEditor::FProbabilityDistribution LargeDistribution(Large);
	double NormalSum = 0;
	double NoRepeatSum = 0;
	for (uint8 Weight : Large)
	{
		NormalSum += LargeDistribution.GetRate(Weight, false);
		NoRepeatSum += LargeDistribution.GetRate(Weight, true);
	}
	TestTrue(TEXT("10,000 entry normal report"), FMath::Abs(NormalSum - 1.0) < 1.e-9);
	TestTrue(TEXT("10,000 entry excluded report"), FMath::Abs(NoRepeatSum - 1.0) < 1.e-9);
	return true;
}
#endif
