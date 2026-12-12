#include "UI/GDSPrimaryLayout.h"

#include "CommonActivatableWidget.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

UCommonActivatableWidget* UGDSPrimaryLayout::PushWidgetToLayer(EGDSUILayer Layer, TSubclassOf<UCommonActivatableWidget> WidgetClass)
{
	UCommonActivatableWidgetStack* Stack = GetLayerStack(Layer);
	if (Stack == nullptr || WidgetClass == nullptr)
	{
		return nullptr;
	}

	// 클래스로 넣으면 스택이 인스턴스를 만들고 풀링한다 (CommonActivatableWidgetContainer.h:31-38).
	return Stack->AddWidget(WidgetClass);
}

UCommonActivatableWidgetStack* UGDSPrimaryLayout::GetLayerStack(EGDSUILayer Layer) const
{
	switch (Layer)
	{
	case EGDSUILayer::Game:  return GameLayer;
	case EGDSUILayer::Menu:  return MenuLayer;
	case EGDSUILayer::Modal: return ModalLayer;
	}
	return nullptr;
}
