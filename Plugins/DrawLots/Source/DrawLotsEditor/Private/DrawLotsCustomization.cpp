#include "DrawLotsCustomization.h"
#include "DrawLotsSimulation.h"
#include "DetailWidgetRow.h"
#include "IDetailChildrenBuilder.h"
#include "IPropertyUtilities.h"
#include "PropertyHandle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "DrawLotsEditor"

namespace DrawLotsEditor
{
	bool ReadWeights(const TSharedRef<IPropertyHandle>& Handle, bool bObject, TArray<uint8>& Out)
	{
		Out.Reset();
		TSharedPtr<IPropertyHandleArray> Array = Handle->AsArray();
		uint32 Count = 0;
		if (!Array || Array->GetNumElements(Count) != FPropertyAccess::Success)
			return false;
		for (uint32 i = 0; i < Count; ++i)
		{
			TSharedPtr<IPropertyHandle> Entry = Array->GetElement(i);
			if (bObject)
				Entry = Entry->GetChildHandle(TEXT("Odds"));
			uint8 Weight = 0;
			if (!Entry || Entry->GetValue(Weight) != FPropertyAccess::Success)
				return false;
			Out.Add(Weight);
		}
		return true;
	}

	double Probability(const TArray<uint8>& Weights, int32 Index, bool bExcludePrevious)
	{
		int64 Total = 0;
		for (uint8 Weight : Weights)
			Total += Weight;
		if (!Weights.IsValidIndex(Index) || Total == 0)
			return 0;
		if (!bExcludePrevious)
			return double(Weights[Index]) / Total;
		double Mass = 0;
		for (uint8 Weight : Weights)
			Mass += double(Weight) * (Total - Weight);
		return Mass > 0 ? double(Weights[Index]) * (Total - Weights[Index]) / Mass : 0;
	}
}

TSharedRef<IPropertyTypeCustomization> FDrawLotsCustomization::MakeIndex()
{
	return MakeShared<FDrawLotsCustomization>(false);
}

TSharedRef<IPropertyTypeCustomization> FDrawLotsCustomization::MakeObject()
{
	return MakeShared<FDrawLotsCustomization>(true);
}

void FDrawLotsCustomization::CustomizeHeader(TSharedRef<IPropertyHandle> Handle, FDetailWidgetRow& Row,
	IPropertyTypeCustomizationUtils&)
{
	Row.NameContent()[Handle->CreatePropertyNameWidget()];
}

void FDrawLotsCustomization::CustomizeChildren(TSharedRef<IPropertyHandle> Handle, IDetailChildrenBuilder& Builder,
	IPropertyTypeCustomizationUtils& Utils)
{
	TSharedPtr<IPropertyHandle> Array = Handle->GetChildHandle(bObject ? TEXT("LotteryItems") : TEXT("Odds"));
	if (!Array)
		return;
	Builder.AddProperty(Array.ToSharedRef());
	TArray<UObject*> Objects;
	Handle->GetOuterObjects(Objects);
	if (Objects.Num() > 1)
		return;

	const TSharedRef<IPropertyHandle> Property = Array.ToSharedRef();
	const bool bIsObject = bObject;
	TSharedPtr<IPropertyHandleArray> ArrayAccess = Array->AsArray();
	uint32 Count = 0;
	if (!ArrayAccess || ArrayAccess->GetNumElements(Count) != FPropertyAccess::Success)
		return;
	TWeakPtr<IPropertyUtilities> WeakUtilities = Utils.GetPropertyUtilities();
	ArrayAccess->SetOnNumElementsChanged(FSimpleDelegate::CreateLambda([WeakUtilities]()
	{
		if (auto Utilities = WeakUtilities.Pin())
			Utilities->RequestRefresh();
	}));

	const auto Exclude = MakeShared<bool>(false);
	const TSharedRef<SVerticalBox> Preview = SNew(SVerticalBox);
	Preview->AddSlot().AutoHeight().Padding(0, 2)
	[
		SNew(SCheckBox)
		.OnCheckStateChanged_Lambda([Exclude](ECheckBoxState State) { *Exclude = State == ECheckBoxState::Checked; })
		[
			SNew(STextBlock).Text(LOCTEXT("Exclude", "Exclude previous entry (long-run rates)"))
		]
	];
	Preview->AddSlot().AutoHeight().Padding(0, 2)
	[
		SNew(STextBlock).Text_Lambda([Property, bIsObject, Exclude]()
		{
			TArray<uint8> Weights;
			if (!DrawLotsEditor::ReadWeights(Property, bIsObject, Weights))
				return LOCTEXT("Unavailable", "Preview unavailable for mixed values.");
			int32 Positive = 0;
			for (auto Weight : Weights)
				Positive += Weight > 0 ? 1 : 0;
			if (Positive == 0)
				return LOCTEXT("Empty", "No positive weights: draw fails.");
			if (*Exclude && Positive == 1)
				return LOCTEXT("Single", "One positive entry: subsequent draws fail.");
			if (*Exclude && Positive == 2)
				return LOCTEXT("Two", "Two positive entries: draws alternate.");
			return LOCTEXT("Ready", "Adjust weights above to preview the distribution.");
		})
	];
	for (uint32 i = 0; i < Count; ++i)
	{
		auto Rate = [Property, bIsObject, Exclude, i]()
		{
			TArray<uint8> Weights;
			return DrawLotsEditor::ReadWeights(Property, bIsObject, Weights)
				? DrawLotsEditor::Probability(Weights, i, *Exclude) : 0.0;
		};
		Preview->AddSlot().AutoHeight().Padding(0, 2)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text_Lambda([Property, bIsObject, i]()
				{
					FString Name = FString::Printf(TEXT("[%u]"), i);
					if (bIsObject && Property->AsArray())
					{
						uint32 Num = 0;
						Property->AsArray()->GetNumElements(Num);
						if (i < Num)
						{
							FString Item;
							if (auto Child = Property->AsArray()->GetElement(i)->GetChildHandle(TEXT("Item")))
								Child->GetValueAsDisplayString(Item);
							Name += TEXT(" ") + Item;
						}
					}
					return FText::FromString(Name);
				})
			]
			+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
			[
				SNew(SProgressBar).Percent_Lambda([Rate]() -> TOptional<float> { return float(Rate()); })
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(6, 0)
			[
				SNew(STextBlock).Text_Lambda([Rate]() { return FText::AsPercent(Rate()); })
			]
		];
	}
	Preview->AddSlot().AutoHeight().Padding(0, 6)[SNew(SDrawLotsSimulation).Property(Property).Object(bIsObject).Exclude(Exclude)];
	Builder.AddCustomRow(LOCTEXT("Preview", "Probability Preview")).WholeRowContent()[Preview];
}

#undef LOCTEXT_NAMESPACE
