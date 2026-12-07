#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BTService_UpdateEnemyTarget.generated.h"

/**
 * 定期更新玩家目标、视线、距离和可攻击状态。
 * Blackboard 只保存数据，敌人战斗状态也在这里统一切换。
 */
UCLASS()
class ECHOESOFABYSS_API UBTService_UpdateEnemyTarget : public UBTService
{
    GENERATED_BODY()

public:
    UBTService_UpdateEnemyTarget();

protected:
    virtual void TickNode(
        UBehaviorTreeComponent& OwnerComp,
        uint8* NodeMemory,
        float DeltaSeconds
    ) override;

    // Blackboard 键：当前玩家目标
    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FBlackboardKeySelector TargetActorKey;

    // Blackboard 键：目标是否在攻击距离内
    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FBlackboardKeySelector IsTargetInRangeKey;

    // Blackboard 键：目标是否可见
    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FBlackboardKeySelector HasLineOfSightKey;

    // Blackboard 键：距离和攻击冷却是否满足
    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FBlackboardKeySelector CanAttackKey;

    // Blackboard 键：当前平面距离
    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FBlackboardKeySelector DistanceKey;
};
