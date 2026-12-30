#include "DrawLotsTableCustomization.h"
#include "DrawLotsTable.h"
#include "DetailWidgetRow.h"
#include "IDetailChildrenBuilder.h"
#include "PropertyHandle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "DrawLotsTableCustomization"

namespace
{
	bool ReadTable(const TSharedRef<IPropertyHandle>& Handle, FDrawLotsTable& Out)
	{
		TArray<void*> Data;
		Handle->AccessRawData(Data);
		if (Data.Num() != 1 || !Data[0])
			return false;
		Out = *static_cast<FDrawLotsTable*>(Data[0]);
		return true;
	}
	struct FPreviewSettings
	{
		int32 Seed = 12345;
		int32 Count = 10000;
		FText Report;
	};
}

void FDrawLotsTableCustomization::CustomizeHeader(TSharedRef<IPropertyHandle> Handle, FDetailWidgetRow& Row,
	IPropertyTypeCustomizationUtils&)
{
	Row.NameContent()[Handle->CreatePropertyNameWidget()];
}

void FDrawLotsTableCustomization::CustomizeChildren(TSharedRef<IPropertyHandle> Handle, IDetailChildrenBuilder& Builder,
	IPropertyTypeCustomizationUtils&)
{
	uint32 Children = 0;
	Handle->GetNumChildren(Children);
	for (uint32 i = 0; i < Children; ++i)
		if (auto Property = Handle->GetChildHandle(i))
			Builder.AddProperty(Property.ToSharedRef());
	const auto Settings = MakeShared<FPreviewSettings>();
	const auto Report = SNew(STextBlock).AutoWrapText(true).Text_Lambda([Settings](){return Settings->Report;});
	Builder.AddCustomRow(LOCTEXT("Analyze", "Table analysis")).WholeRowContent()
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 3)
		[
			SNew(STextBlock).AutoWrapText(true).Text_Lambda([Handle]()
			{
				FDrawLotsTable Table;
				if (!ReadTable(Handle, Table))
					return LOCTEXT("Mixed", "Select a single table.");
				int64 Sum = 0;
				for (const auto& Entry : Table.Entries)
					Sum += FMath::Max(0, Entry.Weight);
				if (Sum == 0)
					return LOCTEXT("Empty", "No positive entries.");
				FString Text = TEXT("Initial distribution (before constraints)");
				for (int32 i = 0; i < Table.Entries.Num(); ++i)
				{
					const auto& Entry = Table.Entries[i];
					Text += FString::Printf(TEXT("\n[%d] %s  %.2f%%"), i, *Entry.Name.ToString(), 100.0 * FMath::Max(0, Entry.Weight) / Sum);
				}
				return FText::FromString(Text);
			})
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text(LOCTEXT("Draws", "Draws"))]
			+ SHorizontalBox::Slot().FillWidth(1).Padding(4,0)
			[
				SNew(SSpinBox<int32>).MinValue(1).MaxValue(1000000).Value(Settings->Count)
				.OnValueChanged_Lambda([Settings](int32 V){Settings->Count=V;})
			]
			+ SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Text(LOCTEXT("Seed", "Seed"))]
			+ SHorizontalBox::Slot().FillWidth(1).Padding(4,0)
			[
				SNew(SSpinBox<int32>).Value(Settings->Seed)
				.OnValueChanged_Lambda([Settings](int32 V){Settings->Seed=V;})
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton).Text(LOCTEXT("Run", "Simulate")).OnClicked_Lambda([Handle, Settings]()
				{
					FDrawLotsTable Table;
					if (!ReadTable(Handle, Table) || int64(Settings->Count) * Table.Entries.Num() > 20000000)
					{
						Settings->Report = LOCTEXT("Limit", "Select one table and reduce work to 20 million entry visits.");
						return FReply::Handled();
					}
					FDrawLotsState State;
					FRandomStream Stream(Settings->Seed);
					TArray<int32> Hits;
					Hits.Init(0, Table.Entries.Num());
					int32 Failed = 0;
					for (int32 i = 0; i < Settings->Count; ++i)
					{
						const int32 Result = UDrawLotsTableLibrary::DrawTable(Table, State, Stream);
						if (Hits.IsValidIndex(Result))
							++Hits[Result];
						else
							++Failed;
					}
					FString Text = FString::Printf(TEXT("Snapshot: %d draws, seed %d, %d failed"), Settings->Count, Settings->Seed, Failed);
					for (int32 i = 0; i < Hits.Num(); ++i)
						Text += FString::Printf(TEXT("\n[%d] %s: %d (%.2f%%)"), i, *Table.Entries[i].Name.ToString(), Hits[i], 100.0 * Hits[i] / Settings->Count);
					Settings->Report = FText::FromString(Text);
					return FReply::Handled();
				})
			]
		]
		+ SVerticalBox::Slot().AutoHeight()[Report]
	];
}
#undef LOCTEXT_NAMESPACE
