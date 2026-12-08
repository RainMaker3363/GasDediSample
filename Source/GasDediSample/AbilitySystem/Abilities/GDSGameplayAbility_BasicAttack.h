#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "GDSGameplayAbility_BasicAttack.generated.h"

class UGameplayEffect;

/**
 * 기본 공격 (세션 2).
 * - NetExecutionPolicy = ServerOnly, 예측 없음: 클라가 요청하면 서버에서만 실행된다. 세션 3에서 LocalPredicted와 비교
 * - InstancingPolicy = InstancedPerActor: ASC마다 인스턴스 하나를 재사용
 * - 서버에서 앞쪽 구 오버랩으로 타겟을 찾고, 데미지 GE를 타겟 ASC에 적용한다
 * DamageEffectClass는 BP 자식(GA_BasicAttack)에서 지정한다.
 */
UCLASS(Abstract)
class UGDSGameplayAbility_BasicAttack : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UGDSGameplayAbility_BasicAttack();

protected:
	//~ UGameplayAbility
	/** 실행 위치: 서버 전용 (ServerOnly) */
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	//~ End UGameplayAbility

	/** 실행 위치: 서버. Avatar 앞쪽 구 범위에서 ASC를 가진 첫 번째 다른 액터. 없으면 nullptr */
	AActor* FindTargetInFront(const AActor* Avatar) const;

	/** 타겟에 적용할 데미지 GE (Instant, Health 감소) */
	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	/** Avatar 위치에서 구 중심까지 거리 */
	UPROPERTY(EditDefaultsOnly, Category = "Targeting", meta = (ClampMin = 0))
	float AttackRange = 100.f;

	/** 판정 구 반지름 */
	UPROPERTY(EditDefaultsOnly, Category = "Targeting", meta = (ClampMin = 1))
	float AttackRadius = 75.f;
};
