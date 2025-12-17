#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTDecorator.h"
#include "BTDecorator_CheckXDistance.generated.h"

UCLASS()
class ANWORLD_API UBTDecorator_CheckXDistance : public UBTDecorator
{
	GENERATED_BODY()

public:
	UBTDecorator_CheckXDistance();

protected:
	virtual bool CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const override;

public:
	// Ключ, де лежить точка центру
	UPROPERTY(EditAnywhere, Category = "AI")
	struct FBlackboardKeySelector CenterLocationKey;

	// Максимальна відстань по X
	UPROPERTY(EditAnywhere, Category = "AI")
	float MaxDistanceX = 1000.0f;
};