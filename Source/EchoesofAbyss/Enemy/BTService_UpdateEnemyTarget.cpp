#include "BTService_UpdateEnemyTarget.h"

#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "EchoesofAbyss/Components/HealthComponent.h"
#include "EnemyBase.h"
#include "Kismet/GameplayStatics.h"

UBTService_UpdateEnemyTarget::UBTService_UpdateEnemyTarget()
{
    NodeName = TEXT("Update Enemy Target");

    // 每 0.1 秒刷新，避免 Blackboard 和敌人状态每帧更新
    Interval = 0.1f;
    RandomDeviation = 0.02f;

    TargetActorKey.AddObjectFilter(
        this,
        GET_MEMBER_NAME_CHECKED(UBTService_UpdateEnemyTarget, TargetActorKey),
        AActor::StaticClass()
    );
    IsTargetInRangeKey.AddBoolFilter(
        this,
        GET_MEMBER_NAME_CHECKED(UBTService_UpdateEnemyTarget, IsTargetInRangeKey)
    );
    HasLineOfSightKey.AddBoolFilter(
        this,
        GET_MEMBER_NAME_CHECKED(UBTService_UpdateEnemyTarget, HasLineOfSightKey)
    );
    CanAttackKey.AddBoolFilter(
        this,
        GET_MEMBER_NAME_CHECKED(UBTService_UpdateEnemyTarget, CanAttackKey)
    );
    DistanceKey.AddFloatFilter(
        this,
        GET_MEMBER_NAME_CHECKED(UBTService_UpdateEnemyTarget, DistanceKey)
    );
}

void UBTService_UpdateEnemyTarget::TickNode(
    UBehaviorTreeComponent& OwnerComp,
    uint8* NodeMemory,
    float DeltaSeconds
)
{
    Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

    AAIController* AIController = OwnerComp.GetAIOwner();
    AEnemyBase* Enemy = AIController
        ? Cast<AEnemyBase>(AIController->GetPawn())
        : nullptr;
    UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();

    if (!Enemy || !Blackboard)
    {
        return;
    }

    if (Enemy->IsDead())
    {
        Enemy->SetCombatState(EEnemyCombatState::Dead);
        AIController->StopMovement();
        AIController->ClearFocus(EAIFocusPriority::Gameplay);
        return;
    }

    AActor* Target = Cast<AActor>(
        Blackboard->GetValueAsObject(TargetActorKey.SelectedKeyName)
    );

    const UHealthComponent* TargetHealth = IsValid(Target)
        ? Target->FindComponentByClass<UHealthComponent>()
        : nullptr;
    const bool bTargetAlive = TargetHealth && !TargetHealth->IsDead();

    if (!bTargetAlive)
    {
        Target = UGameplayStatics::GetPlayerPawn(AIController, 0);
        Blackboard->SetValueAsObject(
            TargetActorKey.SelectedKeyName,
            Target
        );
    }

    if (!IsValid(Target))
    {
        Blackboard->SetValueAsBool(IsTargetInRangeKey.SelectedKeyName, false);
        Blackboard->SetValueAsBool(HasLineOfSightKey.SelectedKeyName, false);
        Blackboard->SetValueAsBool(CanAttackKey.SelectedKeyName, false);
        Blackboard->SetValueAsFloat(DistanceKey.SelectedKeyName, 0.0f);

        Enemy->SetCombatState(EEnemyCombatState::Idle);
        AIController->StopMovement();
        AIController->ClearFocus(EAIFocusPriority::Gameplay);
        return;
    }

    const bool bHasLineOfSight = Enemy->CanSeeTarget(Target);
    const float Distance = FVector::Dist2D(
        Enemy->GetActorLocation(),
        Target->GetActorLocation()
    );
    const bool bIsTargetInRange = Distance <= Enemy->GetAttackRange();
    const bool bCanAttack =
        bIsTargetInRange &&
        bHasLineOfSight &&
        !Enemy->IsAttackOnCooldown();

    Blackboard->SetValueAsBool(HasLineOfSightKey.SelectedKeyName, bHasLineOfSight);
    Blackboard->SetValueAsBool(IsTargetInRangeKey.SelectedKeyName, bIsTargetInRange);
    Blackboard->SetValueAsBool(CanAttackKey.SelectedKeyName, bCanAttack);
    Blackboard->SetValueAsFloat(DistanceKey.SelectedKeyName, Distance);

    if (bIsTargetInRange && bHasLineOfSight)
    {
        Enemy->SetCombatState(EEnemyCombatState::Attack);
        AIController->StopMovement();
        AIController->SetFocus(Target);
    }
    else if (bHasLineOfSight)
    {
        Enemy->SetCombatState(EEnemyCombatState::Chase);
        AIController->SetFocus(Target);
    }
    else
    {
        Enemy->SetCombatState(EEnemyCombatState::Idle);
        AIController->StopMovement();
        AIController->ClearFocus(EAIFocusPriority::Gameplay);
    }
}
