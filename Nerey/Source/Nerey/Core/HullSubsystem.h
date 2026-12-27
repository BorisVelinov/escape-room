#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "HullSubsystem.generated.h"

/** Наклонът на корпуса, без зависимост от свят. X: носът е по-високо. Y: десният борд е по-високо. В градуси. */
struct NEREY_API FHullTilt
{
	/** Повече от толкова градуса не се накланя. */
	static constexpr double MaxAngle = 6.0;

	/** При „намалено тресене“ погледът се накланя само толкова. */
	static constexpr double CalmShare = 0.3;

	/** Как е завъртян корпусът спрямо отвеса. */
	static FQuat ToQuat(const FVector2D& Tilt) { return FRotator(Tilt.X, 0.0, -Tilt.Y).Quaternion(); }

	/** Накъде се плъзга неукрепен предмет, в осите на корпуса. Дължината е синусът на наклона. */
	static FVector2D GetDownhill(const FVector2D& Tilt)
	{
		const FVector Down = ToQuat(Tilt).UnrotateVector(-FVector::UpVector);
		return FVector2D(Down.X, Down.Y);
	}
};

/**
 * Къде и как плува подводницата. Нивото не мърда: накланя се погледът на героя, дребните предмети и външната сцена.
 * Обща система: загадка 7 я накланя, загадка 8 ще я движи.
 */
UCLASS()
class NEREY_API UHullSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Към този наклон корпусът тръгва бавно и тежко. */
	void SetTarget(const FVector2D& Degrees) { Target = Degrees.GetClampedToMaxSize(FHullTilt::MaxAngle); }
	/** Направо в този наклон: при връщане от запис. */
	void Snap(const FVector2D& Degrees);

	const FVector2D& GetTarget() const { return Target; }
	const FVector2D& GetTilt() const { return Tilt; }
	/** Градуси в секунда: колко силно скърца корпусът. */
	double GetSpeed() const { return Speed.Size(); }

	/** Как да се завърти погледът на героя, за да се види наклонът. */
	FQuat GetViewTurn() const;

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	FVector2D Target = FVector2D::ZeroVector;
	FVector2D Tilt = FVector2D::ZeroVector;
	FVector2D Speed = FVector2D::ZeroVector;
};
