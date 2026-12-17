// Copyright Chronicler.

#pragma once

#include "CommonPlayerController.h"
#include "CameraAssistInterface.h"

#include "AbilityPlayerController.generated.h"

class AModularAbilityPlayerState;
class UModularAbilitySystemComponent;
class FPrimitiveComponentId;

/** Project player controller with Modular Gameplay Ability input processing. */
UCLASS(Config="Game", Meta=(ShortTooltip="Player controller that processes Modular Gameplay Ability input."))
class MODULARGAMEPLAYABILITIES_API AAbilityPlayerController : public ACommonPlayerController, public ICameraAssistInterface
{
	GENERATED_BODY()

public:
	AAbilityPlayerController(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	UFUNCTION(BlueprintCallable, Category="Ability|PlayerController")
	AModularAbilityPlayerState* GetAbilityPlayerState() const;

	UFUNCTION(BlueprintCallable, Category="Ability|PlayerController")
	UModularAbilitySystemComponent* GetModularAbilitySystemComponent() const;
	
	virtual void InitPlayerState() override;
	virtual void CleanupPlayerState() override;
	virtual void OnRep_PlayerState() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void UpdateHiddenComponents(const FVector& ViewLocation, TSet<FPrimitiveComponentId>& OutHiddenComponents) override;
	virtual void PostProcessInput(const float DeltaTime, const bool bGamePaused) override;

	virtual void OnCameraPenetratingTarget() override;

protected:
	virtual void OnAbilityPlayerStateChanged();
private:
	void BroadcastOnAbilityPlayerStateChanged();
	bool bHideViewTargetPawnNextFrame = false;
};
