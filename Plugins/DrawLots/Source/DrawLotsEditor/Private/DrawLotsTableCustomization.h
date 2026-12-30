#pragma once
#include "IPropertyTypeCustomization.h"

class FDrawLotsTableCustomization : public IPropertyTypeCustomization
{
public:
	static TSharedRef<IPropertyTypeCustomization> Make()
	{
		return MakeShared<FDrawLotsTableCustomization>();
	}
	void CustomizeHeader(TSharedRef<IPropertyHandle>, FDetailWidgetRow&, IPropertyTypeCustomizationUtils&) override;
	void CustomizeChildren(TSharedRef<IPropertyHandle>, IDetailChildrenBuilder&, IPropertyTypeCustomizationUtils&) override;
};
