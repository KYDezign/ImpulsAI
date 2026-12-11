#pragma once
#include "CoreMinimal.h"

struct FDispatchMetric {
    FString Title, Unit, Plan, Fact, Delta;
    int32 Severity=0;
};
struct FDispatchRecord {
    FString Title, Role, Type, Summary;
    TArray<TPair<FString,FString>> Sections;
};
struct FDispatchStep {
    FString Title, Layer, Target, Text;
};
struct FDispatchChain {
    FString Title;
    TArray<FDispatchStep> Steps;
};
struct FDispatchDomain {
    TMap<FString,FDispatchRecord> Records;
    TMap<FString,TArray<FDispatchMetric>> Metrics;
    TMap<FString,FString> Roles;
    TArray<FDispatchChain> Chains;
    FString Period;
    bool Load();
    static FString Key(const AActor* Actor);
};
