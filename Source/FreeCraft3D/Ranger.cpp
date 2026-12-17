#include "Frontier.h"
#include "Components/InputComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "ProceduralMeshComponent.h"
#include "Scalability.h"

static const TCHAR *Labels[] = {TEXT("Air"),  TEXT("Grass"), TEXT("Earth"),  TEXT("Stone"),  TEXT("Sand"),
                                TEXT("Snow"), TEXT("Wood"),  TEXT("Leaves"), TEXT("Copper"), TEXT("Crystal")};
ARanger::ARanger()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(34, 88);
    Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    Boom->SetupAttachment(GetCapsuleComponent());
    Boom->SetRelativeLocation(FVector(0, 0, 68));
    Boom->TargetArmLength = 0;
    Boom->ProbeSize = 14;
    Boom->bUsePawnControlRotation = true;
    Eye = CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    Eye->SetupAttachment(Boom, USpringArmComponent::SocketName);
    GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
    GetCharacterMovement()->JumpZVelocity = 535;
}
void ARanger::SetupPlayerInputComponent(UInputComponent *Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindKey(EKeys::Escape, IE_Pressed, this, &ARanger::PauseGame).bExecuteWhenPaused = true;
    Input->BindKey(EKeys::P, IE_Pressed, this, &ARanger::PauseGame).bExecuteWhenPaused = true;
    Input->BindAxis("Forward", this, &ARanger::Forward);
    Input->BindAxis("Strafe", this, &ARanger::Strafe);
    Input->BindAxis("Look", this, &ARanger::Look);
    Input->BindAxis("Turn", this, &ARanger::Turn);
}
void ARanger::PauseGame()
{
    auto *G = GetWorld()->GetAuthGameMode<AFrontierMode>();
    if (!G || !G->Ready)
        return;
    bool Paused = UGameplayStatics::IsGamePaused(this);
    if (!Paused)
        G->SaveWorld();
    UGameplayStatics::SetGamePaused(this, !Paused);
}
void ARanger::Forward(float Amount)
{
    AddMovementInput(GetActorForwardVector(), Amount);
}
void ARanger::Strafe(float Amount)
{
    AddMovementInput(GetActorRightVector(), Amount);
}
void ARanger::Look(float Amount)
{
    AddControllerPitchInput(Amount * Sensitivity);
}
void ARanger::Turn(float Amount)
{
    AddControllerYawInput(Amount * Sensitivity);
}
void ARanger::NotifyPlayer(FString Message)
{
    Notice = Message;
    Until = GetWorld()->GetTimeSeconds() + 3;
}
void ARanger::Interact(bool Place)
{
    auto *G = GetWorld()->GetAuthGameMode<AFrontierMode>();
    auto *S = G->Data.Get();
    FVector From = Eye->GetComponentLocation();
    FHitResult Hit;
    FCollisionQueryParams Query(NAME_None, true, this);
    Query.bReturnFaceIndex = true;
    if (!GetWorld()->LineTraceSingleByChannel(Hit, From, From + Eye->GetForwardVector() * (650.f + Boom->TargetArmLength), ECC_Visibility, Query))
        return;
    // Keep the interaction radius independent of camera retraction.
    if (FVector::DistSquared(Boom->GetComponentLocation(), Hit.ImpactPoint) > 650.0 * 650.0)
        return;
    auto *TerrainMesh = Cast<UProceduralMeshComponent>(Hit.GetComponent());
    if (!TerrainMesh)
        return;
    FVector Pos = (Hit.ImpactPoint + Hit.ImpactNormal * (Place ? 2 : -2)) / 100;
    FIntVector P(FMath::FloorToInt(Pos.X), FMath::FloorToInt(Pos.Y), FMath::FloorToInt(Pos.Z));
    if (P.Z <= 0 || P.Z >= fc::Height)
        return;
    FIntPoint Key(fc::chunk(P.X, G->Width), fc::chunk(P.Y, G->Width));
    if (!G->Chunks.Contains(Key) || G->Dirty.Contains(Key) || G->Pending.Contains(Key))
        return;
    int32 Id = Selected + 1;
    if (Place)
    {
        if (S->Mode != 1 && !S->Items[Id])
        {
            NotifyPlayer(TEXT("Slot empty"));
            return;
        }
        FVector Center = FVector(P) * 100 + FVector(50);
        if (GetCapsuleComponent()->Bounds.GetBox().Intersect(FBox::BuildAABB(Center, FVector(50))))
            return;
        if (S->Mode != 1)
            --S->Items[Id];
    }
    else
    {
        int32 Section = INDEX_NONE;
        TerrainMesh->GetMaterialFromCollisionFaceIndex(Hit.FaceIndex, Section);
        Id = Section;
        if (Id <= 0 || Id > fc::Crystal)
            return;
        if (S->Mode == 0)
        {
            int Need = Id == fc::Crystal ? 2 : Id == fc::Copper ? 1 : 0;
            if (S->Pick < Need)
            {
                NotifyPlayer(Need == 2 ? TEXT("Copper pick required") : TEXT("Stone pick required"));
                return;
            }
            if (Need && --S->Durability <= 0)
                S->Pick = 0;
            if (Id == fc::Leaves)
                S->Hunger = FMath::Min(100.f, S->Hunger + 4);
        }
        if (S->Mode != 1)
            ++S->Items[Id];
    }
    G->Edit(P, Place ? Id : 0);
    NotifyPlayer(FString::Printf(TEXT("%s %s"), Place ? TEXT("Placed") : TEXT("Collected"), Labels[Id]));
    BlockChanged(Hit.ImpactPoint, Id, Place);
}
void ARanger::Landed(const FHitResult &Hit)
{
    auto *G = GetWorld()->GetAuthGameMode<AFrontierMode>();
    if (G && G->Data && G->Data->Mode == 0)
        G->Data->Health -= FMath::Max(0.f, float(-GetVelocity().Z - 1050) * .08f);
    Super::Landed(Hit);
}
void ARanger::Tick(float Delta)
{
    Super::Tick(Delta);
    auto *PC = Cast<APlayerController>(Controller);
    auto *G = GetWorld()->GetAuthGameMode<AFrontierMode>();
    if (!PC || !G)
        return;
    if (G->Menu)
    {
        auto Tap = [PC](FKey K) { return PC->WasInputKeyJustPressed(K); };
        if (Tap(EKeys::Up))
            G->Choice = (G->Choice + 2) % 3;
        if (Tap(EKeys::Down))
            G->Choice = (G->Choice + 1) % 3;
        if (Tap(EKeys::Right))
            G->NewMode = (G->NewMode + 1) % 3;
        if (Tap(EKeys::Left))
            G->NewMode = (G->NewMode + 2) % 3;
        if (Tap(EKeys::N))
            G->NewSeed = FMath::RandRange(1, 999999);
        if (Tap(EKeys::Enter))
        {
            FString World = FString::Printf(TEXT("Highlands%d"), G->Choice + 1);
            FString Options = FString::Printf(TEXT("World=%s?Seed=%d?Mode=%d"), *World, G->NewSeed, G->NewMode);
            UGameplayStatics::OpenLevel(this, FName(TEXT("/Engine/Maps/Entry")), true, Options);
        }
        return;
    }
    if (!G->Ready)
        return;
    auto *S = G->Data.Get();
    auto Press = [PC](FKey K) { return PC->WasInputKeyJustPressed(K); };
    auto Held = [PC](FKey K) { return PC->IsInputKeyDown(K); };
    if (Press(EKeys::E))
        Bag = !Bag;
    if (Press(EKeys::F6))
        G->SaveWorld();
    if (Press(EKeys::F5))
    {
        Third = !Third;
        Boom->TargetArmLength = Third ? 260.f : 0.f;
    }
    if (Press(EKeys::R) && S->Mode == 1)
        Flying = !Flying;
    if (Press(EKeys::LeftBracket))
        G->Radius = FMath::Max(2, G->Radius - 1);
    if (Press(EKeys::RightBracket))
        G->Radius = FMath::Min(10, G->Radius + 1);
    if (Press(EKeys::F2))
    {
        auto Quality = Scalability::GetQualityLevels();
        int Level = (Quality.ShadowQuality + 1) % 5;
        Quality.SetFromSingleQualityLevel(Level);
        Scalability::SetQualityLevels(Quality);
        NotifyPlayer(FString::Printf(TEXT("Graphics %d / 5"), Level + 1));
    }
    if (Press(EKeys::Equals))
        Sensitivity = FMath::Min(3.f, Sensitivity + .1f);
    if (Press(EKeys::Hyphen))
        Sensitivity = FMath::Max(.1f, Sensitivity - .1f);
    const FKey Keys[] = {EKeys::One, EKeys::Two,   EKeys::Three, EKeys::Four, EKeys::Five,
                         EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine};
    for (int i = 0; i < 9; i++)
        if (Press(Keys[i]))
            Selected = i;
    if (!Bag)
    {
        if (Press(EKeys::LeftMouseButton))
            Interact(false);
        else if (Press(EKeys::RightMouseButton))
            Interact(true);
    }
    else if (Press(EKeys::C))
    {
        bool Upgrade = S->Items[fc::Copper] >= 3;
        int Resource = Upgrade ? fc::Copper : fc::Rock;
        if (S->Items[Resource] >= 3 && S->Items[fc::Timber] >= 2)
        {
            S->Items[Resource] -= 3;
            S->Items[fc::Timber] -= 2;
            S->Pick = Upgrade ? 2 : 1;
            S->Durability = Upgrade ? 80 : 32;
            NotifyPlayer(Upgrade ? TEXT("Copper pick crafted") : TEXT("Stone pick crafted"));
        }
        else
            NotifyPlayer(TEXT("Need more resources"));
    }
    auto *Move = GetCharacterMovement();
    FVector Loc = GetActorLocation();
    int X = FMath::FloorToInt(Loc.X / 100), Y = FMath::FloorToInt(Loc.Y / 100);
    auto InWater = [&](double Z) {
        const int Level = FMath::FloorToInt(Z / 100.);
        if (const uint8 *Edit = S->Changes.Find(FIntVector(X, Y, Level)))
            return *Edit == fc::Water;
        return Level <= fc::Sea && Level > fc::ground(X, Y, S->Seed);
    };
    Swimming = InWater(Loc.Z);
    Submerged = InWater(Boom->GetComponentLocation().Z);
    ShelterCheck -= Delta;
    if (G->Rain > 0 && ShelterCheck <= 0)
    {
        const FVector Head = Boom->GetComponentLocation();
        Exposed = !GetWorld()->LineTraceTestByChannel(Head, Head + FVector(0, 0, 9000),
            ECC_Visibility, FCollisionQueryParams(NAME_None, true, this));
        ShelterCheck = .25f;
    }
    if (Swimming || Flying)
    {
        Move->SetMovementMode(MOVE_Flying);
        Move->MaxFlySpeed = Flying ? 850 : 280;
        AddMovementInput(FVector::UpVector, Held(EKeys::SpaceBar) ? 1 : Held(EKeys::LeftControl) ? -1 : 0);
    }
    else
    {
        if (Move->IsFlying())
            Move->SetMovementMode(MOVE_Falling);
        if (Press(EKeys::SpaceBar))
            Jump();
        if (!Held(EKeys::SpaceBar))
            StopJumping();
        if (Held(EKeys::LeftControl))
            Crouch();
        else
            UnCrouch();
    }
    bool Sprint = Held(EKeys::LeftShift) && Energy > 1 && GetVelocity().Size2D() > 10;
    Move->MaxWalkSpeed = Sprint ? 780 : 435;
    Energy = FMath::Clamp(Energy + Delta * (Sprint ? -14 : 9), 0.f, 100.f);
    if (S->Mode == 0)
    {
        S->Hunger = FMath::Max(0.f, S->Hunger - Delta * (Sprint ? .12f : .045f));
        S->Breath = FMath::Clamp(S->Breath + Delta * (Submerged ? -5 : 18), 0.f, 100.f);
        if (!S->Breath || !S->Hunger)
            S->Health -= Delta * 7;
        else if (S->Hunger > 75)
            S->Health = FMath::Min(100.f, S->Health + Delta);
    }
    if (S->Health <= 0 || Loc.Z < -500)
    {
        S->Health = S->Hunger = S->Breath = 100;
        Move->DisableMovement();
        SetActorLocation(FVector(50, 50, 3300));
        G->Ready = false;
        NotifyPlayer(TEXT("Returned to camp"));
    }
}
void AFrontierHUD::DrawHUD()
{
    Super::DrawHUD();
    auto *G = GetWorld()->GetAuthGameMode<AFrontierMode>();
    auto *P = Cast<ARanger>(GetOwningPawn());
    if (!G || !P || !Canvas)
        return;
    auto *S = G->Data.Get();
    float X = Canvas->SizeX * .5f, Y = Canvas->SizeY * .5f;
    FLinearColor Panel(.01, .025, .035, .88), Ink(.94, .91, .79), Gold(1, .63, .22);
    if (G->Menu)
    {
        const TCHAR *Modes[] = {TEXT("Survival"), TEXT("Creative"), TEXT("Exploration")};
        float A = FMath::Max(16.f, X - 420);
        DrawRect(Panel, A, Y - 195, 396, 390);
        DrawRect(Gold, A, Y - 195, 6, 390);
        DrawText(TEXT("FREECRAFT  3D"), Ink, A + 26, Y - 170, nullptr, 3);
        DrawText(TEXT("H I G H L A N D S    /    SELECT WORLD"), Gold, A + 26, Y - 112);
        for (int i = 0; i < 3; i++)
        {
            FString Name = FString::Printf(TEXT("Highlands%d"), i + 1);
            bool Exists = UGameplayStatics::DoesSaveGameExist(Name, 0);
            if (i == G->Choice)
                DrawRect(FLinearColor(.18, .24, .21, .96), A + 20, Y - 78 + i * 43, 352, 39);
            DrawText(FString::Printf(TEXT("%02d      %s"), i + 1, Exists ? TEXT("Continue") : TEXT("New world")),
                     i == G->Choice ? Gold : Ink, A + 32, Y - 68 + i * 43, nullptr, 1.35);
        }
        DrawText(FString::Printf(TEXT("New worlds    /    %s    /    Seed %d"), Modes[G->NewMode], G->NewSeed), Ink,
                 A + 26, Y + 72);
        DrawText(TEXT("Up/down   Slot       Left/right   Mode       N   Reroll"), Ink, A + 26, Y + 104);
        DrawText(TEXT("ENTER    /    PLAY"), Gold, A + 26, Y + 144, nullptr, 1.4);
        return;
    }
    if (UGameplayStatics::IsGamePaused(this))
    {
        DrawRect(Panel, X - 162, Y - 56, 324, 112);
        DrawText(TEXT("PAUSED"), Gold, X - 125, Y - 35, nullptr, 2);
        DrawText(TEXT("P   /   Resume"), Ink, X - 125, Y + 12);
        return;
    }
    if (P->Submerged)
        DrawRect(FLinearColor(.01f,.23f,.35f,.42f),0,0,2*X,2*Y);
    else if (G->Rain > 0 && P->Exposed)
    {
        const float Seconds = GetWorld()->GetTimeSeconds();
        for(int i=0; i<int(175*G->Rain); ++i)
        {
            const float DropY = FMath::Fmod(i*.618034f + Seconds*(1.1f+.07f*(i%6)),1.f);
            const float DropX = FMath::Fmod(i*.381966f + .09f*DropY,1.f);
            DrawLine(DropX*2*X,DropY*2*Y,DropX*2*X+2,DropY*2*Y+12,
                     FLinearColor(.65f,.83f,1.f,.32f*G->Rain),1.f);
        }
    }
    DrawRect(Panel, 18, 18, 294, 105);
    DrawText(TEXT("FREECRAFT  3D    /    ") + G->Slot, Gold, 30, 28, nullptr, 1.25);
    DrawText(FString::Printf(TEXT("HP %.0f    FOOD %.0f    RUN %.0f    AIR %.0f"), S->Health, S->Hunger, P->Energy,
                             S->Breath),
             Ink, 30, 57);
    const int Minutes = int(S->Hour * 60);
    DrawText(FString::Printf(TEXT("%02d:%02d   /   %s"),Minutes/60,Minutes%60,
        P->Submerged ? TEXT("Underwater") : G->Rain>.1f ? TEXT("Rain") : TEXT("Clear")),Gold,30,96);
    DrawRect(Ink, X - 7, Y, 15, 2);
    DrawRect(Ink, X, Y - 7, 2, 15);
    float W = FMath::Min(78.f, X * .21f);
    for (int i = 0; i < 9; i++)
    {
        float A = X + (i - 4.5f) * W;
        DrawRect(Panel, A, Y * 2 - 78, W - 2, 58);
        if (i == P->Selected)
            DrawRect(Gold, A, Y * 2 - 78, W - 2, 4);
        DrawText(Labels[i + 1], Ink, A + 5, Y * 2 - 66);
        DrawText(S->Mode == 1 ? FString(TEXT("Unlimited")) : FString::FromInt(S->Items[i + 1]), Gold, A + 5,
                 Y * 2 - 45);
    }
    if (P->Bag)
    {
        DrawRect(Panel, X - 210, Y - 90, 420, 180);
        DrawText(TEXT("FIELD KIT    /    CRAFTING"), Gold, X - 188, Y - 72, nullptr, 1.5);
        DrawText(FString::Printf(TEXT("Pick tier %d     Durability %d"), S->Pick, S->Durability), Ink, X - 188, Y - 30);
        DrawText(TEXT("C    2 wood + 3 copper or 3 stone   /   Replace pick"), Ink, X - 188, Y);
        DrawText(TEXT("Mine leaves for food. Copper takes priority."), Ink, X - 188, Y + 26);
        DrawText(TEXT("E    Back to world"), Gold, X - 188, Y + 54);
    }
    if (!G->Ready || P->Until > GetWorld()->GetTimeSeconds())
        DrawText(G->Ready ? P->Notice : FString(TEXT("Generating terrain...")), Ink, X - 75, Y * 2 - 115, nullptr,
                 1.25);
}
