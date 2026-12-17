// Fill out your copyright notice in the Description page of Project Settings.

#pragma once


#include "DataAsset/ModularPawnData.h"
#include "DataAsset/IAbilityPawnDataInterface.h"
#include "AbilityPawnData.generated.h"

/**
 * 
 */
UCLASS()
class MODULARGAMEPLAYABILITIES_API UAbilityPawnData : public UModularPawnData, public IAbilityPawnDataInterface
{
	GENERATED_BODY()
	
public:

	//Begin IAbilityPawnDataInterface
	virtual TArray<UModularAbilitySet*> GetAbilitySet() const override;
	virtual UModularAbilityTagRelationshipMapping* GetTagRelationshipMapping() const override;
	//End IAbilityPawnDataInterface

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Abilites" )
	TObjectPtr<UModularAbilityTagRelationshipMapping> TagRelationshipMapping;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Abilites" )
	TArray<TObjectPtr<UModularAbilitySet>> AbilitySets;
};
