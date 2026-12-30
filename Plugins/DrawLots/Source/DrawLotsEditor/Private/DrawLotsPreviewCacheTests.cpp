#include "DrawLotsProbabilityPreview.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrawLotsPreviewCacheTest, "DrawLots.Editor.PreviewCache",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDrawLotsPreviewCacheTest::RunTest(const FString&)
{
	DrawLotsEditor::FProbabilityPreviewCache Cache;
	TArray<uint8> Weights = {80, 15, 5};
	int32 ReadCount = 0;
	bool bReadable = true;
	auto Read = [&](TArray<uint8>& Out)
	{
		++ReadCount;
		Out = Weights;
		return bReadable;
	};

	Cache.Refresh(Read);
	TestTrue(TEXT("Initial preview available"), Cache.IsAvailable());
	TestTrue(TEXT("Weighted rate"), FMath::Abs(Cache.GetRate(0, false) - 0.8) < 1.e-12);
	TestTrue(TEXT("No-repeat rate"), FMath::Abs(Cache.GetRate(0, true) - 1600.0 / 3350.0) < 1.e-12);
	for (int32 Pass = 0; Pass < 100; ++Pass)
		for (int32 Index = 0; Index < Weights.Num(); ++Index)
		{
			Cache.Refresh(Read);
			Cache.GetRate(Index, false);
			Cache.Refresh(Read);
			Cache.GetRate(Index, true);
		}
	TestEqual(TEXT("All rows and exclusion modes share one read"), ReadCount, 1);

	Weights = {1, 99};
	Cache.Invalidate();
	Cache.Invalidate();
	Cache.Refresh(Read);
	TestEqual(TEXT("Coalesced property changes rebuild once"), ReadCount, 2);
	TestEqual(TEXT("Positive entries after resize"), Cache.GetPositiveCount(), 2);
	TestTrue(TEXT("Both entries alternate"), FMath::Abs(Cache.GetRate(0, true) - 0.5) < 1.e-12);
	TestTrue(TEXT("Removed index returns zero"), Cache.GetRate(2, false) == 0);

	Weights = {0, 255, 0};
	Cache.Invalidate();
	Cache.Refresh(Read);
	TestEqual(TEXT("One positive candidate"), Cache.GetPositiveCount(), 1);
	TestTrue(TEXT("Single entry fails with exclusion"), Cache.GetRate(1, true) == 0);
	TestTrue(TEXT("Single entry normal probability"), Cache.GetRate(1, false) == 1);

	Weights = {0, 0};
	Cache.Invalidate();
	Cache.Refresh(Read);
	TestTrue(TEXT("Zero table is valid"), Cache.IsAvailable());
	TestEqual(TEXT("No positive entries"), Cache.GetPositiveCount(), 0);
	TestTrue(TEXT("Zero table rate"), Cache.GetRate(0, false) == 0);

	bReadable = false;
	Cache.Invalidate();
	Cache.Refresh(Read);
	TestFalse(TEXT("Unavailable property reported"), Cache.IsAvailable());
	TestTrue(TEXT("Unavailable property clears previous rates"), Cache.GetRate(0, false) == 0);
	Cache.Refresh(Read);
	TestEqual(TEXT("Unavailable snapshots also cached"), ReadCount, 5);

	bReadable = true;
	Weights = {1, 2, 3};
	Cache.Invalidate();
	Cache.Refresh(Read);
	TestTrue(TEXT("Recover after edit"), Cache.IsAvailable());
	TestTrue(TEXT("Recovered rate"), FMath::Abs(Cache.GetRate(2, false) - 0.5) < 1.e-12);
	Weights.Init(1, 10000);
	Cache.Invalidate();
	Cache.Refresh(Read);
	double TotalRate = 0;
	for (int32 Index = 0; Index < Weights.Num(); ++Index)
	{
		Cache.Refresh(Read);
		TotalRate += Cache.GetRate(Index, false);
		Cache.Refresh(Read);
		Cache.GetRate(Index, true);
	}
	TestEqual(TEXT("10,000 rows require only one additional snapshot"), ReadCount, 7);
	TestTrue(TEXT("Large distribution normalizes to one"), FMath::Abs(TotalRate - 1.0) < 1.e-9);
	return true;
}
#endif
