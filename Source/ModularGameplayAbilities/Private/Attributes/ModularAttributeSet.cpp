// Fill out your copyright notice in the Description page of Project Settings.


#include "Attributes/ModularAttributeSet.h"

#include "ActorComponent/ModularAbilitySystemComponent.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ModularAttributeSet)

UModularAttributeSet::UModularAttributeSet()
{
	
}

UWorld* UModularAttributeSet::GetWorld() const
{
	const UObject* Outer = GetOuter();
	check(Outer);

	return Outer->GetWorld();
}

UModularAbilitySystemComponent* UModularAttributeSet::GetLyraAbilitySystemComponent() const
{
	return Cast<UModularAbilitySystemComponent>(GetOwningAbilitySystemComponent());
}
