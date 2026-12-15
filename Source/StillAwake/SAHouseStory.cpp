#include "SAHouse.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

void ASAHouse::BuildStoryProps()
{
    const int First = Groups.Num();
    BuildTaskProps();
    BuildCleaningProps();
    BuildDayProps();
    auto AddList = [&](const TCHAR *Id, FVector Point)
    {
        auto *Paper = Group(Id, Point, -6);
        Box(Paper, {}, {18, 24, .3}, TEXT("linen"), false);
        for (int Row = 0; Row < 5; ++Row)
        {
            Box(Paper, {-6, 7. - Row * 3, .2}, {1.4, 1.4, .06}, TEXT("slate"), false);
            Box(Paper, {1, 7. - Row * 3, .2}, {10. - Row % 3, .2, .06}, TEXT("walnut"), false);
        }
    };
    AddList(TEXT("story.list"), {1090, -550, 411});
    const FVector Island = Props.FindChecked(TEXT("kitchen.island"))->GetActorLocation();
    AddList(TEXT("story.copy"), Island + FVector(-66, 38, 98.25));
    AddFurnishing(Group(TEXT("story.journal"), {1370, -551, 413}, -7), TEXT("House/SM_Journal"), {}, false)
        ->SetRelativeScale3D(FVector(.67));
    AddFurnishing(Group(TEXT("story.plant"), {394, 73, 1}), TEXT("House/SM_PottedPalm"), {}, false);
    AddFurnishing(Group(TEXT("story.laundry"), {1071, 47, 428}), TEXT("House/SM_WashLinens"), {}, false);
    AddFurnishing(Group(TEXT("story.train"), {1083, 35, 429}), TEXT("House/SM_WoodenTrain"), {}, false)
        ->SetRelativeScale3D(FVector(.62));
    auto *Mug = Group(TEXT("story.mug"), Island + FVector(-80, -21, 98));
    Shape(Mug, Cylinder, {0, 0, 6}, {10, 10, 12}, TEXT("blue"), false);
    Shape(Mug, Cylinder, {0, 0, 12}, {8, 8, .2}, TEXT("brown"), false);
    Box(Mug, {5.5, 0, 7}, {5, 2, 6}, TEXT("blue"), false);

    auto *Floor = Group(TEXT("story.tiles"), {936.5, -252.5, 1.6});
    for (int X = -4; X <= 4; ++X)
        for (int Y = -3; Y <= 3; ++Y)
            Box(Floor, {X * 65., Y * (435. / 7), 0}, {64.5, 435. / 7 - .5, .6},
                (X + Y) % 2 ? TEXT("umberTile") : TEXT("roseTile"), false);
    auto *Cabinets = Group(TEXT("story.cabinets"), {849, -446, 193});
    // The altered kitchen replaces the window with a continuous backsplash and upper cabinets.
    Box(Cabinets, {-10, -9, -70}, {169, 4, 56}, TEXT("grout"), false);
    for (int Column = 0; Column < 8; ++Column)
        for (int Row = 0; Row < 3; ++Row)
            Box(Cabinets, {-83.5 + Column * 21., -6, -87. + Row * 18.}, {20.6, 2, 17.6}, TEXT("tile1"), false);
    Box(Cabinets, {0, 0, 43}, {206, 41, 4}, TEXT("slate"), false);
    for (int Door = -1; Door <= 1; ++Door)
    {
        const double X = Door * 68.;
        Box(Cabinets, {X, 0, 0}, {67, 32, 85}, TEXT("slate"), false);
        for (double Side : {-1., 1.})
        {
            Box(Cabinets, {X + 30 * Side, 17, 0}, {7, 3, 85}, TEXT("slate"), false);
            Box(Cabinets, {X, 17, 39 * Side}, {53, 3, 7}, TEXT("slate"), false);
            Box(Cabinets, {X + 29, 20, -26 + Side * 6}, {1.5, 4, 1.5}, TEXT("brass"), false);
        }
        Box(Cabinets, {X + 29, 22, -26}, {1.6, 1.6, 15}, TEXT("brass"), false);
    }
    auto *Marks = Group(TEXT("story.scratches"), {1259, 74, 470});
    Box(Group(TEXT("story.opening"), {1259, 73, 447}), {}, {69, 1, 193}, TEXT("night"), false);
    for (int I = 0; I < 5; ++I)
    {
        const double Length = 37. - FMath::Abs(I - 2) * 7;
        Shape(Marks, Sphere, {I * 5. - 10, 0, I * 1.5}, {1.15, .35, Length}, TEXT("oak"), false)
            ->SetRelativeRotation({-26. + 3 * I, 0, 0});
        Shape(Marks, Sphere, {I * 5. - 10.35, -.2, I * 1.5}, {.42, .2, Length + 5}, TEXT("black"), false)
            ->SetRelativeRotation({-25. + 3 * I, 0, 0});
    }
    auto *Mirror = Group(TEXT("story.mirror"), {1074, 80, 493});
    Box(Mirror, {}, {110, 4, 99}, TEXT("walnut"), false);
    Box(Mirror, {0, -3, 0}, {104, 2, 93}, TEXT("glass"), false);
    auto *Shadow = Group(TEXT("story.reflection"), {1074, 75, 493});
    auto AddShadow = [&](double X, double Z, double Width, double Height, double Lean)
    {
        Shape(Shadow, Sphere, {X, 0, Z}, {Width, 1, Height}, TEXT("black"), false)
            ->SetRelativeRotation({Lean, 0, 0});
    };
    AddShadow(-14, 9, 17, 25, 32);
    AddShadow(-2, 13, 11, 30, -48);
    AddShadow(8, -12, 23, 60, 8);
    AddShadow(21, -12, 7, 56, 18);
    AddShadow(-5, -13, 7, 48, -8);
    for (int I = 0; I < 5; ++I)
        AddShadow(-22. + 2. * I, -2, 2, 13. + I % 2 * 6, -9);
    Shape(Shadow, Sphere, {-14, -1, 11}, {2, .5, 1.5}, TEXT("lampGlass"), false);
    auto *Wall = Group(TEXT("story.panel"), {1222, -616, 474});
    Box(Wall, {}, {266, 2, 257}, TEXT("slate"), false);
    AddLandscape(Wall, TEXT("House/M_Harbor"), {0, 3, 63}, 152);
    for (int I = First; I < Groups.Num(); ++I)
        Groups[I]->Visible(false);

    auto *Photo = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/StillAwake/Art/M_Family.M_Family"));
    PhotoMaterial = UMaterialInstanceDynamic::Create(Photo, this);
}

void ASAHouse::SetPhoto(const TCHAR *Name)
{
    const FString Path = FString::Printf(TEXT("/Game/StillAwake/Art/T_%s.T_%s"), Name, Name);
    CurrentPhoto = LoadObject<UTexture2D>(nullptr, *Path);
    PhotoMaterial->SetTextureParameterValue(TEXT("Photo"), CurrentPhoto);
    PhotoPrint->SetMaterial(0, PhotoMaterial);
}

void ASAHouse::Refinish(const TCHAR *Id, FName Slot, const TCHAR *Finish)
{
    auto *Mesh = Props.FindChecked(Id)->FindComponentByClass<UStaticMeshComponent>();
    const int Index = Mesh->GetMaterialIndex(Slot);
    if (Index == INDEX_NONE)
        return;
    Finishes.Emplace(Mesh, Index);
    Mesh->SetMaterial(Index, Materials.FindChecked(Finish));
}

void ASAHouse::ResetDressing()
{
    for (const auto &Pair : Finishes)
        Pair.Key->SetMaterial(Pair.Value, Pair.Key->GetStaticMesh()->GetMaterial(Pair.Value));
    Finishes.Reset();
    StoryNight = 0;
    bReplaced = false;
    CurrentPhoto = nullptr;
}

void ASAHouse::StraightenPicture()
{
    Props.FindChecked(TEXT("painting.397"))->Reset();
    Props.FindChecked(TEXT("foyer.blackcat"))->Reset();
}

void ASAHouse::DressDay(int Day, bool ChangedKitchen)
{
    ShiftRooms(Day);
    Props.FindChecked(TEXT("day.vase"))->Visible(Day == 6);
    SetDaylight(true);
    ArrangeBed(0);
    Props.FindChecked(TEXT("clean.cart"))->Visible(true);
    Props.FindChecked(TEXT("clean.lid"))->Visible(true);
    for (const TCHAR *Id : {TEXT("story.list"), TEXT("story.journal"), TEXT("story.plant"), TEXT("story.mug")})
        Props.FindChecked(Id)->Visible(true);
    Props.FindChecked(TEXT("story.copy"))->Visible(Day == 5);
    Props.FindChecked(TEXT("story.train"))->Visible(Day < 5 || Day >= 7);
    Props.FindChecked(TEXT("story.laundry"))->Visible(Day == 2 || Day == 4);
    Props.FindChecked(TEXT("kitchen.dishes"))->Visible(Day != 5);
    SetPhoto(Day >= 3 && Day <= 6 ? TEXT("FamilyLake") : TEXT("Family"));
    if (Day <= 2)
        for (const TCHAR *Id : {TEXT("painting.397"), TEXT("foyer.blackcat")})
            Props.FindChecked(Id)->AddActorLocalRotation(FRotator(0, 0, Day == 1 ? 14 : -14));
    if (Day == 2)
    {
        Props.FindChecked(TEXT("story.mug"))->SetActorLocation(
            Props.FindChecked(TEXT("kitchen.island"))->GetActorLocation() + FVector(87, -15, 98));
        Props.FindChecked(TEXT("kitchen.fridgeDoor"))->AddActorLocalRotation(FRotator(0, 28, 0));
    }
    if (!ChangedKitchen)
        return;

    Props.FindChecked(TEXT("story.tiles"))->Visible(true);
    Props.FindChecked(TEXT("story.cabinets"))->Visible(true);
    Props.FindChecked(TEXT("kitchen.magnets"))->Visible(true);
    Refinish(TEXT("kitchen.island"), TEXT("bayGreen"), TEXT("rosePaint"));
    Refinish(TEXT("kitchen.island"), TEXT("limestone"), TEXT("walnut"));
    Refinish(TEXT("kitchen.wallCounter"), TEXT("ivoryPaint"), TEXT("slate"));
    Refinish(TEXT("kitchen.wallCounter"), TEXT("limestone"), TEXT("walnut"));
    Refinish(TEXT("kitchen.range"), TEXT("ivoryPaint"), TEXT("slate"));
    Refinish(TEXT("kitchen.range"), TEXT("limestone"), TEXT("walnut"));
    Refinish(TEXT("kitchen.fridgeDoor"), TEXT("enamel"), TEXT("slate"));
    if (Day == 9)
    {
        DressReplacement();
        Props.FindChecked(TEXT("foyer.whitecat"))->AddActorWorldOffset({172, 0, 0});
        Props.FindChecked(TEXT("foyer.blackcat"))->AddActorWorldOffset({-172, 0, 0});
        Props.FindChecked(TEXT("living.cat"))->Visible(true);
        Props.FindChecked(TEXT("foyer.runner"))->Visible(false);
    }
}

void ASAHouse::OpenCloset(int Day)
{
    ClosetLeaf->SetActorRelativeRotation(FRotator(0, 104, 0));
    ClosetLeaf->SetActorEnableCollision(false);
    Props.FindChecked(TEXT("story.scratches"))->Visible(Day == 4);
    Props.FindChecked(TEXT("story.opening"))->Visible(Day == 6);
}

void ASAHouse::DressReplacement()
{
    if (bReplaced)
        return;
    bReplaced = true;
    Props.FindChecked(TEXT("upstairs.master.landscape"))->Visible(false);
    Props.FindChecked(TEXT("story.panel"))->Visible(true);
    Props.FindChecked(TEXT("upstairs.master.clock"))->Visible(false);
    Props.FindChecked(TEXT("story.mirror"))->Visible(true);
    auto *Train = Props.FindChecked(TEXT("story.train")).Get();
    Train->Visible(true);
    Train->SetActorLocation({1220, -420, 407});
    Train->SetActorScale3D(FVector(1.25));
    Props.FindChecked(TEXT("upstairs.master.dresser"))->SetActorLocation({968, -414, 342});
    Props.FindChecked(TEXT("upstairs.master.dresser"))->SetActorRotation({0, -90, 0});
    Refinish(TEXT("upstairs.master.bed"), TEXT("quilt"), TEXT("blush"));
    Refinish(TEXT("upstairs.master.bed"), TEXT("throw"), TEXT("slate"));
    Refinish(TEXT("upstairs.master.bed"), TEXT("upholstery"), TEXT("slate"));
    if (!Props.FindChecked(TEXT("clean.frame"))->IsHidden())
        ArrangeBed(0);
    SetPhoto(TEXT("FamilyMorning"));
}

void ASAHouse::DressNight(int Night, double Rest)
{
    StoryNight = Night;
    if (Night == 3)
    {
        Props.FindChecked(TEXT("upstairs.master.clock"))->Visible(false);
        Props.FindChecked(TEXT("story.mirror"))->Visible(true);
    }
    if ((Night == 6 && Rest >= .35) || (Night == 7 && Rest >= .15))
        DressReplacement();
}
