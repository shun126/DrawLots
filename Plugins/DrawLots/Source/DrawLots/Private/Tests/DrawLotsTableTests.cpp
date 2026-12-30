#include "DrawLotsTable.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrawLotsTableTest, "DrawLots.Runtime.Table",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FDrawLotsTableTest::RunTest(const FString&)
{
	FDrawLotsTable Table;
	Table.Entries.SetNum(4);
	Table.Entries[0].Weight = 0;
	Table.Entries[1].Weight = 100;
	Table.Entries[2].Weight = 1;
	Table.Entries[3].Weight = 2;
	FRandomStream Stream(71);
	TArray<int32> Batch = UDrawLotsTableLibrary::DrawWithoutReplacement(Table, 99, Stream);
	TestEqual(TEXT("Clamped unique batch"), Batch.Num(), 3);
	TestTrue(TEXT("Each positive entry appears once"), Batch.Contains(1) && Batch.Contains(2) && Batch.Contains(3));
	Table.Mode = EDrawLotsMode::ShuffleBag;
	FDrawLotsState State;
	for (int32 Cycle = 0; Cycle < 5; ++Cycle)
	{
		TSet<int32> Selected;
		for (int32 i = 0; i < 3; ++i)
			Selected.Add(UDrawLotsTableLibrary::DrawTable(Table, State, Stream));
		TestTrue(TEXT("Bag cycle"), Selected.Num() == 3 && !Selected.Contains(INDEX_NONE) && !Selected.Contains(0));
	}
	Table.Entries.SetNum(1);
	Table.Entries[0].Weight = 1;
	Table.Entries[0].Cooldown = 2;
	Table.Mode = EDrawLotsMode::Weighted;
	TestEqual(TEXT("First draw"), UDrawLotsTableLibrary::DrawTable(Table, State, Stream), 0);
	TestEqual(TEXT("Cooldown 1"), UDrawLotsTableLibrary::DrawTable(Table, State, Stream), INDEX_NONE);
	TestEqual(TEXT("Cooldown 2"), UDrawLotsTableLibrary::DrawTable(Table, State, Stream), INDEX_NONE);
	TestEqual(TEXT("Cooldown elapsed"), UDrawLotsTableLibrary::DrawTable(Table, State, Stream), 0);
	return true;
}
#endif
