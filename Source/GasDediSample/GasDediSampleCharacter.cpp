// Copyright Epic Games, Inc. All Rights Reserved.

#include "GasDediSampleCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "GasDediSample.h"
#include "AbilitySystemComponent.h"
#include "Player/GDSPlayerState.h"
#include "UnrealEngine.h"	// GetDebugStringForWorld

AGasDediSampleCharacter::AGasDediSampleCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

UAbilitySystemComponent* AGasDediSampleCharacter::GetAbilitySystemComponent() const
{
	const AGDSPlayerState* GDSPlayerState = GetPlayerState<AGDSPlayerState>();
	return GDSPlayerState ? GDSPlayerState->GetAbilitySystemComponent() : nullptr;
}

void AGasDediSampleCharacter::BeginPlay()
{
	Super::BeginPlay();

	// 실행 위치: 전부 (서버 · 소유 클라 · 시뮬레이티드 프록시).
	// 세션 1 확인용: 템플릿 스폰은 지연 스폰이 아니라서(GameModeBase.cpp:1231) 서버에서는 PossessedBy보다 먼저 불린다.
	// 서버/클라 구분: GetDebugStringForWorld가 NetMode와 PIE 인스턴스로 "Dedicated Server" / "Client 1" 등을 만든다
	// (UnrealEngine.cpp:709). UWorld 이름에는 UEDPIE_N_ 접두어가 붙지 않는다 (접두어는 패키지 이름에만, World.cpp:4422).
	UE_LOG(LogGasDediSample, Log, TEXT("[%s] BeginPlay %s Role=%s Controller=%s PlayerState=%s"),
		*GetDebugStringForWorld(GetWorld()), *GetName(), *UEnum::GetValueAsString(GetLocalRole()),
		*GetNameSafe(GetController()), *GetNameSafe(GetPlayerState()));
}

void AGasDediSampleCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// 실행 위치: 서버 전용.
	InitAbilityActorInfoFromPlayerState();   // 실행 위치: 서버

	// 세션 2: Avatar 연결 뒤에 부여한다. 부여 목록(ActivatableAbilities)은 ASC 복제로 소유 클라에 간다
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (AbilitySet && ASC)
	{
		AbilitySet->GiveToAbilitySystem(ASC, &GrantedHandles, this);
	}
}

void AGasDediSampleCharacter::UnPossessed()
{
	// 실행 위치: 서버 전용.
	// Super가 SetPlayerState(nullptr)를 하므로(Pawn.cpp:719) ASC는 그 전에 얻는다
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		GrantedHandles.TakeFromAbilitySystem(ASC);
	}

	Super::UnPossessed();
}

void AGasDediSampleCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	// 실행 위치: 클라 전용 (소유 클라 · 시뮬레이티드 프록시 모두).
	InitAbilityActorInfoFromPlayerState();   // 실행 위치: 클라 (내 캐릭터 · 남의 캐릭터 모두)
}

void AGasDediSampleCharacter::InitAbilityActorInfoFromPlayerState()
{
	AGDSPlayerState* GDSPlayerState = GetPlayerState<AGDSPlayerState>();
	if (!GDSPlayerState)                     // (3)
	{
		return;
	}

	UAbilitySystemComponent* ASC = GDSPlayerState->GetAbilitySystemComponent();
	ASC->InitAbilityActorInfo(GDSPlayerState, this);   // (4) Owner = PS, Avatar = 나
}

void AGasDediSampleCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AGasDediSampleCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AGasDediSampleCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AGasDediSampleCharacter::Look);
	}
	else
	{
		UE_LOG(LogGasDediSample, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AGasDediSampleCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void AGasDediSampleCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void AGasDediSampleCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void AGasDediSampleCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AGasDediSampleCharacter::DoJumpStart()
{
	// signal the character to jump
	Jump();
}

void AGasDediSampleCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}
