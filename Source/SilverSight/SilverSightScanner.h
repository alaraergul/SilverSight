#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SilverSightScanner.generated.h"

// AI Algilama Modu (Silver Palace / Neural Constellation)
UENUM(BlueprintType)
enum class EScanMode : uint8
{
    PassiveRadar    UMETA(DisplayName = "Pasif Radar (360°)"),
    FocusedLens     UMETA(DisplayName = "Odakli Vision Lens (Konik)"),
    SpatialMapping  UMETA(DisplayName = "Uzamsal Haritalama (Coklu Lazer)")
};

// Tespit Edilen Nesne Icin Telemetri Paketi
USTRUCT(BlueprintType)
struct FDetectedEvidence
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    FString ActorName;

    UPROPERTY(BlueprintReadOnly)
    float DistanceMeters = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    float ConfidenceScore = 0.0f;

    UPROPERTY(BlueprintReadOnly)
    FVector ImpactLocation = FVector::ZeroVector;
};

UCLASS()
class SILVERSIGHT_API ASilverSightScanner : public AActor
{
    GENERATED_BODY()
    
public:
    ASilverSightScanner();

protected:
    virtual void BeginPlay() override;

public:
    virtual void Tick(float DeltaTime) override;

    // Aktif tarama modu
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SilverSight AI")
    EScanMode CurrentMode = EScanMode::SpatialMapping;

    // Tarama menzili (cm)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SilverSight AI")
    float ScanRange = 2000.0f;

    // Coklu isin (LiDAR benzeri) sayisi
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SilverSight AI", meta = (ClampMin = "1", ClampMax = "24"))
    int32 MultiRayCount = 12;

    // Tarama hizi
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SilverSight AI")
    float ScanRotationSpeed = 60.0f;

    // Tespit edilen son kanitlar / objeler
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SilverSight AI")
    TArray<FDetectedEvidence> DetectedTargets;

    // Mod degistirme fonksiyonu (Blueprint veya klavyeden cagrilabilir)
    UFUNCTION(BlueprintCallable, Category = "SilverSight AI")
    void CycleScanMode();

private:
    float CurrentAngle = 0.0f;

    void ExecuteSpatialScan(float DeltaTime);
    float CalculateAIConfidence(float DistanceMeters, AActor* TargetActor) const;
};
