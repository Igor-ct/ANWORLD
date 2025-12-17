#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTDecorator.h"
#include "BTDecorator_IsCloseToTarget.generated.h"

UCLASS()
class ANWORLD_API UBTDecorator_IsCloseToTarget : public UBTDecorator
{
	GENERATED_BODY()

public:
	UBTDecorator_IsCloseToTarget();

protected:
	UPROPERTY(EditAnywhere, Category = "AI")
	FBlackboardKeySelector TargetKey;

	UPROPERTY(EditAnywhere, Category = "AI")
	float AttackRange = 100.0f;
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;
};