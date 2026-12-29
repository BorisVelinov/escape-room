#pragma once

#include "CoreMinimal.h"

/** Къде застава протегнатата лява ръка, в координатите на нивото. Дясната е огледалото ѝ (UOtherHandComponent). */
struct FGripPose
{
	/** Средата на дръжката в осите на ръката: make_arm.py --grip я пише като „GRIP handle center“. */
	static FVector GetCenter() { return FVector(7.7, 11.42, 0.17); }
	/** Върхът на протегнатия показалец, същият скрипт: „GRIP finger tip“. */
	static FVector GetTip() { return FVector(6.9, 20.35, -4.29); }

	FVector Location = FVector::ZeroVector;
	FQuat Turn = FQuat::Identity;
	/** Ръкавът се върти около китката, спрямо ръката. */
	FVector SleevePlace = FVector::ZeroVector;
	FQuat SleeveTurn = FQuat::Identity;
	/** Удължава ръкава, когато копчето е по-далеч: краят му да не се вижда. */
	double SleeveLength = 1.0;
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
		const double Wrist = FMath::Clamp(Skew - Hand, -WristSkew, WristSkew);
		const FVector Normal = Across ^ Axis;
		const auto Turned = [&](double Degrees)
		{
			const double Angle = FMath::DegreesToRadians(Degrees);
			return FRotationMatrix::MakeFromYX(Across * FMath::Cos(Angle) + Axis * FMath::Sin(Angle), Normal).ToQuat();
		};
		Pose.Turn = Turned(Hand);
		// Идва отдолу откъм рамото, малко над дръжката, после се спуска и пръстите се свиват.
		const float Travel = FMath::SmoothStep(0.f, 0.72f, Alpha);
		Pose.Close = FMath::SmoothStep(0.6f, 1.f, Alpha);
		const FVector Away = (-Straight.GetSafeNormal() * 46.0 - FVector(0.0, 0.0, 16.0)) * (1.f - Travel) - Normal * 4.5 * (1.f - Pose.Close) * Travel;
		Pose.Location = Place + Away - Pose.Turn.RotateVector(GetCenter());
		Pose.BendSleeve(Pose.Turn.Inverse() * Turned(Hand + Wrist));
		return Pose;
	}

	/** Натиска копче с показалеца. Normal: накъде гледа копчето. */
	static FGripPose Press(const FVector& Eyes, double Yaw, const FVector& Place, const FVector& Normal, float Alpha)
	{
		FGripPose Pose;
		const FVector Straight = (Place - GetShoulder(Eyes, Yaw)).GetSafeNormal();
		// Отдолу нагоре: така китката не закрива копчето от очите.
		const FVector Finger = (Straight * 0.35 - Normal + FVector(0.0, 0.0, 0.62)).GetSafeNormal();
		Pose.Turn = FRotationMatrix::MakeFromYX(Finger, -FVector::UpVector).ToQuat();
		const float Travel = FMath::SmoothStep(0.f, 0.85f, Alpha);
		const FVector Away = (-Straight * 40.0 - FVector(0.0, 0.0, 14.0)) * (1.f - Travel) - Finger * 2.5 * (1.f - FMath::SmoothStep(0.85f, 1.f, Alpha));
		Pose.Location = Place + Away - Pose.Turn.RotateVector(GetTip());
		Pose.BendSleeve(Pose.Turn.Inverse() * FQuat::FindBetweenNormals(Finger, (Straight + Finger * 0.35).GetSafeNormal()) * Pose.Turn);
		Pose.SleeveLength = FMath::Clamp(FVector::Dist(Place, GetShoulder(Eyes, Yaw)) / 58.0, 1.0, 1.6);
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

	void BendSleeve(const FQuat& Bend)
	{
		const FVector Pivot(3.8, -3.0, 0.0);
		SleevePlace = Pivot - Bend.RotateVector(Pivot);
		SleeveTurn = Bend;
	}
};
