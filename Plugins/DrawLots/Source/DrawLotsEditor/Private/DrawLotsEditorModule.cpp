#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "DrawLotsCustomization.h"

class FDrawLotsEditorModule : public IModuleInterface
{
public:
	void StartupModule() override
	{
		auto& Properties = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
		Properties.RegisterCustomPropertyTypeLayout("DrawLotsIndex",
			FOnGetPropertyTypeCustomizationInstance::CreateStatic(&FDrawLotsCustomization::MakeIndex));
		Properties.RegisterCustomPropertyTypeLayout("DrawLotsObject",
			FOnGetPropertyTypeCustomizationInstance::CreateStatic(&FDrawLotsCustomization::MakeObject));
		Properties.NotifyCustomizationModuleChanged();
	}

	void ShutdownModule() override
	{
		if (auto* Properties = FModuleManager::GetModulePtr<FPropertyEditorModule>("PropertyEditor"))
		{
			Properties->UnregisterCustomPropertyTypeLayout("DrawLotsIndex");
			Properties->UnregisterCustomPropertyTypeLayout("DrawLotsObject");
			Properties->NotifyCustomizationModuleChanged();
		}
	}
};

IMPLEMENT_MODULE(FDrawLotsEditorModule, DrawLotsEditor)
