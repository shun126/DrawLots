#include "DrawLotsAssetFactory.h"
#include "DrawLotsDataAsset.h"

UDrawLotsAssetFactory::UDrawLotsAssetFactory()
{
	SupportedClass = UDrawLotsDataAsset::StaticClass();
	bCreateNew = true;
	bEditAfterNew = true;
}

UObject* UDrawLotsAssetFactory::FactoryCreateNew(UClass* Class, UObject* InParent, FName Name,
	EObjectFlags Flags, UObject*, FFeedbackContext*)
{
	return NewObject<UDrawLotsDataAsset>(InParent, Class, Name, Flags | RF_Transactional);
}
