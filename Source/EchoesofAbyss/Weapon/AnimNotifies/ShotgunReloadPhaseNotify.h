// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "ShotgunReloadPhaseNotify.generated.h"

// 主换弹 Montage 中的阶段事件。
UENUM(BlueprintType)
enum class EShotgunReloadPhase : uint8
{
	OpenFinished,
	LoopFinished,
	CloseFinished
};

UCLASS(meta = (DisplayName = "Shotgun Reload Phase"))
class ECHOESOFABYSS_API UShotgunReloadPhaseNotify : public UAnimNotify
{
	GENERATED_BODY()

public:
	// 在 Montage 编辑器中为每个 Notify 选择具体阶段。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shotgun Reload")
	EShotgunReloadPhase Phase = EShotgunReloadPhase::OpenFinished;

	virtual void Notify(
		USkeletalMeshComponent* MeshComp,
		UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;
};
