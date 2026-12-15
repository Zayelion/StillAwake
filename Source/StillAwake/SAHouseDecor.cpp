#include "SAHouse.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

namespace
{
template <typename T>
T *LoadDecor(const TCHAR *Name)
{
    const FString Path = FString::Printf(TEXT("/Game/StillAwake/%s.%s"), Name, *FPaths::GetCleanFilename(Name));
    auto *Asset = LoadObject<T>(nullptr, *Path);
    checkf(Asset, TEXT("Missing house asset %s"), *Path);
    return Asset;
}
}

UStaticMeshComponent *ASAHouse::AddFurnishing(ASAProp *Parent, const TCHAR *Name, FVector Position, bool Solid)
{
    return Shape(Parent, LoadDecor<UStaticMesh>(Name), Position, FVector(100), {}, Solid);
}

UStaticMeshComponent *ASAHouse::AddPrint(ASAProp *Parent, const TCHAR *Material, FVector Position, FVector2D Size,
                                          FRotator Rotation)
{
    auto *Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
    auto *Print = Shape(Parent, Plane, Position, {Size.X, Size.Y, 100}, {}, false);
    Print->SetRelativeRotation(Rotation);
    Print->SetCastShadow(false);
    Print->SetMaterial(0, LoadDecor<UMaterialInterface>(Material));
    return Print;
}

void ASAHouse::AddLandscape(ASAProp *Parent, const TCHAR *Material, FVector Center, double Width, double Yaw)
{
    const FRotator Facing(0, Yaw, 0);
    const double Height = Width * 2 / 3;
    auto AddLayer = [&](double Depth, double Border, double Thickness, const TCHAR *Finish)
    {
        Box(Parent, Center + Facing.RotateVector({0, Depth, 0}), {Width + Border, Thickness, Height + Border},
            Finish, false)->SetRelativeRotation(Facing);
    };
    AddLayer(0, 17, 4, TEXT("walnut"));
    AddLayer(2, 13, 1, TEXT("brass"));
    AddLayer(2.6, 10, 1, TEXT("linen"));
    AddPrint(Parent, Material, Center + Facing.RotateVector({0, 3.2, 0}), {Width, Height}, {0, Yaw, 90});
}

void ASAHouse::AddCurtains(ASAProp *Parent, FVector Position, double Width, double Yaw)
{
    const FRotator Facing(0, Yaw, 0);
    auto *Drapes = AddFurnishing(Parent, TEXT("Bedroom/SM_Drapes"), Position + Facing.RotateVector({0, 13, 0}), false);
    Drapes->SetRelativeRotation(Facing);
    Drapes->SetRelativeScale3D({Width / 182, .71, 1});
}
