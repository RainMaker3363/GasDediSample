#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "GDSPrimaryLayout.generated.h"

class UCommonActivatableWidget;
class UCommonActivatableWidgetStack;

/** 화면 레이어. 아래에서 위로 Game → Menu → Modal 순으로 겹친다. */
UENUM()
enum class EGDSUILayer : uint8
{
	Game,
	Menu,
	Modal,
};

/**
 * 화면 최상위 레이아웃. 레이어마다 Activatable Widget 스택을 하나씩 갖고, 화면은 레이어에 푸시한다.
 * 실행 위치: 로컬 플레이어가 있는 클라만 (PlayerController가 IsLocalPlayerController()일 때 만든다). 데디 서버에는 없다.
 * Lyra PrimaryGameLayout의 단순화 버전: 레이어를 GameplayTag 대신 enum으로, UIExtension 없음.
 */
UCLASS(Abstract)
class UGDSPrimaryLayout : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	/** 레이어 스택에 화면을 푸시한다. 스택 맨 위가 된 화면은 활성화된다. */
	UCommonActivatableWidget* PushWidgetToLayer(EGDSUILayer Layer, TSubclassOf<UCommonActivatableWidget> WidgetClass);

protected:
	UCommonActivatableWidgetStack* GetLayerStack(EGDSUILayer Layer) const;

	// WBP에서 같은 이름의 Common Activatable Widget Stack 3개를 Overlay에 겹쳐 둔다 (아래가 Game).
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> GameLayer;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> MenuLayer;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCommonActivatableWidgetStack> ModalLayer;
};
