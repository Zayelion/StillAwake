#pragma once
#include "CoreMinimal.h"
#include "Core/SAChores.h"

enum class ESAWork
{
    Wash, Wipe, Stir, Sweep, Vacuum, Mirror, Scrub, Bowl, Bag, Bin, Dust, Tub, Upholstery, Fixture,
    Washer, Dryer, Trim, Move, Fridge, Cup, Curtain, Ornament, SetPillowAside, Strip, WashLoad, DryLoad, FillBasket, LiftBasket,
    SetBasketDown, TakeLayer, Spread, Smooth, TuckLeft, TuckRight, Roll, PlacePillow
};

struct FSAWorkStep
{
    ESAWork Motion;
    FString Target;
    FVector Point;
    FVector Stand;
    FString Hint;
    float Duration = 2.2f;
    int Item = INDEX_NONE;

    bool NeedsHands() const
    {
        using enum ESAWork;
        return Motion == Bin || Motion == WashLoad || Motion == DryLoad || Motion == FillBasket ||
               Motion == SetBasketDown || (Motion == Spread && Item != INDEX_NONE);
    }
};

struct FSAChore
{
    TArray<FSAWorkStep> Steps;
    int Index = 0;
    const FSAWorkStep &Current() const { return Steps[Index]; }
};

const TCHAR *GetChoreId(SA::Chore Job);
FSAChore PlanWork(SA::Assignment Assignment);
