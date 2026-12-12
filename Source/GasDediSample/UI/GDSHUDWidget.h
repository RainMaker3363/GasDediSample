#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "GDSHUDWidget.generated.h"

class UAbilitySystemComponent;
class UProgressBar;
class UTextBlock;
struct FGameplayTag;
struct FOnAttributeChangeData;

/**
 * 게임 HUD: 내 체력 바, 강타 쿨다운. Game 레이어에 푸시한다.
 * 실행 위치: 소유 클라만. 값은 Tick 폴링 없이 ASC 델리게이트로 받는다.
 *   체력: OnRep_Health → GAMEPLAYATTRIBUTE_REPNOTIFY → ASC 어트리뷰트 변경 델리게이트 (GameplayEffect.cpp:3743, :3782-3790)
 *   쿨다운: Cooldown.Attack.Slam 태그 개수 변경 이벤트 (AbilitySystemComponent.h:720). 남은 시간 숫자만 표시 중에 타이머로 갱신
 */
UCLASS(Abstract)
class UGDSHUDWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	/**
	 * 내 ASC가 준비되면 부른다. 다시 불러도 된다 (먼저 이전 바인딩을 푼다).
	 * 호출 위치: PC::CreateHUD(순서 A, ASC가 먼저 준비된 경우) 또는 Character::InitAbilityActorInfoFromPlayerState(순서 B, HUD가 먼저인 경우)
	 */
	void InitWithAbilitySystem(UAbilitySystemComponent* InASC);

protected:
	virtual void NativeDestruct() override;

	/**
	 * HUD는 게임 화면이므로 Game 입력 모드를 선언한다.
	 * 선언하지 않으면 CommonUI가 기본값 FUIInputConfig()(Menu · NoCapture, UIActionRouterTypes.cpp:684-688)를 적용해 카메라 입력이 막힌다
	 * (FActivatableTreeRoot::ApplyLeafmostNodeConfig, UIActionRouterTypes.cpp:1708-1716).
	 */
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

	void HandleHealthChanged(const FOnAttributeChangeData& ChangeData);
	void HandleCooldownTagChanged(const FGameplayTag Tag, int32 NewCount);

	// --- 뼈대 ---
	void UnbindFromAbilitySystem();
	void RefreshHealthBar() const;
	void StartCooldownDisplay();
	void StopCooldownDisplay();
	void RefreshCooldownText();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> SlamCooldownText;

	/** 약한 참조: HUD가 ASC(PlayerState) 수명을 붙잡지 않게 한다. */
	TWeakObjectPtr<UAbilitySystemComponent> BoundASC;

	FDelegateHandle HealthChangedHandle;
	FDelegateHandle MaxHealthChangedHandle;
	FDelegateHandle CooldownTagChangedHandle;
	FTimerHandle CooldownRefreshTimer;
};
