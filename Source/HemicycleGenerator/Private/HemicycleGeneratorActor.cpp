#include "HemicycleGeneratorActor.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/Csv/CsvParser.h"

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

void AHemicycleGeneratorActor::ReloadGroupsFile()
{
    FString Path = GroupsFile.FilePath;
    if (FPaths::IsRelative(Path))
    {
        Path = FPaths::Combine(FPaths::ProjectDir(), Path);
    }
    FString CSV;
    if (!FPaths::GetExtension(Path).Equals(TEXT("csv"), ESearchCase::IgnoreCase)
        || !FFileHelper::LoadFileToString(CSV, *Path))
    {
        ImportStatus = TEXT("Cannot read CSV / Lecture CSV impossible");
        return;
    }
    ApplyGroupsCSV(CSV);
}

bool AHemicycleGeneratorActor::ApplyGroupsCSV(const FString& CSV)
{
    auto Reject = [this](const FString& Reason)
    {
        ImportStatus = Reason;
        return false;
    };
    FString Text = CSV.TrimStartAndEnd();
    Text.RemoveFromStart(TEXT("\uFEFF"));
    // Choose the delimiter from the header. Preserve punctuation inside quoted fields.
    if (Text.StartsWith(TEXT("Group;Seats"), ESearchCase::IgnoreCase))
    {
        bool bQuoted = false;
        for (int32 I = 0; I < Text.Len(); ++I)
        {
            if (Text[I] == '"') { bQuoted = !bQuoted; }
            else if (!bQuoted && Text[I] == ';') { Text[I] = ','; }
            else if (!bQuoted && Text[I] == ',') { return Reject(TEXT("Mixed delimiters / Separateurs mixtes")); }
        }
        if (bQuoted) { return Reject(TEXT("Unclosed quote / Guillemets ouverts")); }
    }
    const FCsvParser Parser(MoveTemp(Text));
    const auto& Data = Parser.GetRows();
    if (Data.Num() < 2 || Data[0].Num() != 2
        || !FString(Data[0][0]).TrimStartAndEnd().Equals(TEXT("Group"), ESearchCase::IgnoreCase)
        || !FString(Data[0][1]).TrimStartAndEnd().Equals(TEXT("Seats"), ESearchCase::IgnoreCase))
    {
        return Reject(TEXT("Expected / Attendu: Group,Seats"));
    }
    const int32 Capacity = GetRowSeatTotal();
    int32 Remaining = Capacity;
    TArray<FHemicycleGroup> Next;
    TSet<FName> Names;
    for (int32 I = 1; I < Data.Num(); ++I)
    {
        const auto& Cells = Data[I];
        const FString Error = FString::Printf(TEXT("Invalid group or count / Groupe ou nombre invalide: %d"), I + 1);
        if (Cells.Num() != 2) { return Reject(Error); }
        const FString Label = FString(Cells[0]).TrimStartAndEnd();
        const FString Value = FString(Cells[1]).TrimStartAndEnd();
        if (Label.IsEmpty() || Label.Len() > 128 || Value.IsEmpty()) { return Reject(Error); }
        int64 Count = 0;
        for (TCHAR Digit : Value)
        {
            if (Digit < '0' || Digit > '9') { return Reject(Error); }
            Count = Count * 10 + (Digit - '0');
            if (Count > Remaining) { return Reject(Error); }
        }
        const FName Name(*Label);
        if (Name.IsNone() || Names.Contains(Name)) { return Reject(Error); }
        Names.Add(Name);
        FHemicycleGroup Group;
        for (const FHemicycleGroup& Existing : Groups)
        {
            if (Existing.GroupName == Name) { Group = Existing; break; }
        }
        Group.GroupName = Name;
        Group.SeatCount = static_cast<int32>(Count);
        Remaining -= Group.SeatCount;
        Next.Add(Group);
    }
    if (Remaining != 0 || Capacity <= 0)
    {
        return Reject(FString::Printf(TEXT("Expected total / Total attendu: %d"), Capacity));
    }
    Modify();
    Groups = MoveTemp(Next);
    GenerateHemicycle();
    ImportStatus = FString::Printf(TEXT("OK: %d"), GeneratedSeatCount);
    return true;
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

    Seats.StableSort([this](const FSeatBuildData& A, const FSeatBuildData& B)
    {
        if (Distribution == EHemicycleOrder::AngularLegacy)
        {
            return bReverseSeats ? A.SortScore > B.SortScore : A.SortScore < B.SortScore;
        }
        if (A.RowIndex != B.RowIndex)
        {
            return Distribution == EHemicycleOrder::InnerToOuter
                ? A.RowIndex < B.RowIndex : A.RowIndex > B.RowIndex;
        }
        return bReverseSeats ? A.SeatIndexInRow > B.SeatIndexInRow : A.SeatIndexInRow < B.SeatIndexInRow;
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
        if (SeatMesh)
        {
            Component->SetStaticMesh(SeatMesh.Get());
        }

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
