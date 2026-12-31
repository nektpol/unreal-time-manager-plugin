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
- Offers five simulation presets and Pause. The host game applies them to the world.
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

## Time Manager editor panel

Open the panel from **Window > Time Manager**. During Play In Editor (PIE), the speed buttons show the configured preset rates. The panel reports the rate returned by `GetSimulationSpeedMultiplier()`.

- **Save Speed Settings** writes the presets to `DefaultGame.ini`. During PIE, it also asks the running clock to reapply its selected preset through the world speed binding.
- **Add Time** and **Apply to Running Game** are disabled, including while PIE is paused. Use **Save as Project Start Date** to set the starting date for the next play session.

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
  - `SimulationSpeeds` maps Speed1 through Speed5 to world rates. Defaults are 1× through 5×. Missing, nonpositive or nonfinite entries fall back to 1×.
  - `CalendarSecondsPerSimulationSecond` defaults to 60. With 60 seconds per minute, one simulation second advances the calendar by one minute.
  - `DefaultSpeed` selects the initial preset.
- Sun
  - `bUseDayLengthCurve` (enables variable daylight over the year)
  - `FlatDayDurationHours` (fallback daylight duration)
  - `DayLengthByDayCurve` (`CurveFloat`, X = day-of-year, Y = daylight hours)
    - Example: `11h 21m` => `11 + 21/60 = 11.35` (set `Y = 11.35`)
    - Example: `13h 45m` => `13 + 45/60 = 13.75` (set `Y = 13.75`)

## Migrating an existing project

Remove the old `SpeedMultipliers` entries from `DefaultGame.ini`. They represented calendar rates. Copying values such as 60 or 300 into the new array would request extreme world speeds. Use the plugin defaults or set the following values in the existing settings section.

```ini
[/Script/TimeManager.TimeManagerSettings]
CalendarSecondsPerSimulationSecond=60
!SimulationSpeeds=ClearArray
+SimulationSpeeds=1.0
+SimulationSpeeds=2.0
+SimulationSpeeds=3.0
+SimulationSpeeds=4.0
+SimulationSpeeds=5.0
```

## Connecting speed controls to the world

The clock samples elapsed `UWorld::GetTimeSeconds()` and multiplies it by the calendar rate. Unreal already accounts for pause and dilation. At 2× with the default calendar, one real second advances two calendar minutes. Avoid multiplying world delta or animation rates by the preset again.

1. At world begin play, get the game instance's clock and call `BeginWorldClock(World)` to establish the time baseline. The clock also detects world changes automatically.
2. Bind one C++ world owner to `ApplyWorldSpeed`. Its callback takes `ETimeSpeed` and returns whether the request succeeded. Apply the initial preset by calling `SetTimeSpeed(GetCurrentSpeed())` on the clock after binding.
3. For Pause, use Unreal's game pause. For running presets, clear pause and apply `GetDefault<UTimeManagerSettings>()->GetMultiplierForSpeed(NewSpeed)` through global time dilation. Return false if the world cannot accept the request.
4. Unbind the callback when its owner leaves the world. Check `ApplyWorldSpeed.IsBoundToObject(this)` first so a previous world cannot remove the new binding.

Without a binding, all presets, including **Pause**, only update the selection. The calendar continues following actual world time. A rejected request leaves the selection unchanged. Reapplying the same preset invokes the callback but emits no change event.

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
- `float GetSimulationSpeedMultiplier() const` returns effective world dilation when a world is available and `ApplyWorldSpeed` is bound. In that case it returns zero while the world is paused. Otherwise it returns the configured preset rate, with zero for the Pause preset.
- `float GetCurrentSpeedMultiplier() const` is a compatibility alias for the simulation rate. Update any callers that expected calendar seconds per real second.
- `FString GetFormattedTime() const` (`HH:MM`)
- `FString GetFormattedDate() const` (`Day MonthName Year`)
- `TArray<FString> GetAllMonthNames() const`
- `int32 GetDaysPerYear() const`

### Write/control API

- `void SetTimeSpeed(ETimeSpeed NewSpeed)`
- `void BeginWorldClock(UWorld& World)` and `FApplyWorldSpeed ApplyWorldSpeed` are C++ integration points for [connecting speed controls to the world](#connecting-speed-controls-to-the-world).
- `void SetDateTime(const FGameDateTime& NewDateTime)` and `void AddGameSeconds(float GameSeconds)` ignore requests in game worlds, including paused PIE. Projects that used these functions to change a live date should configure the starting date before play.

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
  - `bool IsDaytime() const` is exposed in Blueprint as the pure **Is Daytime** node on a Sun Rotator reference. It uses the same sunrise and sunset calculation as the light rotation and returns `true` from sunrise (inclusive) to sunset (exclusive). The query also works without an assigned directional light.

When synced to subsystem time, daylight duration is evaluated from Time Manager settings (`FlatDayDurationHours` or `DayLengthByDayCurve`).

## Example usage

### Pause and resume at the previous speed (C++)

```cpp
#include "TimeManagerSubsystem.h"
#include "TimeManagerTypes.h"

void AMyGameMode::TogglePause()
{
    // Store ETimeSpeed ResumeSpeed = ETimeSpeed::Speed1 as a game mode member.
    if (UTimeManagerSubsystem* TM = GetGameInstance()->GetSubsystem<UTimeManagerSubsystem>())
    {
        if (TM->GetCurrentSpeed() == ETimeSpeed::Paused)
        {
            TM->SetTimeSpeed(ResumeSpeed);
        }
        else
        {
            ResumeSpeed = TM->GetCurrentSpeed();
            TM->SetTimeSpeed(ETimeSpeed::Paused);
        }
    }
}
```

### Listen to day changes (Blueprint)

1. Get `TimeManagerSubsystem` in your UI/controller blueprint.
2. Bind to `OnNewDay`.
3. Update your HUD when the event fires.

## Notes and behavior details

- Month and day input are clamped to valid ranges from current settings.
- `SetDateTime` applies clamping and keeps seconds non-negative.
- Outside gameplay, `AddGameSeconds` accepts positive increments only.

## Troubleshooting

- If month names show `Unknown`, verify `Months` is configured and not empty.
- If time appears static, check that world time advances and the calendar rate is finite and positive.
- If the selected speed changes without affecting gameplay, verify the world owner bound `ApplyWorldSpeed` for the active game instance.
- If values look off, verify custom day units (`HoursPerDay`, `MinutesPerHour`, `SecondsPerMinute`).

## License

Neko Creative Technologies' contributions to Time Manager are available under the [MIT License](LICENSE). `TimeManager.Build.cs` and `TimeManager.cpp` carry Epic Games copyright notices.
