// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HealthComponent.generated.h"

class AActor;
class AController;
class UDamageType;

// 生命值变化事件，方便之后的 HUD 显示血条
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHealthChangedSignature, float, CurrentHealth, float, MaxHealth);
// 死亡事件，将死亡 Actor 传给监听者
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDeathSignature, AActor*, DeadActor);

// 通用生命值组件，可同时挂载到玩家、敌人
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class ECHOESOFABYSS_API UHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UHealthComponent();
	
	// 返回扣除的生命值
	UFUNCTION(BlueprintCallable, Category = "Health")
	float ApplyDamage(float DamageAmount);
	
	// 返回当前是否已经死亡
	UFUNCTION(Blueprintpure, Category = "Health")
	bool IsDead() const { return bIsDead; }
	
	// 返回 0 到 1 之间的生命值百分比
	UFUNCTION(Blueprintpure, Category = "Health")
	float GetHealthPercent() const;
	
	// 返回当前生命值，供 HUD 等只读界面使用。
	UFUNCTION(BlueprintPure, Category = "Health|UI")
	float GetCurrentHealth() const;

	// 返回最大生命值，供 HUD 显示和计算使用。
	UFUNCTION(BlueprintPure, Category = "Health|UI")
	float GetMaxHealth() const;
	
	// 生命值变化时广播
	UPROPERTY(BlueprintAssignable, Category = "Health")
	FOnHealthChangedSignature OnHealthChanged;
	
	// 生命值归零时广播
	UPROPERTY(BlueprintAssignable, Category = "Health")
	FOnDeathSignature OnDeath;

protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health")
	float MaxHealth = 100.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health")
	float CurrentHealth = 100.0f;
	
private:
	UFUNCTION()
	void HandleOwnerTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* EventInstigator, AActor* DamageCauser);
	
	bool bIsDead = false;
	
};
