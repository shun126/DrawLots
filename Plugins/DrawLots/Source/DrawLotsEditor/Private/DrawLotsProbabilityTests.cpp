#include "DrawLotsSimulation.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrawLotsProbabilityTest, "DrawLots.Editor.Probability",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDrawLotsProbabilityTest::RunTest(const FString&)
{
	const TArray<uint8> Weights = {80, 15, 5};
	const TArray<uint8> Two = {99, 1};
	TestTrue(TEXT("Independent cumulative probability"),
		FMath::Abs(DrawLotsEditor::HitProbability(Weights, 2, 10, false) - 0.4012630607616213) < 1.e-10);
	TestTrue(TEXT("No-repeat cumulative probability"),
		FMath::Abs(DrawLotsEditor::HitProbability(Weights, 2, 10, true) - 0.8159859760525179) < 1.e-10);
	TestTrue(TEXT("Single draw"), FMath::Abs(DrawLotsEditor::HitProbability(Two, 1, 1, true) - 0.01) < 1.e-12);
	TestTrue(TEXT("Alternating guarantee"), FMath::Abs(DrawLotsEditor::HitProbability(Two, 1, 2, true) - 1.0) < 1.e-12);
	TestEqual(TEXT("Disabled candidate"), DrawLotsEditor::HitProbability({100, 0}, 1, 10, true), 0.0);
	return true;
}
#endif
