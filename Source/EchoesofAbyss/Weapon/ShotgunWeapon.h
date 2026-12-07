// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "WeaponBase.h"
#include "ShotgunWeapon.generated.h"

UCLASS()
class ECHOESOFABYSS_API AShotgunWeapon : public AWeaponBase
{
	GENERATED_BODY()
	
public:
	AShotgunWeapon();

	virtual bool StartReload() override;
	virtual void CancelReload() override;
	
	/**
	 * 开始动画播放完成后，由 BP_Shotgun 调用。
	 * 不要在动画还没结束时就自动进入第一发。
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Shotgun Reload")
	void NotifyReloadStartAnimationFinished();
	
	/**
	 * 当前单发装填动画播放完成后，由 BP_Shotgun 调用。
	 * 它会决定播放下一发，还是进入收枪动画。
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Shotgun Reload")
	void NotifyReloadStepAnimationFinished();
	
	/**
	 * 单发动画中的装填点。
	 * 推荐由 AnimNotify 调用，保证弹药数字和手部动画同步。
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Shotgun Reload")
	void NotifyShellInsertionPoint();
	
	/**
	 * 收枪动画播放完成后，由 BP_Shotgun 调用。
	 * 只有这里才把武器状态恢复为 Idle。
	 */
	UFUNCTION(BlueprintCallable, Category = "Weapon|Shotgun Reload")
	void NotifyReloadEndAnimationFinished();
	
	// 给 HUD 读取本阶段的信息，作为只读数据暴露。
	UFUNCTION(BlueprintPure, Category = "Weapon|Shotgun Reload")
	int32 GetShellsRemainingToLoad() const { return ShellsRemainingToLoad; }
	
	UFUNCTION(BlueprintPure, Category = "Weapon|Shotgun Reload")
	int32 GetShellsLoadedThisReload() const { return ShellsLoadedThisReload; }

	/**
	 * 通知 Blueprint 开始播放打开弹仓动画。
	 * ShellsToLoad 是本次实际需要装填的数量。
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Shotgun Reload")
	void OnShotgunReloadStarted(int32 ShellsToLoad);

	/**
	 * 通知 Blueprint 播放一次循环的单发装填动画。
	 * 每次只播放一发，不把整个换弹循环做成一个长 Montage。
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Shotgun Reload")
	void OnShotgunReloadShellStarted(int32 CurrentShellNumber, int32 ShellsToLoadTotal);

	/**
	 * 通知 Blueprint 和 HUD：这一发已经真正写入弹仓。
	 * 音效和弹药数量 UI 可以在这里刷新。
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Shotgun Reload")
	void OnShotgunShellInserted(int32 CurrentAmmo, int32 CurrentReserveAmmo, int32 LoadedShellNumber, int32 ShellsToLoadTotal);

	// 通知 Blueprint 播放关闭弹仓动画。
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Shotgun Reload")
	void OnShotgunReloadEndStarted();

	/**
	 * 通知 Blueprint 停止全部换弹 Montage。
	 * 已装入的子弹不会回滚，因为 CancelReload 不清空已经写入的 AmmoInMagazine。
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Shotgun Reload")
	void OnShotgunReloadCancelled(int32 LoadedShells);
	
private:
	// 开始播放下一发装填动画。
	void StartNextShellStep();

	// 进入关闭弹仓阶段。
	void StartReloadEnd();

	// 真正把一发子弹从备弹移入弹仓。
	bool TryLoadOneShell();

	// 清理所有临时状态，不修改弹仓和备弹。
	void ResetReloadRuntime();
	
	// 本次总共准备装填多少发。
	int32 TotalShellsToLoad = 0;

	// 本次还剩多少发没有装填。
	int32 ShellsRemainingToLoad = 0;

	// 本次已经成功装填多少发。
	int32 ShellsLoadedThisReload = 0;

	// 是否正在等待开始动画完成。
	bool bReloadStartPending = false;

	// 当前是否有一发装填动画正在播放。
	bool bReloadStepPending = false;

	// 当前单发动画中是否已经触发过装填点，防止 Notify 重复加弹。
	bool bShellInsertedInCurrentStep = false;

	// 是否已经进入关闭弹仓阶段。
	bool bReloadEndPending = false;
};

















