#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BTService_ChasePlayer.generated.h"

UCLASS()
class ANWORLD_API UBTService_ChasePlayer : public UBTService
{
	GENERATED_BODY()

public:
	UBTService_ChasePlayer();

protected:
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;


	UPROPERTY(EditAnywhere, Category = "AI")
	FBlackboardKeySelector TargetActorKey;

	UPROPERTY(EditAnywhere, Category = "AI")
	float AcceptanceRadius = 40.0f;

private:
	FVector LastTargetLocation;
};