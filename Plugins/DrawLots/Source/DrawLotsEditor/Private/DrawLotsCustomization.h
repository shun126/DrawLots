#pragma once
#include "CoreMinimal.h"
#include "IPropertyTypeCustomization.h"

class IPropertyHandle;
class SWidget;

class FDrawLotsCustomization : public IPropertyTypeCustomization
{
public:
	static TSharedRef<IPropertyTypeCustomization> MakeIndex();
	static TSharedRef<IPropertyTypeCustomization> MakeObject();
	explicit FDrawLotsCustomization(bool bInObject) : bObject(bInObject) {}
	void CustomizeHeader(TSharedRef<IPropertyHandle> Handle, FDetailWidgetRow& Row,
		IPropertyTypeCustomizationUtils& Utils) override;
	void CustomizeChildren(TSharedRef<IPropertyHandle> Handle, IDetailChildrenBuilder& Builder,
		IPropertyTypeCustomizationUtils& Utils) override;
private:
	bool bObject;
};
