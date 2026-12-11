#pragma once
#include "DispatchDomain.h"

enum class EBoardGoal : uint8 { Exceptions, Compare, Coverage };
struct FBoardSpec {
    EBoardGoal Goal=EBoardGoal::Exceptions;
    FString Role,Metric,Unit;
    bool CriticalOnly=false;
    bool Save() const;
    bool Restore();
};
struct FBoardItem {
    FString Id,Title,Detail;
    int32 Severity=0;
    double Difference=0;
};
struct FBoardPlan {
    TArray<FBoardItem> Items;
    TArray<FString> Roles;
    TArray<FDispatchMetric> Choices;
    int32 Total=0,WithData=0,Alerts=0,Critical=0,Unassigned=0;
    FString Title,Explanation,Indicator;
    bool MissingChoice=false;
    static FBoardPlan Build(const FDispatchDomain& Domain,const FBoardSpec& Spec);
};
