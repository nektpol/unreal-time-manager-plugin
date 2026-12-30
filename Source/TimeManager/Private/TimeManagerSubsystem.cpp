// Copyright Neko Creative Technologies. All Rights Reserved.

#include "TimeManagerSubsystem.h"
#include "TimeManagerSettings.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"

// =============================================================================
// Lifecycle Methods
// =============================================================================

void UTimeManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);


	const UTimeManagerSettings* S = GetSettings();

	CurrentSpeed = S->DefaultSpeed;
	const int32 MonthCount = FMath::Max(S->Months.Num(), 1);

	CurrentDateTime.Year   = S->StartYear;
	CurrentDateTime.Month  = FMath::Clamp(S->StartMonth, 1, MonthCount);
	CurrentDateTime.Day    = FMath::Max(S->StartDay, 1);
	CurrentDateTime.Hour   = FMath::Clamp(S->StartHour,   0, FMath::Max(S->HoursPerDay - 1, 0));
	CurrentDateTime.Minute = FMath::Clamp(S->StartMinute, 0, FMath::Max(S->MinutesPerHour - 1, 0));
	CurrentDateTime.Second = 0.f;

	AccumulatedSeconds = 0.f;
}

void UTimeManagerSubsystem::Deinitialize()
{
	Super::Deinitialize();
}

// =============================================================================
// Tick Implementation (FTickableGameObject)
// =============================================================================

void UTimeManagerSubsystem::BeginWorldClock(UWorld& World)
{
	SampleWorld = &World;
	LastWorldSeconds = World.GetTimeSeconds();
}

void UTimeManagerSubsystem::Tick(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld()) return;
	if (SampleWorld.Get() != World)
	{
		BeginWorldClock(*World);
		return;
	}

	const double Now = World->GetTimeSeconds();
	const double Elapsed = Now - LastWorldSeconds;
	LastWorldSeconds = Now;
	const float Rate = GetSettings()->CalendarSecondsPerSimulationSecond;
	if (Elapsed > 0 && FMath::IsFinite(Rate) && Rate > 0.f)
	{
		AdvanceTime(Elapsed * Rate);
	}
}

// =============================================================================
// Time Advancement Core
// =============================================================================

void UTimeManagerSubsystem::AdvanceTime(float GameDeltaSeconds)
{
	if (GameDeltaSeconds <= 0.f) return;

	const UTimeManagerSettings* S = GetSettings();

	const float SecondsPerMinuteF = static_cast<float>(FMath::Max(1, S->SecondsPerMinute));

	AccumulatedSeconds += GameDeltaSeconds;

	if (AccumulatedSeconds < SecondsPerMinuteF)
	{
		// Sub-minute accumulation - update display seconds without rolling to next minute
		CurrentDateTime.Second = AccumulatedSeconds;
		return;
	}

	// Convert accumulated seconds into whole minutes and fractional remainder
	const int32 WholeMinutes   = FMath::FloorToInt(AccumulatedSeconds / SecondsPerMinuteF);
	AccumulatedSeconds         = FMath::Fmod(AccumulatedSeconds, SecondsPerMinuteF);
	CurrentDateTime.Second     = AccumulatedSeconds;

	// Capture state before rolling to detect when time units change (for events)
	const int32 OldMinute = CurrentDateTime.Minute;
	const int32 OldHour   = CurrentDateTime.Hour;
	const int32 OldDay    = CurrentDateTime.Day;
	const int32 OldMonth  = CurrentDateTime.Month;
	const int32 OldYear   = CurrentDateTime.Year;

	// --- Roll minutes → hours ---
	CurrentDateTime.Minute += WholeMinutes;
	const int32 MinutesPerHour = FMath::Max(S->MinutesPerHour, 1);

	if (CurrentDateTime.Minute >= MinutesPerHour)
	{
		const int32 ExtraHours     = CurrentDateTime.Minute / MinutesPerHour;
		CurrentDateTime.Minute    %= MinutesPerHour;
		CurrentDateTime.Hour      += ExtraHours;

		// --- Roll hours → days ---
		const int32 HoursPerDay = FMath::Max(S->HoursPerDay, 1);
		if (CurrentDateTime.Hour >= HoursPerDay)
		{
			const int32 ExtraDays  = CurrentDateTime.Hour / HoursPerDay;
			CurrentDateTime.Hour  %= HoursPerDay;
			CurrentDateTime.Day   += ExtraDays;

			// --- Roll days → months/years ---
			while (S->Months.Num() > 0)
			{
				const int32 DaysThisMonth = S->GetDaysInMonth(CurrentDateTime.Month - 1);
				if (CurrentDateTime.Day <= DaysThisMonth) break;

				CurrentDateTime.Day -= DaysThisMonth;
				CurrentDateTime.Month++;

				if (CurrentDateTime.Month > S->Months.Num())
				{
					CurrentDateTime.Month = 1;
					CurrentDateTime.Year++;
				}
			}
		}
	}

	// Broadcast events when each time unit changes
	if (CurrentDateTime.Year   != OldYear)   OnNewYear.Broadcast(CurrentDateTime.Year);
	if (CurrentDateTime.Month  != OldMonth)  OnNewMonth.Broadcast(CurrentDateTime.Month);
	if (CurrentDateTime.Day    != OldDay)    OnNewDay.Broadcast(CurrentDateTime.Day);
	if (CurrentDateTime.Hour   != OldHour)   OnNewHour.Broadcast(CurrentDateTime.Hour);
	if (CurrentDateTime.Minute != OldMinute) OnNewMinute.Broadcast(CurrentDateTime.Minute);
}

// =============================================================================
// Public API - Getters
// =============================================================================

const UTimeManagerSettings* UTimeManagerSubsystem::GetSettings() const
{
	return GetDefault<UTimeManagerSettings>();
}

FGameDateTime UTimeManagerSubsystem::GetDateTime() const
{
	FGameDateTime Copy  = CurrentDateTime;
	Copy.Second         = AccumulatedSeconds;
	return Copy;
}

FString UTimeManagerSubsystem::GetMonthName() const
{
	const UTimeManagerSettings* S = GetSettings();
	if (S->Months.IsValidIndex(CurrentDateTime.Month - 1))
	{
		return S->Months[CurrentDateTime.Month - 1].MonthName;
	}
	return TEXT("Unknown");
}

float UTimeManagerSubsystem::GetSimulationSpeedMultiplier() const
{
	if (ApplyWorldSpeed.IsBound() && GetWorld())
	{
		return GetWorld()->IsPaused() ? 0.f : GetWorld()->GetWorldSettings()->GetEffectiveTimeDilation();
	}
	return GetSettings()->GetMultiplierForSpeed(CurrentSpeed);
}

FString UTimeManagerSubsystem::GetFormattedTime() const
{
	return FString::Printf(TEXT("%02d:%02d"), CurrentDateTime.Hour, CurrentDateTime.Minute);
}

FString UTimeManagerSubsystem::GetFormattedDate() const
{
	return FString::Printf(TEXT("%d %s %d"), CurrentDateTime.Day, *GetMonthName(), CurrentDateTime.Year);
}

TArray<FString> UTimeManagerSubsystem::GetAllMonthNames() const
{
	const UTimeManagerSettings* S = GetSettings();
	TArray<FString> Names;
	Names.Reserve(S->Months.Num());
	for (const FMonthDefinition& M : S->Months)
	{
		Names.Add(M.MonthName);
	}
	return Names;
}

int32 UTimeManagerSubsystem::GetDaysPerYear() const
{
	return GetSettings()->GetDaysPerYear();
}

// =============================================================================
// Public API - Setters
// =============================================================================

void UTimeManagerSubsystem::SetTimeSpeed(ETimeSpeed NewSpeed)
{
	if (NewSpeed > ETimeSpeed::Speed5) return;
	if (ApplyWorldSpeed.IsBound() && !ApplyWorldSpeed.Execute(NewSpeed)) return;
	if (CurrentSpeed == NewSpeed) return;
	CurrentSpeed = NewSpeed;
	OnTimeSpeedChanged.Broadcast(NewSpeed);
}

void UTimeManagerSubsystem::SetDateTime(const FGameDateTime& NewDateTime)
{
	if (GetWorld() && GetWorld()->IsGameWorld()) return;
	const UTimeManagerSettings* S = GetSettings();
	const int32 MonthCount = FMath::Max(S->Months.Num(), 1);

	CurrentDateTime.Year = FMath::Max(NewDateTime.Year, 1);
	CurrentDateTime.Month = FMath::Clamp(NewDateTime.Month, 1, MonthCount);
	CurrentDateTime.Day = FMath::Max(NewDateTime.Day, 1);
	CurrentDateTime.Hour = FMath::Clamp(NewDateTime.Hour, 0, FMath::Max(S->HoursPerDay - 1, 0));
	CurrentDateTime.Minute = FMath::Clamp(NewDateTime.Minute, 0, FMath::Max(S->MinutesPerHour - 1, 0));
	CurrentDateTime.Second = FMath::Max(NewDateTime.Second, 0.f);

	const int32 MaxDay = FMath::Max(S->GetDaysInMonth(CurrentDateTime.Month - 1), 1);
	CurrentDateTime.Day = FMath::Clamp(CurrentDateTime.Day, 1, MaxDay);

	AccumulatedSeconds = FMath::Max(NewDateTime.Second, 0.f);
}

void UTimeManagerSubsystem::AddGameSeconds(float GameSeconds)
{
	if (GetWorld() && GetWorld()->IsGameWorld()) return;
	AdvanceTime(GameSeconds);
}

