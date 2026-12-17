// Fill out your copyright notice in the Description page of Project Settings.


#include "DataAsset/AbilityPawnData.h"

TArray<UModularAbilitySet*> UAbilityPawnData::GetAbilitySet() const
{
	return AbilitySets;
}

UModularAbilityTagRelationshipMapping* UAbilityPawnData::GetTagRelationshipMapping() const
{
	return TagRelationshipMapping;
}
