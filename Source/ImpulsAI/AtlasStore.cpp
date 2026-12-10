#include "AtlasStore.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/ScopeLock.h"
#include "Misc/CommandLine.h"

namespace {
FCriticalSection StoreLock;
FString Folder() { FString Phase; return FPaths::ProjectSavedDir() / (FParse::Value(FCommandLine::Get(),TEXT("AtlasCheck="),Phase)?TEXT("Automation/Atlas"):TEXT("Atlas")); }
FString Read(const FString& Path) {
    if (!IFileManager::Get().FileExists(*Path)) return TEXT("");
    FString Data;
    if (!FFileHelper::LoadFileToString(Data,*Path) || Data.IsEmpty()) return TEXT("!read-error");
    return Data;
}
FString Write(const FString& Name, const FString& Data) {
    TSharedPtr<FJsonObject> Json;
    if (Data.Len()>16000000 || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Data),Json) || !Json.IsValid())
        return TEXT("Недопустимый документ");
    const FString Dest=Folder()/Name;
    const FString Temp=Dest+FGuid::NewGuid().ToString()+TEXT(".tmp");
    if (!IFileManager::Get().MakeDirectory(*Folder(),true) ||
        !FFileHelper::SaveStringToFile(Data,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) ||
        !IFileManager::Get().Move(*Dest,*Temp,true,false,false,true)) {
        IFileManager::Get().Delete(*Temp);
        return TEXT("Ошибка записи");
    }
    return TEXT("");
}
}
FString UAtlasStore::ReadCatalog() {
    FScopeLock Lock(&StoreLock);
    return Read(Folder()/TEXT("catalog.json"));
}
FString UAtlasStore::SaveCatalog(const FString& Previous, const FString& Payload) {
    FScopeLock Lock(&StoreLock);
    if (Read(Folder()/TEXT("catalog.json"))!=Previous) return TEXT("Каталог изменён. Откройте карту заново.");
    return Write(TEXT("catalog.json"),Payload);
}
FString UAtlasStore::SaveReport(const FString& Payload) {
    const FString Name=TEXT("report-")+FGuid::NewGuid().ToString()+TEXT(".json");
    const FString Error=Write(Name,Payload);
    return Error.IsEmpty()?FPaths::ConvertRelativePathToFull(Folder()/Name):Error;
}
