// Copyright Neko Creative Technologies. All Rights Reserved.


#include "SunRotator.h"

#include "Engine/DirectionalLight.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "TimeManagerSettings.h"
#include "TimeManagerSubsystem.h"

namespace
{
	struct FSolarTime
	{
		float MappedHours;
		bool bIsDaytime;
	};

	FSolarTime EvaluateSolarTime(float ClockHours, float DayDurationHours)
	{
		const float WrappedHours = FMath::Fmod(ClockHours, 24.0f);
		const float NormalizedClockHours = WrappedHours < 0.0f ? WrappedHours + 24.0f : WrappedHours;
		const float ClampedDayDuration = FMath::Clamp(DayDurationHours, 0.0f, 24.0f);
		const float NightDuration = 24.0f - ClampedDayDuration;
		const float Sunrise = 12.0f - (ClampedDayDuration * 0.5f);
		const float Sunset = 12.0f + (ClampedDayDuration * 0.5f);

		if (ClampedDayDuration > KINDA_SMALL_NUMBER && NormalizedClockHours >= Sunrise && NormalizedClockHours < Sunset)
		{
			const float DayAlpha = (NormalizedClockHours - Sunrise) / ClampedDayDuration;
			return {6.0f + (DayAlpha * 12.0f), true};
		}

		if (NightDuration <= KINDA_SMALL_NUMBER)
		{
			return {6.0f, true};
		}

		const float HoursSinceSunset = (NormalizedClockHours >= Sunset)
			? (NormalizedClockHours - Sunset)
			: (NormalizedClockHours + 24.0f - Sunset);
		const float NightAlpha = FMath::Clamp(HoursSinceSunset / NightDuration, 0.0f, 1.0f);
		return {18.0f + (NightAlpha * 12.0f), false};
	}
}

ASunRotator::ASunRotator()
{
	PrimaryActorTick.bCanEverTick = true;

	DirectionalLightActor = nullptr;
	SunYaw = 0.0f;
	bAutoFindDirectionalLight = true;
	bUseTimeManagerSubsystem = true;
	RealSecondsPerFullDay = 1200.0f;
	TimeOfDayHours = 6.0f;
	DayDurationHours = 12.0f;
	bRunCycle = true;
	CachedTimeManagerSubsystem = nullptr;
}

void ASunRotator::BeginPlay()
{
	Super::BeginPlay();

	if (bAutoFindDirectionalLight && !DirectionalLightActor)
	{
		TryFindDirectionalLight();
	}

	if (!SyncFromTimeManager())
	{
		RefreshDayDurationFromSettings();
		SetTimeOfDayHours(TimeOfDayHours);
	}
}

void ASunRotator::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (SyncFromTimeManager())
	{
		return;
	}

	if (!bRunCycle || RealSecondsPerFullDay <= 0.0f)
	{
		return;
	}

	RefreshDayDurationFromSettings();

	const float HoursPerSecond = 24.0f / RealSecondsPerFullDay;
	TimeOfDayHours = FMath::Fmod(TimeOfDayHours + DeltaTime * HoursPerSecond, 24.0f);

	if (TimeOfDayHours < 0.0f)
	{
		TimeOfDayHours += 24.0f;
	}

	ApplySunRotation();
}

void ASunRotator::SetTimeOfDayHours(float NewTimeOfDayHours)
{
	TimeOfDayHours = FMath::Clamp(NewTimeOfDayHours, 0.0f, 24.0f);
	ApplySunRotation();
}

void ASunRotator::AssignDirectionalLight(ADirectionalLight* InDirectionalLight)
{
	DirectionalLightActor = InDirectionalLight;
	ApplySunRotation();
}

bool ASunRotator::IsDaytime() const
{
	return EvaluateSolarTime(TimeOfDayHours, DayDurationHours).bIsDaytime;
}

void ASunRotator::ApplySunRotation() const
{
	if (!DirectionalLightActor)
	{
		return;
	}

	// Mirror the clock across the light's pitch axis so daytime hours produce the bright side of the sky.
	const float WrappedHours = FMath::Fmod(EvaluateSolarTime(TimeOfDayHours, DayDurationHours).MappedHours, 24.0f);
	const float NormalizedHours = (WrappedHours < 0.0f) ? (WrappedHours + 24.0f) : WrappedHours;
	const float SunPitch = 90.0f - (NormalizedHours / 24.0f) * 360.0f;
	DirectionalLightActor->SetActorRotation(FRotator(SunPitch, SunYaw, 0.0f));
}

void ASunRotator::TryFindDirectionalLight()
{
	if (UWorld* World = GetWorld())
	{
		AActor* FoundLight = UGameplayStatics::GetActorOfClass(World, ADirectionalLight::StaticClass());
		DirectionalLightActor = Cast<ADirectionalLight>(FoundLight);
	}
}

bool ASunRotator::SyncFromTimeManager()
{
	if (!bUseTimeManagerSubsystem)
	{
		return false;
	}

	if (!CachedTimeManagerSubsystem.IsValid())
	{
		if (UGameInstance* GameInstance = GetGameInstance())
		{
			CachedTimeManagerSubsystem = GameInstance->GetSubsystem<UTimeManagerSubsystem>();
		}
	}

	UTimeManagerSubsystem* TimeSubsystem = CachedTimeManagerSubsystem.Get();
	if (!TimeSubsystem)
	{
		return false;
	}

	const UTimeManagerSettings* Settings = GetDefault<UTimeManagerSettings>();
	const float HoursPerDay = static_cast<float>(FMath::Max(Settings->HoursPerDay, 1));
	const float MinutesPerHour = static_cast<float>(FMath::Max(Settings->MinutesPerHour, 1));
	const float SecondsPerMinute = static_cast<float>(FMath::Max(Settings->SecondsPerMinute, 1));
	const int32 DayOfYear = Settings->GetDayOfYear(TimeSubsystem->GetMonth(), TimeSubsystem->GetDay());
	DayDurationHours = Settings->GetDayDurationHoursForDayOfYear(DayOfYear);

	const float TotalSecondsPerDay = HoursPerDay * MinutesPerHour * SecondsPerMinute;
	const float CurrentSecondOfDay =
		(static_cast<float>(TimeSubsystem->GetHour()) * MinutesPerHour * SecondsPerMinute) +
		(static_cast<float>(TimeSubsystem->GetMinute()) * SecondsPerMinute) +
		TimeSubsystem->GetSecond();

	const float NormalizedDayTime = FMath::Clamp(CurrentSecondOfDay / TotalSecondsPerDay, 0.0f, 1.0f);
	TimeOfDayHours = NormalizedDayTime * 24.0f;
	ApplySunRotation();
	return true;
}

void ASunRotator::RefreshDayDurationFromSettings()
{
	const UTimeManagerSettings* Settings = GetDefault<UTimeManagerSettings>();
	DayDurationHours = Settings ? Settings->GetDayDurationHoursForDayOfYear(1) : 12.0f;
}

