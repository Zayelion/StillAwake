#include "SAHouse.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Scene.h"
#include "Materials/MaterialInstanceDynamic.h"

void ASAHouse::AddFixture(const FString &Id, FVector Position, float Lumens, float Radius, const FLinearColor &Color,
                          bool CeilingLight)
{
    auto *Fixture = Group(Id, Position);
    if (CeilingLight)
        AddFurnishing(Fixture, TEXT("House/SM_OpalLight"), {}, false)->SetCastShadow(false);

    auto *Light = NewObject<UPointLightComponent>(Fixture);
    Fixture->AddInstanceComponent(Light);
    Light->SetupAttachment(Fixture->GetRootComponent());
    Light->SetMobility(EComponentMobility::Movable);
    // Separate the light source from the plaster to soften the hotspot above the shade.
    if (CeilingLight)
        Light->SetRelativeLocation({0, 0, -37});
    Light->SetIntensityUnits(ELightUnits::Lumens);
    const float ExposureScale = .074f; // The first-person camera uses fixed exposure.
    const float Intensity = Lumens * ExposureScale;
    Light->SetIntensity(Intensity);
    Light->SetLightColor(Color);
    Light->SetAttenuationRadius(Radius);
    Light->SetSourceRadius(14);
    Light->SetSoftSourceRadius(21);
    Light->SetShadowBias(.38f);
    Light->SetShadowSlopeBias(.45f);
    Light->SetCastShadows(CeilingLight);
    Light->RegisterComponent();
    Lights.Add(Light);
    FixtureLumens.Add(Intensity);
}

void ASAHouse::ApplyBrightness(float Value, bool /*Dawn*/)
{
    BrightnessScale = Value;
    for (int Index = 0; Index < Lights.Num(); ++Index)
        Lights[Index]->SetIntensity(FixtureLumens[Index] * Value);
    ApplySleepBrightness();
}

void ASAHouse::DetailFirstFloor()
{
    const FLinearColor Warm(1, .78f, .55f);
    const FLinearColor Neutral(1, .89f, .76f);
    AddFixture(TEXT("light.frontporch"), {-113, 0, 274}, 1150, 410, Warm);
    AddFixture(TEXT("light.backporch"), {1190, 133, 281}, 1050, 430, Warm);
    AddFixture(TEXT("light.foyer"), {170, 0, 282}, 1570, 525, Warm);
    AddFixture(TEXT("light.dining"), {218, -300, 282}, 1670, 455, Warm);
    AddFixture(TEXT("light.study"), {220, 298, 282}, 1480, 445, Warm);
    AddFixture(TEXT("light.powder"), {534, -185, 282}, 750, 245, Neutral);
    AddFixture(TEXT("light.living"), {946, 50, 282}, 2100, 540, Warm);
    AddFixture(TEXT("light.kitchen"), {890, -185, 282}, 2620, 530, Neutral);
    AddFixture(TEXT("light.breakfast"), {1554, -175, 282}, 1730, 455, Warm);
    AddFixture(TEXT("light.rearEntry"), {1640, -348, 282}, 1330, 425, Warm);
    AddFixture(TEXT("light.laundry"), {1685, -566, 282}, 1175, 310, Neutral);
    AddFixture(TEXT("light.garageNear"), {2070, -400, 282}, 2300, 560, Neutral);
    AddFixture(TEXT("light.garageFar"), {2330, -287, 282}, 2250, 545, Neutral);
    AddFixture(TEXT("light.storage"), {2190, -719, 282}, 850, 410, Warm);
    const FLinearColor Moonlight(.36f, .56f, 1);
    AddFixture(TEXT("light.deck"), {1406, 341, 202}, 680, 364, Moonlight, false);
    AddFixture(TEXT("light.stairs"), {596, 154, 133}, 405, 305, Moonlight, false);
    AddFixture(TEXT("light.hearth"), {896, 319, 207}, 415, 322, Moonlight, false);
    AddFixture(TEXT("light.counter"), {815, -330, 165}, 198, 260, Moonlight, false);

    auto *Sash = Props.FindChecked(TEXT("living.window")).Get();
    Box(Sash, {7, 130, -20}, {6, 10, 20}, TEXT("brass"), false);
    Box(Sash, {12, 130, -14}, {6, 8, 13}, TEXT("brass"), false);

    auto *Runner = Group(TEXT("foyer.runner"), {219, 0, 1.35});
    AddPrint(Runner, TEXT("House/M_HallRug"), {}, {344, 93});
    auto *Rug = Group(TEXT("living.rug"), {948, 219, 1.35});
    AddPrint(Rug, TEXT("Bedroom/M_BedroomRug"), {}, {299, 236}, {0, 90, 0});
    AddLandscape(Props.FindChecked(TEXT("living.hearth")), TEXT("House/M_Harbor"), {0, 2, 158}, 71, 180);
    auto *Dining = Props.FindChecked(TEXT("dining.sideboard")).Get();
    AddLandscape(Dining, TEXT("Bedroom/M_BedroomLake"), {0, -20, 188}, 137);
    AddPrint(Dining, TEXT("House/M_HallRug"), {-62, 124, 1.1}, {297, 199});

    auto *Desk = Group(TEXT("study.desk"), {289, 416, 0}, 180);
    AddFurnishing(Desk, TEXT("House/SM_WritingDesk"))->SetRelativeScale3D({1.27, 1.16, 1.09});
    AddFurnishing(Desk, TEXT("House/SM_Stationery"), {0, 0, 79}, false);
    auto *Lamp = AddFurnishing(Desk, TEXT("Bedroom/SM_TableLamp"), {-51, -8, 79}, false);
    Lamp->SetCastShadow(false);
    Lamp->SetMaterialByName(TEXT("shade"), Materials.FindChecked(TEXT("lampGlass")));
    AddFixture(TEXT("light.desk"), {340, 424, 120}, 185, 171, Warm, false);
    AddLandscape(Desk, TEXT("House/M_Harbor"), {0, -42, 176}, 119);
    auto *StudyChair = Group(TEXT("study.chair"), {132, 311, 0}, 90);
    AddFurnishing(StudyChair, TEXT("House/SM_LoungeChair"))->SetRelativeScale3D({.815, .96, 1});
    AddPrint(StudyChair, TEXT("Bedroom/M_BedroomRug"), {0, -79, 1.1}, {204, 277});
    auto *Books = Group(TEXT("study.books"), {397, 309, 0}, 90);
    AddFurnishing(Books, TEXT("House/SM_Bookcase"))->SetRelativeScale3D({1.2, 1.23, 1.22});
    AddFurnishing(Books, TEXT("Bedroom/SM_Bouquet"), {34, 1, 169.6}, false);

    auto *Powder = Group(TEXT("powder.fixtures"), {446, -193, 0}, -90);
    AddFurnishing(Powder, TEXT("House/SM_Vanity"), {26, 20, 0})->SetRelativeScale3D({.47, .76, 1});
    auto *Toilet = AddFurnishing(Powder, TEXT("House/SM_Toilet"), {-28, 24, 0});
    Toilet->SetRelativeRotation({0, 90, 0});
    Toilet->SetRelativeScale3D({.94, .88, 1});

    auto *Deck = Group(TEXT("deck.table"), {1332, 324, 1.6});
    AddFurnishing(Deck, TEXT("House/SM_PorchTable"))->SetRelativeScale3D({1.23, 1.38, 1});
    AddFurnishing(Deck, TEXT("Bedroom/SM_Bouquet"), {-29, 0, 79.5}, false);
    auto *Bench = Group(TEXT("deck.bench"), {1425, 436, 1.6}, 180);
    AddFurnishing(Bench, TEXT("House/SM_HallBench"));

    for (float X : {1598.f, 1810.f})
    {
        auto *Appliance = Group(FString::Printf(TEXT("laundry.appliance.%d"), int(X)), {X, -585, 0},
                                X < 1700 ? -90 : 90);
        AddFurnishing(Appliance, TEXT("House/SM_FrontLoader"));
        if (X < 1700)
            AddFurnishing(Group(TEXT("laundry.linens"), {X, -585, 90}, -90), TEXT("House/SM_WashLinens"), {}, false);
        if (X > 1700)
            AddFurnishing(Appliance, TEXT("House/SM_WashSupplies"), {0, 0, 90}, false);
    }
    auto *Mudroom = Group(TEXT("rearEntry.hooks"), {1849, -280, 0}, 90);
    AddFurnishing(Mudroom, TEXT("House/SM_MudroomHooks"), {}, false);
    auto *Vehicle = Group(TEXT("garage.car"), {2230, -418, 0});
    AddFurnishing(Vehicle, TEXT("House/SM_StationWagon"));
    auto *Rack = Group(TEXT("garage.storageShelves"), {2230, -752, 0});
    AddFurnishing(Rack, TEXT("House/SM_GarageShelves"));
}
