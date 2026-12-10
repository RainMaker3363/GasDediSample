#include "AbilitySystem/Abilities/GDSGameplayAbility_SelfBuff.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystem/GDSAttributeSet.h"
#include "AbilitySystem/GDSGameplayTags.h"
#include "GameplayEffect.h"
#include "GasDediSample.h"
#include "UnrealEngine.h"	// GetDebugStringForWorld

UGDSGameplayAbility_SelfBuff::UGDSGameplayAbility_SelfBuff()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	SetAssetTags(FGameplayTagContainer(GDSGameplayTags::Ability_Buff_BattleCry));
}

void UGDSGameplayAbility_SelfBuff::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	// 실행 위치: 서버 전용 (NetExecutionPolicy = ServerOnly). Super는 부르지 않는다 (BasicAttack과 같은 이유)

	// (1) 비용 · 쿨다운 확정. 실패하면 취소로 끝낸다
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, /*bWasCancelled=*/true);
		return;
	}

	if (BuffEffectClass != nullptr)
	{
		// (2) 나에게 적용 (GameplayAbility.h:615). 지속 시간 · 스택은 GE 설정이 정한다.
		//     스택이 쌓이면 기존 GE의 핸들이 온다 (GameplayEffect.cpp:4288 → AbilitySystemComponent.cpp:1086).
		//     스택 한계에서 Deny Overflow Application이면 무효 핸들 (GameplayEffect.cpp:4250), 아니면 스택 유지 + 지속 시간 갱신
		const FActiveGameplayEffectHandle ActiveHandle = ApplyGameplayEffectToOwner(Handle, ActorInfo, ActivationInfo,
			BuffEffectClass->GetDefaultObject<UGameplayEffect>(), GetAbilityLevel());

		// (3) 적용 결과 로그. 무효 핸들이면 GetCurrentStackCount는 0 (AbilitySystemComponent.cpp:1375)
		const float AttackPower = ActorInfo->AbilitySystemComponent->GetNumericAttribute(UGDSAttributeSet::GetAttackPowerAttribute());
		const int32 StackCount = ActorInfo->AbilitySystemComponent->GetCurrentStackCount(ActiveHandle);

		UE_LOG(LogGasDediSample, Log, TEXT("[%s] BattleCry applied=%d AttackPower=%.1f Stack=%d"),
			*GetDebugStringForWorld(GetWorld()), ActiveHandle.IsValid(), AttackPower, StackCount);
	}

	// (4) 버프는 GE가 들고 있으므로 어빌리티는 바로 끝낸다. 모든 경로에서 End해야 InstancedPerActor가 다음 발동을 받는다
	//     (이미 활성이면 거부: AbilitySystemComponent_Abilities.cpp:1848)
	EndAbility(Handle, ActorInfo, ActivationInfo, true, /*bWasCancelled=*/false);
}
