#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GDSOverheadHealthWidget.generated.h"

class UAbilitySystemComponent;
class UProgressBar;
struct FOnAttributeChangeData;

/**
 * 캐릭터 머리 위 체력 바. 캐릭터의 WidgetComponent(Screen 공간)가 만든다.
 * 실행 위치: 클라 전부 (내 캐릭터 · 시뮬레이티드 프록시). 데디 서버에서는 연결하지 않는다.
 * 레이어 스택에 넣는 화면이 아니라서 CommonActivatableWidget이 아니라 UUserWidget을 상속한다 (입력 모드에 관여하지 않음).
 * 값은 HUD와 같은 경로로 받는다: 그 캐릭터 PS의 AttributeSet 복제 → OnRep_Health → ASC 어트리뷰트 변경 델리게이트.
 */
UCLASS(Abstract)
class UGDSOverheadHealthWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 이 위젯을 가진 캐릭터의 ASC에 연결한다. 다시 불러도 된다 (먼저 이전 바인딩을 푼다). nullptr이면 해제만 한다. */
	void InitWithAbilitySystem(UAbilitySystemComponent* InASC);

protected:
	virtual void NativeDestruct() override;

	void HandleHealthChanged(const FOnAttributeChangeData& ChangeData);
	void UnbindFromAbilitySystem();
	void RefreshHealthBar() const;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthBar;

	/** 약한 참조: 위젯이 ASC(PlayerState) 수명을 붙잡지 않게 한다. */
	TWeakObjectPtr<UAbilitySystemComponent> BoundASC;

	FDelegateHandle HealthChangedHandle;
	FDelegateHandle MaxHealthChangedHandle;
};
