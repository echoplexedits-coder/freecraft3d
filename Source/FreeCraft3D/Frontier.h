#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/SaveGame.h"
#include "Terrain.h"
#include "Wildlife.h"
#include "Frontier.generated.h"

UCLASS()
class UFrontierSave : public USaveGame
{
    GENERATED_BODY()
  public:
    UPROPERTY() int32 Seed = 731;
    UPROPERTY() FVector Position = FVector(50, 50, 3300);
    UPROPERTY() FRotator Aim = FRotator::ZeroRotator;
    UPROPERTY() TMap<FIntVector, uint8> Changes;
    UPROPERTY() TArray<int32> Items;
    UPROPERTY() float Hour = 8;
    UPROPERTY() float Health = 100;
    UPROPERTY() float Hunger = 100;
    UPROPERTY() float Breath = 100;
    UPROPERTY() int32 Pick = 0;
    UPROPERTY() int32 Durability = 0;
    UPROPERTY() int32 Mode = 0;
};

UCLASS()
class AFrontierMode : public AGameModeBase
{
    GENERATED_BODY()
  public:
    AFrontierMode();
    virtual void InitGame(const FString &MapName, const FString &Options, FString &Error) override;
    virtual void BeginPlay() override;
    virtual void Tick(float Delta) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY() TObjectPtr<UFrontierSave> Data;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly) int32 Width = 16;
    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite) int32 Radius = 4;
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> Palette;
    UPROPERTY() TObjectPtr<class ADirectionalLight> Sun;
    UPROPERTY() TObjectPtr<class AExponentialHeightFog> Mist;
    UFUNCTION(BlueprintCallable) bool SaveWorld();
    UPROPERTY() TObjectPtr<class UStaticMesh> RabbitCube;
    UPROPERTY() TArray<TObjectPtr<class UInstancedStaticMeshComponent>> Fur;
    fc::Rabbit Rabbits[6];
    void UpdateWildlife(float Delta, FVector Location);
    void Edit(FIntVector P, uint8 Block);
    void Apply(FIntPoint Key, const std::vector<fc::Face> &Faces);
    // Runtime index only. The flat save format remains compatible with earlier worlds.
    TMap<FIntPoint, TArray<FIntVector>> EditBuckets;
    FIntPoint BucketFor(FIntVector P) const;
    TMap<FIntPoint, AActor *> Chunks;
    TSet<FIntPoint> Pending, Dirty;
    FIntPoint Center = FIntPoint::ZeroValue;
    FString Slot;
    bool Menu = true;
    int32 Choice = 0, NewMode = 0, NewSeed = 9;
    bool Ready = false, Started = false, Writable = true;
    float SaveClock = 0, Rain = 0;
};

UCLASS(Blueprintable)
class ARanger : public ACharacter
{
    GENERATED_BODY()
  public:
    ARanger();
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<class USpringArmComponent> Boom;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<class UCameraComponent> Eye;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Sensitivity = 1;
    UFUNCTION(BlueprintImplementableEvent) void BlockChanged(FVector Location, int32 MaterialIndex, bool Placed);
    virtual void SetupPlayerInputComponent(UInputComponent *Input) override;
    virtual void Tick(float Delta) override;
    virtual void Landed(const FHitResult &Hit) override;
    void PauseGame();
    void Forward(float Amount);
    void Strafe(float Amount);
    void Turn(float Amount);
    void Look(float Amount);
    void Interact(bool Place);
    void NotifyPlayer(FString Message);
    float Energy = 100, Until = 0;
    FString Notice;
    int32 Selected = 0;
    bool Submerged = false, Exposed = false;
    float ShelterCheck = 0;
    bool Bag = false, Third = false, Flying = false, Swimming = false;
};

UCLASS()
class AFrontierHUD : public AHUD
{
    GENERATED_BODY()
  public:
    virtual void DrawHUD() override;
};
