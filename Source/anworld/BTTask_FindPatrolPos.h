#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "BTTask_FindPatrolPos.generated.h"

UCLASS()
class ANWORLD_API UBTTask_FindPatrolPos : public UBTTask_BlackboardBase
{
	GENERATED_BODY()

public:
	UBTTask_FindPatrolPos();
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

protected:
	UPROPERTY(EditAnywhere, Category = "AI")
	float PatrolRadius = 1000.0f;

	UPROPERTY(EditAnywhere, Category = "AI")
	struct FBlackboardKeySelector HomeLocationKey;
};