# TimeManager Plugin

`TimeManager` is a runtime + editor plugin that provides a configurable in-game calendar and clock.
It runs as a `UGameInstanceSubsystem`, so it persists across level loads.

# Project Origin

`TimeManager` was originally developed as part of a personal Unreal Engine project, where it was created to handle the game's calendar, time progression, and day/night cycle.

As the system evolved into a self-contained and reusable solution, it was separated from the original project, cleaned up, and adapted into a standalone plugin. It is now maintained as an open-source Unreal Engine plugin so it can be reused in other projects without depending on the original codebase.

The plugin is designed to remain project-agnostic and can be configured through Project Settings or controlled through its Blueprint and C++ APIs.

## What it does

- Tracks game date/time with a custom calendar (month names and days per month).
- Supports custom day length (`HoursPerDay`, `MinutesPerHour`, `SecondsPerMinute`).
- Supports 5 speed levels plus paused state.
- Broadcasts events when minute/hour/day/month/year changes.
- Exposes a Blueprint and C++ API for reading and controlling time.
- Includes an optional `ASunRotator` actor that can sync directional light rotation to in-game time.

## Module layout

- Runtime module: `TimeManager`
- Editor module: `TimeManagerEditor` (adds editor-facing UI/tools)

## Setup

1. Enable the plugin in **Edit > Plugins**.
2. Restart the editor if prompted.
3. Configure settings in **Project Settings > Game > Time Manager**.

## Configuration (Project Settings)

All settings are in `UTimeManagerSettings` and are saved to `DefaultGame.ini`.

- Calendar
  - `Months` (`TArray<FMonthDefinition>`) - ordered months and day counts.
  - `HoursPerDay`
  - `MinutesPerHour`
  - `SecondsPerMinute`
- Starting Date
  - `StartYear`, `StartMonth`, `StartDay`, `StartHour`, `StartMinute`
- Speed
  - `SpeedMultipliers` (must map to Speed1..Speed5)
  - `DefaultSpeed`
- Sun
  - `bUseDayLengthCurve` (enables variable daylight over the year)
  - `FlatDayDurationHours` (fallback daylight duration)
  - `DayLengthByDayCurve` (`CurveFloat`, X = day-of-year, Y = daylight hours)
    - Example: `11h 21m` => `11 + 21/60 = 11.35` (set `Y = 11.35`)
    - Example: `13h 45m` => `13 + 45/60 = 13.75` (set `Y = 13.75`)

## Core public API

Primary class: `UTimeManagerSubsystem` (`Source/TimeManager/Public/TimeManagerSubsystem.h`)

Related actor: `ASunRotator` (`Source/TimeManager/Public/SunRotator.h`)

### Accessing the subsystem

C++:

```cpp
UTimeManagerSubsystem* TimeManager = GetGameInstance()->GetSubsystem<UTimeManagerSubsystem>();
```

Blueprint:

- `Get Game Instance`
- `Get Subsystem` (class = `TimeManagerSubsystem`)

### Read API

- `FGameDateTime GetDateTime() const`
- `int32 GetHour() const`
- `int32 GetMinute() const`
- `float GetSecond() const`
- `int32 GetDay() const`
- `int32 GetMonth() const`
- `FString GetMonthName() const`
- `int32 GetYear() const`
- `ETimeSpeed GetCurrentSpeed() const`
- `float GetCurrentSpeedMultiplier() const`
- `FString GetFormattedTime() const` (`HH:MM`)
- `FString GetFormattedDate() const` (`Day MonthName Year`)
- `TArray<FString> GetAllMonthNames() const`
- `int32 GetDaysPerYear() const`

### Write/control API

- `void SetTimeSpeed(ETimeSpeed NewSpeed)`
- `void SetDateTime(const FGameDateTime& NewDateTime)`
- `void AddGameSeconds(float GameSeconds)`

## Events

`UTimeManagerSubsystem` exposes multicast delegates:

- `OnTimeSpeedChanged(ETimeSpeed NewSpeed)`
- `OnNewMinute(int32 NewMinute)`
- `OnNewHour(int32 NewHour)`
- `OnNewDay(int32 NewDay)`
- `OnNewMonth(int32 NewMonth)`
- `OnNewYear(int32 NewYear)`

## Public data types

Defined in `Source/TimeManager/Public/TimeManagerTypes.h`:

- `ETimeSpeed` - `Paused`, `Speed1`, `Speed2`, `Speed3`, `Speed4`, `Speed5`
- `FMonthDefinition`
  - `FString MonthName`
  - `int32 DaysInMonth`
- `FGameDateTime`
  - `Year`, `Month`, `Day`, `Hour`, `Minute`, `Second`

## Sun rotation (optional)

`ASunRotator` can drive a `DirectionalLight` either from `UTimeManagerSubsystem` time or from a real-time cycle.

- Key properties:
  - `DirectionalLightActor` - explicit light reference.
  - `bAutoFindDirectionalLight` - auto-assign first directional light if none set.
  - `bUseTimeManagerSubsystem` - when enabled, rotation follows in-game time.
  - `SunYaw` - yaw offset for world alignment.
  - `RealSecondsPerFullDay`, `TimeOfDayHours`, `bRunCycle` - manual cycle controls when not synced to subsystem.

- Useful methods:
  - `SetTimeOfDayHours(float NewTimeOfDayHours)`
  - `AssignDirectionalLight(ADirectionalLight* InDirectionalLight)`
  - `GetAssignedDirectionalLight() const`

When synced to subsystem time, daylight duration is evaluated from Time Manager settings (`FlatDayDurationHours` or `DayLengthByDayCurve`).

## Example usage

### Example 1: Pause/resume and set speed (C++)

```cpp
#include "TimeManagerSubsystem.h"
#include "TimeManagerTypes.h"

void AMyGameMode::SetFastForward(bool bEnable)
{
    if (UTimeManagerSubsystem* TM = GetGameInstance()->GetSubsystem<UTimeManagerSubsystem>())
    {
        TM->SetTimeSpeed(bEnable ? ETimeSpeed::Speed4 : ETimeSpeed::Speed1);
    }
}
```

### Example 2: Warp time (C++)

```cpp
FGameDateTime Target;
Target.Year = 2;
Target.Month = 3;
Target.Day = 12;
Target.Hour = 18;
Target.Minute = 30;
Target.Second = 0.f;

TM->SetDateTime(Target);
```

### Example 3: Listen to day changes (Blueprint)

1. Get `TimeManagerSubsystem` in your UI/controller blueprint.
2. Bind to `OnNewDay`.
3. Update your HUD when the event fires.

## Notes and behavior details

- Month and day input are clamped to valid ranges from current settings.
- `SetDateTime` applies clamping and keeps seconds non-negative.
- `AddGameSeconds` advances immediately (use negative values with care; forward flow is the primary path).
- Time only advances while speed multiplier is greater than `0`.

## Troubleshooting

- If month names show `Unknown`, verify `Months` is configured and not empty.
- If time appears static, confirm speed is not `Paused` and multipliers are valid.
- If values look off, verify custom day units (`HoursPerDay`, `MinutesPerHour`, `SecondsPerMinute`).

