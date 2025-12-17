#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Services/BTService_BlackboardBase.h"
#include "BTService_CheckPlayer.generated.h"

UCLASS()
class ANWORLD_API UBTService_CheckPlayer : public UBTService_BlackboardBase
{
    GENERATED_BODY()

public:
    UBTService_CheckPlayer();

protected:
    virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;

    UPROPERTY(EditAnywhere, Category = "AI")
    float AggroRange = 800.0f;
};