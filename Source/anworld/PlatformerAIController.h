#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "PlatformerTypes.h"
#include "Async/Async.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "PlatformerAIController.generated.h"

class AAGridManager;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPathFinished);

UCLASS(Blueprintable)
class ANWORLD_API APlatformerAIController : public AAIController
{
    GENERATED_BODY()

public:
    APlatformerAIController();

    // Викликається з BTTask_Attack
    UFUNCTION(BlueprintCallable, Category = "AI Combat")
    void TryAttackTarget(AActor* TargetActor);

    UPROPERTY(BlueprintReadOnly, Category = "AI")
    bool bIsStunned = false;

    FTimerHandle StunTimerHandle;

    // Функція, яку ти викличеш з Блупринта при ударі
    UFUNCTION(BlueprintCallable, Category = "AI")
    void ApplyStun(float Duration);

    // Внутрішня функція, що спрацює, коли таймер закінчиться
    void OnStunFinished();

    // Допоміжна функція, щоб повернутися обличчям до цілі
    void FaceTarget(FVector TargetLocation);

    void SetAcceptanceRadius(float NewRadius) { AcceptanceRadius = NewRadius; };

    virtual void OnPossess(APawn* InPawn) override;

    virtual void Tick(float DeltaTime) override;
    virtual void BeginPlay() override;
    void UpdatePathSegment(FVector TargetLocation);

    UFUNCTION(BlueprintCallable, Category = "AI")
    bool IsMoving() const { return bIsMoving; }

    UFUNCTION(BlueprintCallable, Category = "AI Navigation")
    void MoveToLocationPlatformer(FVector TargetLocation);

    void StopMovement();


    UPROPERTY(BlueprintAssignable, Category = "AI Navigation")
    FOnPathFinished OnPathComplete;

    UFUNCTION(BlueprintCallable, Category = "AI")
    bool IsComputingPath() const { return bIsComputingPath; }

protected:
    //КОМПОНЕНТИ BT 
    UPROPERTY(EditDefaultsOnly, Category = "AI")
    UBehaviorTree* BehaviorTreeAsset;

    UPROPERTY()
    UBehaviorTreeComponent* BehaviorTreeComponent;

    UPROPERTY()
    UBlackboardComponent* BlackboardComponent;

    //НАВІГАЦІЯ
    UPROPERTY()
    AAGridManager* GridManager;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Properties")
    bool bCanJump = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI Navigation")
    float AcceptanceRadius = 50.0f;

    //СТАН РУХУ
    bool bIsMoving = false;
    TArray<FVector> PathPoints;
    TArray<EPlatformerMoveType> MoveTypes;
    int32 CurrentPathIndex = 0;
    float DefaultJumpZ = 0.0f;

    bool bIsComputingPath = false;
    uint32 MoveRequestID = 0;
    void HandleMovement();

    UFUNCTION(BlueprintNativeEvent, Category = "AI")
    void PerformJump();

    virtual void PerformJump_Implementation();
};