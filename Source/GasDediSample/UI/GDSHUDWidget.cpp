#include "UI/GDSHUDWidget.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystem/GDSAttributeSet.h"
#include "AbilitySystem/GDSGameplayTags.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "CommonInputModeTypes.h"
#include "GameplayEffect.h"
#include "GasDediSample.h"
#include "Input/UIActionBindingHandle.h"
#include "TimerManager.h"

void UGDSHUDWidget::InitWithAbilitySystem(UAbilitySystemComponent* InASC)
{
	// 실행 위치: 소유 클라만 (HUD는 로컬 PC에만 만들어진다).
	// 델리게이트는 "바뀔 때"만 오므로, 바인딩 직후 현재 값으로 한 번 채운다.
	UnbindFromAbilitySystem();
	
	if (InASC == nullptr)
	{
		return;
	}
	
	BoundASC = InASC;
	HealthChangedHandle = InASC->GetGameplayAttributeValueChangeDelegate(UGDSAttributeSet::GetHealthAttribute()).AddUObject(this, &ThisClass::HandleHealthChanged);
	MaxHealthChangedHandle = InASC->GetGameplayAttributeValueChangeDelegate(UGDSAttributeSet::GetMaxHealthAttribute()).AddUObject(this, &ThisClass::HandleHealthChanged);
	CooldownTagChangedHandle = InASC->RegisterGameplayTagEvent(GDSGameplayTags::Cooldown_Attack_Slam, EGameplayTagEventType::NewOrRemoved).AddUObject(this, &ThisClass::HandleCooldownTagChanged);
	
	const float Health = InASC->GetNumericAttribute(UGDSAttributeSet::GetHealthAttribute());
	
	RefreshHealthBar();
	if (InASC->HasMatchingGameplayTag(GDSGameplayTags::Cooldown_Attack_Slam))
	{
		StartCooldownDisplay();
	}
	else
	{
		StopCooldownDisplay();
	}
	
	UE_LOG(LogGasDediSample, Log, TEXT("[%s t=%.3f] HUD Init ASC=<%s>, Health=<%.2f>"),
		*GetDebugStringForWorld(GetWorld()), FPlatformTime::Seconds(), *InASC->GetName(), Health);
}

void UGDSHUDWidget::HandleHealthChanged(const FOnAttributeChangeData& ChangeData)
{
	// 클라에서는 OnRep_* 안의 GAMEPLAYATTRIBUTE_REPNOTIFY에서 불린다 (그래서 OnRep_Health 로그보다 먼저 찍힌다).
	RefreshHealthBar();
	
	UE_LOG(LogGasDediSample, Log, TEXT("[%s t=%.3f] HUD <%s> <Old : %.2f> -> <New : %.2f>"),
		*GetDebugStringForWorld(GetWorld()), FPlatformTime::Seconds(),
		*ChangeData.Attribute.GetName(), ChangeData.OldValue, ChangeData.NewValue);
}

void UGDSHUDWidget::HandleCooldownTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	// NewOrRemoved 이벤트라 0 ↔ 1 이상으로 바뀔 때만 온다. LocalPredicted 강타는 예측 쿨다운 GE로 서버 응답 전에 Count=1이 된다.
	if (NewCount > 0)
	{
		StartCooldownDisplay();
	}
	else
	{
		StopCooldownDisplay();
	}
	
	UE_LOG(LogGasDediSample, Log, TEXT("[%s t=%.3f] HUD <%s> Count = %d"),
		*GetDebugStringForWorld(GetWorld()), FPlatformTime::Seconds(),
		*Tag.GetTagName().ToString(), NewCount);
}

void UGDSHUDWidget::NativeDestruct()
{
	UnbindFromAbilitySystem();
	Super::NativeDestruct();
}

TOptional<FUIInputConfig> UGDSHUDWidget::GetDesiredInputConfig() const
{
	// 캡처 모드는 템플릿 기본값과 같게 둔다. 세 번째 인자(true)로 캡처 중에는 커서를 숨긴다.
	return FUIInputConfig(ECommonInputMode::Game, EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown, /*bInHideCursorDuringViewportCapture=*/true);
}

void UGDSHUDWidget::UnbindFromAbilitySystem()
{
	StopCooldownDisplay();

	if (UAbilitySystemComponent* ASC = BoundASC.Get())
	{
		ASC->GetGameplayAttributeValueChangeDelegate(UGDSAttributeSet::GetHealthAttribute()).Remove(HealthChangedHandle);
		ASC->GetGameplayAttributeValueChangeDelegate(UGDSAttributeSet::GetMaxHealthAttribute()).Remove(MaxHealthChangedHandle);
		ASC->RegisterGameplayTagEvent(GDSGameplayTags::Cooldown_Attack_Slam, EGameplayTagEventType::NewOrRemoved).Remove(CooldownTagChangedHandle);
	}

	HealthChangedHandle.Reset();
	MaxHealthChangedHandle.Reset();
	CooldownTagChangedHandle.Reset();
	BoundASC.Reset();
}

void UGDSHUDWidget::RefreshHealthBar() const
{
	const UAbilitySystemComponent* ASC = BoundASC.Get();
	if (ASC == nullptr || HealthBar == nullptr)
	{
		return;
	}

	const float Health = ASC->GetNumericAttribute(UGDSAttributeSet::GetHealthAttribute());
	const float MaxHealth = ASC->GetNumericAttribute(UGDSAttributeSet::GetMaxHealthAttribute());
	HealthBar->SetPercent(MaxHealth > 0.f ? Health / MaxHealth : 0.f);
}

void UGDSHUDWidget::StartCooldownDisplay()
{
	RefreshCooldownText();

	// 남은 시간 숫자는 프레임마다 바뀌는 값이라 표시 중에만 0.1초 타이머로 갱신한다 (어트리뷰트가 아니라 GE 남은 시간).
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(CooldownRefreshTimer, this, &UGDSHUDWidget::RefreshCooldownText, 0.1f, /*bLoop=*/true);
	}
}

void UGDSHUDWidget::StopCooldownDisplay()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CooldownRefreshTimer);
	}

	if (SlamCooldownText)
	{
		SlamCooldownText->SetText(FText::FromString(TEXT("Slam Ready")));
	}
}

void UGDSHUDWidget::RefreshCooldownText()
{
	const UAbilitySystemComponent* ASC = BoundASC.Get();
	if (ASC == nullptr || SlamCooldownText == nullptr)
	{
		return;
	}

	// 쿨다운 태그를 주는 활성 GE의 남은 시간. Owning 태그 쿼리는 GE의 Asset · Granted 태그를 함께 본다 (GameplayEffect.cpp:6112-6127).
	// LocalPredicted 강타면 클라가 예측 적용한 쿨다운 GE도 여기 잡힌다.
	const FGameplayEffectQuery Query = FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(FGameplayTagContainer(GDSGameplayTags::Cooldown_Attack_Slam));
	float Remaining = 0.f;
	for (const TPair<float, float>& RemainingAndDuration : ASC->GetActiveEffectsTimeRemainingAndDuration(Query))
	{
		Remaining = FMath::Max(Remaining, RemainingAndDuration.Key);
	}

	SlamCooldownText->SetText(FText::FromString(FString::Printf(TEXT("Slam %.1f"), Remaining)));
}
