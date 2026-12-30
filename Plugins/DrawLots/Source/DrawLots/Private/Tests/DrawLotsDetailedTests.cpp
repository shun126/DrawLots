#include "DrawLotsDataAsset.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrawLotsDetailedTest, "DrawLots.Runtime.Detailed",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)
bool FDrawLotsDetailedTest::RunTest(const FString&)
{
	FDrawLotsTable Table;
	Table.Entries.SetNum(2);
	Table.Entries[0].Name = TEXT("Common");
	Table.Entries[1].Name = TEXT("Rare");
	Table.Entries[1].Cooldown = 1;
	TMap<FName, float> Modifiers;
	Modifiers.Add(TEXT("Common"), 0);
	Modifiers.Add(TEXT("Rare"), 2);
	FRandomStream Stream(11);
	FDrawLotsState State;
	FDrawLotsTrace Trace;
	TestEqual(TEXT("Dynamic weights"), UDrawLotsTableLibrary::DrawTableDetailed(Table, State, Stream, Modifiers, Trace), 1);
	TestEqual(TEXT("Eligible total"), Trace.EligibleTotal, int64(2));
	TestEqual(TEXT("Next attempt fails due to cooldown"), UDrawLotsTableLibrary::DrawTableDetailed(Table, State, Stream, Modifiers, Trace), INDEX_NONE);
	TestTrue(TEXT("Trace cooldown reason"), Trace.Entries[1].Exclusion == EDrawLotsExclusion::Cooldown);
	TestEqual(TEXT("Cooldown recovery"), UDrawLotsTableLibrary::DrawTableDetailed(Table, State, Stream, Modifiers, Trace), 1);
#if !UE_BUILD_SHIPPING && !UE_BUILD_TEST
	State.Reset();
	TestEqual(TEXT("Force eligible"), UDrawLotsTableLibrary::DrawTableDetailed(Table, State, Stream, Modifiers, Trace, 1), 1);
	TestTrue(TEXT("Forced trace"), Trace.bForced);
	TestEqual(TEXT("Force cannot bypass cooldown"), UDrawLotsTableLibrary::DrawTableDetailed(Table, State, Stream, Modifiers, Trace, 1), INDEX_NONE);
#endif
	auto* Root = NewObject<UDrawLotsDataAsset>();
	auto* Child = NewObject<UDrawLotsDataAsset>();
	Root->Table.Entries.SetNum(1);
	Child->Table.Entries.SetNum(1);
	Root->ChildTables.Add(0, Child);
	FDrawLotsHierarchyState Hierarchy;
	FDrawLotsHierarchyResult Result;
	Modifiers.Reset();
	TestTrue(TEXT("Hierarchical leaf"), Root->DrawHierarchy(Hierarchy, Stream, Modifiers, Result));
	TestEqual(TEXT("Leaf index"), Result.LeafIndex, 0);
	TestEqual(TEXT("Path length"), Result.Steps.Num(), 2);
	TArray<FString> Errors;
	TestTrue(TEXT("Valid graph"), Root->ValidateHierarchy(Errors));
	Child->ChildTables.Add(0, Root);
	TestFalse(TEXT("Invalid graph"), Root->ValidateHierarchy(Errors));
	Hierarchy.Reset();
	TestFalse(TEXT("Cycle fails safely"), Root->DrawHierarchy(Hierarchy, Stream, Modifiers, Result));
	TestTrue(TEXT("Cycle failure reported"), Result.Failure.Contains(TEXT("Cycle")));
	return true;
}
#endif
