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
#include "GasDediSamplePlayerController.h"
#include "Player/GDSPlayerState.h"
#include "Input/GDSInputConfig.h"
#include "UnrealEngine.h"	// GetDebugStringForWorld
#include "UI/GDSHUDWidget.h"
#include "UI/GDSOverheadHealthWidget.h"
#include "Components/WidgetComponent.h"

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

	// 머리 위 체력 바. 캡슐 반높이(96) 위에 둔다. Screen 공간이라 가려지지 않고 항상 같은 픽셀 크기로 그린다.
	OverheadHealthComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("OverheadHealth"));
	OverheadHealthComponent->SetupAttachment(RootComponent);
	OverheadHealthComponent->SetRelativeLocation(FVector(0.f, 0.f, 110.f));
	OverheadHealthComponent->SetWidgetSpace(EWidgetSpace::Screen);
	OverheadHealthComponent->SetDrawSize(FVector2D(120.f, 12.f));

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
	
	// 세션 4b: 머리 위 위젯은 Super 안의 컴포넌트 BeginPlay(InitWidget)에서 만들어지므로 그 뒤에 부른다.
	// PS가 캐릭터보다 먼저 와 있던 경우에 대비한 경로 (PIE 12/13에서는 PS가 아직 없어 연결되지 않았다).
	TryBindOverheadHealth();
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
	if (ASC == nullptr)
	{
		return;
	}
	
	ASC->InitAbilityActorInfo(GDSPlayerState, this);   // (4) Owner = PS, Avatar = 나

	// 순서 B: HUD가 먼저 만들어져 있으면 여기서 연결한다.
	// 이 함수는 서버(PossessedBy) · 소유 클라 · 시뮬레이티드 프록시 모두에서 불리므로 소유 클라(IsLocallyControlled)만 거른다.
	// 데디 서버는 로컬 컨트롤러가 없어 false, 남의 캐릭터는 그 PC가 내 클라에 없어 Controller가 null (BeginPlay 로그의 Controller=None).
	if (IsLocallyControlled())
	{
		if (const AGasDediSamplePlayerController* MyPC = GetController<AGasDediSamplePlayerController>())
		{
			if (UGDSHUDWidget* HUD = MyPC->GetHUDWidget())
			{
				HUD->InitWithAbilitySystem(ASC);
			}
		}
	}

	// 세션 4b: 머리 위 체력 바는 남의 캐릭터에도 연결해야 하므로 IsLocallyControlled 필터 밖에서 부른다.
	// PIE(12/13)에서는 4건 모두 이 경로로 연결됐다 (BeginPlay 시점에는 PS가 없어 ASC=None).
	TryBindOverheadHealth();
}

void AGasDediSampleCharacter::TryBindOverheadHealth()
{
	// 데디 서버는 그릴 화면이 없다. IsRunningDedicatedServer()는 PIE 단일 프로세스에서 false라서(CoreMisc.h:146-152) NetMode로 거른다.
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	// 둘 다 준비된 쪽 호출에서만 연결된다: ASC는 PS가 복제돼야, 위젯은 컴포넌트 BeginPlay 뒤에야 있다.
	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	UGDSOverheadHealthWidget* OverheadWidget = Cast<UGDSOverheadHealthWidget>(OverheadHealthComponent->GetUserWidgetObject());

	// 실패한 호출도 찍어서 어느 호출 지점에서 연결됐는지 로그로 구분한다. 액터 이름은 월드마다 다르다 (서버 C_1 = 클라 2의 C_0).
	UE_LOG(LogGasDediSample, Log, TEXT("[%s t=%.3f] Overhead Bind %s ASC=<%s> Widget=<%s>"),
		*GetDebugStringForWorld(GetWorld()), FPlatformTime::Seconds(),
		*GetName(), *GetNameSafe(ASC), *GetNameSafe(OverheadWidget));

	if (ASC != nullptr && OverheadWidget != nullptr)
	{
		OverheadWidget->InitWithAbilitySystem(ASC);
	}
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

		// Abilities: 액션마다 InputTag를 페이로드로 묶어 바인딩 (EnhancedInputComponent.h:482의 VarTypes 오버로드).
		// Started = 누른 순간 한 번. 떼는 입력(Completed)은 홀드형 어빌리티가 생길 때 추가한다
		if (InputConfig)
		{
			for (const FGDSInputAction& Action : InputConfig->AbilityInputActions)
			{
				if (Action.InputAction && Action.InputTag.IsValid())
				{
					EnhancedInputComponent->BindAction(Action.InputAction, ETriggerEvent::Started, this, &AGasDediSampleCharacter::OnAbilityInputPressed, Action.InputTag);
				}
			}
		}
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

void AGasDediSampleCharacter::OnAbilityInputPressed(FGameplayTag InputTag)
{
	// (1) ASC는 PS에 있다. 클라에서 PS가 아직 복제 전이면 입력을 무시한다
	AGDSPlayerState* GDSPlayerState = GetPlayerState<AGDSPlayerState>();
	if (!GDSPlayerState)
	{
		return;
	}

	UAbilitySystemComponent* ASC = GDSPlayerState->GetAbilitySystemComponent();
	if (ASC == nullptr)
	{
		return;
	}

	// (2) 입력 태그를 가진 스펙을 모은다. 이 목록이 클라에 있는 이유: 부여 목록이 소유 클라에 복제된다 (OnRep_ActivateAbilities)
	//     발동은 루프 밖에서 한다. 발동 중에 ActivatableAbilities가 바뀌면 순회 중인 배열이 깨질 수 있다 (참고: Lyra ProcessAbilityInput)
	TArray<FGameplayAbilitySpecHandle> Handles;
	for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
	{
		if (Spec.GetDynamicSpecSourceTags().HasTagExact(InputTag))
		{
			Handles.Add(Spec.Handle);

			// t=: FPlatformTime::Seconds(). PIE는 서버 · 클라가 한 프로세스라 같은 시계 → 로그끼리 빼면 지연 시간
			UE_LOG(LogGasDediSample, Log, TEXT("[%s t=%.3f] Input %s -> %s"),
				*GetDebugStringForWorld(GetWorld()), FPlatformTime::Seconds(), *InputTag.ToString(), *GetNameSafe(Spec.Ability));
		}
	}

	// (3) ServerOnly면 TryActivateAbility 안에서 클라가 CanActivateAbility로 먼저 검사하고(:1663),
	//     통과해야 CallServerTryActivateAbility(:1668)로 서버에 요청한다. 쿨다운 중이면 RPC 없이 실패
	for (const FGameplayAbilitySpecHandle& Handle : Handles)
	{
		ASC->TryActivateAbility(Handle);
	}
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
