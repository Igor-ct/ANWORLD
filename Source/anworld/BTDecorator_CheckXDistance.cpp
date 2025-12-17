#include "BTDecorator_CheckXDistance.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "AIController.h"
#include "GameFramework/Actor.h"

UBTDecorator_CheckXDistance::UBTDecorator_CheckXDistance()
{
	NodeName = "Check X Distance";

	CenterLocationKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTDecorator_CheckXDistance, CenterLocationKey));

	bAllowAbortLowerPri = true;
	bAllowAbortNone = true;
	FlowAbortMode = EBTFlowAbortMode::Self;
}

bool UBTDecorator_CheckXDistance::CalculateRawConditionValue(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) const
{
	const AAIController* Controller = OwnerComp.GetAIOwner();
	if (!Controller) return false;

	const APawn* Pawn = Controller->GetPawn();
	if (!Pawn) return false;

	const UBlackboardComponent* BlackboardComp = OwnerComp.GetBlackboardComponent();
	if (!BlackboardComp) return false;

	// Отримуємо значення
	const FVector CenterLoc = BlackboardComp->GetValueAsVector(CenterLocationKey.SelectedKeyName);
	const FVector BotLoc = Pawn->GetActorLocation();

	// Перевірка по модулю
	float DistX = FMath::Abs(BotLoc.X - CenterLoc.X);

	return DistX > MaxDistanceX;
}