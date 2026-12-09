#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayAbilitySpecHandle.h"
#include "ActiveGameplayEffectHandle.h"
#include "GameplayTagContainer.h"
#include "GDSAbilitySet.generated.h"

class UAbilitySystemComponent;
class UGameplayAbility;
class UGameplayEffect;

/** AbilitySet에 넣는 어빌리티 한 줄 */
USTRUCT(BlueprintType)
struct FGDSAbilitySet_Ability
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, Category = "Ability")
	TSubclassOf<UGameplayAbility> Ability;

	UPROPERTY(EditDefaultsOnly, Category = "Ability", meta = (ClampMin = 1))
	int32 AbilityLevel = 1;

	/** 이 어빌리티를 발동할 입력. 비워 두면 입력으로는 발동하지 않는다 (패시브 · 태그 발동용) */
	UPROPERTY(EditDefaultsOnly, Category = "Ability", meta = (Categories = "InputTag"))
	FGameplayTag InputTag;
};

/** AbilitySet에 넣는 이펙트 한 줄 (부여 시 자기 자신에게 적용. 패시브 · 초기 스탯용) */
USTRUCT(BlueprintType)
struct FGDSAbilitySet_Effect
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, Category = "Effect")
	TSubclassOf<UGameplayEffect> Effect;

	UPROPERTY(EditDefaultsOnly, Category = "Effect")
	float EffectLevel = 1.f;
};

/**
 * AbilitySet으로 부여한 것들의 핸들. 회수할 때 쓴다.
 * 서버에서만 채워진다 (부여 자체가 서버 전용).
 */
USTRUCT()
struct FGDSAbilitySet_GrantedHandles
{
	GENERATED_BODY()

	void AddAbilitySpecHandle(const FGameplayAbilitySpecHandle& Handle);
	void AddEffectHandle(const FActiveGameplayEffectHandle& Handle);

	/** 실행 위치: 서버. 부여했던 어빌리티 · 이펙트를 ASC에서 제거하고 핸들을 비운다 */
	void TakeFromAbilitySystem(UAbilitySystemComponent* ASC);

	bool IsEmpty() const { return AbilitySpecHandles.IsEmpty() && EffectHandles.IsEmpty(); }

private:
	UPROPERTY()
	TArray<FGameplayAbilitySpecHandle> AbilitySpecHandles;

	UPROPERTY()
	TArray<FActiveGameplayEffectHandle> EffectHandles;
};

/**
 * 어빌리티 · 이펙트 묶음 데이터 에셋 (AbilitySet 패턴, 참고: Lyra ULyraAbilitySet).
 * 무엇을 줄지는 에셋(데이터)으로, 언제 줄지는 코드(캐릭터 PossessedBy)로 나눈다.
 * AttributeSet은 PlayerState 서브오브젝트로 이미 있으므로 여기서 다루지 않는다.
 */
UCLASS(BlueprintType, Const)
class UGDSAbilitySet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/**
	 * 실행 위치: 서버 전용 (클라에서 부르면 아무것도 하지 않는다).
	 * 부여 결과(ActivatableAbilities)는 ASC 복제로 소유 클라에 전달된다.
	 */
	void GiveToAbilitySystem(UAbilitySystemComponent* ASC, FGDSAbilitySet_GrantedHandles* OutGrantedHandles, UObject* SourceObject = nullptr) const;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Abilities", meta = (TitleProperty = Ability))
	TArray<FGDSAbilitySet_Ability> GrantedAbilities;

	UPROPERTY(EditDefaultsOnly, Category = "Effects", meta = (TitleProperty = Effect))
	TArray<FGDSAbilitySet_Effect> GrantedEffects;
};
