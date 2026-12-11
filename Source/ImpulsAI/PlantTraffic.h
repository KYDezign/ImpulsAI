#pragma once
#include "CoreMinimal.h"

// All coordinates in cm. Ground traffic uses conservative turning envelopes.
class FPlantTraffic {
    struct FRoute {
        TArray<FVector> Points;
        TArray<double> Distance;
    };
    struct FMover {
        TWeakObjectPtr<AActor> Actor;
        FString Route;
        double Offset=0,Speed=0;
        bool Loop=false;
    };
    TMap<FString,FRoute> Routes;
    TArray<FMover> Fleet;
    TArray<FVector> Cylinders;
    TArray<FBox2D> Boxes;
    int32 Moves=0,Blocked=0;
    bool Clear(const FMover& Self,const FVector& A,const FVector& B)const;
public:
    void Init(const TArray<TWeakObjectPtr<AActor>>& Actors);
    void Step();
    void Report()const;
};
