#pragma once

#include "CoreMinimal.h"
#include "PlatformerTypes.generated.h"

// ENUMS

UENUM(BlueprintType)
enum class EPlatformerMoveType : uint8
{
    Walk        UMETA(DisplayName = "Walk"),
    Jump        UMETA(DisplayName = "Jump"),
    Fall        UMETA(DisplayName = "Fall"),
    SlopeUp     UMETA(DisplayName = "Slope Up"),
    SlopeDown   UMETA(DisplayName = "Slope Down")
};

// STRUCTS
USTRUCT(BlueprintType)
struct FPlatformerEdge
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 TargetNodeIndex = -1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    EPlatformerMoveType MoveType = EPlatformerMoveType::Walk;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float EdgeCost = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FVector RequiredVelocity = FVector::ZeroVector;
};

USTRUCT(BlueprintType)
struct FPlatformerNode
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FIntPoint GridIndex = FIntPoint::ZeroValue;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FVector WorldLocation = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TArray<FPlatformerEdge> Neighbors;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    bool bIsLeftEdge = false;  

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    bool bIsRightEdge = false; 

    bool operator==(const FPlatformerNode& Other) const
    {
        return GridIndex == Other.GridIndex;
    }
};

// Структура для пошуку 
struct FSearchNode
{
    int32 NodeIndex;
    float GCost;
    float HCost;
    int32 ParentIndex;
    EPlatformerMoveType MoveFromParent;

    float FCost() const { return GCost + HCost; }

    FSearchNode(int32 InIndex = -1)
        : NodeIndex(InIndex), GCost(FLT_MAX), HCost(0.f), ParentIndex(-1), MoveFromParent(EPlatformerMoveType::Walk)
    {
    }

    bool operator<(const FSearchNode& Other) const
    {
        return FCost() < Other.FCost(); 
    }
};