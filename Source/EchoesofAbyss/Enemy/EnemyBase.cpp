// Fill out your copyright notice in the Description page of Project Settings.


#include "EnemyBase.h"

#include "EnemyAIController.h"
#include "EchoesofAbyss/Components/HealthComponent.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AEnemyBase::AEnemyBase()
{
    // 敌人不使用 Tick，逻辑由 Behavior Tree Service 驱动
    PrimaryActorTick.bCanEverTick = false;

    // 创建通用生命值组件
    HealthComponent =
        CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));

    // 敌人面向移动方向，而不是始终面向 Controller 的 Yaw
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->bUseControllerDesiredRotation = false;
}

void AEnemyBase::BeginPlay()
{
    Super::BeginPlay();

    if (HealthComponent)
    {
        // 生命值归零时接管死亡清理
        HealthComponent->OnDeath.AddUniqueDynamic(
            this,
            &AEnemyBase::HandleDeath
        );

        // 如果通过特殊方式生成时生命值已经为 0，直接进入 Dead
        if (HealthComponent->IsDead())
        {
            SetCombatState(EEnemyCombatState::Dead);
        }
    }
}

void AEnemyBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    // 销毁、退出 PIE 或切换关卡时清除攻击冷却 Timer
    GetWorldTimerManager().ClearTimer(AttackCooldownTimerHandle);

    Super::EndPlay(EndPlayReason);
}

bool AEnemyBase::IsDead() const
{
    return HealthComponent && HealthComponent->IsDead();
}

bool AEnemyBase::IsAttackOnCooldown() const
{
    return GetWorldTimerManager().IsTimerActive(AttackCooldownTimerHandle);
}

bool AEnemyBase::IsTargetAlive(AActor* TargetActor) const
{
    if (!IsValid(TargetActor) || TargetActor == this)
    {
        return false;
    }

    if (TargetActor->IsActorBeingDestroyed())
    {
        return false;
    }

    // 玩家和敌人共用 HealthComponent，因此可以直接判断目标是否已死亡
    if (const UHealthComponent* TargetHealth =
        TargetActor->FindComponentByClass<UHealthComponent>())
    {
        return !TargetHealth->IsDead();
    }

    // 没有 HealthComponent 的目标不能作为近战有效目标
    return false;
}

bool AEnemyBase::CanSeeTarget(AActor* TargetActor) const
{
    if (!IsTargetAlive(TargetActor))
    {
        return false;
    }

    return HasLineOfSightToTarget(TargetActor);
}

bool AEnemyBase::HasLineOfSightToTarget(AActor* TargetActor) const
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return false;
    }

    // 从敌人的眼睛位置向玩家胸口附近发射视线检测
    FVector EyeLocation;
    FRotator EyeRotation;
    GetActorEyesViewPoint(EyeLocation, EyeRotation);

    const FVector TargetChestLocation =
        TargetActor->GetActorLocation() + FVector(0.0f, 0.0f, 50.0f);

    // 忽略敌人自身和目标本身，只让墙、地面和其他遮挡物阻挡视线
    FCollisionQueryParams QueryParams(
        SCENE_QUERY_STAT(EnemyLineOfSight),
        false,
        this
    );
    QueryParams.AddIgnoredActor(this);
    QueryParams.AddIgnoredActor(TargetActor);

    // 玩家武器的 Actor 是挂载在玩家身上的独立 Actor。
    // 忽略这些附属 Actor，避免枪模或手臂把敌人到玩家胸口的视线挡住。
    TArray<AActor*> TargetAttachedActors;
    TargetActor->GetAttachedActors(TargetAttachedActors);
    for (AActor* AttachedActor : TargetAttachedActors)
    {
        QueryParams.AddIgnoredActor(AttachedActor);
    }

    FHitResult Hit;

    // 返回 false 表示没有挡住，即视线可及
    const bool bBlocked = World->LineTraceSingleByChannel(
        Hit,
        EyeLocation,
        TargetChestLocation,
        ECC_Visibility,
        QueryParams
    );

    return !bBlocked;
}

bool AEnemyBase::IsWithinAttackRange(AActor* TargetActor) const
{
    if (!IsValid(TargetActor) || TargetActor == this)
    {
        return false;
    }

    // 使用平面距离，避免玩家和敌人在轻微高度差时误判超出攻击范围
    const float DistanceSquared =
        FVector::DistSquared2D(
            GetActorLocation(),
            TargetActor->GetActorLocation()
        );

    return DistanceSquared <= FMath::Square(AttackRange);
}

bool AEnemyBase::CanAttackTarget(AActor* TargetActor) const
{
    if (IsDead() ||
        !IsTargetAlive(TargetActor) ||
        !IsWithinAttackRange(TargetActor))
    {
        return false;
    }

    return HasLineOfSightToTarget(TargetActor);
}

bool AEnemyBase::TryAttack(AActor* TargetActor)
{
    // 先检查目标、距离和视线
    if (!CanAttackTarget(TargetActor))
    {
        return false;
    }

    // 冷却尚未结束时不允许再次结算伤害
    if (IsAttackOnCooldown())
    {
        return false;
    }

    // 每次 TryAttack 最多执行一次 ApplyDamage
    UGameplayStatics::ApplyDamage(
        TargetActor,
        AttackDamage,
        GetController(),
        this,
        UDamageType::StaticClass()
    );

    // 成功造成一次攻击后启动冷却
    GetWorldTimerManager().SetTimer(
        AttackCooldownTimerHandle,
        AttackCooldown,
        false
    );

    // Blueprint 中播放攻击动画、音效和特效
    OnEnemyAttack(TargetActor);

    return true;
}

void AEnemyBase::SetCombatState(EEnemyCombatState NewState)
{
    // Dead 是终端状态，禁止死亡后重新进入 Chase 或 Attack
    if (CombatState == EEnemyCombatState::Dead &&
        NewState != EEnemyCombatState::Dead)
    {
        return;
    }

    // 状态没有变化时不重复赋值
    if (CombatState == NewState)
    {
        return;
    }

    CombatState = NewState;
}

void AEnemyBase::HandleDeath(AActor*)
{
    // 先锁定状态，后续 AI 更新不能再把敌人恢复为 Idle
    SetCombatState(EEnemyCombatState::Dead);

    // 死亡后停止攻击冷却，防止残留 Timer 继续运行
    GetWorldTimerManager().ClearTimer(AttackCooldownTimerHandle);

    // 通知 AI 停止 Combat Timer、路径移动和 Focus
    if (AEnemyAIController* EnemyAI =
        Cast<AEnemyAIController>(GetController()))
    {
        EnemyAI->StopCombat();
    }

    // 给蓝图播放死亡动画、死亡音效或掉落逻辑
    OnEnemyDeath();

    // 如果不需要死亡动画，立即销毁
    if (bDestroyOnDeath)
    {
        Destroy();
    }
}








