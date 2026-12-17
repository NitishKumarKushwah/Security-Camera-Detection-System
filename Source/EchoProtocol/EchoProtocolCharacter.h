// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "EchoProtocolCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
struct FInputActionValue;
class UInputMappingContext;
class UUserWidget;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A simple player-controllable third person character
 *  Implements a controllable orbiting camera
 */
UCLASS(abstract)
class AEchoProtocolCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;
	
protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MouseLookAction;

	//Sprint input action
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> SprintAction;

	//Crouch input action
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> CrouchAction;

	//Normal walking speed
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
	float WalkSpeed = 500.0f;

	//Sprinting speed
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement")
	float SprintSpeed = 750.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input",
		meta =(AllowPrivateAccess = "true"))
	UInputAction*InteractAction;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
		Category = "Interaction",
		meta = (AllowPrivateAccess = "true"))
	TSubclassOf<UUserWidget> InteractionPromptClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
		Category = "UI",
		meta = (AllowPrivateAccess = "true"))
	TSubclassOf<class UEchoStealthHudWidget> StealthHudClass;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> InteractionPrompt;

	UPROPERTY(Transient)
	TObjectPtr<UEchoStealthHudWidget> StealthHud;

	UPROPERTY(Transient)
	TObjectPtr<class UTextBlock> InteractionPromptText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	float InteractionTraceDistance = 500.0f;

	bool bIsHacking = false;
	bool bIsSprinting = false;

	AActor* FindInteractableActorInSight() const;
	void UpdateInteractionPrompt();

	//Sprinting
	void StartSprinting();
	void StopSprinting();

	//Crouching
	void ToggleCrouch();
	void Interact();
	virtual void Tick(float DeltaTime) override;

public:

	/** Constructor */
	AEchoProtocolCharacter();	
	virtual void BeginPlay() override;
protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<class UInputMappingContext> DefaultMappingContext;

protected:

	/** Initialize input action bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

public:

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles look inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

	/** Marks whether the player is currently inside a terminal hacking session. */
	UFUNCTION(BlueprintCallable, Category="Interaction")
	void SetIsHacking(bool bNewIsHacking);

	UFUNCTION(BlueprintPure, Category="Interaction")
	bool IsHacking() const { return bIsHacking; }

	UFUNCTION(BlueprintPure, Category="Movement")
	bool IsSprinting() const { return bIsSprinting; }

public:

	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }
};

