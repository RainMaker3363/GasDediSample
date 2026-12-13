// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "AbilitySystem/GDSAbilitySet.h"	// FGDSAbilitySet_GrantedHandles를 값 멤버로 가져서 전방 선언 불가
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "GasDediSampleCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UGDSInputConfig;
class UWidgetComponent;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A simple player-controllable third person character
 *  Implements a controllable orbiting camera
 */
UCLASS(abstract)
class AGasDediSampleCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

	/**
	 * 머리 위 체력 바 (Screen 공간). Widget Class는 BP_ThirdPersonCharacter의 이 컴포넌트에서 지정한다 (WBP_OverheadHealth).
	 * 위젯은 컴포넌트 BeginPlay → InitWidget에서 만들어진다 (WidgetComponent.cpp:748-751, :1746-1763).
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UWidgetComponent> OverheadHealthComponent;

protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MouseLookAction;

	/** 이 캐릭터로 빙의하면 부여할 어빌리티 묶음 (BP_ThirdPersonCharacter에서 지정) */
	UPROPERTY(EditDefaultsOnly, Category="Abilities")
	TObjectPtr<UGDSAbilitySet> AbilitySet;

	/** 서버 전용: AbilitySet으로 부여한 핸들. UnPossessed에서 회수할 때 쓴다 */
	UPROPERTY()
	FGDSAbilitySet_GrantedHandles GrantedHandles;

	/** 어빌리티 입력 액션 ↔ InputTag 목록 (BP_ThirdPersonCharacter에서 지정) */
	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UGDSInputConfig> InputConfig;

public:

	/** Constructor */
	AGasDediSampleCharacter();

	//~ IAbilitySystemInterface
	/** ASC는 PlayerState에 있다. PS가 아직 없으면(클라에서 복제 전) nullptr */
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	//~ End IAbilitySystemInterface

protected:

	//~ AActor / APawn
	virtual void BeginPlay() override;

	/** 서버 전용: Controller가 이 폰을 빙의할 때 (APawn::PossessedBy, Pawn.cpp:671) */
	virtual void PossessedBy(AController* NewController) override;

	/** 서버 전용: 빙의 해제 (APawn::UnPossessed, Pawn.cpp:713). 부여했던 AbilitySet을 회수 */
	virtual void UnPossessed() override;

	/** 클라 전용: 복제된 PlayerState 포인터를 받았을 때. 내 캐릭터 · 남의 캐릭터 모두에서 불린다 (APawn::OnRep_PlayerState, Pawn.cpp:647) */
	virtual void OnRep_PlayerState() override;
	
	/** 서버 · 클라 공통: PS의 ASC에 Owner = PS, Avatar = this로 연결 */
	void InitAbilityActorInfoFromPlayerState();
	//~ End AActor / APawn

	/**
	 * 세션 4b: 머리 위 체력 바를 이 캐릭터의 ASC에 연결한다. 위젯(컴포넌트 BeginPlay)과 ASC(OnRep_PlayerState)의 준비 순서가
	 * 정해져 있지 않아서 BeginPlay와 InitAbilityActorInfoFromPlayerState 양쪽에서 부르고, 둘 다 준비됐을 때만 연결한다.
	 * 실행 위치: 전부에서 불리지만 데디 서버는 거른다 (PIE 단일 프로세스에서는 서버 월드에도 위젯이 만들어진다, CoreMisc.h:146-152).
	 */
	void TryBindOverheadHealth();

protected:

	/** Initialize input action bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

	/**
	 * 실행 위치: 소유 클라 (입력은 로컬 플레이어에게만 들어온다. 데디 서버에는 입력이 없다).
	 * InputConfig의 액션이 눌리면 그 액션의 InputTag를 받아, 같은 태그를 가진 스펙을 찾아 발동한다.
	 */
	void OnAbilityInputPressed(FGameplayTag InputTag);

public:

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles look inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

public:

	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }
};

