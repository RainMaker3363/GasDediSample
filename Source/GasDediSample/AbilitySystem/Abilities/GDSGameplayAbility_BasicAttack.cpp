#include "AbilitySystem/Abilities/GDSGameplayAbility_BasicAttack.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "AbilitySystem/GDSGameplayTags.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameplayEffect.h"
#include "GasDediSample.h"
#include "UnrealEngine.h"	// GetDebugStringForWorld

UGDSGameplayAbility_BasicAttack::UGDSGameplayAbility_BasicAttack()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	// 클라가 TryActivate하면 엔진이 ServerTryActivateAbility RPC를 보내고 서버에서만 실행된다
	// (UAbilitySystemComponent::TryActivateAbility, AbilitySystemComponent_Abilities.cpp:1660-1668)
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;

	// AbilityTags 직접 수정은 5.5부터 deprecated. 생성자에서 SetAssetTags로 지정 (GameplayAbility.h:474, :523)
	SetAssetTags(FGameplayTagContainer(GDSGameplayTags::Ability_Attack_Basic));
}

void UGDSGameplayAbility_BasicAttack::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	// 실행 위치: 서버 전용 (NetExecutionPolicy = ServerOnly).
	// Super를 부르지 않는다: 기본 구현은 BP 이벤트(K2_ActivateAbility)로 넘기는 역할이라 네이티브 어빌리티는 직접 구현한다.

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))                    // (1)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, /*bWasCancelled=*/true);
		return;
	}

	AActor* Target = FindTargetInFront(ActorInfo->AvatarActor.Get());          // (2)
	UAbilitySystemComponent* TargetASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Target);  // (3)

	if (TargetASC && DamageEffectClass)
	{
		const FGameplayEffectSpecHandle SpecHandle = MakeOutgoingGameplayEffectSpec(DamageEffectClass, GetAbilityLevel());  // (4)
		if (SpecHandle.IsValid())
		{
			ActorInfo->AbilitySystemComponent->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);       // (5)
		}
	}
	
	// (6) 끝내야 InstancedPerActor 인스턴스가 다음 발동을 받을 수 있다
	EndAbility(Handle, ActorInfo, ActivationInfo, /*bReplicateEndAbility=*/true, /*bWasCancelled=*/false);
}

AActor* UGDSGameplayAbility_BasicAttack::FindTargetInFront(const AActor* Avatar) const
{
	if (!Avatar)
	{
		return nullptr;
	}

	UWorld* World = Avatar->GetWorld();
	const FVector Center = Avatar->GetActorLocation() + Avatar->GetActorForwardVector() * AttackRange;

	// 서버 판정: 클라가 보낸 타겟을 믿지 않고 서버 월드에서 직접 찾는다
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GDSBasicAttack), /*bTraceComplex=*/false, Avatar);
	World->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(AttackRadius), Params);

	AActor* Target = nullptr;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		if (Candidate && Candidate != Avatar && UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Candidate))
		{
			Target = Candidate;
			break;
		}
	}

	UE_LOG(LogGasDediSample, Log, TEXT("[%s] BasicAttack %s -> Target=%s (overlaps %d)"),
		*GetDebugStringForWorld(World), *GetNameSafe(Avatar), *GetNameSafe(Target), Overlaps.Num());

	return Target;
}
