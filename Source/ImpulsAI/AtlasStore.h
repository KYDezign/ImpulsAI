#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "AtlasStore.generated.h"

UCLASS()
class UAtlasStore : public UObject {
    GENERATED_BODY()
public:
    UFUNCTION() FString ApplyScene(const FString& Payload);
    UFUNCTION() FString FocusObject(const FString& Id);
    UFUNCTION() FString ReadCatalog();
    UFUNCTION() FString SaveCatalog(const FString& Previous, const FString& Payload);
    UFUNCTION() FString SaveReport(const FString& Payload);
};
