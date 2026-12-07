// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WeaponBase.generated.h"

class USceneComponent;
struct FCollisionQueryParams;

UENUM(BlueprintType)
enum class EWeaponState : uint8 
{
	Idle UMETA(DisplayName = "Idle"),
	Firing UMETA(DisplayName = "Firing"),
	Reloading UMETA(DisplayName = "Reloading")
};

UCLASS()
class ECHOESOFABYSS_API AWeaponBase : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AWeaponBase();
	
	// 返回弹匣内的剩余弹药。
	UFUNCTION(BlueprintPure, Category = "Weapon|UI")
	int32 GetAmmoInMagazine() const;

	// 返回当前武器的备用弹药。
	UFUNCTION(BlueprintPure, Category = "Weapon|UI")
	int32 GetReserveAmmo() const;

	// 返回 HUD 显示用的武器名称。
	UFUNCTION(BlueprintPure, Category = "Weapon|UI")
	FText GetWeaponDisplayName() const;
	
	// 由玩家角色传入第一人称相机的位置和屏幕中心方向
	UFUNCTION(BlueprintCallable, Category = "Weapon|Input")
	void StartFire(const FVector& TraceStart, const FVector& TraceDirection);
	
	UFUNCTION(BlueprintCallable, Category = "Weapon|Input")
	void StopFire();
	
	// 检查当前是否可以开火，供输入层、蓝图和调试界面读取
	UFUNCTION(BlueprintPure, Category = "Weapon|State")
	bool CanFire() const;
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Feedback")
	void OnWeaponFired();
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Feedback")
	void OnReloadStarted();
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Feedback")
	void OnReloadFinished();
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Feedback")
	void OnDryFire();
	
	//霰弹枪需要改为逐发换弹，所以允许派生类覆盖开始换弹
	UFUNCTION(BlueprintCallable, Category = "Weapon|Input")
	virtual bool StartReload();
	
	//启用或停用武器
	//武器被停用时也要取消派生类换弹，避免隐藏后继续进入下一发
	UFUNCTION(BlueprintCallable, Category = "Weapon|State")
	virtual void SetWeaponActive(bool bActive);
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Animation")
	void OnWeaponSwitchIn();
	
	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Feedback")
	void OnWeaponSwitchOut();
	
	// 切枪或收枪时必须调用派生类版本，停止霰弹枪自己的流程
	UFUNCTION(BlueprintCallable, Category = "Weapon|State")
	virtual void CancelReload();
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Animation")
	float SwitchInDuration = 0.25f;


protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> WeaponRoot;
	
	// 每次完整开火的总伤害；多弹丸武器会把总伤害平均分配给各弹丸。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Stats")
	float Damage = 20.0f;

	// 每次开火发射的弹丸数。普通枪械为 1，霰弹枪由 BP_Shotgun 配置。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Spread", meta = (ClampMin = "1", ClampMax = "64"))
	int32 PelletsPerShot = 1;

	// 弹丸相对准星方向的最大随机偏角，单位为度。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Spread", meta = (ClampMin = "0", ClampMax = "60"))
	float SpreadHalfAngleDegrees = 0.0f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Stats", meta = (ClampMin = "0.01"))
	float FireInterval = 0.1f;
	
	// 一个弹匣最多容纳的子弹数
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Ammo")
	int32 MagazineSize = 30;
	
	// 弹匣中的剩余子弹数
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Ammo", meta = (ClampMin = "0"))
	int32 AmmoInMagazine = 30;
	
	// 备弹数
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Ammo", meta = (ClampMin = "0"))
	int32 ReserveAmmo = 90;	
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Stats")
	float ReloadDuration = 1.0f;
	
	// 当前武器状态
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Weapon|State")
	EWeaponState WeaponState = EWeaponState::Idle;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	float MaxTraceDistance = 10000.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Weapon")
	bool bDrawDebugTrace = false;
	
	// 当前武器是否处于装备状态
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Weapon|State")
	bool bWeaponActive = true;

	// 当前换弹动作结束后，仅在玩家仍按住开火时尝试开火。
	void TryFireAfterReloadIfHeld();

	// 供派生类在动画节点读取当前开火输入是否仍按住。
	bool IsFireInputHeld() const { return bWantsToFire; }
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Firing")
	bool bIsAutomatic = true;

	// 弹匣打空且有备弹时，自动进入该武器现有的换弹流程。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Ammo")
	bool bAutoReloadWhenEmpty = true;
	
	UPROPERTY(EditDefaultsOnly, Category = "Weapon|UI")
	FText WeaponDisplayName;

private:
	// 自动射击计时器已经按 FireInterval 触发，因此无需再次检查冷却。
	void FireOnce(bool bRespectFireInterval = true);

	bool CanFireInternal(bool bRespectFireInterval) const;

	// 检查空弹匣、备弹和当前状态，成功时调用虚函数 StartReload。
	bool TryStartAutoReload();
	
	void HandleFireTimer();

	// 按当前射速开始自动射击，调用方负责确认仍满足开火条件。
	void BeginAutomaticFire();

	// 延迟开火前从武器拥有者当前视角刷新射线起点和方向。
	void RefreshTraceFromOwnerView();

	// 将射线方向随机偏转到一个圆锥范围内。
	FVector ApplySpread(const FVector& ShotDirection) const;

	// 执行一颗弹丸的射线检测并结算伤害。
	void FirePellet(
		const FVector& TraceStart,
		const FVector& ShotDirection,
		const FCollisionQueryParams& QueryParams,
		float DamagePerPellet);
	
	void ConsumeAmmo();
	
	void FinishReload();
	
	FVector LastTraceStart = FVector::ZeroVector;
	FVector LastTraceDirection = FVector::ForwardVector;
	
	bool bWantsToFire = false;
	
	FTimerHandle FireTimerHandle;
	FTimerHandle ReloadTimerHandle;
	
	double LastFireTime = -TNumericLimits<double>::Max();
	
	// 半自动武器在一次按下期间是否已经开过火。
	bool bHasFiredThisPress = false;
	
};
