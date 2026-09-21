// Copyright Neko Creative Technologies. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "TimeManagerTypes.h"
#include "TimeManagerSubsystem.generated.h"

class UTimeManagerSettings;

// =============================================================================
// Event Declarations
// =============================================================================

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTimeSpeedChanged, ETimeSpeed, NewSpeed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNewMinute,        int32,      NewMinute);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNewHour,          int32,      NewHour);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNewDay,           int32,      NewDay);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNewMonth,         int32,      NewMonthIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNewYear,          int32,      NewYear);

/**
 * UTimeManagerSubsystem
 *
 * Game Instance Subsystem — persists across level loads.
 *
 * C++ access:
 *   UTimeManagerSubsystem* TM = GetGameInstance()->GetSubsystem<UTimeManagerSubsystem>();
 *
 * Blueprint access:
 *   "Get Game Instance" → "Get Subsystem" (class = TimeManagerSubsystem)
 */
UCLASS(BlueprintType)
class TIMEMANAGER_API UTimeManagerSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:

	// =========================================================================
	//  USubsystem Interface
	// =========================================================================

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// =========================================================================
	//  FTickableGameObject Interface
	// =========================================================================

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UTimeManagerSubsystem, STATGROUP_Tickables); }
	virtual bool IsTickable() const override { return !IsTemplate(); }

	// =========================================================================
	//  Public API - Getters
	// =========================================================================

	/** Full date/time snapshot */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Time Manager")
	FGameDateTime GetDateTime() const;

	/** Current in-game hour (0-based) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Time Manager")
	int32 GetHour() const { return CurrentDateTime.Hour; }

	/** Current in-game minute (0-based) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Time Manager")
	int32 GetMinute() const { return CurrentDateTime.Minute; }

	/** Accumulated seconds within the current minute (fractional) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Time Manager")
	float GetSecond() const { return AccumulatedSeconds; }

	/** Current in-game day (1-based) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Time Manager")
	int32 GetDay() const { return CurrentDateTime.Day; }

	/** Current month number (1-based) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Time Manager")
	int32 GetMonth() const { return CurrentDateTime.Month; }

	/** Current month display name from the calendar definition */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Time Manager")
	FString GetMonthName() const;

	/** Current in-game year */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Time Manager")
	int32 GetYear() const { return CurrentDateTime.Year; }

	/** Active time speed enum value */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Time Manager")
	ETimeSpeed GetCurrentSpeed() const { return CurrentSpeed; }

	/** Active time speed as a real-time multiplier (0 = paused) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Time Manager")
	float GetCurrentSpeedMultiplier() const;

	/** Formatted time string: HH:MM */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Time Manager")
	FString GetFormattedTime() const;

	/** Formatted date string: Day MonthName Year  (e.g. "4 April 1") */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Time Manager")
	FString GetFormattedDate() const;

	/** Get the name of all months in calendar order */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Time Manager")
	TArray<FString> GetAllMonthNames() const;

	/** Total days per year based on the current calendar definition */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Time Manager")
	int32 GetDaysPerYear() const;

	// =========================================================================
	//  Public API - Setters
	// =========================================================================

	/** Change the current time speed */
	UFUNCTION(BlueprintCallable, Category = "Time Manager")
	void SetTimeSpeed(ETimeSpeed NewSpeed);

	/** Directly warp to a specific date/time */
	UFUNCTION(BlueprintCallable, Category = "Time Manager")
	void SetDateTime(const FGameDateTime& NewDateTime);

	/** Advance (or rewind if negative) the clock by the given number of in-game seconds */
	UFUNCTION(BlueprintCallable, Category = "Time Manager")
	void AddGameSeconds(float GameSeconds);

	// =========================================================================
	//  Broadcast Events
	// =========================================================================

	/** Fired whenever the time speed changes */
	UPROPERTY(BlueprintAssignable, Category = "Time Manager|Events")
	FOnTimeSpeedChanged OnTimeSpeedChanged;

	/** Fired whenever the minute ticks over */
	UPROPERTY(BlueprintAssignable, Category = "Time Manager|Events")
	FOnNewMinute OnNewMinute;

	/** Fired whenever the hour ticks over */
	UPROPERTY(BlueprintAssignable, Category = "Time Manager|Events")
	FOnNewHour OnNewHour;

	/** Fired whenever the day ticks over */
	UPROPERTY(BlueprintAssignable, Category = "Time Manager|Events")
	FOnNewDay OnNewDay;

	/** Fired whenever the month ticks over (passes the new 1-based month number) */
	UPROPERTY(BlueprintAssignable, Category = "Time Manager|Events")
	FOnNewMonth OnNewMonth;

	/** Fired whenever the year ticks over */
	UPROPERTY(BlueprintAssignable, Category = "Time Manager|Events")
	FOnNewYear OnNewYear;

private:

	/** Core time advancement — GameDeltaSeconds is already scaled by the speed multiplier */
	void AdvanceTime(float GameDeltaSeconds);

	const UTimeManagerSettings* GetSettings() const;

	// =========================================================================
	//  Internal State
	// =========================================================================

	FGameDateTime CurrentDateTime;
	ETimeSpeed    CurrentSpeed = ETimeSpeed::Speed1;

	/** Accumulated in-game seconds within the current minute */
	float AccumulatedSeconds = 0.f;
};

