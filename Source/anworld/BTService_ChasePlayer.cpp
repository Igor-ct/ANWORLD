#include "BTService_ChasePlayer.h"
#include "PlatformerAIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

UBTService_ChasePlayer::UBTService_ChasePlayer()
{
	NodeName = "Chase Player Service";

	Interval = 0.1f;
	RandomDeviation = 0.0f;

	AcceptanceRadius = 40.0f;
}



void UBTService_ChasePlayer::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

    auto* MyController = Cast<APlatformerAIController>(OwnerComp.GetAIOwner());
    if (!MyController) return;

    UObject* TargetObject = OwnerComp.GetBlackboardComponent()->GetValueAsObject(TargetActorKey.SelectedKeyName);
    AActor* TargetActor = Cast<AActor>(TargetObject);
    if (!TargetActor) return;

    FVector TargetLoc = TargetActor->GetActorLocation();

    if (!MyController->IsMoving())
    {
        LastTargetLocation = TargetLoc;
        MyController->MoveToLocationPlatformer(TargetLoc);
    }
    else
    {
        if (FVector::DistSquared(TargetLoc, LastTargetLocation) > (50.0f * 50.0f))
        {
            LastTargetLocation = TargetLoc;
            MyController->UpdatePathSegment(TargetLoc);
        }

    }
}