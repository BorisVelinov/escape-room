#pragma once

#include "CoreMinimal.h"
#include "Player/HandPoses.inl"

/** Къде застава протегнатата лява ръка, в координатите на нивото. Дясната е огледалото ѝ (UOtherHandComponent). */
struct FGripPose
{
	/** Мястото на модела SK_Arm: коренът му е предмишницата. */
	FTransform Arm = FTransform::Identity;
	/** Завъртане на китката и на лакътя, в осите на модела. */
	FQuat Wrist = FQuat::Identity;
	FQuat Elbow = FQuat::Identity;
	/** 0: пръстите са протегнати, 1: стискат. */
	float Close = 0.f;

	/** Стиска дръжка с ос Axis. Alpha: 0 ръката е прибрана, 1 държи. */
	static FGripPose Hold(const FVector& Eyes, double Yaw, const FVector& Place, const FVector& Axis, float Alpha)
	{
		FGripPose Pose;
		const FVector Straight = Place - GetShoulder(Eyes, Yaw);
		// Дланта е напречно на дръжката, а пръстите сочат от рамото към нея.
		const FVector Across = FVector::VectorPlaneProject(Straight, Axis).GetSafeNormal();
		const double Skew = FMath::RadiansToDegrees(FMath::Atan2(Straight | Axis, Straight | Across));
		const double Hand = FMath::Clamp(Skew, -HandSkew, HandSkew);
		const double Bend = FMath::Clamp(Skew - Hand, -WristSkew, WristSkew);
		const FVector Normal = Across ^ Axis;
		const auto Turned = [&](double Degrees)
		{
			const double Angle = FMath::DegreesToRadians(Degrees);
			return FRotationMatrix::MakeFromYX(Across * FMath::Cos(Angle) + Axis * FMath::Sin(Angle), Normal).ToQuat();
		};
		const FQuat Turn = Turned(Hand);
		// Идва отдолу откъм рамото, малко над дръжката, после се спуска и пръстите се свиват.
		const float Travel = FMath::SmoothStep(0.f, 0.72f, Alpha);
		Pose.Close = FMath::SmoothStep(0.6f, 1.f, Alpha);
		const FVector Away = (-Straight.GetSafeNormal() * 46.0 - FVector(0.0, 0.0, 16.0)) * (1.f - Travel) - Normal * 4.5 * (1.f - Pose.Close) * Travel;
		Pose.Assemble(Turn, Place + Away - Turn.RotateVector(HandGripCenter), Turned(Hand + Bend), GetShoulder(Eyes, Yaw));
		return Pose;
	}

	/** Натиска копче с показалеца. Normal: накъде гледа копчето. */
	static FGripPose Press(const FVector& Eyes, double Yaw, const FVector& Place, const FVector& Normal, float Alpha)
	{
		FGripPose Pose;
		const FVector Straight = (Place - GetShoulder(Eyes, Yaw)).GetSafeNormal();
		// Отдолу нагоре: така китката не закрива копчето от очите.
		const FVector Finger = (Straight * 0.35 - Normal + FVector(0.0, 0.0, 0.62)).GetSafeNormal();
		const FQuat Turn = FRotationMatrix::MakeFromYX(Finger, -FVector::UpVector).ToQuat();
		const float Travel = FMath::SmoothStep(0.f, 0.85f, Alpha);
		const FVector Away = (-Straight * 40.0 - FVector(0.0, 0.0, 14.0)) * (1.f - Travel) - Finger * 2.5 * (1.f - FMath::SmoothStep(0.85f, 1.f, Alpha));
		Pose.Close = 1.f;
		Pose.Assemble(Turn, Place + Away - Turn.RotateVector(HandPointTip), FQuat::FindBetweenNormals(Finger, (Straight + Finger * 0.35).GetSafeNormal()) * Turn, GetShoulder(Eyes, Yaw));
		return Pose;
	}

	static FVector GetShoulder(const FVector& Eyes, double Yaw)
	{
		// Лакътят е ниско и навън, за да не закрива ръкавът китката.
		return Eyes + FRotationMatrix(FRotator(0.0, Yaw, 0.0)).TransformVector(FVector(4.0, -44.0, -40.0));
	}

private:
	/** Дланта може да е леко накриво на дръжката, останалото го поема китката. В градуси. */
	static constexpr double HandSkew = 9.0;
	static constexpr double WristSkew = 21.0;

	/** Hand и HandPlace: къде е дланта. Forearm: накъде е предмишницата. Китката е обща за двете. */
	void Assemble(const FQuat& Hand, const FVector& HandPlace, const FQuat& Forearm, const FVector& Shoulder)
	{
		const FVector WristPlace = HandPlace + Hand.RotateVector(ArmWrist);
		Arm = FTransform(Forearm, WristPlace - Forearm.RotateVector(ArmWrist));
		Wrist = Forearm.Inverse() * Hand;
		// Горната част на ръката тръгва към рамото: така краят на ръкава не се вижда никога.
		const FVector Rest = (ArmShoulder - ArmElbow).GetSafeNormal();
		const FVector Wanted = Forearm.UnrotateVector(Shoulder - Arm.TransformPosition(ArmElbow));
		if (Wanted.Size() > 12.0)
		{
			const FQuat Whole = FQuat::FindBetweenNormals(Rest, Wanted.GetSafeNormal());
			const double Angle = FMath::RadiansToDegrees(Whole.GetAngle());
			Elbow = Angle > ElbowLimit ? FQuat::Slerp(FQuat::Identity, Whole, ElbowLimit / Angle) : Whole;
		}
	}

	static constexpr double ElbowLimit = 75.0;
};
