// Copyright Neko Creative Technologies. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AssetRegistry/AssetData.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Input/SCheckBox.h"
#include "TimeManagerTypes.h"

class UTimeManagerSubsystem;
class UWorld;

// =============================================================================
// Plain C++ struct for month list row editing
// =============================================================================

struct FMonthRowData
{
	FString Name;
	int32   Days = 30;

	FMonthRowData() = default;
	FMonthRowData(const FString& InName, int32 InDays) : Name(InName), Days(InDays) {}
};

// ---------------------------------------------------------------

/**
 * STimeManagerWidget — main editor panel for the Time Manager plugin.
 *
 *  Sections:
 *   1. Status bar (PIE / not running)
 *   2. Live date & time clock
 *   3. Speed controls  (PAUSE + Speed 1-5)
 *   4. Add Game Time
 *   5. Starting Date & Time editor
 *   6. Calendar Editor
 *   7. Sun setup & spawn controls
 */
class STimeManagerWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(STimeManagerWidget) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:

	// =========================================================================
	//  Core Display Methods
	// =========================================================================
	UTimeManagerSubsystem* GetSubsystem() const;
	EActiveTimerReturnType RefreshDisplay(double, float);

	// UI section builders
	TSharedRef<SWidget> MakeStatusSection();
	TSharedRef<SWidget> MakeSunSetupSection();
	TSharedRef<SWidget> MakeTimeDisplaySection();
	TSharedRef<SWidget> MakeSpeedSection();
	TSharedRef<SWidget> MakeAddTimeSection();
	TSharedRef<SWidget> MakeStartingDateSection();
	TSharedRef<SWidget> MakeCalendarEditorSection();
	TSharedRef<SWidget> MakeSunDayLengthSection();
	TSharedRef<SWidget> MakeSpeedSettingsSection();
	TSharedRef<SWidget> MakeSpeedButton(ETimeSpeed Speed, const FText& Label);

	// =========================================================================
	//  Display Callbacks
	// =========================================================================
	FText        GetStatusText()    const;
	FSlateColor  GetStatusColor()   const;
	FText        GetTimeText()      const;
	FText        GetDateText()      const;
	FText        GetSpeedInfoText() const;
	FText        GetSunRotatorStatusText() const;
	FSlateColor  GetSunRotatorStatusColor() const;
	FText        GetDirectionalLightStatusText() const;
	FSlateColor  GetDirectionalLightStatusColor() const;

	FReply       OnSpeedClicked(ETimeSpeed Speed);
	FReply       OnSpawnSunRotatorClicked();
	FSlateColor  GetSpeedButtonColor(ETimeSpeed Speed) const;
	bool         IsControlsEnabled() const;
	UWorld* GetEditorWorld() const;
	bool HasSunRotatorInLevel() const;
	bool HasDirectionalLightInLevel() const;

	// =========================================================================
	//  Add Game Time Panel
	// =========================================================================
	FReply           OnAddTimeClicked();
	TOptional<float> GetAddTimeValue()                            const { return AddTimeSeconds; }
	void             OnAddTimeChanged(float V, ETextCommit::Type)       { AddTimeSeconds = V; }
	void             OnAddTimeChangedSpin(float V)                      { AddTimeSeconds = V; }

	float AddTimeSeconds = 60.f;

	// =========================================================================
	//  Starting Date Configuration
	// =========================================================================
	void   SaveSettingsToProjectConfig(class UTimeManagerSettings* Settings) const;
	void   LoadStartingDateFromSettings();
	FReply OnApplyStartDateToSubsystem();
	FReply OnSaveStartDateToSettings();

	int32 EditStartYear   = 1;
	int32 EditStartMonth  = 1;  // 1-based
	int32 EditStartDay    = 1;
	int32 EditStartHour   = 6;
	int32 EditStartMinute = 0;

	// =========================================================================
	//  Speed Multiplier Configuration
	// =========================================================================
	void  LoadSpeedSettingsFromSettings();
	FReply OnSaveSpeedSettingsClicked();
	FText GetNormalSpeedSummaryText() const;

	float EditSpeed1Multiplier = 60.f;
	float EditSpeed2Multiplier = 300.f;
	float EditSpeed3Multiplier = 900.f;
	float EditSpeed4Multiplier = 1800.f;
	float EditSpeed5Multiplier = 3600.f;

	// =========================================================================
	//  Calendar Definition Editor
	// =========================================================================
	void  LoadCalendarFromSettings();
	void  RebuildMonthList();
	FText GetCalendarSummaryText() const;

	FReply OnAddMonthClicked();
	FReply OnSaveCalendarClicked();

	// =========================================================================
	//  Sun Day-Length Editor
	// =========================================================================
	void  LoadSunDayLengthFromSettings();
	FReply OnSaveSunDayLengthClicked();
	ECheckBoxState GetUseDayLengthCurveState() const;
	void OnUseDayLengthCurveChanged(ECheckBoxState NewState);
	void OnDayLengthCurveChanged(const FAssetData& InAssetData);

	int32 EditHoursPerDay      = 24;
	int32 EditMinutesPerHour   = 60;
	int32 EditSecondsPerMinute = 60;
	bool EditUseDayLengthCurve = false;
	float EditFlatDayDurationHours = 12.0f;
	FSoftObjectPath EditDayLengthCurvePath;

	TArray<TSharedPtr<FMonthRowData>> MonthRows;
	TSharedPtr<SVerticalBox>          MonthListContainer;
};
