#include "Frontier.h"
#include "Modules/ModuleManager.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/Controller.h"
#include "Async/Async.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, FreeCraft3D, "FreeCraft3D");

AFrontierMode::AFrontierMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
    DefaultPawnClass = ARanger::StaticClass();
    HUDClass = AFrontierHUD::StaticClass();
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Base(
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    Palette.Add(Base.Object);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    RabbitCube = Cube.Object;
}
void AFrontierMode::InitGame(const FString &MapName, const FString &Options, FString &Error)
{
    Super::InitGame(MapName, Options, Error);
    Width = FMath::Clamp(Width, 8, 32);
    Slot = UGameplayStatics::ParseOption(Options, TEXT("World"));
    Menu = Slot.IsEmpty();
    if (Slot.IsEmpty() || Slot.Len() > 40 || Slot.Contains(TEXT("/")) || Slot.Contains(TEXT("\\")) ||
        Slot.Contains(TEXT("..")))
        Slot = TEXT("Highlands");
    if (UGameplayStatics::DoesSaveGameExist(Slot, 0))
    {
        Data = Cast<UFrontierSave>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
        Writable = Data && Data->Items.Num() == fc::Count;
    }
    if (!Data || !Writable)
    {
        Data = NewObject<UFrontierSave>(this);
        Data->Items.SetNumZeroed(fc::Count);
        Data->Seed = UGameplayStatics::GetIntOption(Options, TEXT("Seed"), 9);
        Data->Mode = FMath::Clamp(UGameplayStatics::GetIntOption(Options, TEXT("Mode"), 0), 0, 2);
    }
    for (const auto &Pair : Data->Changes)
        EditBuckets.FindOrAdd(BucketFor(Pair.Key)).Add(Pair.Key);
    if (auto *BP = LoadClass<ARanger>(nullptr, TEXT("/Game/Frontier/BP_Ranger.BP_Ranger_C")))
        DefaultPawnClass = BP;
    GetWorld()->SpawnActor<APlayerStart>(Data->Position, Data->Aim);
}
void AFrontierMode::BeginPlay()
{
    Super::BeginPlay();
    const FColor Colors[] = {FColor::Black,         FColor(110, 149, 67),  FColor(129, 83, 55),  FColor(115, 119, 123),
                             FColor(231, 202, 146), FColor(225, 242, 253), FColor(118, 77, 46),  FColor(46, 101, 63),
                             FColor(202, 111, 62),  FColor(69, 201, 194),  FColor(38, 119, 155), FColor(48, 45, 52)};
    auto *Land = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Frontier/M_Strata.M_Strata"));
    auto *Tide = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Frontier/M_Tide.M_Tide"));
    for (int i = 1; i < fc::Count; i++)
    {
        auto *Surface = i == fc::Water ? Tide : Land;
        auto *M = UMaterialInstanceDynamic::Create(Surface ? Surface : Palette[0].Get(), this);
        M->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(Colors[i]));
        Palette.Add(M);
    }
    if (RabbitCube)
    {
        auto *Habitat = GetWorld()->SpawnActor<AActor>();
        for (const FColor Color : {FColor(244,221,179),FColor(233,133,123),FColor(35,26,24)})
        {
            auto *Layer = NewObject<UInstancedStaticMeshComponent>(Habitat);
            if (!Habitat->GetRootComponent()) Habitat->SetRootComponent(Layer);
            else Layer->SetupAttachment(Habitat->GetRootComponent());
            Layer->SetMobility(EComponentMobility::Movable);
            Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Layer->SetCanEverAffectNavigation(false);
            Layer->SetStaticMesh(RabbitCube);
            auto *Mat=UMaterialInstanceDynamic::Create(Palette[0].Get(),this);
            Mat->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(Color));
            Layer->SetMaterial(0,Mat);
            Layer->RegisterComponent();
            Fur.Add(Layer);
        }
    }
    auto *Sky = GetWorld()->SpawnActor<AActor>();
    auto *Atmos = NewObject<USkyAtmosphereComponent>(Sky);
    Sky->SetRootComponent(Atmos);
    Atmos->RegisterComponent();
    Sun = GetWorld()->SpawnActor<ADirectionalLight>();
    auto *Light = CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetAtmosphereSunLight(true);
    auto *Fill = GetWorld()->SpawnActor<ASkyLight>()->GetLightComponent();
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SetRealTimeCapture(true);
    Mist = GetWorld()->SpawnActor<AExponentialHeightFog>();
    Mist->GetComponent()->SetMobility(EComponentMobility::Movable);
}
bool AFrontierMode::SaveWorld()
{
    auto *P = Cast<ARanger>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!P || !Ready || !Writable || Menu)
        return false;
    Data->Position = P->GetActorLocation();
    Data->Aim = P->GetControlRotation();
    bool Ok = UGameplayStatics::SaveGameToSlot(Data, Slot, 0);
    P->NotifyPlayer(Ok ? TEXT("World saved") : TEXT("Save failed"));
    SaveClock = 0;
    return Ok;
}
void AFrontierMode::EndPlay(const EEndPlayReason::Type Reason)
{
    SaveWorld();
    Super::EndPlay(Reason);
}
FIntPoint AFrontierMode::BucketFor(FIntVector P) const
{
    return FIntPoint(fc::chunk(P.X, Width), fc::chunk(P.Y, Width));
}
void AFrontierMode::Edit(FIntVector P, uint8 Block)
{
    if (!Data->Changes.Contains(P))
        EditBuckets.FindOrAdd(BucketFor(P)).Add(P);
    Data->Changes.Add(P, Block);
    for (auto &D : fc::Dir)
        Dirty.Add(FIntPoint(fc::chunk(P.X + D[0], Width), fc::chunk(P.Y + D[1], Width)));
}
void AFrontierMode::Tick(float Delta)
{
    Super::Tick(Delta);
    auto *P = Cast<ARanger>(UGameplayStatics::GetPlayerPawn(this, 0));
    if (!P || !Sun)
        return;
    if (Menu)
    {
        P->SetActorLocation(FVector(-700, -800, 4100));
        if (P->GetController())
            P->GetController()->SetControlRotation(FRotator(-19, 42 + GetWorld()->GetTimeSeconds() * 3, 0));
    }
    if (!Started)
    {
        Started = true;
        P->GetCharacterMovement()->DisableMovement();
        if (P->GetController())
            P->GetController()->SetControlRotation(Data->Aim);
        if (!Writable)
            P->NotifyPlayer(TEXT("Load failed - saving disabled"));
    }
    Data->Hour = FMath::Fmod(Data->Hour + Delta / 50.f, 24.f);
    float Angle = (Data->Hour - 6) * 15;
    float Day = FMath::Max(0.f, FMath::Sin(FMath::DegreesToRadians(Angle)));
    // Use world time so rain resumes at the same intensity after loading a save.
    const float Phase = Data->Hour * (PI / 3.f) + (Data->Seed % 97) * .37f;
    Rain = FMath::SmoothStep(.48f, .94f, FMath::Sin(Phase));
    Sun->SetActorRotation(FRotator(-Angle, 32, 0));
    Sun->GetLightComponent()->SetIntensity(12 * Day * (1.f - .65f * Rain) + .05f);
    Sun->GetLightComponent()->SetLightColor(FLinearColor(1, .54f + .44f * Day, .33f + .63f * Day));
    Mist->GetComponent()->SetFogDensity(.015f + .025f * (1 - Day) + .055f * Rain);
    if (Ready && !Menu && (SaveClock += Delta) > 60 && Writable)
        SaveWorld();
    if (Ready) UpdateWildlife(Delta, P->GetActorLocation());
    Radius = FMath::Clamp(Radius, 2, 10);
    FVector L = P->GetActorLocation() / (100. * Width);
    Center = FIntPoint(FMath::FloorToInt(L.X), FMath::FloorToInt(L.Y));
    for (auto It = Chunks.CreateIterator(); It; ++It)
    {
        auto Diff = It.Key() - Center;
        if (FMath::Max(FMath::Abs(Diff.X), FMath::Abs(Diff.Y)) > Radius + 1)
        {
            It.Value()->Destroy();
            It.RemoveCurrent();
        }
    }
    if (!Ready && !Menu && Chunks.Contains(Center))
    {
        Ready = true;
        P->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    }
    for (int r = 0; r <= Radius; r++)
        for (int i = -r; i <= r; i++)
            for (int j = -r; j <= r; j++)
            {
                if (Pending.Num() >= 3)
                    return;
                if (FMath::Max(FMath::Abs(i), FMath::Abs(j)) != r)
                    continue;
                FIntPoint Key = Center + FIntPoint(i, j);
                if (Pending.Contains(Key) || (Chunks.Contains(Key) && !Dirty.Contains(Key)))
                    continue;
                Dirty.Remove(Key);
                Pending.Add(Key);
                int X = Key.X * Width, Y = Key.Y * Width;
                std::vector<fc::Edit> Snapshot;
                // Include the one-cell halo so adjacent chunks agree on exposed faces.
                for (int dx = -1; dx <= 1; ++dx)
                    for (int dy = -1; dy <= 1; ++dy)
                        if (const auto *Bucket = EditBuckets.Find(Key + FIntPoint(dx, dy)))
                            for (const FIntVector &Cell : *Bucket)
                            {
                                const auto V = Cell - FIntVector(X, Y, 0);
                                if (V.X >= -1 && V.X <= Width && V.Y >= -1 && V.Y <= Width)
                                    Snapshot.push_back({V.X, V.Y, V.Z, Data->Changes.FindChecked(Cell)});
                            }
                TWeakObjectPtr<AFrontierMode> Weak(this);
                Async(EAsyncExecution::ThreadPool,
                      [Weak, Key, X, Y, N = Width, Seed = Data->Seed, Snapshot = std::move(Snapshot)]() {
                          auto Faces = fc::build(X, Y, N, Seed, Snapshot);
                          AsyncTask(ENamedThreads::GameThread, [Weak, Key, Faces = std::move(Faces)]() {
                              if (auto *Mode = Weak.Get())
                              {
                                  Mode->Pending.Remove(Key);
                                  if (!Mode->Dirty.Contains(Key))
                                      Mode->Apply(Key, Faces);
                              }
                          });
                      });
            }
}
void AFrontierMode::Apply(FIntPoint Key, const std::vector<fc::Face> &Faces)
{
    AActor *&Tile = Chunks.FindOrAdd(Key);
    if (!Tile)
    {
        Tile = GetWorld()->SpawnActor<AActor>();
        auto *Root = NewObject<UProceduralMeshComponent>(Tile);
        Tile->SetRootComponent(Root);
        Root->SetCollisionProfileName(TEXT("BlockAll"));
        Root->RegisterComponent();
        Tile->SetActorLocation(FVector(Key.X, Key.Y, 0) * Width * 100);
    }
    auto *Mesh = CastChecked<UProceduralMeshComponent>(Tile->GetRootComponent());
    struct FBatch
    {
        TArray<FVector> V, Normals;
        TArray<int32> Indices;
        TArray<FVector2D> UV;
    };
    FBatch Batches[fc::Count];
    for (auto F : Faces)
    {
        auto &B = Batches[F.block];
        auto &D = fc::Dir[F.side];
        FVector Normal(D[0], D[1], D[2]);
        FVector U = D[2] ? FVector::ForwardVector : FVector::UpVector;
        FVector V = FVector::CrossProduct(Normal, U);
        FVector C = FVector(F.x, F.y, F.z) * 100 + FVector(50) + Normal * 50;
        int32 I = B.V.Num();
        B.V.Append({C - (U + V) * 50, C + (U - V) * 50, C + (U + V) * 50, C + (V - U) * 50});
        B.Indices.Append({I, I + 2, I + 1, I, I + 3, I + 2});
        B.UV.Append({FVector2D(0, 0), FVector2D(1, 0), FVector2D(1, 1), FVector2D(0, 1)});
        for (int k = 0; k < 4; k++)
            B.Normals.Add(Normal);
    }
    Mesh->ClearAllMeshSections();
    for (int i = 1; i < fc::Count; i++)
    {
        auto &B = Batches[i];
        if (!B.V.Num())
            continue;
        Mesh->CreateMeshSection(i, B.V, B.Indices, B.Normals, B.UV, TArray<FColor>(), TArray<FProcMeshTangent>(),
                                i != fc::Water);
        Mesh->SetMaterial(i, Palette[i]);
    }
}

void AFrontierMode::UpdateWildlife(float Delta, FVector Location)
{
    if (Fur.Num()!=3) return;
    auto Surface = [this](float X,float Y) -> float {
        const FVector Top(X*100,Y*100,fc::Height*100);
        FHitResult Hit;
        if (!GetWorld()->LineTraceSingleByChannel(Hit,Top,FVector(Top.X,Top.Y,0),ECC_Visibility,
            FCollisionQueryParams(NAME_None,true,UGameplayStatics::GetPlayerPawn(this,0)))) return -1;
        if (Hit.ImpactPoint.Z < (fc::Sea+1)*100 || !Cast<UProceduralMeshComponent>(Hit.GetComponent())) return -1;
        if (Hit.ImpactPoint.Z > (fc::ground(FMath::FloorToInt(X),FMath::FloorToInt(Y),Data->Seed)+1)*100+1) return -1;
        return Hit.ImpactPoint.Z/100;
    };
    int32 Counts[3]={};
    for (int32 Index=0;Index<6;Index++)
    {
        auto &B=Rabbits[Index];
        fc::updateRabbit(B,Index,Data->Seed,Delta,Location.X/100,Location.Y/100,Surface);
        if (!B.active) continue;
        FQuat Rotation(FVector::UpVector,B.heading);
        for(const auto &Part:fc::Parts)
        {
            auto *Layer=Fur[Part.tint].Get();
            const FVector Pos=FVector(B.px(),B.py(),B.pz())+Rotation.RotateVector(FVector(Part.x,Part.y,Part.z));
            const FTransform Pose(Rotation,Pos*100,FVector(Part.w,Part.d,Part.h));
            int32 Id=Counts[Part.tint]++;
            if (Id>=Layer->GetInstanceCount()) Layer->AddInstance(Pose);
            else Layer->UpdateInstanceTransform(Id,Pose,false,false,true);
        }
    }
    for(int32 i=0;i<3;i++)
    {
        auto *Layer=Fur[i].Get();
        while(Layer->GetInstanceCount()>Counts[i]) Layer->RemoveInstance(Layer->GetInstanceCount()-1);
        Layer->MarkRenderStateDirty();
    }
}
