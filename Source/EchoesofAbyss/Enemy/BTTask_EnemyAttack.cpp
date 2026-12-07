#include "BTTask_EnemyAttack.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "EnemyBase.h"

UBTTask_EnemyAttack::UBTTask_EnemyAttack()
{
    NodeName = TEXT("Enemy Attack");

    TargetActorKey.AddObjectFilter(
        this,
        GET_MEMBER_NAME_CHECKED(UBTTask_EnemyAttack, TargetActorKey),
        AActor::StaticClass()
    );
}

EBTNodeResult::Type UBTTask_EnemyAttack::ExecuteTask(
    UBehaviorTreeComponent& OwnerComp,
    uint8* NodeMemory
)
{
    AAIController* AIController = OwnerComp.GetAIOwner();
    AEnemyBase* Enemy = AIController
        ? Cast<AEnemyBase>(AIController->GetPawn())
        : nullptr;
    UBlackboardComponent* Blackboard =
        OwnerComp.GetBlackboardComponent();

    if (!Enemy || !Blackboard)
    {
        return EBTNodeResult::Failed;
    }

    AActor* Target = Cast<AActor>(
        Blackboard->GetValueAsObject(TargetActorKey.SelectedKeyName)
    );

    // TryAttack 会再次检查存活、距离、视线和冷却
    return Enemy->TryAttack(Target)
        ? EBTNodeResult::Succeeded
        : EBTNodeResult::Failed;
}
