#include "UI/GDSOverheadHealthWidget.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystem/GDSAttributeSet.h"
#include "Components/ProgressBar.h"
#include "GameplayEffectTypes.h"
#include "GasDediSample.h"
#include "UnrealEngine.h"	// GetDebugStringForWorld

void UGDSOverheadHealthWidget::InitWithAbilitySystem(UAbilitySystemComponent* InASC)
{
	// 실행 위치: 클라 (호출하는 쪽이 데디 서버를 거른다).
	// 델리게이트는 "바뀔 때"만 오므로, 바인딩 직후 현재 값으로 한 번 채운다.
	UnbindFromAbilitySystem();

	if (InASC == nullptr)
	{
		return;
	}

	BoundASC = InASC;
	HealthChangedHandle = InASC->GetGameplayAttributeValueChangeDelegate(UGDSAttributeSet::GetHealthAttribute()).AddUObject(this, &ThisClass::HandleHealthChanged);
	MaxHealthChangedHandle = InASC->GetGameplayAttributeValueChangeDelegate(UGDSAttributeSet::GetMaxHealthAttribute()).AddUObject(this, &ThisClass::HandleHealthChanged);

	RefreshHealthBar();
}

void UGDSOverheadHealthWidget::NativeDestruct()
{
	UnbindFromAbilitySystem();
	Super::NativeDestruct();
}

void UGDSOverheadHealthWidget::HandleHealthChanged(const FOnAttributeChangeData& ChangeData)
{
	// 남의 캐릭터면 그 캐릭터 PS의 OnRep_Health 안(GAMEPLAYATTRIBUTE_REPNOTIFY)에서 불린다.
	RefreshHealthBar();

	const UAbilitySystemComponent* ASC = BoundASC.Get();
	UE_LOG(LogGasDediSample, Log, TEXT("[%s t=%.3f] Overhead %s <%s> %.2f -> %.2f"),
		*GetDebugStringForWorld(GetWorld()), FPlatformTime::Seconds(),
		*GetNameSafe(ASC ? ASC->GetAvatarActor() : nullptr),
		*ChangeData.Attribute.GetName(), ChangeData.OldValue, ChangeData.NewValue);
}

void UGDSOverheadHealthWidget::UnbindFromAbilitySystem()
{
	if (UAbilitySystemComponent* ASC = BoundASC.Get())
	{
		ASC->GetGameplayAttributeValueChangeDelegate(UGDSAttributeSet::GetHealthAttribute()).Remove(HealthChangedHandle);
		ASC->GetGameplayAttributeValueChangeDelegate(UGDSAttributeSet::GetMaxHealthAttribute()).Remove(MaxHealthChangedHandle);
	}

	HealthChangedHandle.Reset();
	MaxHealthChangedHandle.Reset();
	BoundASC.Reset();
}

void UGDSOverheadHealthWidget::RefreshHealthBar() const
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
