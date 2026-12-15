#include "SAHouse.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

void ASAHouse::FurnishBedroom()
{
    constexpr double Floor = 342;
    auto *Bed = Group(TEXT("upstairs.master.bed"), {1222, -493, Floor});
    AddFurnishing(Bed, TEXT("Bedroom/SM_PrimaryBed"));

    auto *Room = Group(TEXT("upstairs.master.trim"), {1222, -268, Floor});
    for (double Side : {-1., 1.})
    {
        auto *Drapes = AddFurnishing(Room, TEXT("Bedroom/SM_Drapes"), {Side * 200, -353, 0}, false);
        Drapes->SetRelativeScale3D({.62, 1, 1});
        Box(Room, {0, Side * 350, 265}, {565, 7, 10}, TEXT("white"), false);
        Box(Room, {Side * 280, 0, 265}, {7, 704, 10}, TEXT("white"), false);
        Box(Room, {0, Side * 347, 268}, {565, 8, 4}, TEXT("white"), false);
        Box(Room, {Side * 277, 0, 268}, {8, 704, 4}, TEXT("white"), false);
    }
    Box(Room, {0, -352, 135}, {264, 2.5, 268}, TEXT("bedroomPaint"), false);
    for (double Side : {-1., 1.})
    {
        const double Length = Side < 0 ? 304 : 284;
        const double Center = -353 + Length / 2;
        Box(Room, {Side * 282, Center, 45}, {2.5, Length, 88}, TEXT("bedroomPaint"), false);
        Box(Room, {Side * 281, Center, 90}, {4, Length, 4}, TEXT("white"), false);
        for (int Post = 0; Post <= 4; ++Post)
            Box(Room, {Side * 280, -350 + Post * (Length - 6) / 4, 46}, {2, 5, 84}, TEXT("bedroomPaint"), false);
    }
    for (double X : {-126., -87., 87., 126.})
        Box(Room, {X, -349.5, 133}, {3, 3, 240}, TEXT("bedroomPaint"), false);
    for (double Z : {13., 253.})
        Box(Room, {0, -349.5, Z}, {255, 3, 3}, TEXT("bedroomPaint"), false);

    AddPrint(Room, TEXT("Bedroom/M_BedroomRug"), {0, -81, 1.1}, {388, 254});
    auto *Frame = Group(TEXT("upstairs.master.landscape"), {1222, -615, Floor + 194});
    AddLandscape(Frame, TEXT("Bedroom/M_BedroomLake"), {}, 102);

    auto AddNightstand = [&](const TCHAR *Id, const TCHAR *LampId, double Offset)
    {
        auto *Stand = Group(Id, {1222 + Offset, -564, Floor});
        AddFurnishing(Stand, TEXT("Bedroom/SM_Nightstand"));
        auto *Lamp = Group(LampId, Stand->GetActorLocation() + FVector(FMath::Sign(Offset) * 10, -6, 68.5));
        auto *Base = AddFurnishing(Lamp, TEXT("Bedroom/SM_TableLamp"), {}, false);
        Base->SetCastShadow(false);
        return Base->CreateDynamicMaterialInstance(Base->GetMaterialIndex(TEXT("shade")));
    };
    BedsideShade = AddNightstand(TEXT("upstairs.master.nightstand"), TEXT("upstairs.master.lamp"), 133);
    ReadingShade = AddNightstand(TEXT("upstairs.master.readingStand"), TEXT("upstairs.master.readingLamp"), -133);
    auto *Switch = Group(TEXT("upstairs.master.switch"), {1104, -551, Floor + 70});
    Box(Switch, {}, {8, 9, 3}, TEXT("walnut"), false);
    Shape(Switch, Cylinder, {0, 0, 1.8}, {5, 5, 1.3}, TEXT("brass"), false);
    auto *Photo = Group(TEXT("upstairs.master.photo"), {1342, -550, Floor + 80});
    Photo->SetActorRotation(FRotator(9, 104, 0));
    Box(Photo, {}, {2.5, 20, 23}, TEXT("walnut"), false);
    Box(Photo, {1.25, 0, 0}, {.5, 18, 21}, TEXT("brass"), false);
    Box(Photo, {1.55, 0, 0}, {.25, 17, 20}, TEXT("linen"), false);
    PhotoPrint = AddPrint(Photo, TEXT("Bedroom/M_BedroomPhoto"), {1.8, 0, 0}, {13.5, 18}, {0, -90, 90});
    Box(Photo, {-4, 0, -6}, {2, 9, 11}, TEXT("walnut"), false)->SetRelativeRotation({35, 0, 0});

    auto *Dresser = Group(TEXT("upstairs.master.dresser"), {1074, 54, Floor}, 180);
    AddFurnishing(Dresser, TEXT("Bedroom/SM_Dresser"));
    AddFurnishing(Dresser, TEXT("Bedroom/SM_Bouquet"), {51, 0, 86}, false);
    Box(Dresser, {-39, 1, 87.7}, {28, 18, 3.4}, TEXT("slate"), false)->SetRelativeRotation({0, -5, 0});
    Box(Dresser, {-39, 1.3, 87.7}, {27, 18, 2.6}, TEXT("linen"), false)->SetRelativeRotation({0, -5, 0});
    auto *Book = Group(TEXT("story.dresserBook"), {-39, 1, 91.1}, 7);
    Book->AttachToActor(Dresser, FAttachmentTransformRules::KeepRelativeTransform);
    Box(Book, {0, -.2, 0}, {27.4, 17.1, 2.7}, TEXT("linen"), false);
    Box(Book, {0, 8.6, 0}, {28, .8, 3.4}, TEXT("leather"), false);
    for (double Z : {-1.52, 1.52})
        Box(Book, {0, 0, Z}, {28, 18, .36}, TEXT("leather"), false);
    for (double Side : {-1., 1.})
    {
        Box(Book, {12.5 * Side, 0, 1.71}, {.1, 15, .03}, TEXT("gold"), false);
        Box(Book, {0, 7.5 * Side, 1.71}, {25, .1, .03}, TEXT("gold"), false);
    }
    auto *Clock = Group(TEXT("upstairs.master.clock"), {1074, 82, Floor + 165});
    Shape(Clock, Cylinder, {}, {59, 59, 6}, TEXT("walnut"), false)->SetRelativeRotation({0, 0, 90});
    Shape(Clock, Cylinder, {0, -3, 0}, {55, 55, 2}, TEXT("brass"), false)->SetRelativeRotation({0, 0, 90});
    Shape(Clock, Cylinder, {0, -4, 0}, {52, 52, 1}, TEXT("linen"), false)->SetRelativeRotation({0, 0, 90});
    auto AddClockMark = [&](double Angle, double Radius, double Length, double Width)
    {
        const FRotator Rotation(Angle, 0, 0);
        Box(Clock, FVector(0, -5, 0) + Rotation.RotateVector({0, 0, Radius}), {Width, .6, Length}, TEXT("walnut"), false)
            ->SetRelativeRotation(Rotation);
    };
    for (int Hour = 0; Hour < 12; ++Hour)
        AddClockMark(Hour * 30, 22, 4, 1);
    AddClockMark(21, 8, 16, 1.6);
    AddClockMark(246, 10, 20, 1);
    Shape(Clock, Sphere, {0, -5.5, 0}, {3, 2, 3}, TEXT("brass"), false);
}
