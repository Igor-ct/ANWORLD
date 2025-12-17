#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CombatInterface.generated.h"

UINTERFACE(MinimalAPI)
class UCombatInterface : public UInterface
{
	GENERATED_BODY()
};

class ANWORLD_API ICombatInterface
{
	GENERATED_BODY()

public:
	/**
	 * BlueprintNativeEvent дозволяє:
	 * 1. Реалізувати функцію в C++ (через _Implementation).
	 * 2. Реалізувати функцію в Blueprints (через Event node).
	 * 3. Викликати її з C++ через ICombatInterface::Execute_ExecuteAttack().
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Combat")
	void ExecuteAttack(AActor* TargetActor);
};