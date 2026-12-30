#include "DrawLotsDataAsset.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "UObject/Class.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrawLotsAssetBlueprintFlags, "DrawLots.Runtime.AssetBlueprintFlags",
	EAutomationTestFlags::ApplicationContextMask | EAutomationTestFlags::EngineFilter)

bool FDrawLotsAssetBlueprintFlags::RunTest(const FString&)
{
	const UClass* Class = UDrawLotsDataAsset::StaticClass();
	const UFunction* Draw = Class->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UDrawLotsDataAsset, Draw));
	const UFunction* GetItem = Class->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UDrawLotsDataAsset, GetItem));
	if (!TestNotNull(TEXT("Draw is reflected"), Draw) || !TestNotNull(TEXT("GetItem is reflected"), GetItem))
		return false;

	TestTrue(TEXT("Draw is Blueprint callable"), Draw->HasAnyFunctionFlags(FUNC_BlueprintCallable));
	TestFalse(TEXT("Stateful Draw has execution pins"), Draw->HasAnyFunctionFlags(FUNC_BlueprintPure));
	TestTrue(TEXT("Read-only GetItem remains pure"), GetItem->HasAnyFunctionFlags(FUNC_BlueprintPure));
	const UFunction* DrawHierarchy = Class->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UDrawLotsDataAsset, DrawHierarchy));
	if (!TestNotNull(TEXT("DrawHierarchy is reflected"), DrawHierarchy))
		return false;

	TestTrue(TEXT("DrawHierarchy is Blueprint callable"), DrawHierarchy->HasAnyFunctionFlags(FUNC_BlueprintCallable));
	TestFalse(TEXT("Stateful DrawHierarchy has execution pins"), DrawHierarchy->HasAnyFunctionFlags(FUNC_BlueprintPure));
	return true;
}
#endif
