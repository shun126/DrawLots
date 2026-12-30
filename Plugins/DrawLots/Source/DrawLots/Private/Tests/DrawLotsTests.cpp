#include "DrawLots.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrawLotsRegression, "DrawLots.Runtime.Regression",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FDrawLotsRegression::RunTest(const FString&)
{
	FDrawLotsIndex index;
	index.Odds = {0, 255, 0};
	TestEqual(TEXT("Original index"), index.Draw(false), 1);
	TestEqual(TEXT("No eligible entries"), index.Draw(false), INDEX_NONE);
	index.Odds = {1, 0, 255};
	int32 last = INDEX_NONE;
	for (int32 i = 0; i < 100; ++i)
	{
		const int32 result = index.Draw(false);
		TestTrue(TEXT("Valid original index"), result == 0 || result == 2);
		TestTrue(TEXT("No repeated index"), result != last);
		last = result;
	}

	FDrawLotsObject object;
	UObject* a = NewObject<UObject>();
	UObject* b = NewObject<UObject>();
	object.LotteryItems = {FLotteryItem(255, a), FLotteryItem(255, b)};
	UObject* previous = nullptr;
	for (int32 i = 0; i < 100; ++i)
	{
		UObject* result = object.Draw(false);
		TestTrue(TEXT("Valid weighted object"), result == a || result == b);
		TestTrue(TEXT("No repeated entry"), previous != result);
		previous = result;
	}
	FDrawLotsIndex empty;
	TestEqual(TEXT("Empty table"), empty.Draw(true), INDEX_NONE);
	empty.Odds = {0, 0};
	TestEqual(TEXT("Zero weights"), empty.Draw(true), INDEX_NONE);
	FDrawLotsIndex aIndex, bIndex;
	aIndex.Odds = bIndex.Odds = {40, 20, 10};
	FRandomStream aStream(42), bStream(42);
	for (int32 i = 0; i < 100; ++i)
		TestEqual(TEXT("Seed reproduces result"), aIndex.DrawFromStream(aStream, false), bIndex.DrawFromStream(bStream, false));
	aIndex.ResetHistory();
	bIndex.ResetHistory();
	aStream.Reset();
	bStream.Reset();
	TestEqual(TEXT("Reset reproduces first draw"), aIndex.DrawFromStream(aStream, false), bIndex.DrawFromStream(bStream, false));
	return true;
}
#endif
