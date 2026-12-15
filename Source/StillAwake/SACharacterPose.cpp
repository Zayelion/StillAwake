#include "SACharacter.h"
#include "SAGameMode.h"
#include "SAHouse.h"
#include "Camera/CameraComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkinnedAsset.h"
#include "Engine/World.h"
#include "Math/RotationMatrix.h"

namespace
{
constexpr double StickerContact = .32;

struct FLimb
{
    double Side;
    FName Thigh, Shin, Foot, Upper, Lower, Hand, Thumb, ThumbTip;
    FName Fingers[4], Middle[4], Distal[4];
};

const FLimb Limbs[] = {
    {-1, TEXT("thigh_l"), TEXT("shin_l"), TEXT("foot_l"), TEXT("upper_l"), TEXT("lower_l"), TEXT("hand_l"),
     TEXT("thumb_l"), TEXT("thumbtip_l"), {TEXT("digit0_l"), TEXT("digit1_l"), TEXT("digit2_l"), TEXT("digit3_l")},
     {TEXT("tip0_l"), TEXT("tip1_l"), TEXT("tip2_l"), TEXT("tip3_l")},
     {TEXT("distal0_l"), TEXT("distal1_l"), TEXT("distal2_l"), TEXT("distal3_l")}},
    {1, TEXT("thigh_r"), TEXT("shin_r"), TEXT("foot_r"), TEXT("upper_r"), TEXT("lower_r"), TEXT("hand_r"),
     TEXT("thumb_r"), TEXT("thumbtip_r"), {TEXT("digit0_r"), TEXT("digit1_r"), TEXT("digit2_r"), TEXT("digit3_r")},
     {TEXT("tip0_r"), TEXT("tip1_r"), TEXT("tip2_r"), TEXT("tip3_r")},
     {TEXT("distal0_r"), TEXT("distal1_r"), TEXT("distal2_r"), TEXT("distal3_r")}}
};

// All targets are in mesh space. Solve the elbow/knee on the circle connecting the two bone lengths.
struct FBodyPose
{
    UPoseableMeshComponent &Mesh;
    const TArray<FTransform> &Rest;
    TArray<FTransform> &Pose;

    FVector Origin(FName Name) const { return Rest[Mesh.GetBoneIndex(Name)].GetLocation(); }

    void Place(FName Name, FVector Joint, FQuat Rotation)
    {
        const int32 Index = Mesh.GetBoneIndex(Name);
        Pose[Index] = FTransform(Rotation * Rest[Index].GetRotation(), Joint);
    }

    FVector Bend(FName First, FName Second, FName End, FVector Start, FVector Target, FVector Pole)
    {
        const FVector Upper = Origin(Second) - Origin(First);
        const FVector Lower = Origin(End) - Origin(Second);
        const FVector Axis = (Target - Start).GetSafeNormal();
        const double Reach = FMath::Clamp((Target - Start).Size(), FMath::Abs(Upper.Size() - Lower.Size()) + .1,
                                          Upper.Size() + Lower.Size() - .1);
        const double Along = (Upper.SizeSquared() - Lower.SizeSquared() + Reach * Reach) / (2 * Reach);
        const double Height = FMath::Sqrt(FMath::Max(0., Upper.SizeSquared() - Along * Along));
        const FVector Joint = Start + Axis * Along + FVector::VectorPlaneProject(Pole, Axis).GetSafeNormal() * Height;
        const FVector Tip = Start + Axis * Reach;
        Place(First, Start, FQuat::FindBetweenNormals(Upper.GetSafeNormal(), (Joint - Start).GetSafeNormal()));
        Place(Second, Joint, FQuat::FindBetweenNormals(Lower.GetSafeNormal(), (Tip - Joint).GetSafeNormal()));
        return Tip;
    }

    void Flex(const FLimb &Limb, FVector Wrist, FQuat Rotation, double Curl)
    {
        Place(Limb.Hand, Wrist, Rotation);
        const auto BendJoint = [&](FName Parent, FName Joint, FQuat Bend)
        {
            const int32 Index = Mesh.GetBoneIndex(Parent);
            const FQuat Turn = Pose[Index].GetRotation() * Rest[Index].GetRotation().Inverse();
            const FVector Offset = Origin(Joint) - Rest[Index].GetLocation();
            Place(Joint, Pose[Index].GetLocation() + Turn.RotateVector(Offset), Turn * Bend);
        };
        // Spread the thumb along a flat surface, then oppose the fingers as the grip closes.
        const double Spread = FMath::Max(0., 1 - 3 * Curl);
        BendJoint(Limb.Hand, Limb.Thumb, FQuat(FVector::ForwardVector, Limb.Side * .32 * Spread) *
                                         FQuat(FVector::RightVector, .46 * Curl - .19 * Spread));
        BendJoint(Limb.Thumb, Limb.ThumbTip, FQuat(FVector::RightVector, .39 * Curl));
        for (int Index = 0; Index < 4; ++Index)
        {
            const double Angle = -Limb.Side * Curl * (.68 + Index * .067);
            const double Fan = (Index - 1.5) * (.031 * Spread - .017 * Curl);
            BendJoint(Limb.Hand, Limb.Fingers[Index], FQuat(FVector::RightVector, Fan) *
                                                     FQuat(FVector::ForwardVector, Angle));
            BendJoint(Limb.Fingers[Index], Limb.Middle[Index], FQuat(FVector::ForwardVector, Angle * 1.33));
            BendJoint(Limb.Middle[Index], Limb.Distal[Index], FQuat(FVector::ForwardVector, Angle * .72));
        }
    }
};

double Ease(double Start, double End, double T)
{
    return FMath::SmoothStep(Start, End, T);
}

FQuat OrientHand(double Side, FVector Fingers, FVector Back)
{
    return FRotationMatrix::MakeFromZY(-Fingers, Side * Back).ToQuat();
}
}

void ASACharacter::ReleaseSticker()
{
    if (auto *Sticker = HeldSticker.Get())
        Sticker->SetActorLocation(ReachPoint);
    HeldSticker.Reset();
}

void ASACharacter::Reach(ESAAction Next, FVector Point, AActor *Sticker)
{
    ReleaseSticker();
    Action = Next;
    ActionAge = 0;
    ReachPoint = Point;
    HeldSticker = Sticker;
}

bool ASACharacter::IsReaching() const
{
    return (Action == ESAAction::Read && ActionAge < .38f) || (Action == ESAAction::LieDown && ActionAge < .62f);
}

void ASACharacter::PoseBody(ASAGameMode &Game, float Delta, FVector Travel)
{
    const bool Visible = (Game.Stage == ESAStage::Day && !Game.IsInspectingCloset()) ||
                         Game.Stage == ESAStage::Hunt || Game.Stage == ESAStage::HuntResult ||
                         Game.Stage == ESAStage::Sleep;
    Body->SetVisibility(Visible);
    if (!Visible || !Body->GetSkinnedAsset())
        return;
    // The mesh bounds use the standing pose. Keep extended hands visible when leaning over a surface.
    const float BoundsScale = Game.IsDoingTask() || Game.IsCarrying() || Game.HasMug() ? 8.f : 2.f;
    if (Body->BoundsScale != BoundsScale)
        Body->SetBoundsScale(BoundsScale);
    const auto &Skeleton = Body->GetSkinnedAsset()->GetRefSkeleton();
    if (RestPose.IsEmpty())
    {
        RestPose = Skeleton.GetRefBonePose();
        for (int Index = 1; Index < RestPose.Num(); ++Index)
            RestPose[Index] *= RestPose[Skeleton.GetParentIndex(Index)];
    }
    auto &Bones = Body->BoneSpaceTransforms;
    Bones = RestPose;
    FBodyPose Pose{*Body, RestPose, Bones};
    ActionAge += Delta;
    if (ActionAge > .75f && Action != ESAAction::LieDown)
        Action = ESAAction::Idle;
    const double ReachAmount = Ease(0, .29, ActionAge) * (1 - Ease(.40, .73, ActionAge));
    const double Sit = Action == ESAAction::LieDown ? Ease(.13, .86, ActionAge) : 0.;
    if (Sit > 0)
        Camera->SetRelativeLocation({0, 0, 77 - 38 * Sit});

    const double Distance = Travel.Size2D();
    const double Speed = Distance / FMath::Max(.001f, Delta);
    const float Moving = Game.CanMove() ? FMath::Clamp(float(Speed / 170), 0.f, 1.f) : 0.f;
    Pace = FMath::FInterpConstantTo(Pace, Moving, Delta, 6.f);
    if (Moving > .01f)
    {
        StepDirection = GetActorTransform().InverseTransformVectorNoScale(Travel).GetSafeNormal2D();
        Stride = FMath::Fmod(Stride + float(Distance * UE_TWO_PI / FMath::Clamp(119. + Speed * .07, 120., 170.)), UE_TWO_PI);
    }
    const double Wave = FMath::Sin(Stride) * Pace;
    const double Breath = FMath::Sin(GetWorld()->GetTimeSeconds() * 1.85) * .47;
    const FVector TaskLean = Game.IsDoingTask() ? Camera->GetRelativeLocation() - FVector(0, 0, 77) : FVector::ZeroVector;
    const FVector Hips = FVector(0, 1.55 * Wave, -2.1 - 1.52 * Wave * Wave - 35 * Sit) + TaskLean * .45;
    const FTransform Space = Body->GetComponentTransform();
    const auto &Contact = Game.House->DoorHand;
    const bool AtDoor = Game.CanMove() && !Contact.Normal.IsZero() && Action != ESAAction::Sticker;
    if (AtDoor)
    {
        Action = ESAAction::Idle;
        if (DoorWeight < .01f)
        {
            DoorSide = Space.InverseTransformPosition(Contact.Point).Y < 0 ? -1.f : 1.f;
            DoorPoint = Contact.Point;
        }
        // Slide the palm down the leaf to catch the knob as the shoulder passes the hinge.
        DoorPoint = FMath::VInterpConstantTo(DoorPoint, Contact.Point, Delta, 310.);
        DoorNormal = Contact.Normal;
    }
    DoorWeight = FMath::FInterpConstantTo(DoorWeight, AtDoor ? 1.f : 0.f, Delta, AtDoor ? 5.6f : 3.7f);
    Grip = FMath::FInterpConstantTo(Grip, AtDoor && Contact.bGrip ? 1.f : 0.f, Delta, 6.f);
    const FVector ToKnob = Space.InverseTransformPosition(DoorPoint) - Pose.Origin(TEXT("chest"));
    const FVector Lean = ToKnob.GetClampedToMaxSize(16.) * (Grip * DoorWeight);
    const FVector Sway = Hips + FVector(Pace * 3 + 9 * Sit, 0, Breath) + .5 * Lean + TaskLean * .55;
    const FQuat Twist(FVector::UpVector, -.075 * Wave);
    Pose.Place(TEXT("pelvis"), Pose.Origin(TEXT("pelvis")) + Hips, FQuat(FVector::UpVector, .08 * Wave));
    Pose.Place(TEXT("spine"), Pose.Origin(TEXT("spine")) + .5 * (Hips + Sway), FQuat::Identity);
    Pose.Place(TEXT("chest"), Pose.Origin(TEXT("chest")) + Sway, Twist);
    // Keep the head behind the eye camera while retaining its silhouette in the player's shadow.
    const double Look = Camera->GetForwardVector().Z;
    Pose.Place(TEXT("head"), Pose.Origin(TEXT("head")) + FVector(-5, Hips.Y, Hips.Z - 5 * Look) + TaskLean * .55, Twist);
    if (bInBed)
        Bones[Body->GetBoneIndex(TEXT("head"))].SetScale3D(FVector::ZeroVector);

    for (const auto &Limb : Limbs)
    {
        const double Side = Limb.Side;
        const double Swing = Side * Wave;
        const double Lift = FMath::Max(0., Side * FMath::Cos(Stride) * Pace);
        const FVector Hip = Pose.Origin(Limb.Thigh) + Hips;
        FVector Ankle = Pose.Origin(Limb.Foot) + StepDirection * (Swing * 22) + FVector(6 + 10 * Sit, 0, Lift * 10);
        const FVector Foot = Pose.Bend(Limb.Thigh, Limb.Shin, Limb.Foot, Hip, Ankle, {1, .16 * Side, 0});
        Pose.Place(Limb.Foot, Foot, FQuat(FVector::RightVector, -.22 * Swing * Lift));

        const FVector Shoulder = Pose.Origin(TEXT("chest")) + Sway + (Side == DoorSide ? .5 * Lean : FVector::ZeroVector) +
            Twist.RotateVector(Pose.Origin(Limb.Upper) - Pose.Origin(TEXT("chest")));
        FVector Wrist(10 - 20 * Swing, 26 * Side, 85 + 10 * FMath::Abs(Swing) + Breath);
        FQuat Hand = FQuat(FVector::RightVector, -.2 + .62 * Swing);
        double Curl = .32 + Pace * .23;
        auto ReachFor = [&](FVector Point, FVector Fingers, FVector Back, double Amount, double Bend)
        {
            const FQuat Target = OrientHand(Side, Fingers, Back);
            Wrist = FMath::Lerp(Wrist, Point - Fingers.GetSafeNormal() * 7., Amount);
            Hand = FQuat::Slerp(Hand, Target, Amount);
            Curl = FMath::Lerp(Curl, Bend, Amount);
        };
        if (bInBed)
        {
            const FVector Blanket = Body->GetRelativeTransform().InverseTransformPosition({53, 17 * Side, -19 + Breath});
            ReachFor(Blanket, {.27, -.31 * Side, -1}, {1, 0, .27}, 1, .15);
        }
        if (DoorWeight > 0 && DoorSide == Side)
        {
            const FVector Out = Space.InverseTransformVectorNoScale(DoorNormal);
            const FVector Palm = Space.InverseTransformPosition(DoorPoint) + Out * (2.6 + Grip) +
                                 FVector::UpVector * (Grip * 3);
            const FVector Across = FVector::CrossProduct(Out, FVector::UpVector);
            ReachFor(Palm, FVector::UpVector - Across * (.17 * Side) - Out * .055, Out,
                     Ease(0, 1, DoorWeight), .035 + Grip);
        }
        const FVector Aim = Space.InverseTransformPosition(ReachPoint);
        if (Action == ESAAction::Read || Action == ESAAction::LieDown)
        {
            const double Span = Action == ESAAction::Read ? 11. : 21.;
            ReachFor(Aim + FVector(0, Span * Side, 6), {1, -.24 * Side, -.4}, FVector::UpVector,
                     ReachAmount, .25);
        }
        if (Action == ESAAction::Page && Side < 0)
        {
            const double Turn = ReachPoint.Y * (Ease(.15, .53, ActionAge) - .5);
            const FVector Page = Camera->GetComponentTransform().TransformPosition({44, -9 - Turn * 35, -11});
            ReachFor(Space.InverseTransformPosition(Page), {1, .35, .21}, {0, 0, 1}, ReachAmount, .44);
        }
        if (Action == ESAAction::Switch && Side > 0)
        {
            const FVector Up = Space.InverseTransformVectorNoScale(FVector::UpVector);
            const FVector Finger = Body->GetRelativeTransform().InverseTransformVectorNoScale({-.79, .56, -.25});
            ReachFor(Aim + Up * 4 - Finger * 9, Finger, Up, ReachAmount, .13);
        }
        if (Action == ESAAction::Sticker && Side > 0)
        {
            const FTransform View = Camera->GetComponentTransform();
            const FVector Start = Space.InverseTransformPosition(View.TransformPosition({39, 13, -12}));
            const FVector Back = Space.InverseTransformVectorNoScale(-View.GetUnitAxis(EAxis::X));
            const FVector Up = Space.InverseTransformVectorNoScale(View.GetUnitAxis(EAxis::Z));
            const FVector Press = FMath::Lerp(Start, Aim + Back * 2.5, Ease(.14, StickerContact, ActionAge));
            ReachFor(Press, Up - Back * .58, Back, Ease(0, .16, ActionAge) * (1 - Ease(.4, .72, ActionAge)), .16);
        }
        if (Game.IsDoingTask() || Game.IsCarrying() || Game.HasMug())
        {
            const auto &Target = Side < 0 ? Game.House->LeftHand : Game.House->RightHand;
            ReachFor(Space.InverseTransformPosition(Target.Point), Space.InverseTransformVectorNoScale(Target.Fingers),
                     Space.InverseTransformVectorNoScale(Target.Back), Target.Weight, Target.Curl);
        }
        const FVector Elbow = bInBed ? FVector(.12, -.06 * Side, -1) : FVector(-.72, Side * .68, -1);
        Wrist = Pose.Bend(Limb.Upper, Limb.Lower, Limb.Hand, Shoulder, Wrist, Elbow);
        Pose.Flex(Limb, Wrist, Hand, Curl);
        if (Game.IsDoingTask() || Game.IsCarrying() || Game.HasMug())
        {
            // Bind the authored grip to the solved wrist, including when the arm reaches its limit.
            const auto &GripTarget = Side < 0 ? Game.House->LeftHand : Game.House->RightHand;
            const auto Bone = Body->GetBoneIndex(Limb.Hand);
            for (auto *Prop : {GripTarget.Tool, GripTarget.Part})
            {
                if (!Prop || Prop->IsHidden())
                    continue;
                const FQuat Desired = OrientHand(Side, Space.InverseTransformVectorNoScale(GripTarget.Fingers),
                                                Space.InverseTransformVectorNoScale(GripTarget.Back));
                const FVector GripWrist = GripTarget.Point - GripTarget.Fingers.GetSafeNormal() * 7.;
                const FTransform Socket(Space.GetRotation() * Desired * RestPose[Bone].GetRotation(), GripWrist);
                const auto Local = Prop->GetActorTransform().GetRelativeTransform(Socket);
                if (Prop->GetRootComponent()->GetAttachParent() != Body)
                    Prop->AttachToComponent(Body, FAttachmentTransformRules::KeepWorldTransform, Limb.Hand);
                Prop->SetActorRelativeTransform(Local);
            }
        }
        if (Side > 0 && HeldSticker.IsValid())
        {
            const FVector Palm = Space.TransformPosition(Wrist + Hand.RotateVector({0, -3.7, -8}));
            HeldSticker->SetActorLocation(FMath::Lerp(Palm, ReachPoint, Ease(.19, StickerContact, ActionAge)));
            if (ActionAge >= StickerContact)
                ReleaseSticker();
        }
    }

    // Convert child first so each parent still has its component-space pose.
    for (int Index = Bones.Num() - 1; Index > 0; --Index)
        Bones[Index].SetToRelativeTransform(Bones[Skeleton.GetParentIndex(Index)]);
    Body->MarkRefreshTransformDirty();
}

void ASAHouse::Visit(double T)
{
    auto *Mara = Props.FindChecked(TEXT("day.mara")).Get();
    Mara->Visible(T < 1);
    const double In = FMath::SmoothStep(.2, .48, T), Out = FMath::SmoothStep(.65, 1., T);
    const double Walk = In - Out;
    const double Lift = FMath::SmoothStep(.47, .54, T);
    const double Put = FMath::SmoothStep(.54, .64, T);
    const double Reach = FMath::SmoothStep(.41, .49, T) * (1 - FMath::SmoothStep(.64, .7, T));
    const FVector Path(-85 + 364 * Walk, -29 * Walk, 1.2);
    Mara->SetActorLocationAndRotation(Path, FRotator(0, -90 * (FMath::SmoothStep(.42, .48, T) +
                                         FMath::SmoothStep(.65, .72, T)), 0));
    const FVector Book(301 - 34 * Put, -83 + 5 * Put, 82 + 24 * (Lift - Put));
    Props.FindChecked(TEXT("foyer.book"))->SetActorLocationAndRotation(Book, {0, 29 * Put, 0});
    const auto &Skeleton = Visitor->GetSkinnedAsset()->GetRefSkeleton();
    TArray<FTransform> Ref = Skeleton.GetRefBonePose();
    for (int I = 1; I < Ref.Num(); ++I)
        Ref[I] *= Ref[Skeleton.GetParentIndex(I)];
    auto &Bones = Visitor->BoneSpaceTransforms;
    Bones = Ref;
    FBodyPose Pose{*Visitor, Ref, Bones};
    const double Phase = Walk * UE_DOUBLE_PI * 6, Stride = FMath::Sin(Phase);
    for (const auto &Limb : Limbs)
    {
        const double Side = Limb.Side;
        const FVector Foot = Pose.Origin(Limb.Foot) + FVector(23 * Stride * Side, 0, 10 * FMath::Max(0., Side * Stride));
        Pose.Bend(Limb.Thigh, Limb.Shin, Limb.Foot, Pose.Origin(Limb.Thigh), Foot, {1, Side * .16, 0});
        const FVector Rest(8 - Side * 21 * Stride, Side * 24, 84);
        const FVector Target = Visitor->GetComponentTransform().InverseTransformPosition(Book + FVector(9 * Side, 4, 4));
        const FVector Wrist = Pose.Bend(Limb.Upper, Limb.Lower, Limb.Hand, Pose.Origin(Limb.Upper),
                                        FMath::Lerp(Rest, Target, Reach), {-1, Side * .6, -1});
        Pose.Flex(Limb, Wrist, FQuat::Slerp(FQuat::Identity, OrientHand(Side, {1, 0, -.28}, {0, 0, 1}), Reach), .35);
    }
    for (int Index = Bones.Num() - 1; Index > 0; --Index)
        Bones[Index].SetToRelativeTransform(Bones[Skeleton.GetParentIndex(Index)]);
    Visitor->MarkRefreshTransformDirty();
}
