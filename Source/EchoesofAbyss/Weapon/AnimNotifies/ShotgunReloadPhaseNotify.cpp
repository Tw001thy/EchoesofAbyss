// Fill out your copyright notice in the Description page of Project Settings.


#include "ShotgunReloadPhaseNotify.h"

#include "Components/SkeletalMeshComponent.h"
#include "EchoesofAbyss/Weapon/ShotgunWeapon.h"

void UShotgunReloadPhaseNotify::Notify(
	USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	// Montage 播放于 BP_Shotgun 的 FirstPersonArms，
	// 因此 MeshComp 的 Owner 就是 AShotgunWeapon。
	if (!MeshComp)
	{
		return;
	}

	AShotgunWeapon* Shotgun =
		Cast<AShotgunWeapon>(MeshComp->GetOwner());

	if (!Shotgun)
	{
		return;
	}

	// 根据 Notify 上配置的阶段推进 C++ 状态。
	switch (Phase)
	{
	case EShotgunReloadPhase::OpenFinished:
		Shotgun->NotifyReloadStartAnimationFinished();
		break;

	case EShotgunReloadPhase::LoopFinished:
		Shotgun->NotifyReloadStepAnimationFinished();
		break;

	case EShotgunReloadPhase::CloseFinished:
		Shotgun->NotifyReloadEndAnimationFinished();
		break;

	default:
		break;
	}
}

