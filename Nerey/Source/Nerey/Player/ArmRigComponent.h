#pragma once

#include "Components/PoseableMeshComponent.h"
#include "ArmRigComponent.generated.h"

/** Как са свити пръстите. Позите се правят от make_hands.py и са в HandPoses.inl. */
UENUM(BlueprintType)
enum class EHandPose : uint8
{
	/** Както е моделиран: пръстите са леко отпуснати. */
	Rest,
	/** Леко свита длан, докато героят гледа часовника. */
	Watch,
	/** Държи телефона. */
	Phone,
};

/**
 * Ръката с ръкавица, кожа и ръкав: един модел с кости (SK_Arm). Лявата е истинската, дясната е огледалото ѝ.
 * Коренът е предмишницата, затова часовникът не мърда спрямо нея.
 */
UCLASS(ClassGroup = (Nerey))
class NEREY_API UArmRigComponent : public UPoseableMeshComponent
{
	GENERATED_BODY()

public:
	UArmRigComponent(const FObjectInitializer& Initializer);

	/** Между две пози. Alive: колко мърдат пръстите сами, 0 е никак. */
	void SetHand(EHandPose From, EHandPose To, float Alpha, float Alive = 0.f);

	/** Мястото на костта в координатите на нивото. */
	FVector GetBonePlace(FName Bone) const;

	/** Къде е ръката спрямо предмета в нея, заедно с огледалото за дясната. */
	static FTransform GetPlace(EHandPose Pose);

	/** false: моделът няма всички кости, които позите очакват. */
	bool IsComplete();

private:
	void FindBones();

	/** За всяка кост от модела: номерът ѝ в позите, или INDEX_NONE. */
	TArray<int32> PoseIndex;
	/** Костите в покой, в осите на модела. */
	TArray<FTransform> RestPlaces;
};
