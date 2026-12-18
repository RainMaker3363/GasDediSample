#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
// 전방 선언 불가: ATTRIBUTE_ACCESSORS_BASIC의 Setter가 헤더 안 inline 함수에서 ASC 멤버를 호출한다 (AttributeSet.h:441-449)
#include "AbilitySystemComponent.h"
#include "GDSAttributeSet.generated.h"

/**
 * 플레이어 기본 어트리뷰트 (Health, Mana).
 * PlayerState의 서브오브젝트로 생성되고, ASC가 생성자 서브오브젝트를 찾아 등록한다.
 * 값 변경은 서버에서 GameplayEffect로만 한다. 클라이언트는 OnRep으로 받는다.
 */
UCLASS()
class UGDSAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UGDSAttributeSet();

	//~ UObject
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End UObject

	//~ UAttributeSet
	/** Base 값이 바뀌기 직전 (Instant GE가 여기로 온다, GameplayEffect.cpp:4001). 실행 위치: 서버 (예측 시 클라도) */
	virtual void PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const override;

	/** Current 값이 바뀌기 직전 (Duration · Infinite GE의 모디파이어 반영 포함). 실행 위치: 서버 (예측 시 클라도) */
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;

	/**
	 * Current 값이 바뀐 직후 (FGameplayAttribute::SetNumericValueChecked, AttributeSet.cpp:95-97).
	 * 실행 위치: 서버 · 클라 모두 (클라는 예측 modifier 적용 · 제거, OnRep 뒤 재집계 때).
	 * 세션 4c 확인용: Mana의 예측 비용이 클라에서 언제 반영 · 되돌려지는지 로그
	 */
	virtual void PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue) override;

	/** GE 실행(Instant · Periodic) 직후. 실행 위치: 서버. 세션 2에서는 확인용 로그만 */
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;
	//~ End UAttributeSet

	ATTRIBUTE_ACCESSORS_BASIC(UGDSAttributeSet, Health)
	ATTRIBUTE_ACCESSORS_BASIC(UGDSAttributeSet, MaxHealth)
	ATTRIBUTE_ACCESSORS_BASIC(UGDSAttributeSet, Mana)
	ATTRIBUTE_ACCESSORS_BASIC(UGDSAttributeSet, MaxMana)
	ATTRIBUTE_ACCESSORS_BASIC(UGDSAttributeSet, AttackPower)

protected:
	UFUNCTION()
	void OnRep_Health(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_MaxHealth(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_Mana(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_MaxMana(const FGameplayAttributeData& OldValue);
	
	UFUNCTION()
	void OnRep_AttackPower(const FGameplayAttributeData& OldValue);

	/** Health는 0~MaxHealth, Mana는 0~MaxMana로 자른다 */
	void ClampAttribute(const FGameplayAttribute& Attribute, float& NewValue) const;

private:
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "GDS|Health", meta = (AllowPrivateAccess = true))
	FGameplayAttributeData Health;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxHealth, Category = "GDS|Health", meta = (AllowPrivateAccess = true))
	FGameplayAttributeData MaxHealth;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Mana, Category = "GDS|Mana", meta = (AllowPrivateAccess = true))
	FGameplayAttributeData Mana;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxMana, Category = "GDS|Mana", meta = (AllowPrivateAccess = true))
	FGameplayAttributeData MaxMana;
	
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_AttackPower, Category = "GDS|AttackPower", meta = (AllowPrivateAccess = true))
	FGameplayAttributeData AttackPower;
};
