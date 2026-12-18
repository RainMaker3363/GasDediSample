#include "AbilitySystem/GDSAttributeSet.h"

#include "GameplayEffect.h"	// FGameplayEffectSpec (ModCallbackData에는 전방 선언만 있다)
#include "GameplayEffectExtension.h"	// FGameplayEffectModCallbackData
#include "GasDediSample.h"
#include "Net/UnrealNetwork.h"
#include "UnrealEngine.h"	// GetDebugStringForWorld

UGDSAttributeSet::UGDSAttributeSet()
{
	// 초기값. 게임플레이 중 변경이 아니라 생성 시점 기본값이라 Init으로 직접 넣는다 (서버 · 클라 모두 같은 CDO 값).
	InitHealth(100.f);
	InitMaxHealth(100.f);
	InitMana(50.f);
	InitMaxMana(50.f);
	InitAttackPower(0.f);	// 버프(Duration GE)로만 올라간다. 강타 데미지 = -(AttackPower + 30) (GE_Damage_Slam AttributeBased)
}

void UGDSAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// COND_None: 체력 바는 남의 캐릭터에도 보여야 하므로 모든 연결에 복제.
	// REPNOTIFY_Always: 엔진 GAS 예측 문서의 요구사항 (GameplayPrediction.h:127), Lyra도 동일 (LyraHealthSet.cpp:34).
	// OnChanged의 비교 대상은 "받기 직전의 로컬 값"이다 (RepLayout.cpp:3374-3387). Base · Current 중 하나라도 다르면 OnRep이 온다.
	// 세션 4c 확인: 예측 Instant GE(마나 코스트)는 클라에서 Current만 바꾸고 서버는 Base를 바꾸므로 OnChanged여도 OnRep이 왔다.
	// 예측으로 로컬 값이 서버 값과 완전히 같아지는 경우(예: Duration GE 예측)에는 OnChanged면 OnRep이 빠진다(추측, 미확인). 그래서 Always를 유지한다.
	DOREPLIFETIME_CONDITION_NOTIFY(UGDSAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UGDSAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UGDSAttributeSet, Mana, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UGDSAttributeSet, MaxMana, COND_None, REPNOTIFY_Always);
	// COND_OwnerOnly: 공격력은 내 HUD에만 필요하다. 남의 클라에는 복제하지 않는다 (데미지 계산은 서버가 하므로 다른 클라가 알 필요 없음)
	DOREPLIFETIME_CONDITION_NOTIFY(UGDSAttributeSet, AttackPower, COND_OwnerOnly, REPNOTIFY_Always);
}

void UGDSAttributeSet::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
	Super::PreAttributeBaseChange(Attribute, NewValue);
	ClampAttribute(Attribute, NewValue);
}

void UGDSAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	ClampAttribute(Attribute, NewValue);
}

void UGDSAttributeSet::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	// 세션 4c 확인용: 예측 비용(Instant GE)은 클라에서 무한 지속 modifier처럼 Current만 바꾼다 (GameplayPrediction.h:119-126)
	if (Attribute == GetManaAttribute())
	{
		const AActor* Owner = GetOwningActor();
		UE_LOG(LogGasDediSample, Log, TEXT("[%s t=%.3f] PostAttributeChange %s Mana Current %.1f -> %.1f (Base=%.1f)"),
			*GetDebugStringForWorld(Owner ? Owner->GetWorld() : nullptr), FPlatformTime::Seconds(), *GetNameSafe(Owner),
			OldValue, NewValue, Mana.GetBaseValue());
	}
}

void UGDSAttributeSet::ClampAttribute(const FGameplayAttribute& Attribute, float& NewValue) const
{
	// 여기서 자르는 것은 "최종 값의 범위"뿐이다. 데미지 계산 같은 게임 규칙은 GE · ExecCalc 쪽에서 한다
	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth());
	}
	else if (Attribute == GetManaAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxMana());
	}
}

void UGDSAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		const AActor* Owner = GetOwningActor();
		UE_LOG(LogGasDediSample, Log, TEXT("[%s t=%.3f] PostGameplayEffectExecute %s Health=%.1f (GE %s, magnitude %.1f)"),
			*GetDebugStringForWorld(Owner ? Owner->GetWorld() : nullptr), FPlatformTime::Seconds(), *GetNameSafe(Owner), GetHealth(),
			*GetNameSafe(Data.EffectSpec.Def), Data.EvaluatedData.Magnitude);
	}
}

// OnRep: 클라이언트 전용 (서버에서는 불리지 않는다).
// 복제된 값을 ASC의 Base 값으로 반영하고, 어트리뷰트 변경 델리게이트를 발생시킨다.
void UGDSAttributeSet::OnRep_Health(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGDSAttributeSet, Health, OldValue);

	// 세션 2 확인용: B의 체력 변화가 A · B 두 클라 모두에 오는지 (COND_None이라 모든 연결에 복제)
	const AActor* Owner = GetOwningActor();
	UE_LOG(LogGasDediSample, Log, TEXT("[%s t=%.3f] OnRep_Health %s: %.1f -> %.1f"),
		*GetDebugStringForWorld(Owner ? Owner->GetWorld() : nullptr), FPlatformTime::Seconds(), *GetNameSafe(Owner),
		OldValue.GetCurrentValue(), GetHealth());
}

void UGDSAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGDSAttributeSet, MaxHealth, OldValue);
}

void UGDSAttributeSet::OnRep_Mana(const FGameplayAttributeData& OldValue)
{
	// 세션 4c 확인용: OnRep에 들어온 시점에 Mana에는 이미 받은 값이 들어 있고, OldValue는 받기 직전의 로컬 값이다.
	// REPNOTIFY_OnChanged는 이 둘(Base · Current 모두)이 같으면 OnRep을 건너뛴다 (RepLayout.cpp:3373-3385)
	const AActor* Owner = GetOwningActor();
	const FString WorldString = GetDebugStringForWorld(Owner ? Owner->GetWorld() : nullptr);
	UE_LOG(LogGasDediSample, Log, TEXT("[%s t=%.3f] OnRep_Mana %s: Local {Base %.1f, Current %.1f} -> Received {Base %.1f, Current %.1f}"),
		*WorldString, FPlatformTime::Seconds(), *GetNameSafe(Owner),
		OldValue.GetBaseValue(), OldValue.GetCurrentValue(), Mana.GetBaseValue(), Mana.GetCurrentValue());

	GAMEPLAYATTRIBUTE_REPNOTIFY(UGDSAttributeSet, Mana, OldValue);

	// 재집계 후 값: Base는 서버 값, Current는 아직 남은 예측 modifier까지 반영한 값
	UE_LOG(LogGasDediSample, Log, TEXT("[%s t=%.3f] OnRep_Mana %s: after re-aggregate Current %.1f (Base %.1f)"),
		*WorldString, FPlatformTime::Seconds(), *GetNameSafe(Owner), Mana.GetCurrentValue(), Mana.GetBaseValue());
}

void UGDSAttributeSet::OnRep_MaxMana(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGDSAttributeSet, MaxMana, OldValue);
}

void UGDSAttributeSet::OnRep_AttackPower(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGDSAttributeSet, AttackPower, OldValue);

	// 세션 3b 확인용: COND_OwnerOnly라 버프를 쓴 본인 클라에서만 찍혀야 한다
	const AActor* Owner = GetOwningActor();
	UE_LOG(LogGasDediSample, Log, TEXT("[%s] OnRep_AttackPower %s: %.1f -> %.1f"),
		*GetDebugStringForWorld(Owner ? Owner->GetWorld() : nullptr), *GetNameSafe(Owner),
		OldValue.GetCurrentValue(), GetAttackPower());
}
