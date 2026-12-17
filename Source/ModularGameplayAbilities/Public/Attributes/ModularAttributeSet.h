// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "AttributeSet.h"
#include "ModularAttributeSet.generated.h"


class UModularAbilitySystemComponent;
struct FGameplayEffectSpec;

/** 
 * Delegate used to broadcast attribute events, some of these parameters may be null on clients: 
 * @param EffectInstigator	The original instigating actor for this event
 * @param EffectCauser		The physical actor that caused the change
 * @param EffectSpec		The full effect spec for this change
 * @param EffectMagnitude	The raw magnitude, this is before clamping
 * @param OldValue			The value of the attribute before it was changed
 * @param NewValue			The value after it was changed
*/

DECLARE_MULTICAST_DELEGATE_SixParams(FModularAttributeEffect, AActor* /*EffectInstigator*/, AActor* /*EffectCauser*/,
                                     const FGameplayEffectSpec* /*EffectSpec*/, float /*EffectMagnitude*/,
                                     float /*OldValue*/, float /*NewValue*/);

/**
 * Base Attribute set  
 */
UCLASS()
class MODULARGAMEPLAYABILITIES_API UModularAttributeSet : public UAttributeSet
{
	GENERATED_BODY()
public:
	UModularAttributeSet();
	
	UWorld* GetWorld() const override;
	UModularAbilitySystemComponent* GetLyraAbilitySystemComponent() const;
};
