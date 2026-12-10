#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "GDSGameplayAbility_SelfBuff.generated.h"

class UGameplayEffect;

/**
 * 자기 자신에게 버프 GE를 거는 어빌리티 (세션 3b, 전투 함성).
 * - NetExecutionPolicy = ServerOnly, 예측 없음 (세션 3c에서 LocalPredicted와 비교)
 * - InstancingPolicy = InstancedPerActor
 * - 강타(BasicAttack)가 "타겟 ASC에 적용"이라면 이쪽은 "내 ASC에 적용". 지속 시간 · 스택은 GE 설정이 정한다
 * BuffEffectClass는 BP 자식(GA_BattleCry)에서 지정한다.
 */
UCLASS(Abstract)
class UGDSGameplayAbility_SelfBuff : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UGDSGameplayAbility_SelfBuff();

protected:
	//~ UGameplayAbility
	/** 실행 위치: 서버 전용 (ServerOnly) */
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	//~ End UGameplayAbility

	/** 나에게 걸 버프 GE (Duration, AttackPower 증가) */
	UPROPERTY(EditDefaultsOnly, Category = "Buff")
	TSubclassOf<UGameplayEffect> BuffEffectClass;
};
