#include "EnemyAIController.h"

#include "BrainComponent.h"
#include "BehaviorTree/BehaviorTree.h"

AEnemyAIController::AEnemyAIController()
{
    // Behavior Tree 和 Service 驱动逻辑，Controller 本身无需 Tick
    PrimaryActorTick.bCanEverTick = false;
}

void AEnemyAIController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);

    if (BehaviorTreeAsset)
    {
        // Blackboard 资产由 BehaviorTreeAsset 自动引用
        RunBehaviorTree(BehaviorTreeAsset);
    }
}

void AEnemyAIController::OnUnPossess()
{
    StopCombat();
    Super::OnUnPossess();
}

void AEnemyAIController::StopCombat()
{
    // 停止 BT，防止敌人死亡后继续执行 Move To 或 Attack
    if (UBrainComponent* Brain = GetBrainComponent())
    {
        Brain->StopLogic(TEXT("EnemyCombatStopped"));
    }

    StopMovement();
    ClearFocus(EAIFocusPriority::Gameplay);
}
