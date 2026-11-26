// Fill out your copyright notice in the Description page of Project Settings.


#include "HealthComponent.h"

#include "ModuleDescriptor.h"
#include "GameFramework/Actor.h"

// Sets default values for this component's properties
UHealthComponent::UHealthComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = false;

	// ...
}

// Called when the game starts
void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();
	
	bIsDead = FMath::IsNearlyZero(CurrentHealth);
	
	if (AActor* Owner = GetOwner())
	{
		// 让组件自动接管 Owner 收到的普通 TakeDamage 调用
		Owner->OnTakeAnyDamage.AddUniqueDynamic(this, &UHealthComponent::HandleOwnerTakeAnyDamage);
	}
	
	// 初始化时通知 UI 当前生命值
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
}

void UHealthComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AActor* Owner = GetOwner())
	{
		// 组件结束时移除动态委托
		Owner->OnTakeAnyDamage.RemoveDynamic(this, &UHealthComponent::HandleOwnerTakeAnyDamage);
	}
	
	Super::EndPlay(EndPlayReason);
}

// Called every frame
void UHealthComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

float UHealthComponent::ApplyDamage(float DamageAmount)
{
	if (DamageAmount <= 0.0f || bIsDead)
	{
		return 0.0f;
	}
	
	const float PreviousHealth = CurrentHealth;
	CurrentHealth = FMath::Clamp(CurrentHealth - DamageAmount, 0.0f, MaxHealth);
	const float AppliedDamage = PreviousHealth - CurrentHealth;
	
	OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
	UE_LOG(LogTemp, Display, TEXT("Health %s: %f->%f"), *GetNameSafe(GetOwner()), PreviousHealth, CurrentHealth);
	
	if (CurrentHealth <= 0.0f)
	{
		bIsDead = true;
		OnDeath.Broadcast(GetOwner());
	}
	return AppliedDamage;
}

float UHealthComponent::GetHealthPercent() const
{
	return MaxHealth > 0.0f ? CurrentHealth / MaxHealth : 0.0f;
}

void UHealthComponent::HandleOwnerTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
	AController* EventInstigator, AActor* DamageCauser)
{
	ApplyDamage(Damage);
}








