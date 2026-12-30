#pragma once
#include "AssetTypeActions_Base.h"
#include "Toolkits/AssetEditorToolkit.h"

class UDrawLotsDataAsset;
class IDetailsView;

class FDrawLotsAssetEditor : public FAssetEditorToolkit
{
public:
	void Open(UDrawLotsDataAsset* Asset, EToolkitMode::Type Mode, const TSharedPtr<IToolkitHost>& Host);
	FName GetToolkitFName() const override { return TEXT("DrawLotsAssetEditor"); }
	FText GetBaseToolkitName() const override;
	FString GetWorldCentricTabPrefix() const override { return TEXT("DrawLots"); }
	FLinearColor GetWorldCentricTabColorScale() const override { return FLinearColor(0.1f, 0.5f, 0.8f); }
	void RegisterTabSpawners(const TSharedRef<FTabManager>& Manager) override;
	void UnregisterTabSpawners(const TSharedRef<FTabManager>& Manager) override;
private:
	TSharedPtr<IDetailsView> Details;
	TWeakObjectPtr<UDrawLotsDataAsset> Asset;
	TSharedRef<SDockTab> SpawnDetails(const FSpawnTabArgs& Args);
};

class FDrawLotsAssetActions : public FAssetTypeActions_Base
{
public:
	FText GetName() const override;
	FColor GetTypeColor() const override { return FColor(45, 145, 230); }
	UClass* GetSupportedClass() const override;
	uint32 GetCategories() override { return EAssetTypeCategories::Misc; }
	void OpenAssetEditor(const TArray<UObject*>& Objects, TSharedPtr<IToolkitHost> Host) override;
};
