#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SilverSightScanner.generated.h"

UENUM(BlueprintType)
enum class EScanMode : uint8
{
    PassiveRadar    UMETA(DisplayName = "Pasif Radar (360°)"),
    FocusedLens     UMETA(DisplayName = "Odakli Vision Lens"),
    SpatialMapping  UMETA(DisplayName = "Uzamsal LiDAR (12 Isin)")
};

USTRUCT(BlueprintType)
struct FDetectedEvidence
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FString ActorName;
    UPROPERTY(BlueprintReadOnly) FString ComponentTag;
    UPROPERTY(BlueprintReadOnly) bool bIsEvidence = false;
    UPROPERTY(BlueprintReadOnly) float DistanceMeters = 0.0f;
    UPROPERTY(BlueprintReadOnly) float ConfidenceScore = 0.0f; // 0-100 AI Sigmoid skoru
    UPROPERTY(BlueprintReadOnly) FVector ImpactLocation = FVector::ZeroVector;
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

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SilverSight AI")
    EScanMode CurrentMode = EScanMode::SpatialMapping;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SilverSight AI")
    float ScanRange = 2200.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SilverSight AI", meta = (ClampMin = "1", ClampMax = "24"))
    int32 MultiRayCount = 12;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SilverSight AI")
    float ScanRotationSpeed = 55.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SilverSight AI")
    TArray<FDetectedEvidence> DetectedTargets;

    // Blueprint / Tus ile cagrilabilen fonksiyonlar
    UFUNCTION(BlueprintCallable, Category = "SilverSight AI")
    void CycleScanMode();

    UFUNCTION(BlueprintCallable, Category = "SilverSight AI")
    FString GetNeuralConstellationReport() const;

private:
    float CurrentAngle = 0.0f;
    int32 TotalEvidenceFound = 0;

    void ExecuteSpatialScan(float DeltaTime);
    float ComputeNeuralConfidence(float DistanceMeters, bool bIsEvidence, float AngleCosine) const;
};
