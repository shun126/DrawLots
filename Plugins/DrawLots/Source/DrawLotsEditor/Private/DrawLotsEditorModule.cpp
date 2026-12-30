#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "DrawLotsCustomization.h"
#include "DrawLotsTableCustomization.h"
#include "DrawLotsAssetEditor.h"
#include "AssetToolsModule.h"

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
		Properties.RegisterCustomPropertyTypeLayout("DrawLotsTable",
			FOnGetPropertyTypeCustomizationInstance::CreateStatic(&FDrawLotsTableCustomization::Make));
		Properties.NotifyCustomizationModuleChanged();
		Actions = MakeShared<FDrawLotsAssetActions>();
		FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get().RegisterAssetTypeActions(Actions.ToSharedRef());
	}

	void ShutdownModule() override
	{
		if (auto* Module = FModuleManager::GetModulePtr<FAssetToolsModule>("AssetTools"))
			if (Actions.IsValid())
				Module->Get().UnregisterAssetTypeActions(Actions.ToSharedRef());
		Actions.Reset();
		if (auto* Properties = FModuleManager::GetModulePtr<FPropertyEditorModule>("PropertyEditor"))
		{
			Properties->UnregisterCustomPropertyTypeLayout("DrawLotsIndex");
			Properties->UnregisterCustomPropertyTypeLayout("DrawLotsObject");
			Properties->UnregisterCustomPropertyTypeLayout("DrawLotsTable");
			Properties->NotifyCustomizationModuleChanged();
		}
	}
private:
	TSharedPtr<IAssetTypeActions> Actions;
};

IMPLEMENT_MODULE(FDrawLotsEditorModule, DrawLotsEditor)
