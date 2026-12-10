#include "AtlasStore.h"
#include "MapMode.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Serialization/JsonSerializer.h"

FString UAtlasStore::ApplyScene(const FString& Payload) {
    AMapMode* Mode = GetTypedOuter<AMapMode>();
    UWorld* World = Mode ? Mode->GetWorld() : nullptr;
    TArray<TSharedPtr<FJsonValue>> Rows;
    if (!World || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Payload), Rows))
        return TEXT("Ошибка чтения объектов сцены");
    TMap<FName,AStaticMeshActor*> Existing;
    for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
        for (FName Tag : It->Tags) Existing.Add(Tag,*It);
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M_Asset.M_Asset"));
    for (const auto& Row : Rows) {
        const auto O=Row->AsObject();
        if (!O.IsValid()) return TEXT("Пустой объект");
        FString Id, Type;
        double X,Y,W,H,Z;
        if (!O->TryGetStringField(TEXT("id"),Id) || Id.IsEmpty() ||
            !O->TryGetStringField(TEXT("type"),Type) || !O->TryGetNumberField(TEXT("x"),X) ||
            !O->TryGetNumberField(TEXT("y"),Y) || !O->TryGetNumberField(TEXT("w"),W) ||
            !O->TryGetNumberField(TEXT("h"),H) || !O->TryGetNumberField(TEXT("z"),Z) ||
            FMath::Abs(X)>5001 || FMath::Abs(Y)>5001 || W<=0 || H<=0 || Z<=0)
            return TEXT("Некорректная геометрия");
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,Type==TEXT("Tank")?
            TEXT("/Engine/BasicShapes/Cylinder.Cylinder"):TEXT("/Engine/BasicShapes/Cube.Cube"));
        if (!Mesh || !Material) return TEXT("Недоступен ресурс примитива");
        AStaticMeshActor* Actor=Existing.FindRef(FName(*Id));
        if (!Actor) Actor=World->SpawnActor<AStaticMeshActor>();
        if (!Actor) return TEXT("Не удалось создать объект");
        Actor->Tags.AddUnique(FName(*Id));
        UStaticMeshComponent* Comp=Actor->GetStaticMeshComponent();
        Comp->SetMobility(EComponentMobility::Movable);
        Comp->SetStaticMesh(Mesh);
        Comp->SetMaterial(0,Material);
        const FVector Location(X*100,-Y*100,(Type==TEXT("Land")?-1:1)*Z*50);
        Actor->SetActorLocation(Location);
        Actor->SetActorScale3D(FVector(W,H,Z));
        if (!Actor->GetActorLocation().Equals(Location,1.0)) return TEXT("Расхождение координат сцены");
    }
    return FString();
}

FString UAtlasStore::FocusObject(const FString& Id) {
    AMapMode* Mode=GetTypedOuter<AMapMode>();
    return Mode && Mode->ShowObject(Id)?TEXT(""):TEXT("Объект не найден в сцене");
}
