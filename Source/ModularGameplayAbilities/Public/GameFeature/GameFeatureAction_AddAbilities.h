// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "GameFeature/GameFeatureAction_WorldActionBase.h"
#include "GameplayAbilities/ModularAbilitySet.h"
#include "GameplayAbilities/ModularGameplayAbility.h"
#include "GameFeatureAction_AddAbilities.generated.h"

class UAttributeSet;
class UDataTable;
class AActor;
class UActorComponent;
struct FComponentRequestHandle;

USTRUCT(BlueprintType)
struct FModularAbilityGrant
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(AssetBundles="Client,Server"))
	TSoftClassPtr<UModularGameplayAbility> AbilityType;
};

USTRUCT(BlueprintType)
struct FModularAttributeSetGrant
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(AssetBundles="Client,Server"))
	TSoftClassPtr<UAttributeSet> AttributeSetType;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta=(AssetBundles="Client,Server"))
	TSoftObjectPtr<UDataTable> InitializationData;
};

USTRUCT()
struct FModularGameFeatureAbilitiesEntry
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, Category="Abilities")
	TSoftClassPtr<AActor> ActorClass;
	UPROPERTY(EditAnywhere, Category="Abilities")
	TArray<FModularAbilityGrant> GrantedAbilities;
	UPROPERTY(EditAnywhere, Category="Attributes")
	TArray<FModularAttributeSetGrant> GrantedAttributes;
	UPROPERTY(EditAnywhere, Category="Abilities", meta=(AssetBundles="Client,Server"))
	TArray<TSoftObjectPtr<const UModularAbilitySet>> GrantedAbilitySets;
};

/** Grants configured abilities, attributes and ability sets to matching actors while a feature is active. */
UCLASS(meta=(DisplayName="Add Abilities"))
class MODULARGAMEPLAYABILITIES_API UGameFeatureAction_AddAbilities final : public UGameFeatureAction_WorldActionBase
{
	GENERATED_BODY()
public:
	virtual void OnGameFeatureActivating(FGameFeatureActivatingContext& Context) override;
	virtual void OnGameFeatureDeactivating(FGameFeatureDeactivatingContext& Context) override;
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
	UPROPERTY(EditAnywhere, Category="Abilities", meta=(TitleProperty="ActorClass", ShowOnlyInnerProperties))
	TArray<FModularGameFeatureAbilitiesEntry> AbilitiesList;
private:
	struct FActorGrants
	{
		TArray<FGameplayAbilitySpecHandle> AbilityHandles;
		TArray<TObjectPtr<UAttributeSet>> Attributes;
		TArray<FModularAbilitySet_GrantedHandles> AbilitySetHandles;
	};
	struct FPerContextData
	{
		TMap<TObjectPtr<AActor>, FActorGrants> ActiveActors;
		TArray<TSharedPtr<FComponentRequestHandle>> ComponentRequests;
	};
	TMap<FGameFeatureStateChangeContext, FPerContextData> ContextData;
	virtual void AddToWorld(const FWorldContext& WorldContext, const FGameFeatureStateChangeContext& ChangeContext) override;
	void Reset(FPerContextData& Data);
	void HandleActorExtension(AActor* Actor, FName EventName, int32 EntryIndex, FGameFeatureStateChangeContext Context);
	void AddActorGrants(AActor* Actor, const FModularGameFeatureAbilitiesEntry& Entry, FPerContextData& Data);
	void RemoveActorGrants(AActor* Actor, FPerContextData& Data);
	UActorComponent* FindOrAddComponentForActor(UClass* ComponentClass, AActor* Actor, const FModularGameFeatureAbilitiesEntry& Entry, FPerContextData& Data);
};
