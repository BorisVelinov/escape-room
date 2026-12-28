#pragma once

#include "CoreMinimal.h"

struct FVoyage;

/** Картината на сонара, без зависимост от свят. Импулсът тръгва от подводницата и на всеки 4 секунди обновява скалите до 600 м напред. */
struct NEREY_API FSonarPicture
{
	static constexpr int32 Size = 256;
	/** Толкова секунди пътува импулсът до края на екрана. */
	static constexpr double SweepTime = 1.4;

	TArray<FColor> Pixels;

	/** Нов импулс: запомня къде е подводницата и колко шумна е водата в този миг. */
	void Ping(const FVoyage& Voyage);
	/** Age: секунди от импулса. bPath: и линия по верния път, за третата подсказка. */
	void Draw(double Age, bool bPath);

	/** Къде на екрана е точка, която е толкова метра напред и надясно. */
	static FVector2D ToScreen(double Ahead, double Right);
	/** Колко светла е картината там, 0 до 1. */
	double GetLight(const FVector2D& Spot) const;
	/** Броят на ехата в последния импулс. */
	int32 GetEchoCount() const { return Shots[0].Echoes.Num(); }

private:
	struct FEcho { double Ahead, Right, Radius, Power; };
	struct FShot
	{
		TArray<FEcho> Echoes;
		TArray<FVector2D> Path;
		double Noise = 0.0;
	};

	void Dot(const FVector2D& Spot, double Radius, const FLinearColor& Color);

	/** Новият импулс и предишният, който той постепенно заменя. */
	FShot Shots[2];
	TArray<FLinearColor> Light;
	int32 Seed = 0;
};
