#include "PlatformerAIController.h"
#include "AAGridManager.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Async/Async.h"
#include "CombatInterface.h" 
APlatformerAIController::APlatformerAIController()
{
    PrimaryActorTick.bCanEverTick = true;

    BehaviorTreeComponent = CreateDefaultSubobject<UBehaviorTreeComponent>(TEXT("BehaviorTreeComp"));
    BlackboardComponent = CreateDefaultSubobject<UBlackboardComponent>(TEXT("BlackboardComp"));
}

void APlatformerAIController::BeginPlay()
{
    Super::BeginPlay();

    AActor* FoundActor = UGameplayStatics::GetActorOfClass(GetWorld(), AAGridManager::StaticClass());
    GridManager = Cast<AAGridManager>(FoundActor);

    if (!GridManager)
    {
        UE_LOG(LogTemp, Error, TEXT("PlatformerAIController: GridManager NOT FOUND on the level!"));
    }

    ACharacter* MyChar = Cast<ACharacter>(GetPawn());
    if (MyChar)
    {
        DefaultJumpZ = MyChar->GetCharacterMovement()->JumpZVelocity;
    }
}

void APlatformerAIController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);

    if (BehaviorTreeAsset && BehaviorTreeAsset->BlackboardAsset)
    {
        BlackboardComponent->InitializeBlackboard(*BehaviorTreeAsset->BlackboardAsset);
        BlackboardComponent->SetValueAsVector("HomeLocation", InPawn->GetActorLocation());
        BehaviorTreeComponent->StartTree(*BehaviorTreeAsset);
    }
}

void APlatformerAIController::MoveToLocationPlatformer(FVector TargetLocation)
{
    if (!GridManager) return;
    APawn* MyPawn = GetPawn();
    if (!MyPawn) return;

    if (bIsComputingPath)
    {
        return;
    }

    MoveRequestID++;
    uint32 ThisRequestID = MoveRequestID;
    bIsComputingPath = true;

    GridManager->GetPathAsync(
        MyPawn->GetActorLocation(),
        TargetLocation,
        bCanJump,
        [thisWeak = TWeakObjectPtr<APlatformerAIController>(this), ThisRequestID](bool bFound, TArray<FVector> OutPoints, TArray<EPlatformerMoveType> OutMoves)
        {
            if (!thisWeak.IsValid()) return;
            auto* Self = thisWeak.Get();

            if (Self->MoveRequestID != ThisRequestID)
            {
                return;
            }

            Self->bIsComputingPath = false;

            if (bFound && OutPoints.Num() > 0)
            {
                Self->PathPoints = MoveTemp(OutPoints);
                Self->MoveTypes = MoveTemp(OutMoves);
                Self->CurrentPathIndex = 0;
                Self->bIsMoving = true;
            }
            else
            {
                Self->StopMovement();
                Self->OnPathComplete.Broadcast();
            }
        }
    );
}

void APlatformerAIController::StopMovement()
{
    MoveRequestID++;

    bIsMoving = false;
    bIsComputingPath = false;

    if (GetPawn())
    {
        GetPawn()->ConsumeMovementInputVector();
    }
}

void APlatformerAIController::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (bIsStunned)
    {
        return;
    }

    if (bIsMoving)
    {
        HandleMovement();
    }
}

void APlatformerAIController::ApplyStun(float Duration)
{
    if (bIsStunned) return; 

    bIsStunned = true;

    StopMovement();

    if (GetPawn())
    {
        GetPawn()->ConsumeMovementInputVector();
        ACharacter* MyChar = Cast<ACharacter>(GetPawn());
        if (MyChar)
        {
            MyChar->GetCharacterMovement()->StopMovementImmediately();
        }
    }

    GetWorld()->GetTimerManager().SetTimer(
        StunTimerHandle,
        this,
        &APlatformerAIController::OnStunFinished,
        Duration,
        false
    );
}

void APlatformerAIController::OnStunFinished()
{
    bIsStunned = false;
}

void APlatformerAIController::HandleMovement()
{
    APawn* MyPawn = GetPawn();
    if (!MyPawn) return;

    if (CurrentPathIndex >= PathPoints.Num())
    {
        bIsMoving = false;
        OnPathComplete.Broadcast();
        StopMovement();
        return;
    }

    FVector Target = PathPoints[CurrentPathIndex];
    FVector MyLoc = MyPawn->GetActorLocation();

    EPlatformerMoveType CurrentMove = EPlatformerMoveType::Walk;
    if (MoveTypes.IsValidIndex(CurrentPathIndex))
    {
        CurrentMove = MoveTypes[CurrentPathIndex];
    }

    if (CurrentMove == EPlatformerMoveType::Jump)
    {
        ACharacter* MyChar = Cast<ACharacter>(MyPawn);
        if (!MyChar) return;
        UCharacterMovementComponent* MoveComp = MyChar->GetCharacterMovement();
        if (!MoveComp) return;

        if (!MoveComp->IsMovingOnGround())
        {
            float Dist2D = FVector::DistSquared2D(MyLoc, Target);
            float HeightDiff = FMath::Abs(MyLoc.Z - Target.Z);
            bool bSuccess = (Dist2D < FMath::Square(AcceptanceRadius * 3.0f) && HeightDiff < 80.0f) ||
                (MoveComp->IsMovingOnGround() && Dist2D < FMath::Square(AcceptanceRadius * 5.0f));
            if (bSuccess)
            {
                CurrentPathIndex++;
            }
            return;
        }

        FVector ToTarget2D = Target - MyLoc;
        ToTarget2D.Z = 0.0f;
        if (ToTarget2D.SizeSquared2D() > 10000.0f)
        {
            float Dot = FVector::DotProduct(MyPawn->GetActorForwardVector(), ToTarget2D.GetSafeNormal());
            if (Dot < 0.7f)
            {
                float InputValue = (ToTarget2D.X > 0.0f) ? 1.0f : -1.0f;
                MyPawn->AddMovementInput(FVector::ForwardVector, InputValue);
                return;
            }
        }

        float Direction = (Target.X > MyLoc.X) ? 1.0f : -1.0f;
        FVector EdgePos = GridManager->FindPlatformEdge(MyLoc, Direction);
        float DistToEdge = FVector::Dist2D(MyLoc, EdgePos);
        if (DistToEdge < 40.0f) 
        {
            FVector BackDir = FVector(-Direction, 0, 0); 
            MyPawn->AddMovementInput(BackDir, 1.0f);
            return; 
        }

        PerformJump();
        return;
    }

    float Dist2D = FVector::DistSquared2D(Target, MyLoc);
    float RadiusSq = AcceptanceRadius * AcceptanceRadius;
    if (Dist2D <= RadiusSq && FMath::Abs(Target.Z - MyLoc.Z) <= AcceptanceRadius * 1.5f)
    {
        CurrentPathIndex++;
        return;
    }

    FVector Direction = Target - MyLoc;
    Direction.Z = 0.0f;
    Direction = Direction.GetSafeNormal();
    float MoveInput = (Direction.X > 0.0f) ? 1.0f : -1.0f;
    MyPawn->AddMovementInput(FVector::ForwardVector, MoveInput);
}

void APlatformerAIController::FaceTarget(FVector TargetLocation)
{
    APawn* MyPawn = GetPawn();
    if (!MyPawn) return;

    FVector MyLoc = MyPawn->GetActorLocation();

    float DeltaX = TargetLocation.X - MyLoc.X;

    if (FMath::Abs(DeltaX) < 10.0f) return;

    float TargetYaw = (DeltaX > 0) ? 0.0f : 180.0f;

    FRotator NewRot = FRotator(0.0f, TargetYaw, 0.0f);

    SetControlRotation(NewRot);
}
void APlatformerAIController::TryAttackTarget(AActor* TargetActor)
{
    if (!TargetActor || !IsValid(TargetActor)) return;

    APawn* MyPawn = GetPawn();
    if (!MyPawn || !IsValid(MyPawn)) return;

    FaceTarget(TargetActor->GetActorLocation());
    StopMovement();

    bool bHasInterface = MyPawn->GetClass()->ImplementsInterface(UCombatInterface::StaticClass());

    if (bHasInterface)
    {
        ICombatInterface::Execute_ExecuteAttack(MyPawn, TargetActor);
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("CRITICAL: Pawn %s does NOT implement CombatInterface! Recompile needed."), *MyPawn->GetName());
    }
}


void APlatformerAIController::UpdatePathSegment(FVector TargetLocation)
{
    if (!GridManager) return;

    if (bIsComputingPath) return;

    ACharacter* MyChar = GetCharacter();
    if (MyChar && MyChar->GetCharacterMovement()->IsFalling())
    {
        return;
    }
    if (MoveTypes.IsValidIndex(CurrentPathIndex) && MoveTypes[CurrentPathIndex] == EPlatformerMoveType::Jump)
    {
        return;
    }

    bIsComputingPath = true;
    APawn* MyPawn = GetPawn();
    if (!MyPawn) return;

    uint32 CapturedRequestID = MoveRequestID;

    GridManager->GetPathAsync(
        MyPawn->GetActorLocation(),
        TargetLocation,
        bCanJump,
        [thisWeak = TWeakObjectPtr<APlatformerAIController>(this), CapturedRequestID](bool bFound, TArray<FVector> OutPoints, TArray<EPlatformerMoveType> OutMoves)
        {
            if (!thisWeak.IsValid()) return;
            auto* Self = thisWeak.Get();

            if (Self->MoveRequestID != CapturedRequestID) return;

            Self->bIsComputingPath = false;

            bool bIsBusyJumping = false;

            if (Self->GetCharacter() && Self->GetCharacter()->GetCharacterMovement()->IsFalling())
            {
                bIsBusyJumping = true;
            }

            if (Self->MoveTypes.IsValidIndex(Self->CurrentPathIndex) &&
                Self->MoveTypes[Self->CurrentPathIndex] == EPlatformerMoveType::Jump)
            {
                bIsBusyJumping = true;
            }

            if (bIsBusyJumping)
            {
                return;
            }

            if (bFound && OutPoints.Num() > 0)
            {
                Self->PathPoints = MoveTemp(OutPoints);
                Self->MoveTypes = MoveTemp(OutMoves);
                Self->CurrentPathIndex = 0;
                Self->bIsMoving = true;
            }
        }
    );
}

void APlatformerAIController::PerformJump_Implementation()
{
    ACharacter* MyChar = Cast<ACharacter>(GetPawn());
    if (!MyChar || MyChar->GetCharacterMovement()->IsFalling())
    {
        return;
    }

    if (!PathPoints.IsValidIndex(CurrentPathIndex))
    {
        MyChar->Jump(); 
        return;
    }

    const FVector MyLoc = MyChar->GetActorLocation();
    const FVector ImmediateTarget = PathPoints[CurrentPathIndex];


    FVector FinalTargetLoc = ImmediateTarget;
    for (int32 i = CurrentPathIndex; i < PathPoints.Num(); ++i)
    {
        if (MoveTypes.IsValidIndex(i) &&
            (MoveTypes[i] == EPlatformerMoveType::Walk ||
                MoveTypes[i] == EPlatformerMoveType::SlopeUp ||
                MoveTypes[i] == EPlatformerMoveType::SlopeDown ||
                i == PathPoints.Num() - 1))
        {
            FinalTargetLoc = PathPoints[i];
            break;
        }
    }


    const bool bIsVaulting = (ImmediateTarget.Z > FinalTargetLoc.Z + 30.0f) && (ImmediateTarget.Z > MyLoc.Z + 30.0f);
    const FVector RealTargetXY = bIsVaulting ? ImmediateTarget : FinalTargetLoc;


    const FVector NextTarget = PathPoints[CurrentPathIndex];
    const float DeltaX = FMath::Abs(NextTarget.X - MyLoc.X);
    const float DeltaZ = NextTarget.Z - MyLoc.Z;

    const bool bIsGapJump = (DeltaX > 120.f) && (DeltaX < 600.f) && (FMath::Abs(DeltaZ) < 80.f);

    const bool bIsWallClimb = (DeltaZ > 60.f) && (DeltaX < 120.f);

    const bool bIsCloseVerticalJump = bIsWallClimb;



    UCharacterMovementComponent* Movement = MyChar->GetCharacterMovement();
    const float GravityZ = FMath::Abs(GetWorld()->GetGravityZ()) * Movement->GravityScale;

    float ObstacleHeight = FMath::Max(MyLoc.Z, FMath::Max(ImmediateTarget.Z, RealTargetXY.Z));

    float ArcOffset = bIsCloseVerticalJump ? 130.0f : 90.0f; 
    float DesiredApex = ObstacleHeight + ArcOffset;

    DesiredApex = FMath::Max(DesiredApex, MyLoc.Z + 120.0f);

    float RiseHeight = DesiredApex - MyLoc.Z;
    if (RiseHeight < 60.0f) RiseHeight = 60.0f;

    float JumpZVelocity = FMath::Sqrt(2.0f * GravityZ * RiseHeight);

    FVector LaunchVelocity = FVector::ZeroVector;

    if (bIsCloseVerticalJump)
    {
        FVector Dir = (FinalTargetLoc - MyLoc);
        Dir.Z = 0.0f;
        if (Dir.SizeSquared2D() > 1.0f)
        {
            Dir.Normalize();
        }
        else
        {
            Dir = MyChar->GetActorForwardVector(); 
        }

        const float XYForce = bIsCloseVerticalJump ? 180.0f : 220.0f; 
        LaunchVelocity = Dir * XYForce + FVector(0, 0, JumpZVelocity);
    }
    else
    {
        FVector Dir = (RealTargetXY - MyLoc);
        Dir.Z = 0.0f;
        const float DistXY = Dir.Size2D();

        if (DistXY < 10.0f)
        {
            LaunchVelocity.Z = JumpZVelocity;
        }
        else
        {
            Dir.Normalize();

            const float FallHeight = FMath::Max(0.0f, DesiredApex - RealTargetXY.Z);
            const float TimeToApex = JumpZVelocity / GravityZ;
            const float TimeFalling = FMath::Sqrt(2.0f * FallHeight / GravityZ);
            float TotalTime = TimeToApex + TimeFalling;

            if (TotalTime < 0.1f) TotalTime = 0.7f; 

            float RequiredXYSpeed = DistXY / TotalTime;
             

            const float MaxXY = Movement->GetMaxSpeed() * 3.8f;
            RequiredXYSpeed = FMath::Clamp(RequiredXYSpeed, 120.0f, MaxXY);

            LaunchVelocity = Dir * RequiredXYSpeed + FVector(0, 0, JumpZVelocity);
        }
    }

    MyChar->LaunchCharacter(LaunchVelocity, true, true);
}