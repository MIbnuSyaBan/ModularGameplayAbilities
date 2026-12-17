// Copyright Chronicler.

#include "AbilityPlayerController.h"

#include "Components/PrimitiveComponent.h"
#include "ActorComponent/ModularAbilitySystemComponent.h"
#include "ModalPlayerCameraManager.h"
#include "ModularAbilityTags.h"
#include "ModularAbilityPlayerState.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AbilityPlayerController)

AAbilityPlayerController::AAbilityPlayerController(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PlayerCameraManagerClass = AModalPlayerCameraManager::StaticClass();
}

AModularAbilityPlayerState* AAbilityPlayerController::GetAbilityPlayerState() const
{
	return GetPlayerState<AModularAbilityPlayerState>();
}

UModularAbilitySystemComponent* AAbilityPlayerController::GetModularAbilitySystemComponent() const
{
	const AModularAbilityPlayerState* AbilityPlayerState = GetAbilityPlayerState();
	return AbilityPlayerState ? AbilityPlayerState->GetModularAbilitySystemComponent() : nullptr;
}

void AAbilityPlayerController::InitPlayerState()
{
	Super::InitPlayerState();
	BroadcastOnAbilityPlayerStateChanged();
}

void AAbilityPlayerController::CleanupPlayerState()
{
	Super::CleanupPlayerState();
	BroadcastOnAbilityPlayerStateChanged();
}

void AAbilityPlayerController::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	BroadcastOnAbilityPlayerStateChanged();

	if (UModularAbilitySystemComponent* AbilitySystemComponent = GetModularAbilitySystemComponent())
	{
		AbilitySystemComponent->RefreshAbilityActorInfo();
	}
}

void AAbilityPlayerController::BroadcastOnAbilityPlayerStateChanged()
{
	OnAbilityPlayerStateChanged();
}

void AAbilityPlayerController::OnAbilityPlayerStateChanged()
{
	// Override in subclasses to respond to PlayerState changes.
}

void AAbilityPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
}

void AAbilityPlayerController::OnUnPossess()
{
	if (APawn* PawnBeingUnpossessed = GetPawn())
	{
		if (UModularAbilitySystemComponent* AbilitySystemComponent = GetModularAbilitySystemComponent();
			AbilitySystemComponent && AbilitySystemComponent->GetAvatarActor() == PawnBeingUnpossessed)
		{
			AbilitySystemComponent->SetAvatarActor(nullptr);
		}
	}

	Super::OnUnPossess();
}

void AAbilityPlayerController::OnCameraPenetratingTarget()
{
	bHideViewTargetPawnNextFrame = true;
}

void AAbilityPlayerController::UpdateHiddenComponents(const FVector& ViewLocation, TSet<FPrimitiveComponentId>& OutHiddenComponents)
{
	Super::UpdateHiddenComponents(ViewLocation, OutHiddenComponents);
	if (!bHideViewTargetPawnNextFrame) return;

	AActor* ViewTarget = PlayerCameraManager ? Cast<AActor>(PlayerCameraManager->GetViewTarget()) : nullptr;
	if (ViewTarget)
	{
		auto AddComponentsToHide = [&OutHiddenComponents](const TInlineComponentArray<UPrimitiveComponent*>& Components)
		{
			static const FName NAME_NoParentAutoHide(TEXT("NoParentAutoHide"));
			for (UPrimitiveComponent* Component : Components)
			{
				if (!Component->IsRegistered()) continue;
				OutHiddenComponents.Add(Component->GetPrimitiveSceneId());
				for (USceneComponent* Child : Component->GetAttachChildren())
				{
					UPrimitiveComponent* ChildPrimitive = Cast<UPrimitiveComponent>(Child);
					if (ChildPrimitive && ChildPrimitive->IsRegistered() && !ChildPrimitive->ComponentTags.Contains(NAME_NoParentAutoHide))
					{
						OutHiddenComponents.Add(ChildPrimitive->GetPrimitiveSceneId());
					}
				}
			}
		};

		TInlineComponentArray<UPrimitiveComponent*> Components;
		ViewTarget->GetComponents(Components);
		AddComponentsToHide(Components);
	}
	bHideViewTargetPawnNextFrame = false;
}

void AAbilityPlayerController::PostProcessInput(const float DeltaTime, const bool bGamePaused)
{
	if (UModularAbilitySystemComponent* AbilitySystemComponent = GetModularAbilitySystemComponent())
	{
		AbilitySystemComponent->ProcessAbilityInput(DeltaTime, bGamePaused);
	}

	Super::PostProcessInput(DeltaTime, bGamePaused);
}
