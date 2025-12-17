#include "BTDecorator_IsCloseToTarget.h"
#include "PlatformerAIController.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTDecorator_IsCloseToTarget::UBTDecorator_IsCloseToTarget()
{
    NodeName = "Is Close To Target?";
    TargetKey.AddObjectFilter(this, GET_MEMBER_NAME_CHECKED(UBTDecorator_IsCloseToTarget, TargetKey), AActor::StaticClass());

    bNotifyTick = true;
    bAllowAbortLowerPri = true;
}

void UBTDecorator_IsCloseToTarget::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

    bool bPass = CalculateRawConditionValue(OwnerComp, NodeMemory);

    if (bPass)
    {
        OwnerComp.RequestExecution(this);
    }
}

bool UBTDecorator_IsCloseToTarget::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	auto* Controller = Cast<APlatformerAIController>(OwnerComp.GetAIOwner());
	if (!Controller) return false;

	UObject* TargetObj = OwnerComp.GetBlackboardComponent()->GetValueAsObject(TargetKey.SelectedKeyName);
	AActor* TargetActor = Cast<AActor>(TargetObj);

	if (!TargetActor) return false;

	float DistSq = FVector::DistSquared(Controller->GetPawn()->GetActorLocation(), TargetActor->GetActorLocation());

	return DistSq <= (AttackRange * AttackRange);
}