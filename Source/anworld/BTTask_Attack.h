#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h" 
#include "BTTask_Attack.generated.h"

UCLASS()
class ANWORLD_API UBTTask_Attack : public UBTTask_BlackboardBase
{
    GENERATED_BODY()

public:
    UBTTask_Attack();
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

protected:
    UPROPERTY(EditAnywhere, Category = "AI")
    float AttackRange = 70.0f;
};