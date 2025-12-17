#include "BTService_CheckPlayer.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "AIController.h"
#include "Kismet/GameplayStatics.h" 

UBTService_CheckPlayer::UBTService_CheckPlayer()
{
    NodeName = "Check Player Distance";
}

void UBTService_CheckPlayer::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
    Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

    APawn* MyPawn = OwnerComp.GetAIOwner()->GetPawn();
    APawn* Player = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);

    if (MyPawn && Player)
    {
        float Dist = FVector::Dist(MyPawn->GetActorLocation(), Player->GetActorLocation());

        if (Dist < AggroRange)
        {
            OwnerComp.GetBlackboardComponent()->SetValueAsObject(GetSelectedBlackboardKey(), Player);
        }
        else
        {
            OwnerComp.GetBlackboardComponent()->ClearValue(GetSelectedBlackboardKey());
        }
    }
}