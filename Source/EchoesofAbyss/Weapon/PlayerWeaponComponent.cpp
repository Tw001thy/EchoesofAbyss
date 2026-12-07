// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerWeaponComponent.h"
#include "WeaponBase.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

// Sets default values for this component's properties
UPlayerWeaponComponent::UPlayerWeaponComponent()
{
    // Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
    // off to improve performance if you don't need them.
    PrimaryComponentTick.bCanEverTick = false;

}

void UPlayerWeaponComponent::InitializeWeapon(USceneComponent* AttachToComponent)
{
    UWorld* World = GetWorld();
    AActor* OwnerActor = GetOwner();
    APawn* OwnerPawn = Cast<APawn>(OwnerActor);
    
    if (!World || !OwnerActor || !AttachToComponent || !SpawnedWeapons.IsEmpty())
    {
        return;
    }
    
    for (const TSubclassOf<AWeaponBase>& WeaponClass : WeaponClasses)
    {
        if (!WeaponClass)
        {
            continue;
        }
        
        FActorSpawnParameters SpawnParameters;
        SpawnParameters.Owner = OwnerActor;
        SpawnParameters.Instigator = OwnerPawn;
        SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        
        AWeaponBase* NewWeapon = World->SpawnActor<AWeaponBase>(WeaponClass, AttachToComponent->GetComponentTransform(), SpawnParameters);
        
        if (!NewWeapon)
        {
            continue;
        }
        
        NewWeapon->AttachToComponent(AttachToComponent, FAttachmentTransformRules::SnapToTargetIncludingScale);
        
        // 先生成后全部隐藏。
        NewWeapon->SetWeaponActive(false);
        SpawnedWeapons.Add(NewWeapon);
    }
    
    if (!SpawnedWeapons.IsEmpty())
    {
        // 初次生成武器时不需要播放 Draw。
        ApplyWeaponIndexImmediately(0);
    }
}

void UPlayerWeaponComponent::StartFire(const FVector& TraceStart, const FVector& TraceDirection)
{
    if (!bCombatEnabled || bIsSwitchingWeapon)
    {
        return;
    }
    
    if (GetCurrentWeapon())
    {
        GetCurrentWeapon()->StartFire(TraceStart, TraceDirection);
    }
}

void UPlayerWeaponComponent::StopFire()
{
    if (GetCurrentWeapon())
    {
        GetCurrentWeapon()->StopFire();
    }
}

void UPlayerWeaponComponent::StartReload()
{
    if (!bCombatEnabled || bIsSwitchingWeapon)
    {
        return;
    }
    
    if (GetCurrentWeapon())
    {
        GetCurrentWeapon()->StartReload();
    }
}

AWeaponBase* UPlayerWeaponComponent::GetCurrentWeapon() const
{
    return SpawnedWeapons.IsValidIndex(CurrentWeaponIndex) ? SpawnedWeapons[CurrentWeaponIndex] : nullptr;
}

void UPlayerWeaponComponent::SwitchWeapon(int32 NewIndex)
{
    if (!bCombatEnabled)
    {
        return;
    }
    
    UWorld* World = GetWorld();

    if (!World ||
        !SpawnedWeapons.IsValidIndex(NewIndex) ||
        NewIndex == CurrentWeaponIndex)
    {
        return;
    }

    // 新的切枪输入立即打断上一次切枪，旧计时器不能结束后来的切枪状态。
    World->GetTimerManager().ClearTimer(SwitchTimerHandle);

    // 记录目标武器，但先不切换。
    bIsSwitchingWeapon = true;

    AWeaponBase* OldWeapon = GetCurrentWeapon();
    
    if (OldWeapon)
    {
        // 让旧武器的蓝图停止火焰、换弹和机械音效。
        OldWeapon->OnWeaponSwitchOut();

        // 统一在此完成停火、取消换弹和隐藏。
        OldWeapon->SetWeaponActive(false);
    }
    
    CurrentWeaponIndex = NewIndex;
    
    AWeaponBase* NewWeapon = GetCurrentWeapon();
    if (!NewWeapon)
    {
        bIsSwitchingWeapon = false;
        return;
    }
    
    NewWeapon->SetWeaponActive(true);
    NewWeapon->OnWeaponSwitchIn();

    // 时长属于正在切入的新武器，而不是刚刚收起的旧武器。
    const float Duration = FMath::Max(NewWeapon->SwitchInDuration, 0.0f);

    if (Duration <= 0.0f)
    {
        FinishSwitchIn();
        return;
    }

    World->GetTimerManager().SetTimer(SwitchTimerHandle,this, &UPlayerWeaponComponent::FinishSwitchIn,Duration,false);
}

int32 UPlayerWeaponComponent::GetCurrentWeaponIndex() const
{
    return CurrentWeaponIndex;
}

void UPlayerWeaponComponent::FinishSwitchIn()
{
    bIsSwitchingWeapon = false;
}

void UPlayerWeaponComponent::ApplyWeaponIndexImmediately(int32 NewIndex)
{
    if (!SpawnedWeapons.IsValidIndex(NewIndex))
    {
        return;
    }
    
    for (AWeaponBase* Weapon : SpawnedWeapons)
    {
        if (Weapon)
        {
            Weapon->SetWeaponActive(false);
        }
    }
    
    CurrentWeaponIndex = NewIndex;
    SpawnedWeapons[CurrentWeaponIndex]->SetWeaponActive(true);
}

void UPlayerWeaponComponent::SetCombatEnabled(bool bEnabled)
{
    bCombatEnabled = bEnabled;
    
    if (bCombatEnabled)
    {
        return;
    }
    
    // 如果正在切枪，取消切枪计时，避免死亡后计时器再次改变武器状态
    if (GetWorld())
    {
        GetWorld()->GetTimerManager().ClearTimer(SwitchTimerHandle);
    }
    bIsSwitchingWeapon = false;

    if (AWeaponBase* CurrentWeapon = GetCurrentWeapon())
    {
        CurrentWeapon->StopFire();
        CurrentWeapon->CancelReload();
    }
}

















