#include "SABedCloth.h"
#include "ProceduralMeshComponent.h"

void FSABedCloth::Build(AActor *Owner, int Layer)
{
    Mesh = NewObject<UProceduralMeshComponent>(Owner);
    Mesh->SetupAttachment(Owner->GetRootComponent());
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->RegisterComponent();
    Index = Layer;
    Length = Index == 2 ? 108 : 180 - 18 * Index;
    const double Density[] = {.135, .44, .29}; // kg per square metre
    Mass = Density[Index] * 2.4 * Length / 100;
    constexpr int Count = Width * Height;
    Points.SetNumZeroed(Count);

    Goals.SetNumUninitialized(Count);
    const double DX = 240. / (Width - 1), DY = Length / (Height - 1);
    for (int J = 0; J < Height; ++J)
        for (int I = 0; I < Width; ++I)
        {
            const int K = J * Width + I;
            const double X = I * DX, Y = J * DY;
            UV.Add({X / 100, Y / 100});
            if (I) Links.Add({K - 1, K, DX, 1});
            if (J) Links.Add({K - Width, K, DY, 1});
            if (I && J)
            {
                const double Diagonal = FMath::Sqrt(DX * DX + DY * DY);
                Links.Add({K - Width - 1, K, Diagonal, .5});
                Links.Add({K - Width, K - 1, Diagonal, .5});
            }
            // Align adjoining folds by distance from the foot, even on the shorter throw.
            const double D = Length - Y;
            const double Pleat = FMath::Sin(.17 * X + 1.8 * FMath::Cos(.08 * D));
            Folds.Add(Pleat * FMath::Sin(.07 * D + X * .04) + .6 * FMath::Cos(.21 * D - .08 * X));
        }
    Jumble(0);
    Ball = Tumbled;
    BundleOffset = JumbledOffset;
}

void FSABedCloth::Jumble(int Load)
{
    // The seeded rotation gives the two loads different positions and orientations.
    FRandomStream Stream(931 * Load + Index * 109 + 17);
    const int Slot = (Load + (Load == 3 ? 2 : 1) * Index) % 3;
    const double Angle = (Slot + .16 * Load) * 2 * UE_DOUBLE_PI / 3;
    JumbledOffset = {7 * FMath::Cos(Angle), 11 * FMath::Sin(Angle), 5. * (Slot - 1)};
    const FQuat Twist = FRotator(Stream.RandRange(-80.f, 80.f), Stream.RandRange(-170.f, 170.f), 0).Quaternion();
    Tumbled.Reset();
    for (int K = 0; K < UV.Num(); ++K)
    {
        // Wrap successive folds around the core, with a pleated outer surface.
        const double U = UV[K].X, V = UV[K].Y;
        const double A = U * 7.6 + .44 * FMath::Sin(V * 13) + Index;
        const double B = V * 7.1 + .32 * FMath::Cos(U * 14) + Index;
        const double R = 10.5 + Index + 1.9 * Folds[K] + .9 * FMath::Sin(U * 29 + V * 18);
        const double Ring = R * FMath::Cos(B);
        Tumbled.Add(Twist.RotateVector({Ring * FMath::Cos(A), Ring * FMath::Sin(A), R * FMath::Sin(B)}));
    }
}

FVector FSABedCloth::Fit(const FSABedPose &Pose, int I) const
{
    const double X = 100 * UV[I].X - 120, Y = 100 * UV[I].Y;
    const double U = Y / Length, Side = FMath::Sign(X);
    const double Loose = 1 - Pose.Spread;
    const double Smooth = FMath::SmoothStep(0., .24, Pose.Smooth * 1.24 - (1 - U));
    const double Fold = Folds[I];
    const double Wave = FMath::Sin(Pose.Spread * UE_DOUBLE_PI);
    const double Shift = 12 * FMath::Sin(.042 * X) + 3 * Fold;
    const double Bunch = (.43 + Shift / 180) * (Length - Y) * Loose;
    const double Puff = Index == 1 ? .85 * FMath::Abs(FMath::Sin(.14 * X) * FMath::Sin(.14 * Y)) : 0.;
    double Z = 1.3 + (2.6 + 1.7 * Loose) * Index + Puff + (1 - Smooth) * (2 + Fold) * (1.6 + 3.4 * Loose) +
               Fold * .24 + Wave * (15 + 10 * FMath::Sin((Length - Y) / 36));
    double Along = 120 - Length + Y + Bunch;
    // Rotate the hem through a half turn around the crease. The lip keeps a rounded edge.
    const double Lip = FMath::Max(0., 17 - Y);
    const double Angle = UE_DOUBLE_PI * Pose.Roll;
    Along += Lip * (1 - FMath::Cos(Angle));
    Z += Lip * FMath::Sin(Angle) + Pose.Roll * FMath::Min(1., Lip * .35) * 2.1;
    const double Edge = 85 + 1.6 * Index;
    const double Over = FMath::Max(0., FMath::Abs(X) - Edge);
    const double Tuck = FMath::SmoothStep(0., .32, (X < 0 ? Pose.Left : Pose.Right) * 1.32 - U);
    const double Under = FMath::Max(0., Over - 24 - Index * 2);
    const double Foot = FMath::Max(0., Along - 99 - Index);
    Along -= Foot * .78;
    Z -= FMath::Max(Over - Tuck * Under, Foot);
    const double Across = X - Side * (.84 * Over + Tuck * (Under + .12 * Over)) +
                          Loose * (4 * FMath::Sin(.075 * (Length - Y)) + Fold);
    return {Across, Along, Z};
}

void FSABedCloth::Drape(const FSABedPose &Pose, const FTransform &Frame, double Delta, bool Reset)
{
    const FVector Offset = FMath::Lerp(BundleOffset, JumbledOffset, Pose.Tumble) * (1 - Pose.Separate);
    for (int I = 0; I < Points.Num(); ++I)
    {
        const FVector Folded = FMath::Lerp(Ball[I], Tumbled[I], Pose.Tumble) + Offset;
        Goals[I] = Folded;
        if (Pose.Gather < 1)
            Goals[I] = FMath::Lerp(Fit(Pose, I), Folded, Pose.Gather);
    }
    constexpr double Step = 1. / 60;
    const FVector Speed = ((Frame.GetLocation() - Mesh->GetComponentLocation()) / FMath::Max(Delta, Step))
                              .GetClampedToMaxSize(350);
    const FVector Inertia = Frame.InverseTransformVectorNoScale((Travel - Speed).GetClampedToMaxSize(140));
    Travel = Speed;
    Mesh->SetWorldTransform(Frame);
    if (Reset)
    {
        Points = Previous = Goals;
        Travel = FVector::ZeroVector;
        Remainder = 0;
    }
    Remainder += FMath::Min(.1, Delta);
    const FVector Gravity = Frame.InverseTransformVectorNoScale({0, 0, -980}) * Step * Step;
    bool First = true;
    while (Remainder >= Step)
    {
        Solve(Pose, Gravity + (First && !Reset ? Inertia * Step : FVector::ZeroVector));
        Remainder -= Step;
        First = false;
    }
    Draw();
}

void FSABedCloth::Solve(const FSABedPose &Pose, const FVector &Force)
{
    // Damped Verlet integration with warp, weft and diagonal distance constraints.
    // Contact with the hands and mattress guides folds, without changing rest lengths.
    for (int I = 0; I < Points.Num(); ++I)
    {
        const FVector Here = Points[I];
        Points[I] += (Here - Previous[I]) * .87 + Force;
        Previous[I] = Here;
    }
    const double Stiffness = FMath::Lerp(.51, .049 + .039 / Mass, Pose.Gather);
    for (int Pass = 0; Pass < 4; ++Pass)
    {
        for (const auto &Link : Links)
        {
            const FVector Between = Points[Link.B] - Points[Link.A];
            const double Factor = .5 * Link.Stiffness * (1 - Link.Length / FMath::Max(.001, Between.Size()));
            Points[Link.A] += Between * Factor;
            Points[Link.B] -= Between * Factor;
        }
        for (int I = 0; I < Points.Num(); ++I)
        {
            FVector &P = Points[I];
            P += (Goals[I] - P) * Stiffness;
            if (Pose.Gather == 0 && Goals[I].Z > -10 && FMath::Abs(P.X) < 85 && P.Y < 100)
                P.Z = FMath::Max(P.Z, .7 + 2.6 * Index);
            if (Pose.Basket)
            {
                P.Z = FMath::Max(P.Z, -17.);
                const double D = FMath::Square(P.X / 19) + FMath::Square(P.Y / 25);
                if (D > 1 && P.Z < 6)
                {
                    P.X /= FMath::Sqrt(D);
                    P.Y /= FMath::Sqrt(D);
                }
            }
            if (Pose.Drum > 0)
                P = P.GetClampedToMaxSize(25 - 8.5 * Pose.Drum);
        }
    }
}

void FSABedCloth::Draw()
{
    // Smooth the simulation grid with one subdivision pass. The reverse side needs
    // its own normals when the player turns a hem over or cradles a bundle.
    constexpr int Columns = 2 * Width - 1, Rows = 2 * Height - 1, Count = Columns * Rows;
    TArray<FVector> Surface;
    Surface.SetNumUninitialized(2 * Count);
    Normals.SetNumUninitialized(2 * Count);
    TArray<FProcMeshTangent> Tangents;
    Tangents.SetNumUninitialized(2 * Count);
    const auto Refine = [](const FVector &A, const FVector &B, const FVector &C, int I, int End)
    {
        if (I % 2)
            return (B + C) * .5;
        if (I == 0 || I == End)
            return B;
        return (A + 6 * B + C) * .125;
    };
    for (int X = 0; X < Columns; ++X)
    {
        FVector Line[Height];
        for (int Y = 0; Y < Height; ++Y)
        {
            const int I = Y * Width + X / 2;
            Line[Y] = Refine(Points[I - (X > 1)], Points[I], Points[I + (X < Columns - 1)], X, Columns - 1);
        }
        for (int Y = 0; Y < Rows; ++Y)
        {
            const int J = Y / 2, I = Y * Columns + X;
            Surface[I] = Surface[I + Count] = Refine(Line[J - (Y > 1)], Line[J], Line[J + (Y < Rows - 1)], Y, Rows - 1);
        }
    }
    const bool Create = !Mesh->GetNumSections();
    if (Create)
        SurfaceUV.SetNumUninitialized(2 * Count);
    for (int I = 0; I < Count; ++I)
    {
        const int X = I % Columns, Y = I / Columns;
        const FVector Across = Surface[I + (X < Columns - 1)] - Surface[I - (X > 0)];
        const FVector Along = Surface[I + (Y < Rows - 1) * Columns] - Surface[I - (Y > 0) * Columns];
        Normals[I] = (Across ^ Along).GetSafeNormal();
        Normals[I + Count] = -Normals[I];
        Tangents[I] = Tangents[I + Count] = FProcMeshTangent(Across.GetSafeNormal(), false);
        if (Create)
            SurfaceUV[I] = SurfaceUV[I + Count] = {X * 2.4 / (Columns - 1), Y * Length / (100 * (Rows - 1))};
    }
    if (!Create)
    {
        Mesh->UpdateMeshSection_LinearColor(0, Surface, Normals, SurfaceUV, {}, Tangents);
        return;
    }
    TArray<int32> Faces;
    for (int I = Columns; I < Count; ++I)
        if (I % Columns)
        {
            const int J = I + Count;
            Faces.Append({I - Columns - 1, I - 1, I, I, I - Columns, I - Columns - 1,
                          J, J - 1, J - Columns - 1, J - Columns - 1, J - Columns, J});
        }
    Mesh->CreateMeshSection_LinearColor(0, Surface, Faces, Normals, SurfaceUV, {}, Tangents, false);
}
