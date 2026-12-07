#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "EnemyAIController.generated.h"

class UBehaviorTree;

/**
 * Behavior Tree 驱动器。
 * 目标感知、追击和攻击决策由 BT Service/Task 负责。
 */
UCLASS()
class ECHOESOFABYSS_API AEnemyAIController : public AAIController
{
    GENERATED_BODY()

public:
    AEnemyAIController();

    /**
     * 停止 Behavior Tree、路径移动和焦点。
     * 敌人死亡或失去 Pawn 时调用。
     */
    UFUNCTION(BlueprintCallable, Category = "Enemy|AI")
    void StopCombat();

protected:
    virtual void OnPossess(APawn* InPawn) override;
    virtual void OnUnPossess() override;

    // 在 BP_EnemyAIController 的 Class Defaults 中指定行为树资产
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|AI")
    TObjectPtr<UBehaviorTree> BehaviorTreeAsset;
};
