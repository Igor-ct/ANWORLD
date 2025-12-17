#include "AAGridManager.h"
#include "PaperTileSet.h"
#include "PaperTileMap.h"
#include "Components/InputComponent.h" 
#include "PaperTileLayer.h"
#include "DrawDebugHelpers.h"
#include "Algo/Reverse.h"
#include <queue>
#include <functional>
#include "Kismet/GameplayStatics.h"
#include "Async/Async.h"

AAGridManager::AAGridManager()
{
    PrimaryActorTick.bCanEverTick = false;
}

FName AAGridManager::GetTileType(int32 X, int32 Y)
{
    if (!TileMapComponent) return NAME_None;

    FPaperTileInfo Info = TileMapComponent->GetTile(X, Y, 2);
    if (Info.TileSet && Info.PackedTileIndex != INDEX_NONE)
    {
        return Info.TileSet->GetTileUserData(Info.PackedTileIndex);
    }
    return NAME_None;
}

bool AAGridManager::IsTileSolid(int32 X, int32 Y)
{
    FName Type = GetTileType(X, Y);
    return Type == "wall" ||
        Type == "undeground_floor" ||
        Type == "floor" ||
        Type == "SlopeUp" ||
        Type == "SlopeDown";
}

bool AAGridManager::IsPathBlocked(FVector Start, FVector End)
{
    FHitResult Hit;
    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);

    TArray<AActor*> AllPawns;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), APawn::StaticClass(), AllPawns);
    Params.AddIgnoredActors(AllPawns);

    FVector Offset(0, 0, 10.0f);
    FVector BoxExtent(10.0f, 10.0f, 10.0f);

    bool bHit = GetWorld()->SweepSingleByChannel(
        Hit,
        Start + Offset,
        End + Offset,
        FQuat::Identity,
        ECC_WorldStatic, 
        FCollisionShape::MakeBox(BoxExtent),
        Params
    );

    return bHit;
}



float AAGridManager::GetTileWorldSize() const
{
    float WorldScale = TileMapComponent ? TileMapComponent->GetComponentScale().X : 1.f;
    if (TileMapComponent && TileMapComponent->TileMap)
    {
        return TileMapComponent->TileMap->TileWidth * WorldScale;
    }
    return 1.f;
}


FVector AAGridManager::FindPlatformEdge(FVector StartLocation, float Direction)
{
    if (Nodes.Num() == 0) return StartLocation;

    int32 CurrentNodeIdx = -1;
    float BestDist = FLT_MAX;
    for (int32 i = 0; i < Nodes.Num(); ++i)
    {
        float D = FVector::DistSquared(Nodes[i].WorldLocation, StartLocation);
        if (D < BestDist)
        {
            BestDist = D;
            CurrentNodeIdx = i;
        }
    }

    if (CurrentNodeIdx == -1) return StartLocation;

    float TileSize = GetTileWorldSize();
    int32 Safety = 500;

    while (Safety-- > 0)
    {
        const FPlatformerNode& Curr = Nodes[CurrentNodeIdx];

        if (Direction > 0 && Curr.bIsRightEdge)
        {
            return Curr.WorldLocation - FVector(TileSize * 0.35f, 0.f, 0.f);
        }
        else if (Direction < 0 && Curr.bIsLeftEdge)
        {
            return Curr.WorldLocation + FVector(TileSize * 0.35f, 0.f, 0.f);
        }

        int32 NextNode = -1;
        for (const FPlatformerEdge& Edge : Curr.Neighbors)
        {
            if (Edge.MoveType == EPlatformerMoveType::Jump || Edge.MoveType == EPlatformerMoveType::Fall)
                continue;

            if (!Nodes.IsValidIndex(Edge.TargetNodeIndex)) continue;

            const FPlatformerNode& T = Nodes[Edge.TargetNodeIndex];

            int Dx = T.GridIndex.X - Curr.GridIndex.X;
            if ((Direction > 0 && Dx > 0) || (Direction < 0 && Dx < 0))
            {
                NextNode = Edge.TargetNodeIndex;
                break;
            }
        }

        if (NextNode == -1)
        {
            if (Direction > 0)
                return Curr.WorldLocation - FVector(TileSize * 0.35f, 0.f, 0.f);
            else
                return Curr.WorldLocation + FVector(TileSize * 0.35f, 0.f, 0.f);
        }

        CurrentNodeIdx = NextNode;
    }

    const FPlatformerNode& Final = Nodes[CurrentNodeIdx];
    if (Direction > 0) return Final.WorldLocation - FVector(TileSize * 0.35f, 0.f, 0.f);
    return Final.WorldLocation + FVector(TileSize * 0.35f, 0.f, 0.f);
}

void AAGridManager::AddNode(int32 x, int32 y, TMap<FIntPoint, int32>& GridToIndex)
{
    FName TileType = GetTileType(x, y);

    bool bIsWalkableSurface =
        (TileType == "floor" ||
            TileType == "undeground_floor" ||
            TileType == "SlopeUp" ||
            TileType == "SlopeDown");

    if (!bIsWalkableSurface || IsTileSolid(x, y - 1))
        return;

    FPlatformerNode Node;
    Node.GridIndex = FIntPoint(x, y - 1);

    Node.WorldLocation = TileMapComponent->GetTileCenterPosition(x, y - 1, 0, true);

    if (TileType == "SlopeUp" || TileType == "SlopeDown")
    {
        Node.WorldLocation.Z -= 16.0f;
    }

    Node.bIsLeftEdge = false;
    Node.bIsRightEdge = false;

    int32 NewIdx = Nodes.Add(Node);
    GridToIndex.Add(Node.GridIndex, NewIdx);
}

void AAGridManager::BuildGraph()
{
    if (!TileMapComponent || !TileMapComponent->TileMap) return;

    int32 MapWidth = TileMapComponent->TileMap->MapWidth;
    int32 MapHeight = TileMapComponent->TileMap->MapHeight;

    Nodes.Empty();
    TMap<FIntPoint, int32> GridToIndex;
    GridToIndex.Reserve(MapWidth * MapHeight / 4);

    TSet<FIntPoint> OccupiedCells;
    TSet<int32> AirNodeIndices;

    // =====================================================================
    // Çåìí³ âóçëè
    // =====================================================================
    for (int32 x = 0; x < MapWidth; x++)
    {
        for (int32 y = 0; y < MapHeight; y++)
        {
            AddNode(x, y, GridToIndex);
        }
    }
    for (const FPlatformerNode& N : Nodes) OccupiedCells.Add(N.GridIndex);

    // =====================================================================
    // Çåìíèé ãðàô
    // =====================================================================
    for (int32 i = 0; i < Nodes.Num(); ++i)
    {
        FPlatformerNode& Current = Nodes[i];
        Current.Neighbors.Empty();

        for (int32 dx = -1; dx <= 1; dx += 2)
        {
            for (int32 dy = -1; dy <= 1; ++dy)
            {
                FIntPoint TargetIdx = Current.GridIndex + FIntPoint(dx, dy);
                int32* Found = GridToIndex.Find(TargetIdx);

                if (Found)
                {
                    if (AirNodeIndices.Contains(*Found)) continue;

                    FName TileUnderCurrent = GetTileType(Current.GridIndex.X, Current.GridIndex.Y + 1);
                    FName TileUnderTarget = GetTileType(TargetIdx.X, TargetIdx.Y + 1);

                    bool bSlopeCur = TileUnderCurrent.ToString().Contains("Slope");
                    bool bSlopeTar = TileUnderTarget.ToString().Contains("Slope");
                    bool bSolidTar = IsTileSolid(TargetIdx.X, TargetIdx.Y + 1);

                    if (!bSolidTar && !bSlopeTar) continue;

                    FPlatformerEdge Edge;
                    Edge.TargetNodeIndex = *Found;
                    bool bShouldAdd = false;

                    if (dy == -1)
                    {
                        if (bSlopeTar || bSlopeCur)
                        {
                            Edge.MoveType = EPlatformerMoveType::SlopeUp;
                            Edge.EdgeCost = 1.41f;
                            bShouldAdd = true;
                        }
                    }
                    else if (dy == 1)
                    {
                        if (bSlopeCur || bSlopeTar)
                        {
                            Edge.MoveType = EPlatformerMoveType::SlopeDown;
                            Edge.EdgeCost = 1.0f;
                            bShouldAdd = true;
                        }
                    }
                    else if (dy == 0)
                    {
                        if (bSlopeTar && !bSlopeCur) {
                            Edge.MoveType = EPlatformerMoveType::SlopeUp;
                            Edge.EdgeCost = 1.0f;
                            bShouldAdd = true;
                        }
                        else if (bSlopeCur && !bSlopeTar) {
                            Edge.MoveType = EPlatformerMoveType::SlopeDown;
                            Edge.EdgeCost = 1.0f;
                            bShouldAdd = true;
                        }
                        else {
                            Edge.MoveType = EPlatformerMoveType::Walk;
                            Edge.EdgeCost = 1.0f;
                            bShouldAdd = true;
                        }
                    }

                    if (bShouldAdd)
                    {
                        Current.Neighbors.Add(Edge);
                    }
                }
            }
        }

        for (int32 dx = -MaxJumpDistanceTiles; dx <= MaxJumpDistanceTiles; ++dx)
        {
            if (dx == 0) continue;
            int32 DirX = (dx > 0) ? 1 : -1;
            if (IsTileSolid(Current.GridIndex.X, Current.GridIndex.Y - 1)) continue;

            for (int32 dy = -MaxJumpHeightTiles; dy < 0; ++dy)
            {
                if (FMath::Abs(dx) == 1 && dy == -1) continue;
                FIntPoint TargetIdx = Current.GridIndex + FIntPoint(dx, dy);
                int32* Found = GridToIndex.Find(TargetIdx);
                if (Found)
                {
                    FName TileTarget = GetTileType(TargetIdx.X, TargetIdx.Y + 1);
                    if (TileTarget.ToString().Contains("Slope")) continue;

                    bool bBlocked = false;
                    for (int32 checkX = 1; checkX <= FMath::Abs(dx); checkX++) {
                        int32 IX = Current.GridIndex.X + (checkX * DirX);
                        if (IX != TargetIdx.X && IsTileSolid(IX, TargetIdx.Y)) { bBlocked = true; break; }
                        if (IsTileSolid(IX, TargetIdx.Y - 1)) { bBlocked = true; break; }
                    }
                    if (bBlocked) continue;

                    FPlatformerEdge Edge; Edge.TargetNodeIndex = *Found; Edge.MoveType = EPlatformerMoveType::Jump;
                    Edge.EdgeCost = 10.0f + FMath::Sqrt(float(dx * dx + dy * dy));
                    if (!IsPathBlocked(Current.WorldLocation, Nodes[*Found].WorldLocation)) Current.Neighbors.Add(Edge);
                }
            }
        }

        for (int32 dx = -2; dx <= 2; ++dx)
        {
            for (int32 dy = 1; dy <= 4; ++dy)
            {
                if (FMath::Abs(dx) == 1 && dy == 1) continue;
                FIntPoint TargetIdx = Current.GridIndex + FIntPoint(dx, dy);
                int32* Found = GridToIndex.Find(TargetIdx);
                if (Found && !AirNodeIndices.Contains(*Found))
                {
                    if (dx != 0 && IsTileSolid(Current.GridIndex.X + (dx > 0 ? 1 : -1), Current.GridIndex.Y)) continue;
                    FPlatformerEdge Edge; Edge.TargetNodeIndex = *Found; Edge.MoveType = EPlatformerMoveType::Fall; Edge.EdgeCost = 1.0f;
                    if (!IsPathBlocked(Current.WorldLocation, Nodes[*Found].WorldLocation)) Current.Neighbors.Add(Edge);
                }
            }
        }
    }

    // =====================================================================
    // Êðàéîâ³ ³ ïîâ³òðÿí³ âóçëè
    // =====================================================================
    int32 GroundCount = Nodes.Num();
    for (int32 i = 0; i < GroundCount; ++i)
    {
        bool bHasRightGroundNeighbor = false;
        bool bHasLeftGroundNeighbor = false;

        for (const FPlatformerEdge& Edge : Nodes[i].Neighbors)
        {
            if (!Nodes.IsValidIndex(Edge.TargetNodeIndex)) continue;

            if (Edge.MoveType == EPlatformerMoveType::Walk ||
                Edge.MoveType == EPlatformerMoveType::SlopeUp ||
                Edge.MoveType == EPlatformerMoveType::SlopeDown)
            {
                const FPlatformerNode& NeighborNode = Nodes[Edge.TargetNodeIndex];
                int32 DeltaX = NeighborNode.GridIndex.X - Nodes[i].GridIndex.X;

                if (DeltaX > 0) bHasRightGroundNeighbor = true;
                if (DeltaX < 0) bHasLeftGroundNeighbor = true;
            }
        }

        Nodes[i].bIsRightEdge = !bHasRightGroundNeighbor;
        Nodes[i].bIsLeftEdge = !bHasLeftGroundNeighbor;

        if (!Nodes[i].bIsLeftEdge && !Nodes[i].bIsRightEdge) continue;

        for (int32 dir = -1; dir <= 1; dir += 2)
        {
            if (dir == -1 && !Nodes[i].bIsLeftEdge) continue;
            if (dir == 1 && !Nodes[i].bIsRightEdge) continue;

            int32 AirX = Nodes[i].GridIndex.X + dir;
            int32 AirY = Nodes[i].GridIndex.Y;
            FIntPoint AirPos(AirX, AirY);

            if (OccupiedCells.Contains(AirPos)) continue;
            if (IsTileSolid(AirX, AirY)) continue;

            if (IsTileSolid(AirX, AirY + 1))
            {
                FName BelowTile = GetTileType(AirX, AirY + 1);
                if (!BelowTile.ToString().Contains("Slope")) continue;
            }

            FName TileAtAir = GetTileType(AirX, AirY);
            if (TileAtAir.ToString().Contains("Slope")) continue;

            if (!GridToIndex.Contains(AirPos))
            {
                FPlatformerNode AirNode;
                AirNode.GridIndex = AirPos;
                AirNode.WorldLocation = TileMapComponent->GetTileCenterPosition(AirX, AirY, 0, true);

                int32 AirIdx = Nodes.Add(AirNode);
                GridToIndex.Add(AirPos, AirIdx);
                AirNodeIndices.Add(AirIdx);
                OccupiedCells.Add(AirPos);
            }

            if (int32* AirFound = GridToIndex.Find(AirPos)) {
                FPlatformerEdge Edge; Edge.TargetNodeIndex = *AirFound;
                Edge.MoveType = EPlatformerMoveType::Walk; Edge.EdgeCost = 0.5f;
                Nodes[i].Neighbors.Add(Edge);
            }
        }
    }

    // =====================================================================
    // Ïîâ³òðÿí³ çâÿçêè
    // =====================================================================
    for (int32 idx : AirNodeIndices)
    {
        FPlatformerNode& AirNode = Nodes[idx];

        // -----------------------------------------------------------------
        // ÑÒÐÈÁÎÊ Ç ÓÑÒÓÏÓ: ÇÅÌËß -> ÏÎÂ²ÒÐß
        // -----------------------------------------------------------------
        for (int32 dir = -1; dir <= 1; dir += 2)
        {
            FIntPoint GroundPos = AirNode.GridIndex + FIntPoint(dir, 0);
            if (int32* GroundIdx = GridToIndex.Find(GroundPos))
            {
                if (!AirNodeIndices.Contains(*GroundIdx))
                {
                    FPlatformerEdge EdgeToAir;
                    EdgeToAir.TargetNodeIndex = idx;
                    EdgeToAir.MoveType = EPlatformerMoveType::Jump;
                    EdgeToAir.EdgeCost = 1.0f;
                    Nodes[*GroundIdx].Neighbors.Add(EdgeToAir);
                }
            }
        }

        // -----------------------------------------------------------------
        //  ÑÒÐÈÁÎÊ ÂÃÎÐÓ: ÍÈÆ×À ÇÅÌËß -> ÏÎÂ²ÒÐß
        // -----------------------------------------------------------------
        for (int32 dx = -MaxJumpDistanceTiles; dx <= MaxJumpDistanceTiles; ++dx)
        {
            for (int32 dy = 1; dy <= MaxJumpHeightTiles; ++dy)
            {
                FIntPoint GroundPos = AirNode.GridIndex + FIntPoint(dx, dy);

                if (int32* GroundIdx = GridToIndex.Find(GroundPos))
                {
                    if (!AirNodeIndices.Contains(*GroundIdx))
                    {

                        bool bBlocked = false;

                        FName GTile = GetTileType(GroundPos.X, GroundPos.Y + 1);
                        if (GTile.ToString().Contains("Slope")) continue; 

                        FPlatformerEdge EdgeToAir;
                        EdgeToAir.TargetNodeIndex = idx; 
                        EdgeToAir.MoveType = EPlatformerMoveType::Jump;

                        EdgeToAir.EdgeCost = 3.0f + FMath::Sqrt(float(dx * dx + dy * dy));

                        if (!IsPathBlocked(Nodes[*GroundIdx].WorldLocation, AirNode.WorldLocation))
                        {
                            Nodes[*GroundIdx].Neighbors.Add(EdgeToAir);
                        }
                    }
                }
            }
        }

        // -----------------------------------------------------------------
        //  ÏÐÈÇÅÌËÅÍÍß: ÏÎÂ²ÒÐß -> ÇÅÌËß (Walk / Land)
        // -----------------------------------------------------------------
        for (int32 dir = -1; dir <= 1; dir += 2) {
            if (int32* Found = GridToIndex.Find(AirNode.GridIndex + FIntPoint(dir, 0))) {
                if (!AirNodeIndices.Contains(*Found)) {
                    FPlatformerEdge Edge; Edge.TargetNodeIndex = *Found;
                    Edge.MoveType = EPlatformerMoveType::Walk; Edge.EdgeCost = 0.1f;
                    AirNode.Neighbors.Add(Edge);
                }
            }
        }

        // -----------------------------------------------------------------
        // ÏÀÄ²ÍÍß: ÏÎÂ²ÒÐß -> ÇÅÌËß (Fall)
        // -----------------------------------------------------------------
        for (int32 dx = -MaxHorizontalFall; dx <= MaxHorizontalFall; ++dx) {
            for (int32 dy = 1; dy <= MaxFallHeight; ++dy) {
                FIntPoint TPos = AirNode.GridIndex + FIntPoint(dx, dy);
                if (int32* Found = GridToIndex.Find(TPos)) {
                    if (!AirNodeIndices.Contains(*Found)) {
                        bool bPathClear = true;
                        if (dx != 0) {
                            if (IsTileSolid(AirNode.GridIndex.X + (dx > 0 ? 1 : -1), AirNode.GridIndex.Y)) bPathClear = false;
                            if (IsTileSolid(TPos.X, TPos.Y - 1)) bPathClear = false;
                        }
                        else {
                            for (int k = 1; k < dy; k++) if (IsTileSolid(AirNode.GridIndex.X, AirNode.GridIndex.Y + k)) { bPathClear = false; break; }
                        }
                        if (bPathClear) {
                            FPlatformerEdge Edge; Edge.TargetNodeIndex = *Found; Edge.MoveType = EPlatformerMoveType::Fall;
                            Edge.EdgeCost = 1.0f + dy * 0.2f;
                            if (!IsPathBlocked(AirNode.WorldLocation, Nodes[*Found].WorldLocation)) AirNode.Neighbors.Add(Edge);
                        }
                    }
                }
                if (dx == 0 && IsTileSolid(AirNode.GridIndex.X, AirNode.GridIndex.Y + dy)) break;
            }
        }
    // =====================================================================
    //  ÏÎÂ²ÒÐß -> ÏÎÂ²ÒÐß (ÎÏÒÈÌ²ÇÎÂÀÍÈÉ ÏÎØÓÊ ÑÓÑ²Ä²Â)
    // =====================================================================

        const int32 SearchRangeX = MaxJumpDistanceTiles;
        const int32 SearchRangeYDown = MaxJumpHeightTiles + 5;
        const int32 SearchRangeYUp = MaxJumpHeightTiles;

        for (int32 SrcIdx : AirNodeIndices)
        {
            FPlatformerNode& SrcNode = Nodes[SrcIdx];

            for (int32 dx = -SearchRangeX; dx <= SearchRangeX; ++dx)
            {
                if (dx == 0) continue; 

                for (int32 dy = -SearchRangeYUp; dy <= SearchRangeYDown; ++dy)
                {
                    FIntPoint TestGridPos = SrcNode.GridIndex + FIntPoint(dx, dy);

                    int32* FoundDstIdx = GridToIndex.Find(TestGridPos);
                    if (!FoundDstIdx) continue;

                    int32 DstIdx = *FoundDstIdx;

                    if (!AirNodeIndices.Contains(DstIdx)) continue;

                    const FPlatformerNode& DstNode = Nodes[DstIdx];


                    int32 AbsDeltaX = FMath::Abs(dx);
                    int32 HeightDiffUp = -dy; 

                    int32 AllowedUpward = MaxJumpHeightTiles - (AbsDeltaX / 2);
                    if (AllowedUpward < 0) AllowedUpward = 0;

                    if (HeightDiffUp > 0) {
                        if (HeightDiffUp > AllowedUpward) continue;
                    }
                    else {
                        if (HeightDiffUp < -(MaxJumpHeightTiles + 2)) continue;
                    }

                    int32 ArcHeight = (AbsDeltaX > 3) ? (AbsDeltaX / 2) : 2;
                    int32 HighestPointY = FMath::Min(SrcNode.GridIndex.Y, DstNode.GridIndex.Y);
                    int32 PeakGridY = HighestPointY - ArcHeight;
                    int32 PeakGridX = SrcNode.GridIndex.X + (dx / 2);

                    if (IsTileSolid(PeakGridX, PeakGridY)) continue;

                    FVector PeakWorldPos = TileMapComponent->GetTileCenterPosition(PeakGridX, PeakGridY, 0, true);

                    if (IsPathBlocked(SrcNode.WorldLocation, PeakWorldPos)) continue;
                    if (IsPathBlocked(PeakWorldPos, DstNode.WorldLocation)) continue;

                    FPlatformerEdge AirToAirEdge;
                    AirToAirEdge.TargetNodeIndex = DstIdx;
                    AirToAirEdge.MoveType = EPlatformerMoveType::Jump;
                    float HeightPenalty = (HeightDiffUp > 0) ? (HeightDiffUp * 1.5f) : 0.0f;
                    AirToAirEdge.EdgeCost = 2.0f + AbsDeltaX + HeightPenalty;

                    SrcNode.Neighbors.Add(AirToAirEdge);
                }
            }
        }
    }
}

void AAGridManager::BeginPlay()
{
    Super::BeginPlay();

    EnableInput(GetWorld()->GetFirstPlayerController());

    if (InputComponent)
    {
        InputComponent->BindKey(EKeys::One, IE_Pressed, this, &AAGridManager::OnKey1);
        InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &AAGridManager::OnKey2);
        InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &AAGridManager::OnKey3);
        InputComponent->BindKey(EKeys::Four, IE_Pressed, this, &AAGridManager::OnKey4);
        InputComponent->BindKey(EKeys::Five, IE_Pressed, this, &AAGridManager::OnKey5);
        InputComponent->BindKey(EKeys::Six, IE_Pressed, this, &AAGridManager::OnKey6);
    }
}

void AAGridManager::ToggleDebugBit(int32 Bit)
{
    DebugFlags ^= (1 << Bit);
    DrawGraphDebug(10000.0f, 2.0f, DebugFlags); 
}

void AAGridManager::DrawGraphDebug(float Duration, float Thickness, int32 DrawFlags)
{

    FlushPersistentDebugLines(GetWorld());

    if (Nodes.Num() == 0)
    {
        GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, TEXT("Graph is empty!"));
        return;
    }

    const bool bShowWalk = (DrawFlags & (1 << 0)) != 0; // 1
    const bool bShowSlopeUp = (DrawFlags & (1 << 1)) != 0; // 2
    const bool bShowSlopeDown = (DrawFlags & (1 << 2)) != 0; // 4
    const bool bShowFall = (DrawFlags & (1 << 3)) != 0; // 8
    const bool bShowJump = (DrawFlags & (1 << 4)) != 0; // 16
    const bool bShowAirNodes = (DrawFlags & (1 << 5)) != 0; // 32

    for (const FPlatformerNode& Node : Nodes)
    {
   
        bool bIsSolidBelow = IsTileSolid(Node.GridIndex.X, Node.GridIndex.Y + 1);
        FName TileBelow = GetTileType(Node.GridIndex.X, Node.GridIndex.Y + 1);
        bool bIsSlopeBelow = TileBelow.ToString().Contains("Slope");

        bool bIsAirNode = !bIsSolidBelow && !bIsSlopeBelow;

        if (bIsAirNode)
        {
            if (bShowAirNodes)
            {
                DrawDebugPoint(GetWorld(), Node.WorldLocation, 8.0f, FColor::Magenta, false, Duration);
            }
        }
        else
        {
            DrawDebugPoint(GetWorld(), Node.WorldLocation, 4.0f, FColor::White, false, Duration);
        }

        for (const FPlatformerEdge& Edge : Node.Neighbors)
        {
            if (Nodes.IsValidIndex(Edge.TargetNodeIndex))
            {
                bool bShouldDraw = false;
                FColor Color = FColor::White;

                switch (Edge.MoveType)
                {
                case EPlatformerMoveType::Walk:
                    if (bShowWalk) { bShouldDraw = true; Color = FColor::Green; }
                    break;
                case EPlatformerMoveType::SlopeUp:
                    if (bShowSlopeUp) { bShouldDraw = true; Color = FColor::Blue; }
                    break;
                case EPlatformerMoveType::SlopeDown:
                    if (bShowSlopeDown) { bShouldDraw = true; Color = FColor::Cyan; }
                    break;
                case EPlatformerMoveType::Fall:
                    if (bShowFall) { bShouldDraw = true; Color = FColor::Yellow; }
                    break;
                case EPlatformerMoveType::Jump:
                    if (bShowJump) { bShouldDraw = true; Color = FColor::Red; }
                    break;
                }

                if (bShouldDraw)
                {
                    FVector Start = Node.WorldLocation;
                    FVector End = Nodes[Edge.TargetNodeIndex].WorldLocation;

                    DrawDebugDirectionalArrow(
                        GetWorld(),
                        Start + FVector(0, 0, 5), 
                        End + FVector(0, 0, 5),
                        40.0f,
                        Color,
                        false,
                        Duration,
                        0,
                        Thickness
                    );
                }
            }
        }
    }
}
bool AAGridManager::GetPath(FVector StartPos, FVector EndPos, TArray<FVector>& OutPathPoints, TArray<EPlatformerMoveType>& OutMoveTypes)
{
    return false;
}



struct FLocalEdge
{
    int32 TargetNodeIndex;
    EPlatformerMoveType MoveType;
    float EdgeCost;
};

struct FLocalNode
{
    FIntPoint GridIndex;
    FVector WorldLocation;
    TArray<FLocalEdge> Neighbors;
};

void AAGridManager::GetPathAsync(FVector StartPos, FVector EndPos, bool bCanJump, FPathFoundCallback Callback)
{
    if (!Callback) return;

    TArray<FLocalNode> LocalNodes;
    LocalNodes.Reserve(Nodes.Num());
    for (const FPlatformerNode& N : Nodes)
    {
        FLocalNode LN;
        LN.GridIndex = N.GridIndex;
        LN.WorldLocation = N.WorldLocation;
        LN.Neighbors.Reserve(N.Neighbors.Num());
        for (const FPlatformerEdge& E : N.Neighbors)
        {
            FLocalEdge LE;
            LE.TargetNodeIndex = E.TargetNodeIndex;
            LE.MoveType = E.MoveType;
            LE.EdgeCost = E.EdgeCost;
            LN.Neighbors.Add(LE);
        }
        LocalNodes.Add(MoveTemp(LN));
    }

    int32 StartNodeIdx = -1;
    int32 EndNodeIdx = -1;
    float MinDistStart = FLT_MAX;
    float MinDistEnd = FLT_MAX;

    for (int32 i = 0; i < LocalNodes.Num(); ++i)
    {
        float DStart = FVector::DistSquared(LocalNodes[i].WorldLocation, StartPos);
        if (DStart < MinDistStart) { MinDistStart = DStart; StartNodeIdx = i; }

        float DEnd = FVector::DistSquared(LocalNodes[i].WorldLocation, EndPos);
        if (DEnd < MinDistEnd) { MinDistEnd = DEnd; EndNodeIdx = i; }
    }

    if (StartNodeIdx == -1 || EndNodeIdx == -1 || StartNodeIdx == EndNodeIdx)
    {
        AsyncTask(ENamedThreads::GameThread, [Callback]() { Callback(false, {}, {}); });
        return;
    }

    Async(EAsyncExecution::ThreadPool, [LocalNodes = MoveTemp(LocalNodes), StartNodeIdx, EndNodeIdx, Callback, bCanJump]() mutable
        {
            const int32 N = LocalNodes.Num();

            struct FSearchLocal
            {
                float G = FLT_MAX; 
                int32 Parent = -1;
                EPlatformerMoveType MoveFromParent = EPlatformerMoveType::Walk;
                bool bVisited = false; 
            };

            TArray<FSearchLocal> NodeData;
            NodeData.SetNum(N);

            using PQItem = TPair<float, int32>;
            auto HeapPred = [](const PQItem& A, const PQItem& B) { return A.Key > B.Key; };

            TArray<PQItem> OpenQueue;
            OpenQueue.Reserve(N / 4); 

            auto CalculateHeuristic = [&](int32 NodeIdx) -> float
                {
                    return FVector::Dist(LocalNodes[NodeIdx].WorldLocation, LocalNodes[EndNodeIdx].WorldLocation);
                };

            NodeData[StartNodeIdx].G = 0.f;
            float StartH = CalculateHeuristic(StartNodeIdx);
            OpenQueue.HeapPush(PQItem(StartH, StartNodeIdx), HeapPred);

            bool bFound = false;

            while (OpenQueue.Num() > 0)
            {
                PQItem Top;
                OpenQueue.HeapPop(Top, HeapPred);
                int32 CurrentIdx = Top.Value;

                if (NodeData[CurrentIdx].bVisited) continue;
                NodeData[CurrentIdx].bVisited = true;

                if (CurrentIdx == EndNodeIdx)
                {
                    bFound = true;
                    break;
                }

                for (const FLocalEdge& Edge : LocalNodes[CurrentIdx].Neighbors)
                {
                    if (Edge.MoveType == EPlatformerMoveType::Jump && !bCanJump) continue;

                    int32 NeighborIdx = Edge.TargetNodeIndex;
                    if (NodeData[NeighborIdx].bVisited) continue;

                    float MovementCost = Edge.EdgeCost;

                    if (Edge.MoveType == EPlatformerMoveType::Jump)
                    {
                        bool bIsComboJump = (NodeData[CurrentIdx].MoveFromParent == EPlatformerMoveType::Jump);
                        MovementCost += (bIsComboJump) ? 0.5f : 1.5f; 
                    }

                    float NewG = NodeData[CurrentIdx].G + MovementCost;

                    if (NewG < NodeData[NeighborIdx].G)
                    {
                        NodeData[NeighborIdx].G = NewG;
                        NodeData[NeighborIdx].Parent = CurrentIdx;
                        NodeData[NeighborIdx].MoveFromParent = Edge.MoveType;

                        float H = CalculateHeuristic(NeighborIdx);
                        float F = NewG + H;

                        OpenQueue.HeapPush(PQItem(F, NeighborIdx), HeapPred);
                    }
                }
            }

            TArray<FVector> OutPoints;
            TArray<EPlatformerMoveType> OutMoves;

            if (bFound)
            {
                int32 TraceIdx = EndNodeIdx;
                while (TraceIdx != -1)
                {
                    OutPoints.Add(LocalNodes[TraceIdx].WorldLocation);

                    if (NodeData[TraceIdx].Parent != -1)
                    {
                        OutMoves.Add(NodeData[TraceIdx].MoveFromParent);
                    }
                    else
                    {
                        OutMoves.Add(EPlatformerMoveType::Walk);
                    }

                    TraceIdx = NodeData[TraceIdx].Parent;
                }

                Algo::Reverse(OutPoints);
                Algo::Reverse(OutMoves);

                if (OutMoves.Num() > 0) OutMoves.RemoveAt(0);
            }

            AsyncTask(ENamedThreads::GameThread, [bFound, OutPoints = MoveTemp(OutPoints), OutMoves = MoveTemp(OutMoves), Callback]() mutable
                {
                    Callback(bFound, OutPoints, OutMoves);
                });
        });
}