#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_EnemyAttack.generated.h"

/**
 * 对 Blackboard 中的目标执行一次近战攻击。
 * 距离、视线和冷却仍由 AEnemyBase::TryAttack 再次校验。
 */
UCLASS()
class ECHOESOFABYSS_API UBTTask_EnemyAttack : public UBTTaskNode
{
    GENERATED_BODY()

public:
    UBTTask_EnemyAttack();

    virtual EBTNodeResult::Type ExecuteTask(
        UBehaviorTreeComponent& OwnerComp,
        uint8* NodeMemory
    ) override;

protected:
    // Blackboard 键：要攻击的目标
    UPROPERTY(EditAnywhere, Category = "Blackboard")
    FBlackboardKeySelector TargetActorKey;
};
