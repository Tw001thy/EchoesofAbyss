// Fill out your copyright notice in the Description page of Project Settings.


#include "EnemyBase.h"
#include "EchoesofAbyss/Components/HealthComponent.h"

// Sets default values
AEnemyBase::AEnemyBase()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	
	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));

}

// Called when the game starts or when spawned
void AEnemyBase::BeginPlay()
{
	Super::BeginPlay();
	
	if (HealthComponent)
	{
		HealthComponent->OnDeath.AddUniqueDynamic(this, &AEnemyBase::HandleDeath);
	}
	
}

// Called every frame
void AEnemyBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void AEnemyBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

void AEnemyBase::HandleDeath(AActor* DeadActor)
{
	if (bDestroyOnDeath)
	{
		Destroy();
		UE_LOG(LogTemp, Display, TEXT("Enemy %s is destroyed"), *GetNameSafe(DeadActor));
	}
}








