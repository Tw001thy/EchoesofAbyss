// Fill out your copyright notice in the Description page of Project Settings.


#include "WeaponBase.h"

#include "Components/SceneComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"

// Sets default values
AWeaponBase::AWeaponBase()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	
	WeaponRoot = CreateDefaultSubobject<USceneComponent>(TEXT("WeaponRoot"));
	SetRootComponent(WeaponRoot);

}

int32 AWeaponBase::GetAmmoInMagazine() const
{
	// HUD 只读取弹匣余量，不修改实际弹药。
	return AmmoInMagazine;
}

int32 AWeaponBase::GetReserveAmmo() const
{
	// HUD 只读取备用弹药，换弹逻辑仍由武器自身管理。
	return ReserveAmmo;
}

FText AWeaponBase::GetWeaponDisplayName() const
{
	// 蓝图未填写名称时，使用类名作为兜底，避免 HUD 显示为空。
	return WeaponDisplayName.IsEmpty()
		? FText::FromString(GetClass()->GetName())
		: WeaponDisplayName;
}

// Called when the game starts or when spawned
void AWeaponBase::BeginPlay()
{
	Super::BeginPlay();
	
	FireInterval = FMath::Max(FireInterval, 0.01f);
	ReloadDuration = FMath::Max(ReloadDuration, 0.01f);
	MagazineSize = FMath::Max(MagazineSize, 1);
	AmmoInMagazine  = FMath::Clamp(AmmoInMagazine, 0, MagazineSize);
	ReserveAmmo = FMath::Max(ReserveAmmo, 0);
	PelletsPerShot = FMath::Clamp(PelletsPerShot, 1, 64);
	SpreadHalfAngleDegrees = FMath::Clamp(SpreadHalfAngleDegrees, 0.0f, 60.0f);
	
	WeaponState = EWeaponState::Idle;
}

void AWeaponBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
    	{
    		World->GetTimerManager().ClearTimer(FireTimerHandle);
    		World->GetTimerManager().ClearTimer(ReloadTimerHandle);
    	}
	
	Super::EndPlay(EndPlayReason);
}

void AWeaponBase::FireOnce(bool bRespectFireInterval)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	
	const FVector ShotDirection = LastTraceDirection.GetSafeNormal();
	if (!CanFireInternal(bRespectFireInterval) || LastTraceDirection.IsNearlyZero())
	{
		return;
	}
	// 记录本次有效开火时间，后续点击必须等待 FireInterval。
	LastFireTime = World->GetTimeSeconds();

	// Damage 表示一次开火的总伤害。多弹丸时按弹丸数分配，
	// 避免霰弹枪在 8 颗弹丸全部命中时意外造成 8 倍伤害。
	const float DamagePerPellet = Damage / static_cast<float>(PelletsPerShot);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(WeaponCameraTrace), false);
	QueryParams.AddIgnoredActor(this);
	if (AActor* WeaponOwner = GetOwner())
	{
		QueryParams.AddIgnoredActor(WeaponOwner);
	}
	if (APawn* InstigatorPawn = GetInstigator())
	{
		QueryParams.AddIgnoredActor(InstigatorPawn);
	}

	for (int32 PelletIndex = 0; PelletIndex < PelletsPerShot; ++PelletIndex)
	{
		FirePellet(
			LastTraceStart,
			ApplySpread(ShotDirection),
			QueryParams,
			DamagePerPellet);
	}
	
	ConsumeAmmo();
	OnWeaponFired();

	// 最后一发结算完成后再自动换弹，确保枪声和命中反馈仍会触发。
	if (AmmoInMagazine <= 0)
	{
		TryStartAutoReload();
	}
}

FVector AWeaponBase::ApplySpread(const FVector& ShotDirection) const
{
	if (SpreadHalfAngleDegrees <= KINDA_SMALL_NUMBER)
	{
		return ShotDirection;
	}

	// 在方向向量所在的切平面上计算圆盘内均匀分布的随机偏移，
	// 再投影回以方向向量为中心的圆锥表面。
	FVector AxisY;
	FVector AxisZ;
	ShotDirection.FindBestAxisVectors(AxisY, AxisZ);

	const float RadialDistance = FMath::Sqrt(FMath::FRand());
	const float PolarAngle = FMath::FRandRange(0.0f, 2.0f * PI);
	const float TangentRadius =
		FMath::Tan(FMath::DegreesToRadians(SpreadHalfAngleDegrees)) * RadialDistance;

	return (
		ShotDirection
		+ AxisY * (FMath::Cos(PolarAngle) * TangentRadius)
		+ AxisZ * (FMath::Sin(PolarAngle) * TangentRadius)
	).GetSafeNormal();
}

void AWeaponBase::FirePellet(
	const FVector& TraceStart,
	const FVector& ShotDirection,
	const FCollisionQueryParams& QueryParams,
	float DamagePerPellet)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector TraceEnd = TraceStart + ShotDirection * MaxTraceDistance;

	FHitResult Hit;
	const bool bHit = World->LineTraceSingleByChannel(
		Hit,
		TraceStart,
		TraceEnd,
		ECC_Visibility,
		QueryParams
	);

#if ENABLE_DRAW_DEBUG
	if (bDrawDebugTrace)
	{
		const FVector DebugEnd = bHit ? Hit.ImpactPoint : TraceEnd;
		const FColor DebugColor = bHit ? FColor::Green : FColor::Red;
		DrawDebugLine(World, TraceStart, DebugEnd, DebugColor, false, 1.0f, 0, 1.5f);
	}
#endif

	if (!bHit)
	{
		return;
	}

	AActor* HitActor = Hit.GetActor();
	if (!HitActor || !HitActor->CanBeDamaged())
	{
		return;
	}

	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	FPointDamageEvent DamageEvent(DamagePerPellet, Hit, ShotDirection, nullptr);
	HitActor->TakeDamage(
		DamagePerPellet,
		DamageEvent,
		OwnerPawn ? OwnerPawn->GetController() : nullptr,
		this
	);
}

// 检查弹药和武器状态
bool AWeaponBase::CanFire() const
{
	return CanFireInternal(true);
}

bool AWeaponBase::CanFireInternal(bool bRespectFireInterval) const
{
	if (!bWeaponActive || AmmoInMagazine <= 0 || WeaponState == EWeaponState::Reloading)
	{
		return false;
	}

	if (!bRespectFireInterval)
	{
		return true;
	}

	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	// 无论自动还是半自动，两次有效射击都必须间隔 FireInterval。
	const double CurrentTime = World->GetTimeSeconds();
	return CurrentTime - LastFireTime >= FireInterval;
}

// 开始或持续开火；重复调用只刷新准星，不重置射击 Timer
void AWeaponBase::StartFire(const FVector& TraceStart, const FVector& TraceDirection)
{
	if (!bWeaponActive)
	{
		return;
	}
	
	UWorld* World = GetWorld();
	if (!World || TraceDirection.IsNearlyZero())
	{
		return;
	}
	LastTraceStart = TraceStart;
	LastTraceDirection = TraceDirection.GetSafeNormal();
	
	// 记录调用前是否已经处于按住状态，避免 Triggered 每帧重复播放空枪音效
	const bool bWasRequestingFire = bWantsToFire;
	bWantsToFire = true;

	// 换弹期间只更新当前按住状态，不保存过去是否点过鼠标。
	if (WeaponState == EWeaponState::Reloading)
	{
		return;
	}
	
	if (AmmoInMagazine <= 0)
	{
		// 每次按下空枪只反馈一次，触发事件每帧调用不会重复播放。
		if (!bWasRequestingFire)
		{
			bHasFiredThisPress = true;
			OnDryFire();
		}
		return;
	}
	
	// 已经在连续射击时直接返回，避免每帧重置射速 Timer
	if (WeaponState == EWeaponState::Firing)
	{
		return;
	}
	
	// 半自动武器在松开鼠标前只允许开一枪。
	if (!bIsAutomatic && bHasFiredThisPress)
	{
		return;
	}

	if (!CanFire())
	{
		return;
	}
	
	// 进入 Firing，并立刻打出第一发
	WeaponState = EWeaponState::Firing;
	FireOnce();
	
	if (!bIsAutomatic)
	{
		bHasFiredThisPress = true;
		World->GetTimerManager().ClearTimer(FireTimerHandle);

		// 最后一发可能已经触发自动换弹，不要用 Idle 覆盖 Reloading。
		if (WeaponState != EWeaponState::Reloading)
		{
			WeaponState = EWeaponState::Idle;
		}
		return;
	}
	
	if (AmmoInMagazine <= 0 || !bWantsToFire)
	{
		StopFire();
		return;
	}
	
	// 后续子弹按 FireInterval 循环发射
	BeginAutomaticFire();
}

void AWeaponBase::TryFireAfterReloadIfHeld()
{
	// 已经松手的点击不会保留，必须在这一刻仍处于按住状态。
	if (!bWantsToFire || !bIsAutomatic)
	{
		return;
	}

	if (!bWeaponActive ||
		WeaponState == EWeaponState::Reloading ||
		AmmoInMagazine <= 0)
	{
		StopFire();
		return;
	}

	// 真正开火前读取玩家当前视角。
	RefreshTraceFromOwnerView();

	if (!CanFire())
	{
		StopFire();
		return;
	}

	// 先打出当前按住状态对应的一发，不重置霰弹枪当前开火动画。
	WeaponState = EWeaponState::Firing;
	FireOnce();

	// 如果玩家仍按住鼠标，则继续原有自动连射。
	if (!bWantsToFire || AmmoInMagazine <= 0)
	{
		StopFire();
		return;
	}

	BeginAutomaticFire();
}

void AWeaponBase::RefreshTraceFromOwnerView()
{
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	AController* OwnerController = OwnerPawn ? OwnerPawn->GetController() : nullptr;
	if (!OwnerController)
	{
		return;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	OwnerController->GetPlayerViewPoint(ViewLocation, ViewRotation);

	const FVector ViewDirection = ViewRotation.Vector();
	if (!ViewDirection.IsNearlyZero())
	{
		LastTraceStart = ViewLocation;
		LastTraceDirection = ViewDirection.GetSafeNormal();
	}
}

void AWeaponBase::StopFire()
{
	bWantsToFire = false;
	bHasFiredThisPress = false;
	GetWorldTimerManager().ClearTimer(FireTimerHandle);
	
	if (WeaponState == EWeaponState::Firing)
	{
		WeaponState = EWeaponState::Idle;
	}
}

void AWeaponBase::HandleFireTimer()
{
	if (!bWantsToFire || WeaponState != EWeaponState::Firing)
	{
		StopFire();
		return;
	}
	// 重复 Timer 的时间间隔已经等于 FireInterval，避免同刻浮点误差跳枪。
	FireOnce(false);
	
	if (AmmoInMagazine <= 0)
	{
		StopFire();
	}
}

void AWeaponBase::BeginAutomaticFire()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			FireTimerHandle,
			this,
			&AWeaponBase::HandleFireTimer,
			FireInterval,
			true);
	}
}

void AWeaponBase::ConsumeAmmo()
{
	AmmoInMagazine = FMath::Max(0, AmmoInMagazine - 1);
}

bool AWeaponBase::TryStartAutoReload()
{
	if (!bAutoReloadWhenEmpty ||
		!bWeaponActive ||
		AmmoInMagazine > 0 ||
		ReserveAmmo <= 0 ||
		WeaponState == EWeaponState::Reloading)
	{
		return false;
	}

	// 虚函数分派到霰弹枪的逐发装填流程，其他武器使用基类换弹流程。
	return StartReload();
}

bool AWeaponBase::StartReload()
{
	if (!bWeaponActive)
	{
		return false;
	}
	
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	if (WeaponState == EWeaponState::Reloading || AmmoInMagazine >= MagazineSize || ReserveAmmo <= 0)
	{
		return false;
	}
	
	bWantsToFire = false;
	World->GetTimerManager().ClearTimer(FireTimerHandle);
	
	WeaponState = EWeaponState::Reloading;
	OnReloadStarted();
	World->GetTimerManager().SetTimer(ReloadTimerHandle, this, &AWeaponBase::FinishReload, ReloadDuration, false);
	return true;
}

void AWeaponBase::FinishReload()
{
	GetWorldTimerManager().ClearTimer(ReloadTimerHandle);
	
	if (WeaponState != EWeaponState::Reloading)
	{
		return;
	}
	
	const int32 NeededAmmo = MagazineSize - AmmoInMagazine;
	const int32 LoadedAmmo = FMath::Min(NeededAmmo, ReserveAmmo);
	
	AmmoInMagazine += LoadedAmmo;
	ReserveAmmo -= LoadedAmmo;
	
	WeaponState = EWeaponState::Idle;
	OnReloadFinished();
}

void AWeaponBase::SetWeaponActive(bool bActive)
{
	if (!bActive)
	{
		StopFire();
		CancelReload();
	}

	if (bWeaponActive == bActive)
	{
		SetActorHiddenInGame(!bActive);
		return;
	}
	bWeaponActive = bActive;

	SetActorHiddenInGame(!bActive);
}

void AWeaponBase::CancelReload()
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(ReloadTimerHandle);
	}
	
	if (WeaponState == EWeaponState::Reloading)
	{
		WeaponState = EWeaponState::Idle;
	}
}

























