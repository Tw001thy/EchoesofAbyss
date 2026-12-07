// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EchoesofAbyss/Components/HealthComponent.h"
#include "EchoesofAbyss/Weapon/PlayerWeaponComponent.h"

// Sets default values
APlayerCharacter::APlayerCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	
	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(FVector(0.f, 0.f, 64.f));
	FirstPersonCamera->bUsePawnControlRotation = true;
	
	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
	PlayerWeaponComponent = CreateDefaultSubobject<UPlayerWeaponComponent>(TEXT("PlayerWeaponComponent"));
	
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;
	
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->bUseControllerDesiredRotation = false;
}

// Called when the game starts or when spawned
void APlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	
	// 监听生命值归零。
	// AddUniqueDynamic 可以防止重复绑定同一个函数
	if (HealthComponent)
	{
		HealthComponent->OnDeath.AddUniqueDynamic(this, &APlayerCharacter::HandleDeath);
	}
	
	if (PlayerWeaponComponent)
	{
		PlayerWeaponComponent->InitializeWeapon(FirstPersonCamera);
	}
	
	if (HealthComponent && HealthComponent->IsDead())
	{
		EnterDeathState();
	}
	
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	
	if (!PlayerController)
	{
		return;
	}
	
	if (DefaultMappingContext)
	{
		if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				InputSubsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}
	
	PlayerController->SetShowMouseCursor(false);
	
	PlayerController->SetInputMode(FInputModeGameOnly());
}

void APlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 玩家销毁或切换关卡时移除动态委托，避免悬空监听
	if (HealthComponent)
	{
		HealthComponent->OnDeath.RemoveDynamic(this, &APlayerCharacter::HandleDeath);
	}
	Super::EndPlay(EndPlayReason);
}

// Called to bind functionality to input
void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (MoveAction)
		{
			EnhancedInputComponent->BindAction(
				MoveAction,
				ETriggerEvent::Triggered,
				this,
				&APlayerCharacter::Move);
		}
		
		if (LookAction)
		{
			EnhancedInputComponent->BindAction(
				LookAction,
				ETriggerEvent::Triggered,
				this,
				&APlayerCharacter::Look);
		}
		
		//Jump和StopJumping是ACharacter自带函数
		if (JumpAction)
		{
			EnhancedInputComponent->BindAction(
				JumpAction,
				ETriggerEvent::Started,
				this,
				&ACharacter::Jump);
			
			EnhancedInputComponent->BindAction(
				JumpAction,
				ETriggerEvent::Completed,
				this,
				&ACharacter::StopJumping);
		}
		
		if (FireAction)
		{
			EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &APlayerCharacter::StartFire);
			EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Completed, this, &APlayerCharacter::StopFire);
			EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Triggered, this, &APlayerCharacter::StartFire);
		}
		
		if (ReloadAction)
		{
			EnhancedInputComponent->BindAction(ReloadAction, ETriggerEvent::Started, this, &APlayerCharacter::StartReload);
		}
		
		if (Weapon1Action)
		{
			EnhancedInputComponent->BindAction(
				Weapon1Action,
				ETriggerEvent::Started,
				this,
				&APlayerCharacter::SwitchWeaponSlot,
				0);
		}
		
		if (Weapon2Action)
		{
			EnhancedInputComponent->BindAction(
				Weapon2Action,
				ETriggerEvent::Started,
				this,
				&APlayerCharacter::SwitchWeaponSlot,
				1);
		}
		
		if (Weapon3Action)
		{
			EnhancedInputComponent->BindAction(
				Weapon3Action,
				ETriggerEvent::Started,
				this,
				&APlayerCharacter::SwitchWeaponSlot,
				2);
		}
		
		if (Weapon4Action)
		{
			EnhancedInputComponent->BindAction(
				Weapon4Action,
				ETriggerEvent::Started,
				this,
				&APlayerCharacter::SwitchWeaponSlot,
				3);
		}
	}
}

void APlayerCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();
	
	if (!Controller)
	{
		return;
	}
	
	//只保留Yaw
	const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
	
	AddMovementInput(ForwardDirection, MovementVector.Y);
	AddMovementInput(RightDirection, MovementVector.X);
}

void APlayerCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D LookAxisVector = Value.Get<FVector2D>();
	
	if (!Controller)
	{
		return;
	}
	
	AddControllerYawInput(LookAxisVector.X);
	AddControllerPitchInput(LookAxisVector.Y);
}

void APlayerCharacter::StartFire()
{
	if (PlayerWeaponComponent && FirstPersonCamera)
	{
		PlayerWeaponComponent->StartFire(FirstPersonCamera->GetComponentLocation(), FirstPersonCamera->GetForwardVector());
	}
}

void APlayerCharacter::StopFire()
{
	if (PlayerWeaponComponent)
	{
		PlayerWeaponComponent->StopFire();
	}
}

void APlayerCharacter::StartReload()
{
	if (PlayerWeaponComponent)
	{
		PlayerWeaponComponent->StartReload();
	}
}

void APlayerCharacter::SwitchWeaponSlot(int32 WeaponIndex)
{
	if (PlayerWeaponComponent)
	{
		PlayerWeaponComponent->SwitchWeapon(WeaponIndex);
	}
}

void APlayerCharacter::HandleDeath(AActor* DeadActor)
{
	if (bDeathStateEntered)
	{
		return;
	}
	EnterDeathState();
}

void APlayerCharacter::EnterDeathState()
{
	bDeathStateEntered = true;
	DisablePlayerControl();
	StopAllCombat();
	
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}
	
	// 直接触发蓝图死亡表现，避免额外的委托绑定步骤。
	OnPlayerDied();
}

void APlayerCharacter::StopAllCombat()
{
	if (PlayerWeaponComponent)
	{
		PlayerWeaponComponent->SetCombatEnabled(false);
	}
}

void APlayerCharacter::DisablePlayerControl()
{
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		DisableInput(PlayerController);
		
		PlayerController->SetIgnoreLookInput(true);
		PlayerController->SetIgnoreMoveInput(true);
	}
}

bool APlayerCharacter::IsDead() const
{
	return HealthComponent && HealthComponent->IsDead();
}

UHealthComponent* APlayerCharacter::GetHealthComponent() const
{
	// HUD 通过该接口读取生命值。
	return HealthComponent;
}

UPlayerWeaponComponent* APlayerCharacter::GetPlayerWeaponComponent() const
{
	// HUD 通过该接口读取当前武器和弹药。
	return PlayerWeaponComponent;
}




















