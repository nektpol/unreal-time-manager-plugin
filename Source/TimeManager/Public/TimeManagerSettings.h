// Copyright Neko Creative Technologies. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Curves/CurveFloat.h"
#include "Engine/DeveloperSettings.h"
#include "TimeManagerTypes.h"
#include "TimeManagerSettings.generated.h"

/**
 * UTimeManagerSettings
 *
 * Configure the Time Manager plugin via Project Settings → Game → Time Manager.
 * All properties are saved in DefaultGame.ini.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Time Manager"))
class TIMEMANAGER_API UTimeManagerSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UTimeManagerSettings();

	// =========================================================================
	//  Calendar Definition
	// =========================================================================

	/**
	 * Ordered list of months that make up one year.
	 * Add / remove entries to create any calendar you like.
	 * The total days per year is the sum of all DaysInMonth values.
	 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Calendar",
		meta = (TitleProperty = "MonthName"))
	TArray<FMonthDefinition> Months;

	/** Number of hours in a single in-game day */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Calendar",
		meta = (ClampMin = "1", ClampMax = "10000"))
	int32 HoursPerDay = 24;

	/** Number of minutes in a single in-game hour */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Calendar",
		meta = (ClampMin = "1", ClampMax = "10000"))
	int32 MinutesPerHour = 60;

	/** Number of seconds in a single in-game minute */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Calendar",
		meta = (ClampMin = "1", ClampMax = "10000"))
	int32 SecondsPerMinute = 60;

	// =========================================================================
	//  Starting Date & Time
	// =========================================================================

	/** Year the game starts on */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Starting Date")
	int32 StartYear = 1;

	/** 1-based month number the game starts on */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Starting Date",
		meta = (ClampMin = "1"))
	int32 StartMonth = 1;

	/** Day of the month the game starts on (1-based) */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Starting Date",
		meta = (ClampMin = "1"))
	int32 StartDay = 1;

	/** Hour of day the game starts on (0-based) */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Starting Date",
		meta = (ClampMin = "0"))
	int32 StartHour = 6;

	/** Minute of the hour the game starts on (0-based) */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Starting Date",
		meta = (ClampMin = "0"))
	int32 StartMinute = 0;

	// =========================================================================
	//  Speed Multiplier Configuration
	// =========================================================================

	/**
	 * Real-time multipliers for the five speed levels.
	 * Index 0 = Speed1, 1 = Speed2, 2 = Speed3, 3 = Speed4, 4 = Speed5.
	 * Must have exactly 5 entries.
	 * Example: a value of 60 means 1 real second = 60 in-game seconds.
	 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Speed",
		meta = (ClampMin = "0.001"))
	TArray<float> SpeedMultipliers = { 60.f, 300.f, 900.f, 1800.f, 3600.f };

	/** Speed level active when the game first starts */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Speed")
	ETimeSpeed DefaultSpeed = ETimeSpeed::Speed1;

	// =========================================================================
	//  Daylight Duration Configuration
	// =========================================================================

	/** Use a curve to define daylight hours by day-of-year (X = day, Y = daylight hours). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Sun")
	bool bUseDayLengthCurve = false;

	/** Fallback daylight duration used when no curve is assigned or curve mode is disabled. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Sun",
		meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float FlatDayDurationHours = 12.0f;

	/** Optional curve where X = day and Y = daylight duration in hours. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Sun",
		meta = (AllowedClasses = "/Script/Engine.CurveFloat"))
	TSoftObjectPtr<UCurveFloat> DayLengthByDayCurve;

	// =========================================================================
	//  Utility Methods
	// =========================================================================

	/** Total days in one year (sum of all months' DaysInMonth) */
	int32 GetDaysPerYear() const;

	/** Days in a specific 0-based month index. Returns 0 if out of range. */
	int32 GetDaysInMonth(int32 MonthIndex) const;

	/** Real-time multiplier for a given speed (0 for Paused) */
	float GetMultiplierForSpeed(ETimeSpeed Speed) const;

	/** Converts month/day to a 1-based day-of-year. Returns at least 1. */
	int32 GetDayOfYear(int32 Month, int32 Day) const;

	/** Daylight duration (0..24 hours) for the provided 1-based day-of-year. */
	float GetDayDurationHoursForDayOfYear(int32 DayOfYear) const;
};
