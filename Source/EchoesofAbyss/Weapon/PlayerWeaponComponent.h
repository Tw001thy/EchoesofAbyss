// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlayerWeaponComponent.generated.h"

class AWeaponBase;
class USceneComponent;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class ECHOESOFABYSS_API UPlayerWeaponComponent : public UActorComponent
{
	GENERATED_BODY()

public:    
	// Sets default values for this component's properties
	UPlayerWeaponComponent();
    
	void InitializeWeapon(USceneComponent* AttachToComponent);
    
	void StartFire(const FVector& TraceStart, const FVector& TraceDirection);
	void StopFire();
	void StartReload();
    
	UFUNCTION(BlueprintPure, Category = "Weapon|UI")
	AWeaponBase* GetCurrentWeapon() const;
	
	// 切换武器槽
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void SwitchWeapon(int32 NewIndex);
	
	// 供 HUD 和调试读取。
	UFUNCTION(BlueprintPure, Category = "Weapon")
	int32 GetCurrentWeaponIndex() const;
	
	// 统一启用或停用武器操作
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void SetCombatEnabled(bool bEnabled);

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TArray<TSubclassOf<AWeaponBase>> WeaponClasses;
    
	UPROPERTY(Transient)
	TArray<TObjectPtr<AWeaponBase>> SpawnedWeapons;
	
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Weapon")
	int32 CurrentWeaponIndex = INDEX_NONE;
	
	bool bCombatEnabled = true;
	
	bool bIsSwitchingWeapon = false;
	FTimerHandle SwitchTimerHandle;
	void FinishSwitchIn();
	// 不播放动画，立即应用武器索引，供初始化使用
	void ApplyWeaponIndexImmediately(int32 NewIndex);
    
};









