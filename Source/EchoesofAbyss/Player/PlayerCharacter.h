// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "InputMappingContext.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "PlayerCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class UHealthComponent;
class UPlayerWeaponComponent;

UCLASS()
class ECHOESOFABYSS_API APlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	APlayerCharacter();
	
	UCameraComponent* GetFirstPersonCamera() const
	{
		return FirstPersonCamera;
	}

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FirstPersonCamera;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<UPlayerWeaponComponent> PlayerWeaponComponent;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHealthComponent> HealthComponent;
	
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	
	void StartFire();
	void StopFire();
	void StartReload();
	
	void SwitchWeaponSlot(int32 WeaponIndex);
	
	// HealthComponent 触发死亡时调用。
	UFUNCTION()
	void HandleDeath(AActor* DeadActor);
	
	void EnterDeathState();
	
	void StopAllCombat();
	
	void DisablePlayerControl();

public:	
	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;
	
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;
	
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;
	
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;
	
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> FireAction;
	
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> ReloadAction;
	
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> Weapon1Action;
	
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> Weapon2Action;
	
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> Weapon3Action;
	
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> Weapon4Action;
	
	UFUNCTION(BlueprintPure, Category = "Player|Death")
	bool IsDead() const;
	
	// C++ 死亡流程直接调用此事件，由 BP_PlayerCharacter 实现表现。
	UFUNCTION(BlueprintImplementableEvent, Category = "Player|Death")
	void OnPlayerDied();
	
	// 返回生命值组件，供本角色的 HUD 只读查询。
	UFUNCTION(BlueprintPure, Category = "Player|UI")
	UHealthComponent* GetHealthComponent() const;

	// 返回武器组件，供本角色的 HUD 查询当前武器和弹药。
	UFUNCTION(BlueprintPure, Category = "Player|UI")
	UPlayerWeaponComponent* GetPlayerWeaponComponent() const;
	
private:
	// 防止 HealthComponent 或外部系统重复进入死亡流程
	bool bDeathStateEntered = false;
};
