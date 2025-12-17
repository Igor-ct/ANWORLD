#include "BTTask_FindPatrolPos.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "AIController.h"
#include "AAGridManager.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"

UBTTask_FindPatrolPos::UBTTask_FindPatrolPos()
{
	NodeName = "Find Patrol Pos";
	HomeLocationKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_FindPatrolPos, HomeLocationKey));
}

EBTNodeResult::Type UBTTask_FindPatrolPos::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	if (!Blackboard) return EBTNodeResult::Failed;

	APawn* Pawn = OwnerComp.GetAIOwner()->GetPawn();
	if (!Pawn) return EBTNodeResult::Failed;

	AActor* GridActor = UGameplayStatics::GetActorOfClass(GetWorld(), AAGridManager::StaticClass());
	AAGridManager* GridManager = Cast<AAGridManager>(GridActor);
	if (!GridManager) return EBTNodeResult::Failed;

	FVector HomeLoc = Blackboard->GetValueAsVector(HomeLocationKey.SelectedKeyName);
	bool bMovingRight = Blackboard->GetValueAsBool("IsMovingRight");
	float Dir = bMovingRight ? 1.0f : -1.0f;
	FVector PawnLocation = Pawn->GetActorLocation();

	if (HomeLoc.IsZero()) HomeLoc = PawnLocation;

	FVector TargetPoint = GridManager->FindPlatformEdge(PawnLocation, Dir);

	float MaxX = HomeLoc.X + (Dir * PatrolRadius);

	if (bMovingRight)
	{
		if (TargetPoint.X > MaxX) TargetPoint.X = MaxX;
	}
	else
	{
		if (TargetPoint.X < MaxX) TargetPoint.X = MaxX;
	}

	TargetPoint.Z = PawnLocation.Z;

	float DistToTarget = FVector::Dist2D(PawnLocation, TargetPoint);

	if (DistToTarget < 200.0f)
	{
		bMovingRight = !bMovingRight;
		Blackboard->SetValueAsBool("IsMovingRight", bMovingRight);
		Dir = bMovingRight ? 1.0f : -1.0f;

		TargetPoint = GridManager->FindPlatformEdge(PawnLocation, Dir);

		MaxX = HomeLoc.X + (Dir * PatrolRadius);
		if (bMovingRight)
		{
			if (TargetPoint.X > MaxX) TargetPoint.X = MaxX;
		}
		else
		{
			if (TargetPoint.X < MaxX) TargetPoint.X = MaxX;
		}

		TargetPoint.Z = PawnLocation.Z;
	}

	
	/*DrawDebugSphere(GetWorld(), TargetPoint, 30.0f, 12, FColor::Purple, false, 3.0f);
	DrawDebugLine(GetWorld(), HomeLoc, FVector(HomeLoc.X + PatrolRadius, HomeLoc.Y, HomeLoc.Z), FColor::Green, false, 3.0f, 0, 5.0f);
	DrawDebugLine(GetWorld(), HomeLoc, FVector(HomeLoc.X - PatrolRadius, HomeLoc.Y, HomeLoc.Z), FColor::Green, false, 3.0f, 0, 5.0f);
	*/

	Blackboard->SetValueAsVector(GetSelectedBlackboardKey(), TargetPoint);

	return EBTNodeResult::Succeeded;
}