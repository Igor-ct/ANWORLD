#include "BTTask_Attack.h"
#include "PlatformerAIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Character.h"

UBTTask_Attack::UBTTask_Attack()
{
    NodeName = "Attack Player";
}

EBTNodeResult::Type UBTTask_Attack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{

    auto* MyController = Cast<APlatformerAIController>(OwnerComp.GetAIOwner());
    if (!MyController) return EBTNodeResult::Failed;

    APawn* MyPawn = MyController->GetPawn();
    if (!MyPawn) return EBTNodeResult::Failed;

    UObject* TargetObj = OwnerComp.GetBlackboardComponent()->GetValueAsObject(GetSelectedBlackboardKey());
    AActor* TargetActor = Cast<AActor>(TargetObj);

    if (!TargetActor)
    {
        return EBTNodeResult::Failed;
    }

    float Distance = FVector::Dist(MyPawn->GetActorLocation(), TargetActor->GetActorLocation());

    if (Distance <= AttackRange)
    {
        MyController->TryAttackTarget(TargetActor);

        return EBTNodeResult::Succeeded;
    }

    return EBTNodeResult::Failed;
}