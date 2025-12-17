#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "BTTask_PlatformerMove.generated.h"

UCLASS()
class ANWORLD_API UBTTask_PlatformerMove : public UBTTask_BlackboardBase
{
	GENERATED_BODY()

public:
	UBTTask_PlatformerMove();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;


	virtual void OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult) override;

protected:
	UPROPERTY(EditAnywhere, Category = "AI")
	float AcceptanceRadius = 50.0f;

	UPROPERTY(EditAnywhere, Category = "AI", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float SpeedPercentage = 1.0f;

private:

	float CachedOriginalSpeed = 600.0f;
};