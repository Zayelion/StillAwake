#include "SAHouse.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"

ASAProp::ASAProp()
{
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}
void ASAProp::Visible(bool Value)
{
    SetActorHiddenInGame(!Value);
    SetActorEnableCollision(Value);
}
void ASAProp::Capture()
{
    Baseline = RootComponent->GetRelativeTransform();
    bBaselineVisible = !IsHidden();
    if (Words)
        BaselineText = Words->Text.ToString();
    TArray<UStaticMeshComponent *> Meshes;
    GetComponents(Meshes);
    BaselineMaterials.Reset();
    for (auto *M : Meshes)
        BaselineMaterials.Add(M->GetMaterial(0));
}
void ASAProp::Tint(const FLinearColor &Color)
{
    TArray<UStaticMeshComponent *> Meshes;
    GetComponents(Meshes);
    for (auto *M : Meshes)
    {
        auto *Material = M->GetMaterial(0);
        auto *Current = Cast<UMaterialInstanceDynamic>(Material);
        auto *D = UMaterialInstanceDynamic::Create(Current ? Current->Parent.Get() : Material, this);
        if (Current)
            D->CopyParameterOverrides(Current);
        D->SetVectorParameterValue(TEXT("Tint"), Color);
        M->SetMaterial(0, D);
    }
    bTinted = true;
}
void ASAProp::Reset()
{
    RootComponent->SetRelativeTransform(Baseline);
    Visible(bBaselineVisible);
    if (Words)
        Words->SetText(FText::FromString(BaselineText));
    TArray<UStaticMeshComponent *> Meshes;
    GetComponents(Meshes);
    for (int I = 0; I < Meshes.Num() && I < BaselineMaterials.Num(); ++I)
        Meshes[I]->SetMaterial(0, BaselineMaterials[I]);
    bTinted = false;
}
ASAHouse::ASAHouse()
{
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("HouseRoot"));
}
ASAProp *ASAHouse::Group(const FString &Id, FVector Position, float Yaw)
{
    auto *P = GetWorld()->SpawnActor<ASAProp>(Position, FRotator(0, Yaw, 0));
    Groups.Add(P);
    Props.Add(Id, P);
    P->Tags.Add(FName(*Id));
    return P;
}
UStaticMeshComponent *ASAHouse::Shape(ASAProp *P, UStaticMesh *Mesh, FVector Position, FVector Size, const FString &Mat,
                                      bool Solid)
{
    auto *C = NewObject<UStaticMeshComponent>(P);
    P->AddInstanceComponent(C);
    C->SetupAttachment(P->GetRootComponent());
    C->SetMobility(EComponentMobility::Movable);
    C->SetStaticMesh(Mesh);
    C->SetRelativeLocation(Position);
    C->SetRelativeScale3D(Size / 100);
    C->SetCollisionProfileName(Solid ? TEXT("BlockAll") : TEXT("NoCollision"));
    if (!Mat.IsEmpty())
        C->SetMaterial(0, Materials.FindChecked(Mat));
    C->RegisterComponent();
    return C;
}
UStaticMeshComponent *ASAHouse::Box(ASAProp *P, FVector Pos, FVector Size, const FString &Mat, bool Solid)
{
    return Shape(P, Cube, Pos, Size, Mat, Solid);
}
UTextRenderComponent *ASAHouse::Label(ASAProp *P, const FString &Text, FVector Pos, float Size, FRotator Rotation)
{
    auto *C = NewObject<UTextRenderComponent>(P);
    P->AddInstanceComponent(C);
    C->SetupAttachment(P->GetRootComponent());
    C->SetRelativeLocation(Pos);
    C->SetRelativeRotation(Rotation);
    C->SetHorizontalAlignment(EHTA_Center);
    C->SetVerticalAlignment(EVRTA_TextCenter);
    C->SetWorldSize(Size);
    C->SetTextRenderColor(FColor(230, 220, 193));
    C->SetText(FText::FromString(Text));
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->RegisterComponent();
    P->Words = C;
    return C;
}
void ASAHouse::TileFloor(FVector Center, FVector Size, float Yaw)
{
    auto *P = Group(FString::Printf(TEXT("floor.%d"), Groups.Num()), Center, Yaw);
    Box(P, {0, 0, -6}, {Size.X, Size.Y, 12}, TEXT("grout"));
    const int CountX = FMath::CeilToInt(Size.X / 50);
    const int CountY = FMath::CeilToInt(Size.Y / 50);
    const double TileX = Size.X / CountX;
    const double TileY = Size.Y / CountY;
    for (int Shade = 0; Shade < 3; ++Shade)
    {
        auto *C = NewObject<UInstancedStaticMeshComponent>(P);
        P->AddInstanceComponent(C);
        C->SetupAttachment(P->GetRootComponent());
        C->SetStaticMesh(Cube);
        C->SetMaterial(0, Materials.FindChecked(FString::Printf(TEXT("tile%d"), Shade)));
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->RegisterComponent();
        for (int X = 0; X < CountX; ++X)
            for (int Y = 0; Y < CountY; ++Y)
                if ((X * 17 + Y * 7) % 3 == Shade)
                    C->AddInstance(FTransform(FQuat::Identity,
                                              FVector(-Size.X / 2 + (X + .5) * TileX,
                                                      -Size.Y / 2 + (Y + .5) * TileY, .3),
                                              FVector((TileX - .55) / 100, (TileY - .55) / 100, .008)),
                                   false);
    }
}
void ASAHouse::Door(const FString &Id, FVector Hinge, float Yaw)
{
    AddRoomDoor(Id, Hinge, Yaw);
    if (Id != TEXT("front.door"))
        return;
    auto *Frame = Props.FindChecked(Id + TEXT(".frame")).Get();
    Box(Frame, {-11, 48, 235}, {2, 49, 23}, TEXT("wood"), false);
    Counters.Add(Label(Frame, TEXT("3"), {-13, 48, 235}, 16, {0, 180, 0}));
}
void ASAHouse::Window(float X, bool Opening)
{
    auto *Frame = Group(FString::Printf(TEXT("window.frame.%d"), int(X)), {X, 465, 165}, -90);
    for (float Y : {-80.f, 80.f})
        Box(Frame, {0, Y, 0}, {18, 8, 158}, TEXT("white"));
    for (float Z : {-78.f, 78.f})
        Box(Frame, {0, 0, Z}, {18, 168, 8}, TEXT("white"));
    auto *Sash = Group(Opening ? TEXT("living.window") : TEXT("living.fixedWindow"), {X - 72, 456, 165}, -90);
    AddPane(Sash, {0, 72, 0}, {5, 142, 142});
    for (float Y : {3.f, 141.f})
        Box(Sash, {4, Y, 0}, {6, 5, 142}, TEXT("white"));
    for (float Z : {-69.f, 0.f, 69.f})
        Box(Sash, {4, 72, Z}, {6, 142, 5}, TEXT("white"));
    Box(Sash, {8, 72, 0}, {8, 5, 138}, TEXT("white"));
    auto *Curtains = AddFurnishing(Frame, TEXT("Bedroom/SM_Drapes"), {15, 0, -165}, false);
    Curtains->SetRelativeRotation({0, -90, 0});
    Curtains->SetRelativeScale3D({.91, .75, 1.08});
}
void ASAHouse::Painting(float X, bool White)
{
    auto *Frame = Group(FString::Printf(TEXT("painting.%d"), int(X)), {X, -101.5, 145}, 90);
    Box(Frame, {}, {9, 70, 85}, TEXT("walnut"));
    Box(Frame, {4.5, 0, 0}, {1, 66, 81}, TEXT("brass"), false);
    Box(Frame, {5.1, 0, 0}, {1, 64, 79}, TEXT("wood"), false);
    Box(Frame, {5.7, 0, 0}, {1, 60, 75}, TEXT("brass"), false);
    auto *Cat = Group(White ? TEXT("foyer.whitecat") : TEXT("foyer.blackcat"), {X, -93, 145}, 90);
    AddPrint(Cat, White ? TEXT("House/M_IvoryCat") : TEXT("House/M_OnyxCat"), {}, {58, 73}, {0, -90, 90});
}
void ASAHouse::Build()
{
    Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    Cylinder = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    Cone = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
    Surface = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/StillAwake/M_HouseTextured.M_HouseTextured"));
    if (!Surface)
        Surface = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/StillAwake/M_HouseDetailed.M_HouseDetailed"));
    if (!Surface)
        Surface = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/StillAwake/M_House.M_House"));
    check(Cube && Sphere && Cylinder && Cone && Surface);
    enum class Finish
    {
        Plaster, Paint, Oak, Walnut,
        Ceramic, Grout, Soil, Steel,
        Brass, Linen, Carpet, Paper,
        Glass, Water, Leather, Porcelain
    };
    // Tile order and reference luminance match HouseSurfaces.png.
    constexpr float Midtones[] = {.738f, .727f, .476f, .251f, .594f, .455f, .320f, .479f,
                                  .387f, .587f, .418f, .719f, .243f, .361f, .226f, .752f};
    auto AddMaterial = [&](const TCHAR *Name, Finish Tile, FLinearColor Color, float Roughness = .74f,
                           float Detail = .72f, FVector2D Period = {44, 44}, float Metallic = 0, float Emission = 0)
    {
        auto *M = UMaterialInstanceDynamic::Create(Surface, this);
        const int Index = static_cast<int>(Tile);
        M->SetVectorParameterValue(TEXT("Tint"), Color);
        M->SetVectorParameterValue(TEXT("AtlasTile"), {float(Index % 4), float(Index / 4), Midtones[Index], 0});
        M->SetScalarParameterValue(TEXT("Roughness"), Roughness);
        M->SetScalarParameterValue(TEXT("SurfaceDetail"), Detail);
        M->SetVectorParameterValue(TEXT("GrainScale"), {float(1.0 / Period.X), float(1.0 / Period.Y), 0, 0});
        M->SetScalarParameterValue(TEXT("Metallic"), Metallic);
        M->SetScalarParameterValue(TEXT("Emission"), Emission);
        Materials.Add(Name, M);
    };
    const FVector2D WoodGrain(54, 142);
    AddMaterial(TEXT("cream"), Finish::Plaster, {.52f, .47f, .39f}, .89f, .45f, {63, 63});
    AddMaterial(TEXT("white"), Finish::Paint, {.85f, .83f, .76f}, .65f, .85f, {31, 78});
    AddMaterial(TEXT("ceiling"), Finish::Plaster, {.72f, .69f, .62f}, .9f, .59f, {42, 42});
    AddMaterial(TEXT("wood"), Finish::Walnut, {.16f, .082f, .039f}, .57f, 1.f, WoodGrain);
    AddMaterial(TEXT("doorInset"), Finish::Oak, {.22f, .128f, .071f}, .56f, .95f, WoodGrain);
    AddMaterial(TEXT("tile0"), Finish::Ceramic, {.64f, .63f, .57f});
    AddMaterial(TEXT("tile1"), Finish::Ceramic, {.71f, .70f, .65f});
    AddMaterial(TEXT("tile2"), Finish::Ceramic, {.59f, .59f, .54f});
    AddMaterial(TEXT("roseTile"), Finish::Ceramic, {.53f, .255f, .20f}, .39f);
    AddMaterial(TEXT("umberTile"), Finish::Ceramic, {.115f, .06f, .035f}, .39f);
    AddMaterial(TEXT("rosePaint"), Finish::Paint, {.53f, .255f, .20f}, .55f);
    AddMaterial(TEXT("grout"), Finish::Grout, {.20f, .20f, .18f}, .93f, .68f, {26, 26});
    AddMaterial(TEXT("soil"), Finish::Soil, {.053f, .066f, .049f}, .96f, .88f, {73, 73});
    AddMaterial(TEXT("black"), Finish::Linen, {.012f, .014f, .018f}, .88f, .6f, {19, 19});
    AddMaterial(TEXT("brown"), Finish::Walnut, {.16f, .075f, .035f}, .68f, .89f, WoodGrain);
    AddMaterial(TEXT("curtain"), Finish::Linen, {.23f, .24f, .25f}, .92f, .74f, {24, 28});
    AddMaterial(TEXT("steel"), Finish::Steel, {.35f, .39f, .4f}, .38f, .63f, {36, 24}, .65f);
    AddMaterial(TEXT("blue"), Finish::Paint, {.025f, .08f, .28f});
    AddMaterial(TEXT("yellow"), Finish::Paint, {.8f, .52f, .015f});
    AddMaterial(TEXT("brass"), Finish::Brass, {.48f, .31f, .1f}, .37f, .78f, {24, 24}, .65f);
    AddMaterial(TEXT("gold"), Finish::Brass, {.6f, .47f, .12f}, .42f, .69f, {23, 23}, .45f);
    AddMaterial(TEXT("canvas"), Finish::Paper, {.26f, .23f, .18f}, .93f, .81f, {25, 25});
    AddMaterial(TEXT("night"), Finish::Glass, {.004f, .009f, .018f}, .81f, .47f);
    AddMaterial(TEXT("glass"), Finish::Glass, {.035f, .065f, .10f}, .19f, .85f, {79, 79}, .3f, .12f);
    AddMaterial(TEXT("water"), Finish::Water, {.3f, .48f, .56f}, .17f, .76f, {19, 20});
    AddMaterial(TEXT("stream"), Finish::Water, {.38f, .62f, .76f}, .13f, .48f, {12, 19}, 0, .28f);
    AddMaterial(TEXT("red"), Finish::Paint, {.5f, .03f, .025f});
    AddMaterial(TEXT("lampGlass"), Finish::Porcelain, {.94f, .79f, .59f}, .45f, .64f, {40, 40}, 0, .32f);
    AddMaterial(TEXT("leather"), Finish::Leather, {.215f, .105f, .063f}, .68f, .88f, {21, 21});
    AddMaterial(TEXT("stainless"), Finish::Steel, {.48f, .53f, .55f}, .34f, .75f, {76, 32}, .72f);
    AddMaterial(TEXT("rug"), Finish::Carpet, {.15f, .17f, .14f}, .95f, .67f, {34, 34});
    AddMaterial(TEXT("jute"), Finish::Carpet, {.42f, .35f, .23f}, .95f, .76f, {26, 26});
    AddMaterial(TEXT("walnut"), Finish::Walnut, {.115f, .06f, .035f}, .59f, 1.f, WoodGrain);
    AddMaterial(TEXT("oak"), Finish::Oak, {.34f, .214f, .123f}, .56f, 1.f, WoodGrain);
    AddMaterial(TEXT("linen"), Finish::Linen, {.67f, .63f, .55f}, .94f, .76f, {25, 25});
    AddMaterial(TEXT("sage"), Finish::Linen, {.255f, .34f, .25f}, .88f, .72f, {28, 28});
    AddMaterial(TEXT("slate"), Finish::Paint, {.165f, .23f, .285f}, .72f);
    AddMaterial(TEXT("nightHands"), Finish::Paint, {.135f, .18f, .22f}, .75f, .5f, {25, 25}, 0, .074f);
    AddMaterial(TEXT("porcelain"), Finish::Porcelain, {.82f, .84f, .80f}, .23f, .92f, {47, 47});
    AddMaterial(TEXT("mirror"), Finish::Glass, {.38f, .47f, .54f}, .16f, .63f, {53, 53}, .58f);
    AddMaterial(TEXT("blush"), Finish::Linen, {.53f, .255f, .20f}, .87f, .75f, {24, 24});
    AddMaterial(TEXT("bedroomPaint"), Finish::Plaster, {.15f, .242f, .245f}, .86f, .35f, {85, 85});
    AddMaterial(TEXT("stickerPaper"), Finish::Paper, {.93f, .71f, .31f}, .9f, .67f, {18, 18}, 0, .36f);
    BuildExterior();
    BuildGroundFloor();
    Furnish();
    DetailFirstFloor();
    BuildUpstairs();
    BuildSleepScene();
    BuildStoryProps();
    for (auto P : Groups)
    {
        if (!P->GetAttachParentActor())
            P->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
    }
    for (auto P : Groups)
        P->Capture();
    Reset();
}
void ASAHouse::Furnish()
{
    auto SetPaper = [&](const TCHAR *TableId, const TCHAR *PaperId, FVector Position, float Yaw)
    {
        AddFurnishing(Group(TableId, Position, Yaw), TEXT("House/SM_PorchTable"));
        auto *Paper = Group(PaperId, Position + FVector(0, 0, 80.5), Yaw);
        Box(Paper, {}, {62, 43, 2}, TEXT("white"));
        for (double X : {-27., -5., 25.})
            Box(Paper, {X, 0, 1.07}, {.18, 39, .1}, TEXT("walnut"), false);
        Label(Paper, TEXT("TRYING TO\nKEEP SANE"), {10, 0, 1.5}, 4.4, {90, -90, 0})->SetTextRenderColor(FColor(25, 22, 20));
        AddPrint(Paper, TEXT("House/M_Harbor"), {-16, 0, 1.1}, {18, 23}, {0, 180, 0});
    };
    SetPaper(TEXT("porch.table"), TEXT("porch.newspaper"), {-95, 154, 0}, 0);
    SetPaper(TEXT("backporch.table"), TEXT("backporch.newspaper"), {1440, 390, 1.6}, -90);
    Painting(225, true);
    Painting(397, false);
    auto *Console = Group(TEXT("foyer.table"), {282, -80, 0});
    AddFurnishing(Console, TEXT("House/SM_EntryConsole"));
    AddFurnishing(Console, TEXT("Bedroom/SM_Bouquet"), {-41, 0, 79.5}, false)->SetRelativeScale3D(FVector(.61));
    AddFurnishing(Group(TEXT("foyer.book"), {301, -83, 82}), TEXT("House/SM_Journal"));
    AddFurnishing(Group(TEXT("foyer.clock"), {336, -95, 118}, 90), TEXT("House/SM_Clock"), {}, false);
    AddFurnishing(Group(TEXT("foyer.hooks"), {150, 101, 195}), TEXT("House/SM_Hooks"));
    auto *Coat = Group(TEXT("foyer.raincoat"), {150, 91, 135});
    AddFurnishing(Coat, TEXT("House/SM_Raincoat"), {}, false);
    Coat->Visible(false);

    auto *Sofa = Group(TEXT("living.sofa"), {785, 239, 0}, 90);
    AddFurnishing(Sofa, TEXT("House/SM_LoungeSofa"));
    auto *Cat = Group(TEXT("living.cat"), {800, 264, 79}, 90);
    AddFurnishing(Cat, TEXT("House/SM_CurledCat"), {0, 0, -25}, false);
    Cat->Visible(false);
    auto *Media = Group(TEXT("living.mediaConsole"), {1060, 235, 0}, 180);
    AddFurnishing(Media, TEXT("House/SM_StereoCredenza"));
    auto *Hearth = Group(TEXT("living.hearth"), {894, 447, 0});
    AddFurnishing(Hearth, TEXT("House/SM_StoneHearth"));
    auto *TV = Group(TEXT("living.tv"), {1102, 235, 155}, 180);
    AddFurnishing(TV, TEXT("House/SM_LoungeTV"));
    auto *Static = Group(TEXT("living.static"), {1090, 235, 155}, 180);
    auto *Screen = AddPrint(Static, TEXT("House/M_Interference"), {}, {162, 90}, {0, -90, 90});
    TVInterference = Screen->CreateDynamicMaterialInstance(0);
    Label(Static, TEXT("wake up"), {3, 0, 0}, 22);
    Static->Visible(false);

    const FVector IslandCenter(890, -185, 0);
    auto *Island = Group(TEXT("kitchen.island"), IslandCenter, 90);
    AddFurnishing(Island, TEXT("House/SM_KitchenIsland"));
    auto *Water = Group(TEXT("kitchen.water"), IslandCenter + FVector(-22, 0, 101));
    AddFurnishing(Water, TEXT("House/SM_TapWater"), {}, false)->SetMaterial(0, Materials.FindChecked(TEXT("water")));
    Water->Visible(false);
    auto *Dishes = Group(TEXT("kitchen.dishes"), IslandCenter + FVector(10, 0, 85));
    AddFurnishing(Dishes, TEXT("House/SM_SinkDishes"), {}, false);
    auto *Counter = Group(TEXT("kitchen.wallCounter"), {846, -431, 0}, -90);
    AddFurnishing(Counter, TEXT("House/SM_WallCounter"));
    AddFurnishing(Group(TEXT("kitchen.range"), {1026, -430, 0}), TEXT("House/SM_Range"));
    auto *Fridge = Group(TEXT("kitchen.fridge"), {1148, -421, 0}, -90);
    AddFurnishing(Fridge, TEXT("House/SM_Refrigerator"));
    auto *FridgeDoor = Group(TEXT("kitchen.fridgeDoor"), {1095, -380, 0}, 90);
    AddFurnishing(FridgeDoor, TEXT("House/SM_RefrigeratorDoor"));
    auto *Magnets = Group(TEXT("kitchen.magnets"));
    Magnets->AttachToActor(FridgeDoor, FAttachmentTransformRules::KeepRelativeTransform);
    Magnets->SetActorRelativeTransform(FTransform::Identity);
    const TCHAR *Colors[] = {TEXT("red"), TEXT("yellow"), TEXT("blue")};
    for (int I = 0; I < 6; ++I)
    {
        float Y = -25 - (I % 3) * 19.f, Z = 162 - (I / 3) * 24.f;
        Shape(Magnets, Sphere, {7, Y, Z}, {4, 12, 12}, Colors[I % 3], false);
    }
    Magnets->Visible(false);

    auto *Breakfast = Group(TEXT("kitchen.table"), {1554, -175, 0}, 90);
    AddFurnishing(Breakfast, TEXT("House/SM_BreakfastTable"));
    for (float X : {1476.f, 1632.f})
    {
        auto *Chair = Group(FString::Printf(TEXT("chair.%d"), int(X)), {X, -175, 0}, X < 1554 ? 90 : -90);
        AddFurnishing(Chair, TEXT("House/SM_BreakfastChair"));
    }
    auto *Dining = Group(TEXT("dining.table"), {228, -314, 0});
    AddFurnishing(Dining, TEXT("House/SM_DiningTable"));
    for (float X : {184.f, 274.f})
        for (float Y : {-388.f, -242.f})
        {
            auto *Seat = Group(FString::Printf(TEXT("dining.chair.%d.%d"), int(X), int(Y)), {X, Y, 0},
                               Y < -314 ? 180 : 0);
            AddFurnishing(Seat, TEXT("House/SM_DiningChair"));
        }
    auto *Sideboard = Group(TEXT("dining.sideboard"), {290, -438, 0});
    AddFurnishing(Sideboard, TEXT("House/SM_DiningSideboard"));
}
void ASAHouse::Reset()
{
    ClearNight();
    ReleaseTools();
    ShiftRooms(1);
    LeftHand = RightHand = {};
    for (const TCHAR *Id : {TEXT("upstairs.master.bed"), TEXT("upstairs.bath.toilet"),
                            TEXT("laundry.appliance.1598"), TEXT("laundry.appliance.1810")})
        Props.FindChecked(Id)->FindComponentByClass<UStaticMeshComponent>()->SetVisibility(true);
    SetDaylight(false);
    ResetDressing();
    ClearStickers();
    DoorHand = {};
    for (auto &Door : Doors)
        Door.Value = {};
    SetSleepScene(false, false, 0);
    for (auto P : Groups)
        P->Reset();
    SetCountdown(10);
    TVAge = 0;
    StaticAge = 0;
    if (auto *P = Props.Find(TEXT("living.static")))
        if ((*P)->Words)
            (*P)->Words->SetVisibility(false);
}
void ASAHouse::SetCountdown(int Remaining)
{
    for (auto C : Counters)
        C->SetText(FText::AsNumber(Remaining));
}
void ASAHouse::Animate(float Delta)
{
    auto *TV = Props.FindChecked(TEXT("living.static")).Get();
    if (!TV->IsHidden())
    {
        TVAge += Delta;
        StaticAge += Delta;
        if (StaticAge >= .12f)
        {
            StaticAge = 0;
            TVInterference->SetScalarParameterValue(TEXT("Sequence"), StaticRandom.RandRange(1, 4096));
        }
        if (TV->Words)
            TV->Words->SetVisibility(FMath::Fmod(TVAge, 5.f) > 3.6f);
    }
    auto *Water = Props.FindChecked(TEXT("kitchen.water")).Get();
    if (!Water->IsHidden())
    {
        float W = 1 + .12f * FMath::Sin(GetWorld()->GetTimeSeconds() * 19);
        Water->SetActorRelativeScale3D({W, W, 1});
    }
}
