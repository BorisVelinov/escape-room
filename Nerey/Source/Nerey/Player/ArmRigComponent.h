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
	/** Протяга се към дръжка. */
	Open,
	/** Стиска дръжка с радиус 1.7 см. */
	Grip,
	/** Протегнат показалец за копчетата. */
	Point,
	/** Държи прозрачния лист от плана за долния ръб. */
	Sheet,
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
	/** Протегната ръка: китката и лакътят идват отвън, пръстите са между двете пози. */
	void SetReach(EHandPose From, EHandPose To, float Alpha, const FQuat& Wrist, const FQuat& Elbow);

	/** Как е извита китката при протегната ръка. */
	const FQuat& GetWrist() const { return ShownWrist; }

	/** Къде е ръката спрямо предмета в нея, заедно с огледалото за дясната. */
	static FTransform GetPlace(EHandPose Pose);

	/** false: моделът няма всички кости, които позите очакват. */
	bool IsComplete();

private:
	void FindBones();
	void Apply(EHandPose From, EHandPose To, float Alpha, float Alive, const FQuat* Wrist, const FQuat* Elbow);

	FQuat ShownWrist = FQuat::Identity;
	/** За всяка кост от модела: номерът ѝ в позите, или INDEX_NONE. */
	TArray<int32> PoseIndex;
	/** Костите в покой, в осите на модела. */
	TArray<FTransform> RestPlaces;
};
