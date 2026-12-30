#include "DrawLotsAssetEditor.h"
#include "DrawLotsDataAsset.h"
#include "IDetailsView.h"
#include "PropertyEditorModule.h"
#include "Modules/ModuleManager.h"
#include "Framework/Docking/TabManager.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "DrawLotsAssetEditor"
static const FName DrawLotsDetailsTab(TEXT("DrawLotsAssetDetails"));

void FDrawLotsAssetEditor::Open(UDrawLotsDataAsset* InAsset, EToolkitMode::Type Mode, const TSharedPtr<IToolkitHost>& Host)
{
	Asset = InAsset;
	auto& Properties = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
	FDetailsViewArgs Args;
	Args.bAllowSearch = true;
	Details = Properties.CreateDetailView(Args);
	Details->SetObject(InAsset);
	const auto Layout = FTabManager::NewLayout("DrawLotsAssetEditor_1")
		->AddArea(FTabManager::NewPrimaryArea()->SetOrientation(Orient_Vertical)
			->Split(FTabManager::NewStack()->AddTab(DrawLotsDetailsTab, ETabState::OpenedTab)->SetHideTabWell(true)));
	InitAssetEditor(Mode, Host, TEXT("DrawLotsAssetEditor"), Layout, true, true, InAsset);
	RegenerateMenusAndToolbars();
}

FText FDrawLotsAssetEditor::GetBaseToolkitName() const
{
	return LOCTEXT("Toolkit", "DrawLots Table");
}

void FDrawLotsAssetEditor::RegisterTabSpawners(const TSharedRef<FTabManager>& Manager)
{
	FAssetEditorToolkit::RegisterTabSpawners(Manager);
	Manager->RegisterTabSpawner(DrawLotsDetailsTab, FOnSpawnTab::CreateSP(this, &FDrawLotsAssetEditor::SpawnDetails))
		.SetDisplayName(LOCTEXT("Details", "Lottery Table"));
}

void FDrawLotsAssetEditor::UnregisterTabSpawners(const TSharedRef<FTabManager>& Manager)
{
	Manager->UnregisterTabSpawner(DrawLotsDetailsTab);
	FAssetEditorToolkit::UnregisterTabSpawners(Manager);
}

TSharedRef<SDockTab> FDrawLotsAssetEditor::SpawnDetails(const FSpawnTabArgs&)
{
	return SNew(SDockTab).Label(LOCTEXT("Table", "Lottery Table"))[Details.ToSharedRef()];
}

FText FDrawLotsAssetActions::GetName() const { return LOCTEXT("Asset", "DrawLots Table"); }
UClass* FDrawLotsAssetActions::GetSupportedClass() const { return UDrawLotsDataAsset::StaticClass(); }
void FDrawLotsAssetActions::OpenAssetEditor(const TArray<UObject*>& Objects, TSharedPtr<IToolkitHost> Host)
{
	for (UObject* Object : Objects)
		if (auto* Asset = Cast<UDrawLotsDataAsset>(Object))
			MakeShared<FDrawLotsAssetEditor>()->Open(Asset, Host.IsValid() ? EToolkitMode::WorldCentric : EToolkitMode::Standalone, Host);
}
#undef LOCTEXT_NAMESPACE
