#include "Player/OtherHandComponent.h"

#include "Engine/SkeletalMesh.h"
#include "Player/ArmRigComponent.h"
#include "Player/GripPose.h"
#include "Player/HeldItemComponent.h"
#include "Player/NereyCharacter.h"
#include "Player/WristWatchComponent.h"

namespace
{
	/** Посяга за 0.4 секунди, прибира се за половин, както лявата. */
	constexpr float OtherGrabSpeed = 2.5f;
	constexpr float OtherLetGoSpeed = 2.f;
}

UOtherHandComponent::UOtherHandComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetUsingAbsoluteLocation(true);
	SetUsingAbsoluteRotation(true);
	SetUsingAbsoluteScale(true);
}

void UOtherHandComponent::Grab(USceneComponent* Handle, const FVector& InOffset)
{
	if (Handle && (Target != Handle || bPressing))
	{
		Alpha = FMath::Min(Alpha, 0.45f);
		Target = Handle;
		Offset = InOffset;
		bPressing = false;
	}
}

void UOtherHandComponent::Press(USceneComponent* Button, double Depth)
{
	if (!bPressing)
	{
		Alpha = FMath::Min(Alpha, 0.45f);
	}
	else if (Target != Button)
	{
		// От копче на копче: отдръпва се малко и пак натиска.
		Alpha = FMath::Min(Alpha, 0.78f);
	}
	Target = Button;
	Offset = FVector(Depth, 0.0, 0.0);
	bPressing = true;
	bArrived = false;
}

void UOtherHandComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	ANereyCharacter* Hero = Cast<ANereyCharacter>(GetOwner());
	const USceneComponent* Eyes = GetAttachParent();
	if (!Hero || !Eyes)
	{
		return;
	}
	const USceneComponent* Handle = Target.Get();
	if (Handle)
	{
		Hero->GetHeldItem()->PutAway();
	}
	const bool bWanted = Handle && Hero->GetHeldItem()->GetRaise() <= 0.f;
	const float Before = Alpha;
	Alpha = FMath::FInterpConstantTo(Alpha, bWanted ? 1.f : 0.f, DeltaTime, bWanted ? OtherGrabSpeed : OtherLetGoSpeed);
	if (Alpha <= 0.f)
	{
		if (Before > 0.f && Hand)
		{
			Hand->SetVisibility(false);
		}
		return;
	}
	if (!Hand)
	{
		Hand = NewObject<UArmRigComponent>(GetOwner());
		Hand->SetupAttachment(this);
		Hand->SetSkinnedAssetAndUpdate(Hero->GetWatch()->GetGloveMesh());
		Hand->RegisterComponent();
	}
	Hand->SetVisibility(true);
	if (Handle)
	{
		const FVector Wanted = Handle->GetComponentTransform().TransformPosition(Offset);
		Place = Before <= 0.f || (Alpha >= 1.f && !bPressing) ? Wanted : FMath::VInterpTo(Place, Wanted, DeltaTime, bPressing ? 22.f : 16.f);
		bArrived = FVector::Dist(Place, Wanted) < 0.6;
		Axis = bPressing ? Handle->GetForwardVector() : Handle->GetRightVector();
	}

	// Смята се за лявата ръка в огледалния свят: равнината минава през очите, напред и нагоре.
	const FVector Head = Eyes->GetComponentLocation();
	const double Yaw = Eyes->GetComponentRotation().Yaw;
	const FVector Side = FRotationMatrix(FRotator(0.0, Yaw, 0.0)).GetUnitAxis(EAxis::Y);
	const auto Turn = [&Side](const FVector& Way) { return Way - Side * 2.0 * (Way | Side); };
	const auto Move = [&Turn, &Head](const FVector& Spot) { return Head + Turn(Spot - Head); };
	const FGripPose Pose = bPressing ? FGripPose::Press(Head, Yaw, Move(Place), Turn(Axis), Alpha) : FGripPose::Hold(Head, Yaw, Move(Place), Turn(Axis), Alpha);
	const FQuat Arm = Pose.Arm.GetRotation();
	const FMatrix Axes(Turn(Arm.GetAxisX()), -Turn(Arm.GetAxisY()), Turn(Arm.GetAxisZ()), FVector::ZeroVector);
	SetWorldTransform(FTransform(Axes.ToQuat(), Move(Pose.Arm.GetLocation()), FVector(1.0, -1.0, 1.0)));
	Hand->SetReach(EHandPose::Open, bPressing ? EHandPose::Point : EHandPose::Grip, Pose.Close, Pose.Wrist, Pose.Elbow);
}
