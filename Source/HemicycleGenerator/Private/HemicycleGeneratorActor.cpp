#include "HemicycleGeneratorActor.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"

namespace HemicycleGeneratorPrivate
{
    struct FSeatBuildData
    {
        FTransform Transform = FTransform::Identity;
        float SortScore = 0.0f;
        int32 RowIndex = INDEX_NONE;
        int32 SeatIndexInRow = INDEX_NONE;
    };
}

AHemicycleGeneratorActor::AHemicycleGeneratorActor()
{
    PrimaryActorTick.bCanEverTick = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(SceneRoot);

    const int32 DefaultCounts[] = {26, 29, 32, 35, 38, 41, 44, 47, 50, 53};
    Rows.Reserve(UE_ARRAY_COUNT(DefaultCounts));

    for (int32 RowIndex = 0; RowIndex < UE_ARRAY_COUNT(DefaultCounts); ++RowIndex)
    {
        FHemicycleRow Row;
        Row.SeatCount = DefaultCounts[RowIndex];
        Row.Radius = 340.0f + static_cast<float>(RowIndex) * 45.0f;
        Row.Height = static_cast<float>(RowIndex) * 8.0f;
        Row.AngularOffset = (RowIndex % 2 == 0) ? 0.0f : 0.35f;
        Rows.Add(Row);
    }

    const int32 DefaultGroupCounts[] = {102, 28, 78, 72, 63, 52};
    Groups.Reserve(UE_ARRAY_COUNT(DefaultGroupCounts));

    for (int32 GroupIndex = 0; GroupIndex < UE_ARRAY_COUNT(DefaultGroupCounts); ++GroupIndex)
    {
        FHemicycleGroup Group;
        Group.GroupName = FName(*FString::Printf(TEXT("Group_%02d"), GroupIndex + 1));
        Group.SeatCount = DefaultGroupCounts[GroupIndex];
        Groups.Add(Group);
    }
}

void AHemicycleGeneratorActor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);

    if (bAutoGenerateInConstructionScript)
    {
        GenerateHemicycle();
    }
}

int32 AHemicycleGeneratorActor::GetRowSeatTotal() const
{
    int32 Total = 0;
    for (const FHemicycleRow& Row : Rows)
    {
        Total += FMath::Max(0, Row.SeatCount);
    }
    return Total;
}

int32 AHemicycleGeneratorActor::GetGroupSeatTotal() const
{
    int32 Total = 0;
    for (const FHemicycleGroup& Group : Groups)
    {
        Total += FMath::Max(0, Group.SeatCount);
    }
    return Total;
}

UStaticMeshComponent* AHemicycleGeneratorActor::GetGeneratedSeatMesh(const int32 SeatIndex) const
{
    return GeneratedSeatMeshes.IsValidIndex(SeatIndex) ? GeneratedSeatMeshes[SeatIndex] : nullptr;
}

TArray<UStaticMeshComponent*> AHemicycleGeneratorActor::GetAllGeneratedSeatMeshes() const
{
    TArray<UStaticMeshComponent*> Result;
    Result.Reserve(GeneratedSeatMeshes.Num());

    for (UStaticMeshComponent* Component : GeneratedSeatMeshes)
    {
        Result.Add(Component);
    }

    return Result;
}

void AHemicycleGeneratorActor::DestroyGeneratedComponents()
{
    for (UStaticMeshComponent* Component : GeneratedSeatMeshes)
    {
        if (IsValid(Component))
        {
            Component->DestroyComponent();
        }
    }

    GeneratedSeatMeshes.Reset();
    GeneratedSeats.Reset();
}

void AHemicycleGeneratorActor::ClearHemicycle()
{
    DestroyGeneratedComponents();
    GeneratedSeatCount = 0;
}

void AHemicycleGeneratorActor::ResetRowsToAligned395()
{
    Rows.Reset();

    // Ten complete concentric rows. Counts increase with radius and total exactly 395.
    const int32 AlignedCounts[] = {26, 29, 32, 35, 38, 41, 44, 47, 50, 53};
    Rows.Reserve(UE_ARRAY_COUNT(AlignedCounts));

    for (int32 RowIndex = 0; RowIndex < UE_ARRAY_COUNT(AlignedCounts); ++RowIndex)
    {
        FHemicycleRow Row;
        Row.SeatCount = AlignedCounts[RowIndex];
        Row.Radius = 340.0f + static_cast<float>(RowIndex) * 45.0f;
        Row.Height = static_cast<float>(RowIndex) * 8.0f;
        Row.AngularOffset = 0.0f;
        Rows.Add(Row);
    }

    GenerateHemicycle();
}

void AHemicycleGeneratorActor::GenerateHemicycle()
{
    using namespace HemicycleGeneratorPrivate;

    ClearHemicycle();

    if (Rows.IsEmpty() || Groups.IsEmpty())
    {
        return;
    }

    TArray<FSeatBuildData> Seats;
    Seats.Reserve(GetRowSeatTotal());

    const int32 LastRowIndex = FMath::Max(1, Rows.Num() - 1);

    for (int32 RowIndex = 0; RowIndex < Rows.Num(); ++RowIndex)
    {
        const FHemicycleRow& Row = Rows[RowIndex];
        const int32 SeatCount = FMath::Max(0, Row.SeatCount);

        if (SeatCount == 0)
        {
            continue;
        }

        const float Step = (EndAngle - StartAngle) / static_cast<float>(SeatCount);
        const float NormalizedRow = static_cast<float>(RowIndex) / static_cast<float>(LastRowIndex);

        for (int32 SeatIndex = 0; SeatIndex < SeatCount; ++SeatIndex)
        {
            const float Angle = StartAngle
                + (static_cast<float>(SeatIndex) + 0.5f) * Step
                + Row.AngularOffset;

            const float AngleRadians = FMath::DegreesToRadians(Angle);
            const FVector Location(
                FMath::Cos(AngleRadians) * Row.Radius,
                FMath::Sin(AngleRadians) * Row.Radius,
                Row.Height);

            FSeatBuildData Seat;
            Seat.Transform.SetLocation(Location);
            Seat.SortScore = Angle + NormalizedRow * RadialRowBias * 100.0f;
            Seat.RowIndex = RowIndex;
            Seat.SeatIndexInRow = SeatIndex;
            Seats.Add(Seat);
        }
    }

    Seats.Sort([](const FSeatBuildData& A, const FSeatBuildData& B)
    {
        return A.SortScore < B.SortScore;
    });

    GeneratedSeatMeshes.Reserve(Seats.Num());
    GeneratedSeats.Reserve(Seats.Num());

    int32 CurrentGroupIndex = 0;
    int32 RemainingInCurrentGroup = FMath::Max(0, Groups[0].SeatCount);

    for (int32 GlobalIndex = 0; GlobalIndex < Seats.Num(); ++GlobalIndex)
    {
        const FSeatBuildData& Seat = Seats[GlobalIndex];

        while (CurrentGroupIndex < Groups.Num() - 1 && RemainingInCurrentGroup <= 0)
        {
            ++CurrentGroupIndex;
            RemainingInCurrentGroup = FMath::Max(0, Groups[CurrentGroupIndex].SeatCount);
        }

        if (!Groups.IsValidIndex(CurrentGroupIndex))
        {
            break;
        }

        const FHemicycleGroup& Group = Groups[CurrentGroupIndex];
        const FName ComponentName(*FString::Printf(TEXT("GeneratedSeat_%03d"), GlobalIndex));

        UStaticMeshComponent* Component =
            NewObject<UStaticMeshComponent>(this, ComponentName, RF_Transactional);

        if (Component == nullptr)
        {
            continue;
        }

        Component->SetupAttachment(SceneRoot);
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetCollisionEnabled(
            bEnableCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
        Component->SetGenerateOverlapEvents(false);

        FTransform FinalTransform = Seat.Transform;
        const FVector Location = FinalTransform.GetLocation();
        const float Angle = FMath::RadiansToDegrees(FMath::Atan2(Location.Y, Location.X));

        FinalTransform.SetRotation(
            FRotator(
                Group.RotationOffset.Pitch,
                Angle + Group.RotationOffset.Yaw,
                Group.RotationOffset.Roll).Quaternion());
        FinalTransform.SetScale3D(Group.Scale);

        Component->SetRelativeTransform(FinalTransform);
        Component->ComponentTags.Add(FName(*FString::Printf(TEXT("Seat_%03d"), GlobalIndex)));
        Component->ComponentTags.Add(Group.GroupName);

        AddInstanceComponent(Component);
        Component->RegisterComponent();

        GeneratedSeatMeshes.Add(Component);

        FHemicycleGeneratedSeat GeneratedSeat;
        GeneratedSeat.GlobalIndex = GlobalIndex;
        GeneratedSeat.RowIndex = Seat.RowIndex;
        GeneratedSeat.SeatIndexInRow = Seat.SeatIndexInRow;
        GeneratedSeat.GroupIndex = CurrentGroupIndex;
        GeneratedSeat.GroupName = Group.GroupName;
        GeneratedSeat.MeshComponent = Component;
        GeneratedSeats.Add(GeneratedSeat);

        OnSeatGenerated(Component, GlobalIndex, Seat.RowIndex, Seat.SeatIndexInRow,
            CurrentGroupIndex, Group.GroupName);

        ++GeneratedSeatCount;

        if (RemainingInCurrentGroup > 0)
        {
            --RemainingInCurrentGroup;
        }
    }
}
