// Copyright Neko Creative Technologies. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "TimeManagerTypes.generated.h"

/** How fast game time moves relative to real time */
UENUM(BlueprintType)
enum class ETimeSpeed : uint8
{
	Paused  UMETA(DisplayName = "Paused"),
	Speed1  UMETA(DisplayName = "Speed 1 (Normal)"),
	Speed2  UMETA(DisplayName = "Speed 2"),
	Speed3  UMETA(DisplayName = "Speed 3"),
	Speed4  UMETA(DisplayName = "Speed 4"),
	Speed5  UMETA(DisplayName = "Speed 5 (Fastest)")
};

/** Definition of a single month in the custom calendar */
USTRUCT(BlueprintType)
struct TIMEMANAGER_API FMonthDefinition
{
	GENERATED_BODY()

	/** Display name of this month */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Calendar")
	FString MonthName = TEXT("Month");

	/** How many days this month contains */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Calendar", meta = (ClampMin = "1"))
	int32 DaysInMonth = 30;
};

/** A full in-game date/time snapshot */
USTRUCT(BlueprintType)
struct TIMEMANAGER_API FGameDateTime
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Time")
	int32 Year = 1;

	/** 1-based month number (1..Months.Num()) */
	UPROPERTY(BlueprintReadOnly, Category = "Time")
	int32 Month = 1;

	/** 1-based day of the month */
	UPROPERTY(BlueprintReadOnly, Category = "Time")
	int32 Day = 1;

	UPROPERTY(BlueprintReadOnly, Category = "Time")
	int32 Hour = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Time")
	int32 Minute = 0;

	/** Accumulated seconds within the current minute (fractional) */
	UPROPERTY(BlueprintReadOnly, Category = "Time")
	float Second = 0.f;
};

