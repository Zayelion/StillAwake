#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SABedCloth.h"
#include "SAHouse.generated.h"
class UStaticMesh;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UTextRenderComponent;
class UPointLightComponent;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UStaticMeshComponent;
class UTexture2D;
struct FSAWorkStep;
namespace SA { class Sleep; }
UCLASS()
class STILLAWAKE_API ASAProp : public AActor
{
    GENERATED_BODY()
  public:
    ASAProp();
    UPROPERTY() TObjectPtr<UTextRenderComponent> Words;
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> BaselineMaterials;
    FTransform Baseline;
    FString BaselineText;
    bool bBaselineVisible = true, bTinted = false;
    void Visible(bool Value);
    void Capture();
    void Reset();
    void Tint(const FLinearColor &Color);
};
UCLASS()
class STILLAWAKE_API ASAHouse : public AActor
{
    GENERATED_BODY()
  public:
    ASAHouse();
    void Build();
    void Reset();
    void ApplyBrightness(float Value, bool Dawn = false);
    void DressDay(int Day, bool ChangedKitchen);
    struct FTaskHand
    {
        FVector Point = FVector::ZeroVector, Fingers = FVector::ForwardVector, Back = FVector::UpVector;
        double Weight = 0, Curl = 0;
        ASAProp *Tool = nullptr, *Part = nullptr;
    };
    FTaskHand LeftHand, RightHand;
    void ReleaseTools();
    void Interrupt(const FString &Id, const FSAWorkStep *Step, const FTransform &View);
    void Soil(const FSAWorkStep &Step);
    void ClearMarks(const FSAWorkStep &Step, FVector Contact, double T);
    FVector RoomPoint(FVector Point) const;
    bool bSwapped = false;
    void ShiftRooms(int Day);
    void Visit(double T);
    void PlayCat(const FSAWorkStep &Step, double T, FVector Observer);
    void Repair(const FSAWorkStep &Step, double T);
    void AnimateTask(const FString &Id, const FTransform &View, double T);
    void AnimateWork(const FSAWorkStep &Step, const FTransform &View, double T, double Delta = 1. / 30);
    void CarryLoad(const FSAWorkStep &Step, const FTransform &View, double Delta);
    void ArrangeBed(bool Made);
    void PrepareStep(const FString &Id, const FSAWorkStep &Step);
    void ShowNight(const SA::Sleep &Sleep, const FTransform &Eye, float Delta);
    bool WatchesTV(const FTransform &Eye) const;
    void ClearNight();
    void StraightenPicture();
    void OpenCloset(int Day);
    void DressReplacement();
    void DressNight(int Night, double Rest);
    UPROPERTY() TObjectPtr<UTexture2D> CurrentPhoto;
    void SetCountdown(int Remaining);
    void Animate(float Delta);
    void ToggleDoor(const FString &Id, const FVector &Pusher);
    bool UpdateDoors(float DeltaSeconds, const AActor *Player = nullptr, const FVector &Travel = FVector::ZeroVector);
    bool ShouldCloseDoor(const FString &Id) const;
    bool DoorOpen(const FString &Id) const;
    struct FDoorContact
    {
        FVector Point = FVector::ZeroVector;
        FVector Normal = FVector::ZeroVector;
        bool bGrip = false;
    };
    FDoorContact DoorHand;
    FString FindInspectable(const FVector &Start, const FVector &Direction, const TSet<FString> &Targets,
                            const AActor *Ignore, FVector *StickerPoint = nullptr) const;
    ASAProp *AddSticker(const FString &Target, const FVector &Position, const FVector &ViewLocation);
    void ClearStickers();
    static constexpr float ClosetLungeStart = .68f;
    void SetSleepScene(bool bActive, bool bLampOn, float ClosetProgress, bool bReducedIntensity = false,
                       float DeltaSeconds = 0.f);
    FVector BedInteractionLocation() const;
    FVector BedViewLocation() const;
    static FRotator BedViewRotation();
    static FVector PorchStart()
    {
        return {-145, 0, 90};
    }
    static FVector MapExitToEntrance(const FVector &Position, bool Back)
    {
        if (Back)
        {
            return FVector(1122 - Position.X, 60 - Position.Y, Position.Z);
        }
        return Position;
    }
    UPROPERTY() TMap<FString, TObjectPtr<ASAProp>> Props;
    UPROPERTY() TArray<TObjectPtr<ASAProp>> Groups;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lights;
    UPROPERTY() TArray<TObjectPtr<UTextRenderComponent>> Counters;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> TVInterference;
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMesh> Sphere;
    UPROPERTY() TObjectPtr<UStaticMesh> Cylinder;
    UPROPERTY() TObjectPtr<UStaticMesh> Cone;
    UPROPERTY() TObjectPtr<UMaterialInterface> Surface;
    UPROPERTY() TMap<FString, TObjectPtr<UMaterialInstanceDynamic>> Materials;

  private:
    struct FDoorSwing
    {
        double Progress = 0, Target = 0;
        double EntrySide = 0, ReachTime = 0;
        bool bApproaching = false, bBlocked = false, bTrailing = false, bManual = false;
    };
    TMap<FString, FDoorSwing> Doors;
    static constexpr double DoorWidth = 96;
    static constexpr double DoorHeight = 208;
    float TVAge = 0, StaticAge = 0;
    float BrightnessScale = 1.f;
    float ClosetOpacity = 0.f;
    bool bSleepSceneActive = false, bBedsideLampOn = false, bReducedSleepLighting = false;
    UPROPERTY() TArray<TObjectPtr<ASAProp>> Stickers;
    UPROPERTY() TObjectPtr<ASAProp> ClosetLeaf;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> PhotoPrint;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PhotoMaterial;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
    UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Mist;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Woodland;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Weather;
    UPROPERTY() TObjectPtr<UMaterialInterface> WindowGlass;
    void AddPane(ASAProp *Parent, FVector Position, FVector Size);
    void BuildExterior();
    void SetDaylight(bool bDay);
    void BuildStoryProps();
    void BuildTaskProps();
    void BuildCleaningProps();
    void BuildMarks();
    void BuildDayProps();
    UPROPERTY() TObjectPtr<class UPoseableMeshComponent> Visitor;
    FSABedCloth Fabrics[3];
    void AnimateBedding(const FSAWorkStep &Step, const FTransform &View, double T, double Delta);
    void MoveBedding(const FSABedPose &Pose, const FTransform &Frame, double Delta, int Layer = INDEX_NONE);
    UPROPERTY() TObjectPtr<UPointLightComponent> TaskLight;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> WaterStream;
    void SetPhoto(const TCHAR *Name);
    void Refinish(const TCHAR *Id, FName Slot, const TCHAR *Finish);
    void ResetDressing();
    TArray<TPair<UStaticMeshComponent *, int>> Finishes;
    int StoryNight = 0;
    bool bReplaced = false;
    UPROPERTY() TObjectPtr<ASAProp> ClosetPresence;
    UPROPERTY() TObjectPtr<USceneComponent> ClosetHead;
    UPROPERTY() TObjectPtr<USceneComponent> ClosetJaw;
    UPROPERTY() TObjectPtr<USceneComponent> ClosetHand;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ClosetEye;
    UPROPERTY() TObjectPtr<UPointLightComponent> ClosetBacklight;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ClosetPresenceMaterial;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ClosetBoneMaterial;
    UPROPERTY() TObjectPtr<UPointLightComponent> BedroomCeilingLight;
    UPROPERTY() TObjectPtr<UPointLightComponent> BedsideLight;
    UPROPERTY() TObjectPtr<UPointLightComponent> SleepFill;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BedsideShade;
    UPROPERTY() TObjectPtr<UPointLightComponent> WindowLight;
    UPROPERTY() TObjectPtr<UPointLightComponent> ReadingLight;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ReadingShade;
    TArray<float> FixtureLumens;
    FRandomStream StaticRandom{1926};
    ASAProp *Group(const FString &Id, FVector Position = FVector::ZeroVector, float Yaw = 0);
    UStaticMeshComponent *Shape(ASAProp *Parent, UStaticMesh *Mesh, FVector Position, FVector Size,
                                const FString &Material, bool Solid = true);
    UStaticMeshComponent *Box(ASAProp *Parent, FVector Position, FVector Size, const FString &Material,
                              bool Solid = true);
    UTextRenderComponent *Label(ASAProp *Parent, const FString &Text, FVector Position, float Size = 18,
                                FRotator Rotation = FRotator::ZeroRotator);
    void TileFloor(FVector Center, FVector Size, float Yaw = 0);
    UStaticMeshComponent *AddPrint(ASAProp *Parent, const TCHAR *Material, FVector Position,
                                   FVector2D Size, FRotator Rotation = FRotator::ZeroRotator);
    void AddCurtains(ASAProp *Parent, FVector Position, double Width, double Yaw);
    void AddLandscape(ASAProp *Parent, const TCHAR *Material, FVector Center, double Width, double Yaw = 0);
    void Window(float X, bool Opening);
    void Painting(float X, bool White);
    void Door(const FString &Id, FVector Hinge, float Yaw);
    void Furnish();
    void BuildGroundFloor();
    void DetailFirstFloor();
    void AddFixture(const FString &Id, FVector Position, float Lumens, float Radius, const FLinearColor &Color,
                    bool CeilingLight = true);
    void BuildUpstairs();
    void FurnishUpstairs();
    void FurnishBedroom();
    UStaticMeshComponent *AddFurnishing(ASAProp *Parent, const TCHAR *Name, FVector Position = FVector::ZeroVector,
                                        bool Solid = true);
    void AddRoomDoor(const FString &Id, FVector Hinge, float Yaw);
    void BuildSleepScene();
    void BuildNightProps();
    double CoverLift = 0, CatExit = 0, Emerging = 0, Breath = 0;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> QuiltLining;
    void BuildClosetMonster(ASAProp *Wardrobe);
    void ApplySleepBrightness();
    ASAProp *FindInspectionBacking(const FString &Target) const;
};
