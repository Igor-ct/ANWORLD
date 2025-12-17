#include "BTTask_PlatformerMove.h"
#include "PlatformerAIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"

UBTTask_PlatformerMove::UBTTask_PlatformerMove()
{
    NodeName = "Platformer Move To";
    bNotifyTick = true;
}

EBTNodeResult::Type UBTTask_PlatformerMove::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    auto* MyController = Cast<APlatformerAIController>(OwnerComp.GetAIOwner());
    if (!MyController) return EBTNodeResult::Failed;

    ACharacter* MyChar = MyController->GetCharacter();
    if (!MyChar) return EBTNodeResult::Failed;

    if (MyChar->GetCharacterMovement())
    {
        float BaseMaxSpeed = 600.0f;
        if (const ACharacter* DefaultChar = MyChar->GetClass()->GetDefaultObject<ACharacter>())
        {
            if (DefaultChar->GetCharacterMovement())
            {
                BaseMaxSpeed = DefaultChar->GetCharacterMovement()->MaxWalkSpeed;
            }
        }

        CachedOriginalSpeed = BaseMaxSpeed;

        float NewSpeed = BaseMaxSpeed * SpeedPercentage;
        NewSpeed = FMath::Max(NewSpeed, 50.0f); 

        MyChar->GetCharacterMovement()->MaxWalkSpeed = NewSpeed;
    }

    MyController->SetAcceptanceRadius(AcceptanceRadius);

    FVector TargetLocation = FVector::ZeroVector;
    UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();

    if (BlackboardComp)
    {
        if (BlackboardKey.SelectedKeyType == UBlackboardKeyType_Object::StaticClass())
        {
            UObject* KeyValue = BlackboardComp->GetValueAsObject(BlackboardKey.SelectedKeyName);
            if (AActor* TargetActor = Cast<AActor>(KeyValue))
            {
                TargetLocation = TargetActor->GetActorLocation();
            }
            else
            {
                return EBTNodeResult::Failed;
            }
        }
        else if (BlackboardKey.SelectedKeyType == UBlackboardKeyType_Vector::StaticClass())
        {
            TargetLocation = BlackboardComp->GetValueAsVector(BlackboardKey.SelectedKeyName);
        }
    }

    MyController->MoveToLocationPlatformer(TargetLocation);

    return EBTNodeResult::InProgress;
}

void UBTTask_PlatformerMove::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    auto* MyController = Cast<APlatformerAIController>(OwnerComp.GetAIOwner());
    if (!MyController)
    {
        FinishLatentTask(OwnerComp, EBTNodeResult::Failed);
        return;
    }

    if (MyController->IsComputingPath())
    {
        return;
    }

    if (!MyController->IsMoving())
    {
        FinishLatentTask(OwnerComp, EBTNodeResult::Succeeded);
    }
}

void UBTTask_PlatformerMove::OnTaskFinished(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, EBTNodeResult::Type TaskResult)
{
    Super::OnTaskFinished(OwnerComp, NodeMemory, TaskResult);

    auto* MyController = Cast<APlatformerAIController>(OwnerComp.GetAIOwner());
    if (MyController)
    {
        ACharacter* MyChar = MyController->GetCharacter();
        if (MyChar && MyChar->GetCharacterMovement())
        {
            MyChar->GetCharacterMovement()->MaxWalkSpeed = CachedOriginalSpeed;
        }
    }
}

EBTNodeResult::Type UBTTask_PlatformerMove::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    auto* MyController = Cast<APlatformerAIController>(OwnerComp.GetAIOwner());

    if (MyController)
    {
        MyController->StopMovement();
    }

    return Super::AbortTask(OwnerComp, NodeMemory);
}