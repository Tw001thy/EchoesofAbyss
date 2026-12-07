// Fill out your copyright notice in the Description page of Project Settings.


#include "ShotgunWeapon.h"

AShotgunWeapon::AShotgunWeapon()
{
	PelletsPerShot = 8;
	SpreadHalfAngleDegrees = 4.0f;
}

bool AShotgunWeapon::StartReload()
{
    if (!bWeaponActive ||
        WeaponState == EWeaponState::Reloading ||
        AmmoInMagazine >= MagazineSize ||
        ReserveAmmo <= 0)
    {
        return false;
    }
    
    StopFire();
    
    WeaponState = EWeaponState::Reloading;

    // 本次最多装到弹仓满，同时不能超过当前备弹。
    TotalShellsToLoad = FMath::Min(MagazineSize - AmmoInMagazine, ReserveAmmo);
    ShellsRemainingToLoad = TotalShellsToLoad;
    ShellsLoadedThisReload = 0;

    bReloadStartPending = true;
    bReloadStepPending = false;
    bShellInsertedInCurrentStep = false;
    bReloadEndPending = false;

    // 调用基类通用事件，保持所有武器都有统一的“开始换弹”通知。
    OnReloadStarted();

    // 通知霰弹枪专属动画事件。
    OnShotgunReloadStarted(TotalShellsToLoad);
    return true;
}

void AShotgunWeapon::NotifyReloadStartAnimationFinished()
{
    // 忽略已经取消或由旧动画延迟发来的回调。
    if (WeaponState != EWeaponState::Reloading || !bReloadStartPending)
    {
        return;
    }

    bReloadStartPending = false;

    // 打开弹仓以后，进入第一发装填。
    StartNextShellStep();
}

void AShotgunWeapon::StartNextShellStep()
{
    // 只有正在换弹且没有动画阶段在等待时才能开始新的一发。
    if (WeaponState != EWeaponState::Reloading ||
        bReloadStepPending ||
        bReloadEndPending)
    {
        return;
    }

    // 如果备弹或弹仓状态被外部系统改变，直接进入收尾阶段。
    if (ShellsRemainingToLoad <= 0 ||
        AmmoInMagazine >= MagazineSize ||
        ReserveAmmo <= 0)
    {
        StartReloadEnd();
        return;
    }

    bReloadStepPending = true;
    bShellInsertedInCurrentStep = false;

    // 当前发数从 1 开始显示，方便 HUD 显示“2 / 6”。
    OnShotgunReloadShellStarted(ShellsLoadedThisReload + 1, TotalShellsToLoad);
}

void AShotgunWeapon::NotifyShellInsertionPoint()
{
    // 防止 Montage 被意外重复触发，或者切枪后的旧 Notify 再加一发。
    if (WeaponState != EWeaponState::Reloading ||
        !bReloadStepPending ||
        bShellInsertedInCurrentStep)
    {
        return;
    }

    // 只有成功转移一发子弹后，才标记本轮已经装填。
    if (TryLoadOneShell())
    {
        bShellInsertedInCurrentStep = true;
    }
}

bool AShotgunWeapon::TryLoadOneShell()
{
    // 再次检查弹仓和备弹，适配换弹过程中发生的属性变化。
    if (AmmoInMagazine >= MagazineSize ||
        ReserveAmmo <= 0 ||
        ShellsRemainingToLoad <= 0)
    {
        return false;
    }

    // 一颗子弹从备弹进入弹仓，两个库存必须同时更新。
    ++AmmoInMagazine;
    --ReserveAmmo;
    --ShellsRemainingToLoad;
    ++ShellsLoadedThisReload;

    // 通知 HUD、音效和枪械视觉资源刷新。
    OnShotgunShellInserted(
        AmmoInMagazine,
        ReserveAmmo,
        ShellsLoadedThisReload,
        TotalShellsToLoad);

    return true;
}

void AShotgunWeapon::NotifyReloadStepAnimationFinished()
{
    // 忽略取消后的旧 Montage 完成回调。
    if (WeaponState != EWeaponState::Reloading ||
        !bReloadStepPending)
    {
        return;
    }

    /*
     * AnimNotify 放在错误 Montage、绑定到错误骨骼或忘记添加时，
     * 单发动画仍可能结束但没有加弹。
     * 这里做一次兜底结算并输出警告，避免整把武器永久卡在 Reloading。
     */
    if (!bShellInsertedInCurrentStep)
    {
        TryLoadOneShell();
    }

    bReloadStepPending = false;
    bShellInsertedInCurrentStep = false;

    // 当前这一发已经完整装入。只有此刻仍按住开火时，
    // 才立即结束剩余换弹并开一枪；已经松手则不补射。
    if (IsFireInputHeld())
    {
        const int32 LoadedShells = ShellsLoadedThisReload;

        WeaponState = EWeaponState::Idle;
        ResetReloadRuntime();

        // 通知 Blueprint 停止后续换弹循环；已经装入的弹药不会回滚。
        OnShotgunReloadCancelled(LoadedShells);
        TryFireAfterReloadIfHeld();
        return;
    }

    // 还有待装填的子弹时重新播放单发步骤。
    if (ShellsRemainingToLoad > 0 &&
        AmmoInMagazine < MagazineSize &&
        ReserveAmmo > 0)
    {
        StartNextShellStep();
        return;
    }

    // 全部装完以后才播放关闭弹仓动作。
    StartReloadEnd();
}

void AShotgunWeapon::StartReloadEnd()
{
    // 保证关闭动画只触发一次。
    if (WeaponState != EWeaponState::Reloading ||
        bReloadEndPending)
    {
        return;
    }

    bReloadEndPending = true;
    OnShotgunReloadEndStarted();
}

void AShotgunWeapon::NotifyReloadEndAnimationFinished()
{
    // 晚到的旧动画回调不能结束新一局换弹。
    if (WeaponState != EWeaponState::Reloading ||
        !bReloadEndPending)
    {
        return;
    }

    WeaponState = EWeaponState::Idle;
    ResetReloadRuntime();

    // 基类完成事件只在这里触发一次。
    OnReloadFinished();

    // 如果玩家在关仓动画结束时仍按住开火，则立即开火。
    TryFireAfterReloadIfHeld();
}

void AShotgunWeapon::CancelReload()
{
    // 已经装入弹仓的子弹不回滚，玩家切枪后再次开始时只补剩余数量。
    if (WeaponState != EWeaponState::Reloading)
    {
        Super::CancelReload();
        return;
    }

    const int32 LoadedShells = ShellsLoadedThisReload;

    WeaponState = EWeaponState::Idle;
    ResetReloadRuntime();

    // 通知 Blueprint 停止开始、循环和收尾 Montage。
    OnShotgunReloadCancelled(LoadedShells);
}

void AShotgunWeapon::ResetReloadRuntime()
{
    // 这里只清理换弹运行状态，不修改 AmmoInMagazine 和 ReserveAmmo。
    TotalShellsToLoad = 0;
    ShellsRemainingToLoad = 0;
    ShellsLoadedThisReload = 0;
    bReloadStartPending = false;
    bReloadStepPending = false;
    bShellInsertedInCurrentStep = false;
    bReloadEndPending = false;
}

