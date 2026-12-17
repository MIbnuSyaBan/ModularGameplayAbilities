#include "ModularAbilityPlayerState.h"

#include "Components/GameFrameworkComponentManager.h"
#include "ActorComponent/ModularAbilitySystemComponent.h"
#include "GameplayTagStack.h"
#include "DataAsset/AbilityPawnData.h"
#include "GameplayAbilities/ModularAbilitySet.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ModularAbilityPlayerState)

const FName AModularAbilityPlayerState::NAME_AbilityReady("AbilitiesReady");

AModularAbilityPlayerState::AModularAbilityPlayerState(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ModularAbilitySystemComponent = CreateDefaultSubobject<UModularAbilitySystemComponent>("AbilitySystemComponent");
}

void AModularAbilityPlayerState::SetPawnData(const UModularPawnData* InPawnData)
{
	Super::SetPawnData(InPawnData);
	
	for (const UModularAbilitySet* AbilitySet : GetAbilityPawnData()->AbilitySets)
	{
		if (AbilitySet)
		{
			AbilitySet->GiveToAbilitySystem(ModularAbilitySystemComponent, nullptr);
		}
	}

	UGameFrameworkComponentManager::SendGameFrameworkComponentExtensionEvent(this, NAME_AbilityReady);
}

const UAbilityPawnData* AModularAbilityPlayerState::GetAbilityPawnData() const
{
	return CastChecked<UAbilityPawnData>(PawnData);
}

void AModularAbilityPlayerState::GetLifetimeReplicatedProps(TArray< FLifetimeProperty > & OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
}

void AModularAbilityPlayerState::AddStatTagStack(FGameplayTag Tag, int32 StackCount)
{
	StatTags.AddStack(Tag, StackCount);
}

void AModularAbilityPlayerState::RemoveStatTagStack(FGameplayTag Tag, int32 StackCount)
{
	StatTags.RemoveStack(Tag, StackCount);
}

int32 AModularAbilityPlayerState::GetStatTagStackCount(FGameplayTag Tag) const
{
	return StatTags.GetStackCount(Tag);
}

bool AModularAbilityPlayerState::HasStatTag(FGameplayTag Tag) const
{
	return StatTags.ContainsTag(Tag);
}
