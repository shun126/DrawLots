#pragma once
#include "Factories/Factory.h"
#include "DrawLotsAssetFactory.generated.h"

UCLASS()
class UDrawLotsAssetFactory : public UFactory
{
	GENERATED_BODY()
public:
	UDrawLotsAssetFactory();
	UObject* FactoryCreateNew(UClass* Class, UObject* InParent, FName Name,
		EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn) override;
};
