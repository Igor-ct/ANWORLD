#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PlatformerTypes.h"
#include "PaperTileMapComponent.h"
#include "AAGridManager.generated.h"

using FPathFoundCallback = TFunction<void(bool, TArray<FVector>, TArray<EPlatformerMoveType>)>;

UCLASS(Blueprintable)
class ANWORLD_API AAGridManager : public AActor
{
    GENERATED_BODY()

public:
    AAGridManager();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pathfinding")
    UPaperTileMapComponent* TileMapComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pathfinding")
    TArray<FPlatformerNode> Nodes;

    UFUNCTION(CallInEditor, BlueprintCallable, Category = "Pathfinding|Debug")
    void BuildGraph();
    FName GetTileType(int32 X, int32 Y);
    FVector FindPlatformEdge(FVector StartLocation, float Direction);

    UFUNCTION(BlueprintCallable, Category = "Pathfinding")
    bool GetPath(FVector StartPos, FVector EndPos, TArray<FVector>& OutPathPoints, TArray<EPlatformerMoveType>& OutMoveTypes);

    void GetPathAsync(FVector StartPos, FVector EndPos, bool bCanJump, FPathFoundCallback Callback);

    UFUNCTION(CallInEditor, BlueprintCallable, Category = "Pathfinding|Debug")
    void DrawGraphDebug(float Duration, float Thickness, int32 DrawFlags = 63);
protected:
    UPROPERTY(EditAnywhere, Category = "Pathfinding")
    int32 MaxJumpHeightTiles = 5;
    UPROPERTY(EditAnywhere, Category = "Pathfinding")
    int32 MaxJumpDistanceTiles = 6;

    UPROPERTY(EditAnywhere, Category = "Pathfinding")
     int32 MaxHorizontalFall = 5;
    UPROPERTY(EditAnywhere, Category = "Pathfinding")
    int32 MaxFallHeight = 4;
    virtual void BeginPlay() override;

    bool IsPathBlocked(FVector Start, FVector End);
    void AddNode(int32 x, int32 y, TMap<FIntPoint, int32>& GridToIndex);
    float GetTileWorldSize() const;
    bool IsTileSolid(int32 X, int32 Y);

    int32 DebugFlags = 63;
    void ToggleDebugBit(int32 Bit);
    void OnKey1() { ToggleDebugBit(0); }
    void OnKey2() { ToggleDebugBit(1); }
    void OnKey3() { ToggleDebugBit(2); }
    void OnKey4() { ToggleDebugBit(3); }
    void OnKey5() { ToggleDebugBit(4); }
    void OnKey6() { ToggleDebugBit(5); }
};