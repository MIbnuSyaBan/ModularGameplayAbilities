// Copyright Epic Games, Inc. All Rights Reserved.

#include "GameFeature/GameFeatureAction_AddAbilities.h"

#include "ActorComponent/ModularAbilitySystemComponent.h"
#include "Components/GameFrameworkComponentManager.h"
#include "Engine/DataTable.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameplayAbilities/ModularAbilitySet.h"
#include "ModularAbilityPlayerState.h"
#include "ModularGameplayAbilitiesLogChannels.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#include UE_INLINE_GENERATED_CPP_BY_NAME(GameFeatureAction_AddAbilities)

#define LOCTEXT_NAMESPACE "GameFeatures"

void UGameFeatureAction_AddAbilities::OnGameFeatureActivating(FGameFeatureActivatingContext& Context)
{
	FPerContextData& Data = ContextData.FindOrAdd(Context);
	if (!ensure(Data.ActiveActors.IsEmpty()) || !ensure(Data.ComponentRequests.IsEmpty())) Reset(Data);
	Super::OnGameFeatureActivating(Context);
}

void UGameFeatureAction_AddAbilities::OnGameFeatureDeactivating(FGameFeatureDeactivatingContext& Context)
{
	Super::OnGameFeatureDeactivating(Context);
	if (FPerContextData* Data = ContextData.Find(Context)) Reset(*Data);
}

#if WITH_EDITOR
EDataValidationResult UGameFeatureAction_AddAbilities::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	for (int32 EntryIndex = 0; EntryIndex < AbilitiesList.Num(); ++EntryIndex)
	{
		const FModularGameFeatureAbilitiesEntry& Entry = AbilitiesList[EntryIndex];
		if (Entry.ActorClass.IsNull())
		{
			Context.AddError(FText::Format(LOCTEXT("NullActorClass", "Null ActorClass at index {0}."), FText::AsNumber(EntryIndex)));
			Result = EDataValidationResult::Invalid;
		}
		if (Entry.GrantedAbilities.IsEmpty() && Entry.GrantedAttributes.IsEmpty() && Entry.GrantedAbilitySets.IsEmpty())
		{
			Context.AddError(FText::Format(LOCTEXT("EmptyEntry", "AbilitiesList entry {0} has no grants."), FText::AsNumber(EntryIndex)));
			Result = EDataValidationResult::Invalid;
		}
		for (const FModularAbilityGrant& Grant : Entry.GrantedAbilities)
		{
			if (Grant.AbilityType.IsNull()) { Context.AddError(LOCTEXT("NullAbility", "A granted ability class is empty.")); Result = EDataValidationResult::Invalid; }
		}
		for (const FModularAttributeSetGrant& Grant : Entry.GrantedAttributes)
		{
			if (Grant.AttributeSetType.IsNull()) { Context.AddError(LOCTEXT("NullAttributeSet", "A granted AttributeSet class is empty.")); Result = EDataValidationResult::Invalid; }
		}
		for (const auto& Set : Entry.GrantedAbilitySets)
		{
			if (Set.IsNull()) { Context.AddError(LOCTEXT("NullAbilitySet", "A granted Modular Ability Set is empty.")); Result = EDataValidationResult::Invalid; }
		}
	}
	return Result;
}
#endif

void UGameFeatureAction_AddAbilities::AddToWorld(const FWorldContext& WorldContext, const FGameFeatureStateChangeContext& ChangeContext)
{
	UWorld* World = WorldContext.World();
	UGameInstance* GameInstance = WorldContext.OwningGameInstance;
	if (!World || !GameInstance || !World->IsGameWorld()) return;
	UGameFrameworkComponentManager* Manager = UGameInstance::GetSubsystem<UGameFrameworkComponentManager>(GameInstance);
	if (!Manager) return;
	FPerContextData& Data = ContextData.FindOrAdd(ChangeContext);
	for (int32 Index = 0; Index < AbilitiesList.Num(); ++Index)
	{
		if (AbilitiesList[Index].ActorClass.IsNull()) continue;
		auto Delegate = UGameFrameworkComponentManager::FExtensionHandlerDelegate::CreateUObject(this, &ThisClass::HandleActorExtension, Index, ChangeContext);
		Data.ComponentRequests.Add(Manager->AddExtensionHandler(AbilitiesList[Index].ActorClass, Delegate));
	}
}

void UGameFeatureAction_AddAbilities::Reset(FPerContextData& Data)
{
	while (!Data.ActiveActors.IsEmpty())
	{
		auto It = Data.ActiveActors.CreateIterator();
		RemoveActorGrants(It.Key().Get(), Data);
	}
	Data.ComponentRequests.Reset();
}

void UGameFeatureAction_AddAbilities::HandleActorExtension(AActor* Actor, FName EventName, int32 EntryIndex, FGameFeatureStateChangeContext Context)
{
	FPerContextData* Data = ContextData.Find(Context);
	if (!Data || !AbilitiesList.IsValidIndex(EntryIndex)) return;
	if (EventName == UGameFrameworkComponentManager::NAME_ExtensionRemoved || EventName == UGameFrameworkComponentManager::NAME_ReceiverRemoved)
	{
		RemoveActorGrants(Actor, *Data);
	}
	else if (EventName == UGameFrameworkComponentManager::NAME_ExtensionAdded || EventName == AModularAbilityPlayerState::NAME_AbilityReady)
	{
		AddActorGrants(Actor, AbilitiesList[EntryIndex], *Data);
	}
}

void UGameFeatureAction_AddAbilities::AddActorGrants(AActor* Actor, const FModularGameFeatureAbilitiesEntry& Entry, FPerContextData& Data)
{
	if (!Actor || !Actor->HasAuthority() || Data.ActiveActors.Contains(Actor)) return;
	UActorComponent* FoundComponent = FindOrAddComponentForActor(UModularAbilitySystemComponent::StaticClass(), Actor, Entry, Data);
	UModularAbilitySystemComponent* ASC = Cast<UModularAbilitySystemComponent>(FoundComponent);
	if (!ASC)
	{
		UE_LOG(LogModularGameplayAbilities, Error, TEXT("No Modular Ability System Component found on '%s'; feature grants skipped."), *GetPathNameSafe(Actor));
		return;
	}

	FActorGrants Grants;
	for (const FModularAbilityGrant& Ability : Entry.GrantedAbilities)
	{
		if (TSubclassOf<UGameplayAbility> AbilityClass = Ability.AbilityType.LoadSynchronous())
		{
			FGameplayAbilitySpecHandle Handle = ASC->GiveAbility(FGameplayAbilitySpec(AbilityClass, 1));
			if (Handle.IsValid()) Grants.AbilityHandles.Add(Handle);
		}
	}
	for (const FModularAttributeSetGrant& Attribute : Entry.GrantedAttributes)
	{
		if (TSubclassOf<UAttributeSet> SetClass = Attribute.AttributeSetType.LoadSynchronous())
		{
			UAttributeSet* Set = NewObject<UAttributeSet>(ASC->GetOwner(), SetClass);
			if (!Attribute.InitializationData.IsNull())
			{
				if (UDataTable* InitData = Attribute.InitializationData.LoadSynchronous()) Set->InitFromMetaDataTable(InitData);
			}
			ASC->AddAttributeSetSubobject(Set);
			Grants.Attributes.Add(Set);
		}
	}
	for (const TSoftObjectPtr<const UModularAbilitySet>& SetRef : Entry.GrantedAbilitySets)
	{
		if (const UModularAbilitySet* Set = SetRef.LoadSynchronous())
		{
			Set->GiveToAbilitySystem(ASC, &Grants.AbilitySetHandles.AddDefaulted_GetRef(), Actor);
		}
	}
	Data.ActiveActors.Add(Actor, MoveTemp(Grants));
}

void UGameFeatureAction_AddAbilities::RemoveActorGrants(AActor* Actor, FPerContextData& Data)
{
	FActorGrants* Grants = Data.ActiveActors.Find(Actor);
	if (!Grants) return;
	if (UModularAbilitySystemComponent* ASC = Actor->FindComponentByClass<UModularAbilitySystemComponent>())
	{
		for (UAttributeSet* Attribute : Grants->Attributes) ASC->RemoveSpawnedAttribute(Attribute);
		for (const FGameplayAbilitySpecHandle& Handle : Grants->AbilityHandles) ASC->SetRemoveAbilityOnEnd(Handle);
		for (FModularAbilitySet_GrantedHandles& Handles : Grants->AbilitySetHandles) Handles.TakeFromAbilitySystem(ASC);
	}
	Data.ActiveActors.Remove(Actor);
}

UActorComponent* UGameFeatureAction_AddAbilities::FindOrAddComponentForActor(UClass* ComponentClass, AActor* Actor, const FModularGameFeatureAbilitiesEntry& Entry, FPerContextData& Data)
{
	UActorComponent* Component = Actor->FindComponentByClass(ComponentClass);
	bool bRequest = !Component;
	if (Component && Component->CreationMethod == EComponentCreationMethod::Native)
	{
		bRequest = Component->GetArchetype()->HasAnyFlags(RF_ClassDefaultObject);
	}
	if (bRequest)
	{
		if (UGameFrameworkComponentManager* Manager = UGameInstance::GetSubsystem<UGameFrameworkComponentManager>(Actor->GetGameInstance()))
		{
			Data.ComponentRequests.Add(Manager->AddComponentRequest(Entry.ActorClass, ComponentClass));
		}
		if (!Component) Component = Actor->FindComponentByClass(ComponentClass);
	}
	return Component;
}

#undef LOCTEXT_NAMESPACE
