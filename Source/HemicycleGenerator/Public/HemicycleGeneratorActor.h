#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HemicycleGeneratorActor.generated.h"

class USceneComponent;
class UStaticMeshComponent;

USTRUCT(BlueprintType)
struct HEMICYCLEGENERATOR_API FHemicycleRow
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hemicycle", meta = (ClampMin = "0"))
    int32 SeatCount = 30;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hemicycle", meta = (ClampMin = "0.0"))
    float Radius = 350.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hemicycle")
    float Height = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hemicycle")
    float AngularOffset = 0.0f;
};

USTRUCT(BlueprintType)
struct HEMICYCLEGENERATOR_API FHemicycleGroup
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Group")
    FName GroupName = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Group", meta = (ClampMin = "0"))
    int32 SeatCount = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Group")
    FVector Scale = FVector(1.0f, 1.0f, 1.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Group")
    FRotator RotationOffset = FRotator(0.0f, 90.0f, 0.0f);
};

USTRUCT(BlueprintType)
struct HEMICYCLEGENERATOR_API FHemicycleGeneratedSeat
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Seat")
    int32 GlobalIndex = INDEX_NONE;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Seat")
    int32 RowIndex = INDEX_NONE;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Seat")
    int32 SeatIndexInRow = INDEX_NONE;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Seat")
    int32 GroupIndex = INDEX_NONE;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Seat")
    FName GroupName = NAME_None;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Seat")
    TObjectPtr<UStaticMeshComponent> MeshComponent = nullptr;
};

UCLASS(Blueprintable)
class HEMICYCLEGENERATOR_API AHemicycleGeneratorActor : public AActor
{
    GENERATED_BODY()

public:
    AHemicycleGeneratorActor();

    virtual void OnConstruction(const FTransform& Transform) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hemicycle")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hemicycle|Layout")
    float StartAngle = -82.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hemicycle|Layout")
    float EndAngle = 82.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hemicycle|Layout")
    float RadialRowBias = 0.10f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hemicycle|Layout")
    TArray<FHemicycleRow> Rows;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hemicycle|Groups")
    TArray<FHemicycleGroup> Groups;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hemicycle|Generation")
    bool bAutoGenerateInConstructionScript = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hemicycle|Generation")
    bool bEnableCollision = false;

    // The 395 individual StaticMeshComponents, directly accessible in Blueprint.
    // The plugin does not assign any Static Mesh or Material.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hemicycle|Generated")
    TArray<TObjectPtr<UStaticMeshComponent>> GeneratedSeatMeshes;

    // Same seats with row/group/index metadata.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hemicycle|Generated")
    TArray<FHemicycleGeneratedSeat> GeneratedSeats;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hemicycle|Generated")
    int32 GeneratedSeatCount = 0;

    UFUNCTION(BlueprintCallable, CallInEditor, Category = "Hemicycle")
    void GenerateHemicycle();

    UFUNCTION(BlueprintCallable, CallInEditor, Category = "Hemicycle")
    void ClearHemicycle();

    // Restores ten complete, aligned rows totaling exactly 395 seats.
    UFUNCTION(BlueprintCallable, CallInEditor, Category = "Hemicycle")
    void ResetRowsToAligned395();

    UFUNCTION(BlueprintPure, Category = "Hemicycle")
    int32 GetRowSeatTotal() const;

    UFUNCTION(BlueprintPure, Category = "Hemicycle")
    int32 GetGroupSeatTotal() const;

    // Returns one component at the requested index.
    UFUNCTION(BlueprintPure, Category = "Hemicycle|Generated")
    UStaticMeshComponent* GetGeneratedSeatMesh(int32 SeatIndex) const;

    // Returns the complete array of generated seat components.
    UFUNCTION(BlueprintPure, Category = "Hemicycle|Generated", meta = (DisplayName = "Get All Generated Seat Meshes"))
    TArray<UStaticMeshComponent*> GetAllGeneratedSeatMeshes() const;

    // Called once for every generated component. Implement this event in the child Blueprint
    // to assign a mesh, materials, custom data, tags, visibility, etc.
    UFUNCTION(BlueprintImplementableEvent, Category = "Hemicycle|Generated")
    void OnSeatGenerated(UStaticMeshComponent* SeatMeshComponent, int32 GlobalIndex,
        int32 RowIndex, int32 SeatIndexInRow, int32 GroupIndex, FName GroupName);

private:
    void DestroyGeneratedComponents();
};
