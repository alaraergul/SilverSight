#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SilverPalaceBuilder.generated.h"

// Sahnede uretilen her kanitin AI tarafindan okunacak meta-verisi
USTRUCT(BlueprintType)
struct FPalaceEvidenceData
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FString EvidenceID;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FString Category; // "Forensic", "Cipher", "Artifact"

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float AnomalyLevel = 0.0f; // 0.0 - 1.0 arasi anomali
};

UCLASS()
class SILVERSIGHT_API ASilverPalaceBuilder : public AActor
{
    GENERATED_BODY()
    
public:
    ASilverPalaceBuilder();

protected:
    virtual void BeginPlay() override;

public:
    // AI Tarayicinin okuyabilmesi icin uretilen kanitlarin haritasi
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SilverPalace")
    TMap<FString, FPalaceEvidenceData> EvidenceRegistry;

    UFUNCTION(BlueprintCallable, Category = "SilverPalace")
    void BuildGothicHall();

private:
    UPROPERTY()
    class USceneComponent* Root;

    class UStaticMeshComponent* SpawnBlock(const FString& Name, const FVector& Location, const FVector& Scale, const FLinearColor& Color);
    void SpawnEvidence(const FString& Name, const FString& Category, float Anomaly, const FVector& Location, const FVector& Scale);
    void SpawnGothicLight(const FString& Name, const FVector& Location, const FLinearColor& Color, float Intensity, float Radius);
};
