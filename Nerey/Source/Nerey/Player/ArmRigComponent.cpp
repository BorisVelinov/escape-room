#include "Player/ArmRigComponent.h"

#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Player/HandPoses.inl"

namespace
{
	const FQuat* GetHandPose(EHandPose Pose)
	{
		switch (Pose)
		{
		case EHandPose::Watch: return HandWatch;
		case EHandPose::Phone: return HandPhone;
		default: return nullptr;
		}
	}
}

UArmRigComponent::UArmRigComponent(const FObjectInitializer& Initializer)
	: Super(Initializer)
{
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetCastShadow(false);
	// Ръката е винаги пред очите: по-грубо копие не ѝ трябва.
	VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
}

void UArmRigComponent::FindBones()
{
	const USkeletalMesh* Mesh = Cast<USkeletalMesh>(GetSkinnedAsset());
	if (!Mesh || RestPlaces.Num() == Mesh->GetRefSkeleton().GetNum())
	{
		return;
	}
	const FReferenceSkeleton& Bones = Mesh->GetRefSkeleton();
	PoseIndex.Reset();
	RestPlaces.Reset();
	for (int32 Bone = 0; Bone < Bones.GetNum(); ++Bone)
	{
		int32 Found = INDEX_NONE;
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(ArmBones); ++Index)
		{
			Found = Bones.GetBoneName(Bone) == FName(ArmBones[Index]) ? Index : Found;
		}
		PoseIndex.Add(Found);
		const int32 Parent = Bones.GetParentIndex(Bone);
		RestPlaces.Add(Parent == INDEX_NONE ? Bones.GetRefBonePose()[Bone] : Bones.GetRefBonePose()[Bone] * RestPlaces[Parent]);
	}
}

bool UArmRigComponent::IsComplete()
{
	FindBones();
	int32 Known = 0;
	for (const int32 Index : PoseIndex)
	{
		Known += Index != INDEX_NONE;
	}
	return Known == UE_ARRAY_COUNT(ArmBones);
}

void UArmRigComponent::SetHand(EHandPose From, EHandPose To, float Alpha, float Alive)
{
	FindBones();
	if (RestPlaces.IsEmpty() || BoneSpaceTransforms.Num() != RestPlaces.Num())
	{
		return;
	}
	const FReferenceSkeleton& Bones = Cast<USkeletalMesh>(GetSkinnedAsset())->GetRefSkeleton();
	const FQuat* Start = GetHandPose(From);
	const FQuat* End = GetHandPose(To);
	const double Time = GetWorld()->GetTimeSeconds();
	TArray<FTransform, TInlineAllocator<24>> Moves;
	TArray<FTransform, TInlineAllocator<24>> Places;
	for (int32 Bone = 0; Bone < RestPlaces.Num(); ++Bone)
	{
		const int32 Index = PoseIndex[Bone];
		FQuat Turn = FQuat::Identity;
		if (Index != INDEX_NONE)
		{
			Turn = FQuat::Slerp(Start ? Start[Index] : FQuat::Identity, End ? End[Index] : FQuat::Identity, Alpha);
			if (Alive > 0.f)
			{
				// Живите пръсти никога не стоят съвсем неподвижно: всеки се отпуска и свива едва-едва в свое време.
				const float Drift = FMath::PerlinNoise1D(static_cast<float>(Time * 0.23 + (Index / 3) * 7.3));
				Turn = FQuat::MakeFromRotationVector(Turn.ToRotationVector() * (1.0 + 0.16 * Alive * Drift));
			}
		}
		// Завъртане около ставата, в осите на модела. Така не зависи как са обърнати самите кости.
		const FVector Joint = RestPlaces[Bone].GetLocation();
		const FTransform Own(Turn, Joint - Turn.RotateVector(Joint));
		const int32 Parent = Bones.GetParentIndex(Bone);
		Moves.Add(Parent == INDEX_NONE ? Own : Own * Moves[Parent]);
		Places.Add(RestPlaces[Bone] * Moves[Bone]);
		BoneSpaceTransforms[Bone] = Parent == INDEX_NONE ? Places[Bone] : Places[Bone].GetRelativeTransform(Places[Parent]);
	}
	MarkRefreshTransformDirty();
	RefreshBoneTransforms();
}

FVector UArmRigComponent::GetBonePlace(FName Bone) const
{
	return GetSocketLocation(Bone);
}

FTransform UArmRigComponent::GetPlace(EHandPose Pose)
{
	return Pose == EHandPose::Phone ? HandPhonePlace : FTransform::Identity;
}
