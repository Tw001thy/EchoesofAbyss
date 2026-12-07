// Fill out your copyright notice in the Description page of Project Settings.


#include "ShotgunShellInsertNotify.h"

#include "Components/SkeletalMeshComponent.h"
#include "EchoesofAbyss/Weapon/ShotgunWeapon.h"

void UShotgunShellInsertNotify::Notify(
	USkeletalMeshComponent* MeshComp,
	UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	// Notify 可能被错误地放在其他 Actor 的动画里，因此必须做安全转换。
	if (!MeshComp)
	{
		return;
	}

	// FirstPersonArms 和 WeaponMesh 的 Owner 都是 BP_Shotgun。
	if (AShotgunWeapon* Shotgun =
		Cast<AShotgunWeapon>(MeshComp->GetOwner()))
	{
		Shotgun->NotifyShellInsertionPoint();
	}
}
