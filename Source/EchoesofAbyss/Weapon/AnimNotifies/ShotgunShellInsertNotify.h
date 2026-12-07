// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "ShotgunShellInsertNotify.generated.h"

/**
 * 霰弹枪单发装填 Notify。
 *
 * 把它放在“子弹进入弹仓”的那一帧，
 * C++ 会在这一帧同时扣备弹并增加弹仓弹药。
 */
UCLASS(meta = (DisplayName = "Shotgun Shell Insert"))
class ECHOESOFABYSS_API UShotgunShellInsertNotify : public UAnimNotify
{
	GENERATED_BODY()

public:
	// Montage 播放到 Notify 时，自动转发给拥有该 SkeletalMesh 的霰弹枪。
	virtual void Notify(
		USkeletalMeshComponent* MeshComp,
		UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;
};







