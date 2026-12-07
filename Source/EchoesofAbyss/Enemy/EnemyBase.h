// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EnemyBase.generated.h"

class UHealthComponent;

/**
 * 近战敌人的最小战斗状态。
 * 由 Behavior Tree Service 驱动状态切换。
 */
UENUM(BlueprintType)
enum class EEnemyCombatState : uint8
{
	Idle UMETA(DisplayName = "Idle"),
	Chase UMETA(DisplayName = "Chase"),
	Attack UMETA(DisplayName = "Attack"),
	Dead UMETA(DisplayName = "Dead")
};

UCLASS()
class ECHOESOFABYSS_API AEnemyBase : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AEnemyBase();

	/**
	 * 尝试攻击目标。
	 * 只有目标存活、处于攻击距离、视线可及且冷却结束时才成功。
	 * 一次调用最多造成一次伤害。
	 */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	bool TryAttack(AActor* TargetActor);

	/**
	 * 判断目标是否满足攻击条件。
	 * 不检查攻击冷却，便于 AI 决定是否进入 Attack 状态。
	 */
	UFUNCTION(BlueprintPure, Category = "Enemy|Combat")
	bool CanAttackTarget(AActor* TargetActor) const;

	/**
	 * 判断敌人眼睛到目标胸口之间是否有遮挡。
	 */
	UFUNCTION(BlueprintPure, Category = "Enemy|Combat")
	bool CanSeeTarget(AActor* TargetActor) const;

	/**
	 * 判断目标是否处于攻击距离，不包含视线和冷却检查。
	 */
	UFUNCTION(BlueprintPure, Category = "Enemy|Combat")
	bool IsWithinAttackRange(AActor* TargetActor) const;

	/**
	 * 设置战斗状态。
	 * Dead 是终端状态，死亡后不能被改回 Idle 或 Chase。
	 */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Combat")
	void SetCombatState(EEnemyCombatState NewState);

	UFUNCTION(BlueprintPure, Category = "Enemy|Combat")
	EEnemyCombatState GetCombatState() const
	{
		return CombatState;
	}

	UFUNCTION(BlueprintPure, Category = "Enemy|Combat")
	float GetAttackRange() const
	{
		return AttackRange;
	}

	UFUNCTION(BlueprintPure, Category = "Enemy|Combat")
	bool IsDead() const;

    UFUNCTION(BlueprintPure, Category = "Enemy|Combat")
    bool IsAttackOnCooldown() const;

	/**
	 * AI 决定开始攻击时触发。
	 * BP_Enemy 可在这里播放攻击动画、音效或 Niagara。
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Feedback")
	void OnEnemyAttack(AActor* TargetActor);

	/**
	 * 敌人死亡时触发。
	 * 如果需要在动画结束后销毁 Actor，可以把 bDestroyOnDeath 设为 false，
	 * 在这里播放死亡动画，随后手动调用 Destroy Actor。
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Feedback")
	void OnEnemyDeath();
	
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void HandleDeath(AActor* DeadActor);

	/**
	 * 目标是否仍然存活。
	 * 通过通用 HealthComponent 判断，因此玩家和敌人都适用。
	 */
	bool IsTargetAlive(AActor* TargetActor) const;

	// 已完成目标校验后执行视线检测。
	bool HasLineOfSightToTarget(AActor* TargetActor) const;

	// 通用生命值组件
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHealthComponent> HealthComponent;

	// 近战攻击距离，单位 cm
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat",
		meta = (ClampMin = "0.0", Units = "cm"))
	float AttackRange = 180.0f;

	// 每次攻击造成的伤害
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat",
		meta = (ClampMin = "0.0"))
	float AttackDamage = 10.0f;

	// 两次成功攻击之间的最短时间
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Enemy|Combat",
		meta = (ClampMin = "0.1", Units = "s"))
	float AttackCooldown = 1.2f;

	// 当前战斗状态，动画蓝图和 HUD 可以读取
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Enemy|Combat")
	EEnemyCombatState CombatState = EEnemyCombatState::Idle;

	// false 时保留死亡 Actor，便于播放死亡动画后再手动销毁
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Death")
	bool bDestroyOnDeath = true;

private:
    // 攻击冷却 Timer，防止 AI 低频更新时重复结算伤害
    FTimerHandle AttackCooldownTimerHandle;
};
