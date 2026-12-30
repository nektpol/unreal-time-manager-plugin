// Copyright Neko Creative Technologies. All Rights Reserved.

#include "TimeManagerSettings.h"

#include "Curves/RichCurve.h"

UTimeManagerSettings::UTimeManagerSettings()
{
	CategoryName = TEXT("Game");
	SectionName  = TEXT("Time Manager");

	// Default Earth-like 12-month calendar with 365 days per year
	Months =
	{
		{ TEXT("January"),   31 },
		{ TEXT("February"),  28 },
		{ TEXT("March"),     31 },
		{ TEXT("April"),     30 },
		{ TEXT("May"),       31 },
		{ TEXT("June"),      30 },
		{ TEXT("July"),      31 },
		{ TEXT("August"),    31 },
		{ TEXT("September"), 30 },
		{ TEXT("October"),   31 },
		{ TEXT("November"),  30 },
		{ TEXT("December"),  31 },
	};
}

int32 UTimeManagerSettings::GetDaysPerYear() const
{
	int32 Total = 0;
	for (const FMonthDefinition& M : Months)
	{
		Total += M.DaysInMonth;
	}
	return FMath::Max(Total, 1);
}

int32 UTimeManagerSettings::GetDaysInMonth(int32 MonthIndex) const
{
	if (!Months.IsValidIndex(MonthIndex)) return 0;
	return FMath::Max(Months[MonthIndex].DaysInMonth, 1);
}

float UTimeManagerSettings::GetMultiplierForSpeed(ETimeSpeed Speed) const
{
	if (Speed == ETimeSpeed::Paused) return 0.f;

	// Map ETimeSpeed enum to SimulationSpeeds array index
	// Paused=0, Speed1=1, Speed2=2, Speed3=3, Speed4=4, Speed5=5
	const int32 Idx = static_cast<int32>(Speed) - 1;
	if (SimulationSpeeds.IsValidIndex(Idx))
	{
		const float Rate = SimulationSpeeds[Idx];
		return FMath::IsFinite(Rate) && Rate > 0.f ? Rate : 1.f;
	}
	return 1.f; // Default fallback to 1x speed
}

int32 UTimeManagerSettings::GetDayOfYear(int32 Month, int32 Day) const
{
	const int32 SafeMonthCount = FMath::Max(Months.Num(), 1);
	const int32 ClampedMonth = FMath::Clamp(Month, 1, SafeMonthCount);

	int32 DayOfYear = 0;
	for (int32 Index = 0; Index < ClampedMonth - 1; ++Index)
	{
		DayOfYear += GetDaysInMonth(Index);
	}

	const int32 MaxDayInMonth = FMath::Max(GetDaysInMonth(ClampedMonth - 1), 1);
	DayOfYear += FMath::Clamp(Day, 1, MaxDayInMonth);

	return FMath::Max(DayOfYear, 1);
}

float UTimeManagerSettings::GetDayDurationHoursForDayOfYear(int32 DayOfYear) const
{
	const float DefaultDuration = FMath::Clamp(FlatDayDurationHours, 0.0f, 24.0f);
	if (!bUseDayLengthCurve)
	{
		return DefaultDuration;
	}

	const UCurveFloat* Curve = DayLengthByDayCurve.LoadSynchronous();
	if (!Curve)
	{
		return DefaultDuration;
	}

	const TArray<FRichCurveKey>& Keys = Curve->FloatCurve.GetConstRefOfKeys();
	if (Keys.Num() == 0)
	{
		return DefaultDuration;
	}

	const float CurveMaxDay = FMath::Max(Keys.Last().Time, 1.0f);
	const float SafeDaysPerYear = static_cast<float>(FMath::Max(GetDaysPerYear(), 1));
	const float ClampedDayOfYear = static_cast<float>(FMath::Clamp(DayOfYear, 1, static_cast<int32>(SafeDaysPerYear)));

	float CurveInputDay = ClampedDayOfYear;
	if (!FMath::IsNearlyEqual(CurveMaxDay, SafeDaysPerYear))
	{
		CurveInputDay = FMath::GetMappedRangeValueClamped(FVector2D(1.0f, SafeDaysPerYear), FVector2D(1.0f, CurveMaxDay), ClampedDayOfYear);
	}

	const float CurveDuration = Curve->GetFloatValue(CurveInputDay);
	return FMath::Clamp(CurveDuration, 0.0f, 24.0f);
}

