#pragma once
#include "CoreMinimal.h"

class UProceduralMeshComponent;

struct FSABedPose
{
    double Spread = 0, Smooth = 0, Left = 0, Right = 0, Roll = 0;
    double Gather = 0, Tumble = 0, Separate = 0, Drum = 0;
    bool Basket = false;
};

// One persistent grid per fabric. All distances are in cm and mass is in kg.
class FSABedCloth
{
  public:
    void Build(AActor *Owner, int Layer);
    void Jumble(int Load);
    void Drape(const FSABedPose &Pose, const FTransform &Frame, double Delta, bool Reset = false);
    UProceduralMeshComponent *Mesh = nullptr;

  private:
    static constexpr int Width = 49, Height = 33;
    struct FLink
    {
        int A, B;
        double Length, Stiffness;
    };
    TArray<FLink> Links;
    TArray<FVector2D> UV, SurfaceUV;
    TArray<FVector> Points, Previous, Goals, Normals, Ball, Tumbled;
    TArray<double> Folds;
    FVector BundleOffset, JumbledOffset;
    FVector Travel = FVector::ZeroVector;
    double Remainder = 0, Length = 0, Mass = 0;
    int Index = 0;
    void Solve(const FSABedPose &Pose, const FVector &Force);
    FVector Fit(const FSABedPose &Pose, int I) const;
    void Draw();
};
