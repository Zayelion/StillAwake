#include "SAHouse.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void ASAHouse::FurnishUpstairs()
{
    auto Place = [this](const TCHAR *Id, float X, float Y, float Height = 0, float Yaw = 0)
    {
        constexpr float DeckHeight = 342;
        return Group(Id, {X, Y, DeckHeight + Height}, Yaw);
    };
    // Keep the desktop props out of the inspectable desk's bounding box.
    AddFurnishing(Place(TEXT("upstairs.child.desk"), 345, -222), TEXT("House/SM_WritingDesk"));
    auto *Supplies = Place(TEXT("upstairs.desk.supplies"), 345, -222, 72.5);
    AddFurnishing(Supplies, TEXT("House/SM_Stationery"), {9, 0, 0}, false)->SetRelativeScale3D(FVector(.75));
    AddFurnishing(Supplies, TEXT("Bedroom/SM_TableLamp"), {40, -12, 0}, false)->SetRelativeScale3D(FVector(.72));
    AddFurnishing(Place(TEXT("upstairs.child.doll"), 304, -214, 72.5, 90), TEXT("House/SM_Doll"), {}, false);

    auto *Drawing = Place(TEXT("upstairs.child.drawing"), 268, -174, 133);
    Box(Drawing, {}, {5, 43, 38}, TEXT("oak"), false);
    Box(Drawing, {2.62, 0, 0}, {1, 39, 34}, TEXT("linen"), false);
    for (double Side : {-1., 1.})
        Box(Drawing, {3.35, Side * 14, 15.5}, {.25, 8, 2.5}, TEXT("jute"), false)
            ->SetRelativeRotation({0, 0, Side * 29});
    AddPrint(Drawing, TEXT("House/M_Drawing"), {3.25, 0, 0}, {36, 31}, {0, -90, 90});

    AddFurnishing(Place(TEXT("upstairs.bath.vanity"), 153, -105), TEXT("House/SM_Vanity"));
    AddFurnishing(Place(TEXT("upstairs.bath.toilet"), 63, -99, 0, 90), TEXT("House/SM_Toilet"));
    AddFurnishing(Place(TEXT("upstairs.bath.tub"), 45, 15, 0, 90), TEXT("House/SM_Bath"))
        ->SetRelativeScale3D({.96, 1, 1});
    AddFurnishing(Place(TEXT("upstairs.bath.rail"), 120, 127, 123), TEXT("House/SM_TowelRail"), {}, false);
    AddFurnishing(Place(TEXT("upstairs.bath.towel"), 120, 121, 122), TEXT("House/SM_Towel"), {}, false);
    AddFurnishing(Place(TEXT("upstairs.bath.mat"), 149, 27), TEXT("House/SM_BathMat"), {}, false);

    FurnishBedroom();

    AddFurnishing(Place(TEXT("upstairs.ensuite.shower"), 730, -403), TEXT("House/SM_Shower"));
    AddFurnishing(Place(TEXT("upstairs.ensuite.vanity"), 832, -192, 0, 180), TEXT("House/SM_Vanity"))
        ->SetRelativeScale3D({107. / 91., .9, 1});
    AddFurnishing(Place(TEXT("upstairs.ensuite.toilet"), 875, -430, 0, 180), TEXT("House/SM_Toilet"));
    AddFurnishing(Place(TEXT("upstairs.ensuite.mat"), 801, -285), TEXT("House/SM_BathMat"), {}, false)
        ->SetRelativeScale3D({.92, .95, 1});
    AddFurnishing(Place(TEXT("upstairs.walkin.shelves"), 543, -436), TEXT("House/SM_LinenShelf"));
    AddFurnishing(Place(TEXT("upstairs.gallery.bench"), 746, -135), TEXT("House/SM_HallBench"));

    AddFurnishing(Place(TEXT("upstairs.rear.shelf"), 1690, -68, 0, 180), TEXT("House/SM_Bookcase"));
    AddFurnishing(Place(TEXT("upstairs.media.console"), 2270, -100, 0, 180), TEXT("House/SM_MediaConsole"));
    auto *Seat = Place(TEXT("upstairs.media.seat"), 2270, -283);
    auto *Sofa = AddFurnishing(Seat, TEXT("House/SM_LoungeSofa"));
    Sofa->SetRelativeRotation({0, 180, 0});
    Sofa->SetRelativeScale3D({.57, .74, .84});
    AddPrint(Seat, TEXT("House/M_HallRug"), {0, 78, 1.1}, {233, 155});

    AddFurnishing(Place(TEXT("upstairs.rear.bath.vanity"), 1911, -758), TEXT("House/SM_Vanity"))
        ->SetRelativeScale3D({72. / 91., .9, 1});
    AddFurnishing(Place(TEXT("upstairs.rear.bath.toilet"), 2002, -758, 0, 180), TEXT("House/SM_Toilet"));
    auto *RearMat =
        AddFurnishing(Place(TEXT("upstairs.rear.bath.mat"), 1950, -701), TEXT("House/SM_BathMat"), {}, false);
    RearMat->SetRelativeScale3D({.91, .92, 1});
    RearMat->SetMaterialByName(TEXT("sage"), Materials.FindChecked(TEXT("slate")));
}
