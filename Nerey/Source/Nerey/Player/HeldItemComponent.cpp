#include "Player/HeldItemComponent.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/ItemDefinition.h"
#include "Engine/SkeletalMesh.h"
#include "Player/ArmRigComponent.h"
#include "Player/NereyCharacter.h"
#include "Player/NereyPlayerController.h"
#include "Player/WristWatchComponent.h"

#define LOCTEXT_NAMESPACE "Nerey"

namespace
{
	/** Вдигането трае около 0.7 секунди, свалянето 0.5, приближаването 0.35. */
	constexpr float HoldRaiseSpeed = 1.45f;
	constexpr float HoldLowerSpeed = 2.f;
	constexpr float HoldCloseSpeed = 2.9f;
	/** Градуси завъртане за един градус от мишката. */
	constexpr double TwistPerLook = 2.4;
	constexpr double TiltPerLook = 1.5;
}

UHeldItemComponent::UHeldItemComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UHeldItemComponent::BeginPlay()
{
	Super::BeginPlay();
	// Всяка част е със своя слаба светлина, а стаята не ги усеща.
	ArmPart = MakePart(false);
	ItemPart = MakePart(true);

	EyeLight = MakeLight();
	EyeLight->SetLightingChannels(false, true, false);
	HandLight = MakeLight();
	HandLight->SetLightingChannels(false, false, true);

	SetRelativeScale3D(FVector(ViewShare));
	SetVisibility(false, true);
	EyeLight->SetVisibility(false);
	HandLight->SetVisibility(false);
}

UPointLightComponent* UHeldItemComponent::MakeLight()
{
	UPointLightComponent* Light = NewObject<UPointLightComponent>(GetOwner());
	Light->SetupAttachment(GetAttachParent());
	Light->SetRelativeLocation(FVector(2.0, -5.0, 7.0));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(0.f);
	Light->SetLightColor(FLinearColor(1.f, 0.93f, 0.84f));
	Light->SetAttenuationRadius(45.f);
	Light->SetSourceRadius(4.f);
	Light->SetCastShadows(false);
	Light->SetVolumetricScatteringIntensity(0.f);
	Light->RegisterComponent();
	return Light;
}

UStaticMeshComponent* UHeldItemComponent::MakePart(bool bItem)
{
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(GetOwner());
	Part->SetupAttachment(this);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetCastShadow(false);
	Part->SetLightingChannels(true, bItem, !bItem);
	Part->RegisterComponent();
	return Part;
}

bool UHeldItemComponent::CanHold(const UItemDefinition* Item)
{
	return Item && Item->Mesh && (Item->Hold.Arm || Item->Hold.Hand != EHandPose::Rest);
}

void UHeldItemComponent::Hold(UItemDefinition* Item)
{
	Wanted = CanHold(Item) ? Item : nullptr;
}

void UHeldItemComponent::SetItem(UItemDefinition* Item)
{
	Shown = Item;
	Tilt = ShownTilt = FVector2D::ZeroVector;
	CloseAlpha = 0.f;
	if (!Item)
	{
		return;
	}
	ArmPart->SetStaticMesh(Item->Hold.Arm);
	if (Item->Hold.Hand != EHandPose::Rest && !Glove)
	{
		// Чак сега: часовникът вече е готов и моделът на ръката е при него.
		Glove = NewObject<UArmRigComponent>(GetOwner());
		Glove->SetupAttachment(this);
		Glove->SetSkinnedAssetAndUpdate(CastChecked<ANereyCharacter>(GetOwner())->GetWatch()->GetGloveMesh());
		Glove->SetLightingChannels(true, false, true);
		Glove->SetVisibility(false);
		Glove->RegisterComponent();
	}
	if (Glove && Item->Hold.Hand != EHandPose::Rest)
	{
		Glove->SetRelativeTransform(UArmRigComponent::GetPlace(Item->Hold.Hand));
		Glove->SetHand(Item->Hold.Hand, Item->Hold.Hand, 1.f);
	}
	ItemPart->SetStaticMesh(Item->Mesh);
	ItemPart->EmptyOverrideMaterials();
	if (Item->Material)
	{
		ItemPart->SetMaterial(0, Item->Material);
	}
	if (!HeldBefore.Contains(FSoftObjectPath(Item)))
	{
		HeldBefore.Add(FSoftObjectPath(Item));
		if (ANereyCharacter* Hero = Cast<ANereyCharacter>(GetOwner()))
		{
			Hero->ShowNote(Item->Hold.Note, 5.f);
			Hero->ShowHint(LOCTEXT("HintHold", "Задръж десния бутон: отблизо, мишката го върти     E: прибери"), 10.f);
		}
	}
}

const UPrimitiveComponent* UHeldItemComponent::GetArmPart() const
{
	return Glove && Shown && Shown->Hold.Hand != EHandPose::Rest ? static_cast<const UPrimitiveComponent*>(Glove) : ArmPart;
}

void UHeldItemComponent::ShowParts(bool bShow)
{
	const bool bGlove = Shown && Shown->Hold.Hand != EHandPose::Rest;
	SetVisibility(bShow, true);
	ArmPart->SetVisibility(bShow && !bGlove);
	if (Glove)
	{
		Glove->SetVisibility(bShow && bGlove);
	}
	EyeLight->SetVisibility(bShow);
	HandLight->SetVisibility(bShow);
}

void UHeldItemComponent::AddTilt(const FVector2D& Delta)
{
	Tilt.X = FMath::Clamp(Tilt.X - Delta.X * TwistPerLook, TwistRange.X, TwistRange.Y);
	Tilt.Y = FMath::Clamp(Tilt.Y + Delta.Y * TiltPerLook, -TiltRange, TiltRange);
}

float UHeldItemComponent::GetRaise() const
{
	return 1.f - FMath::Pow(1.f - FMath::SmoothStep(0.f, 1.f, RaiseAlpha), 1.5f);
}

float UHeldItemComponent::GetClose() const
{
	return FMath::SmoothStep(0.f, 1.f, CloseAlpha);
}

float UHeldItemComponent::GetCloseViewAngle() const
{
	return Shown ? Shown->Hold.CloseViewAngle : 0.f;
}

bool UHeldItemComponent::IsFree() const
{
	const ANereyCharacter* Hero = CastChecked<ANereyCharacter>(GetOwner());
	const UWristWatchComponent* Watch = Hero->GetWatch();
	const ANereyPlayerController* Player = Hero->GetController<ANereyPlayerController>();
	const bool bScreen = Player && (Player->GetDocument() || Player->GetInventoryPanel());
	return !bScreen && !Watch->IsRaised() && !Watch->IsReaching() && Watch->GetRaise() <= 0.f && Watch->GetGrip() <= 0.f;
}

void UHeldItemComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ANereyCharacter* Hero = CastChecked<ANereyCharacter>(GetOwner());
	if (Wanted && !Hero->GetInventory()->Contains(Wanted))
	{
		PutAway();
	}
	const bool bFree = IsFree();
	bInspecting = bInspectAsked && Wanted && Wanted == Shown && bFree && RaiseAlpha > 0.6f;
	bInspectAsked = false;

	if (RaiseAlpha <= 0.f && Shown != Wanted && bFree)
	{
		SetItem(Wanted);
	}
	const bool bUp = Wanted && Wanted == Shown && bFree;
	const bool bWasVisible = RaiseAlpha > 0.f;
	RaiseAlpha = FMath::FInterpConstantTo(RaiseAlpha, bUp ? 1.f : 0.f, DeltaTime, bUp ? HoldRaiseSpeed : HoldLowerSpeed);
	CloseAlpha = FMath::FInterpConstantTo(CloseAlpha, bInspecting ? 1.f : 0.f, DeltaTime, HoldCloseSpeed);
	if (bWasVisible != (RaiseAlpha > 0.f))
	{
		ShowParts(RaiseAlpha > 0.f);
	}
	if (!bInspecting)
	{
		Tilt = FVector2D::ZeroVector;
	}
	if (RaiseAlpha > 0.f)
	{
		UpdatePose(DeltaTime);
	}
}

void UHeldItemComponent::UpdatePose(float DeltaTime)
{
	const FHoldPose& Pose = Shown->Hold;
	const float Raise = GetRaise();
	const float Close = GetClose();
	ShownTilt = FMath::Vector2DInterpTo(ShownTilt, Tilt, DeltaTime, bInspecting ? 14.f : 9.f);

	// Отблизо ръката почти не мърда: иначе буквите играят.
	const FVector Offset = Sway.Update(*GetOwner(), DeltaTime) * FMath::Lerp(1.f, 0.35f, Close);
	const FVector Place = FMath::Lerp(Pose.Place, Pose.ClosePlace, Close);
	const FVector Arc = FVector(-1.0, 3.0, 1.0) * FMath::Sin(Raise * UE_PI);
	SetRelativeLocation((FMath::Lerp(LoweredLocation, Place, Raise) + Arc + Offset * Raise) * ViewShare);

	// Лицето на предмета е по +X, а трябва да гледа към камерата.
	const FQuat Turn = FQuat::Slerp(Pose.Turn.Quaternion(), Pose.CloseTurn.Quaternion(), Close);
	const FRotator Tremble(0.3 * Sway.Breath, 0.0, 0.35 * Sway.Drift + 0.25 * Sway.Lag.X);
	const float Wrist = FMath::SmoothStep(0.15f, 1.f, Raise);
	const FQuat Hand = FQuat::Slerp(LoweredRotation.Quaternion(), Turn * (Tremble * (1.f - 0.65f * Close)).Quaternion(), Wrist);
	// Китката се върти около предмишницата, както истинската: ръкавът остава, където е.
	const FQuat Twist(Pose.TwistAxis.GetSafeNormal(), FMath::DegreesToRadians(ShownTilt.X));
	const FQuat Nod = FRotator(ShownTilt.Y, 0.0, 0.0).Quaternion();
	const FQuat Turned = Hand * FRotator(0.0, 180.0, 0.0).Quaternion() * Twist;
	const float Back = FMath::SmoothStep(static_cast<float>(TwistRange.Y) * 0.35f, static_cast<float>(TwistRange.Y), static_cast<float>(ShownTilt.X));
	SetRelativeRotation(Nod * FQuat::Slerp(Turned, Pose.BackTurn.Quaternion(), Back));

	const float Power = Raise * FMath::Lerp(0.6f, 1.f, Close);
	EyeLight->SetIntensity(EyeLightIntensity * Power);
	HandLight->SetIntensity(HandLightIntensity * Power);
}

#undef LOCTEXT_NAMESPACE
