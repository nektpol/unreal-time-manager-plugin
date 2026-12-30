// Copyright Neko Creative Technologies. All Rights Reserved.

#include "STimeManagerWidget.h"
#include "SunRotator.h"
#include "TimeManagerSubsystem.h"
#include "TimeManagerSettings.h"

#include "Curves/CurveFloat.h"
#include "Engine/DirectionalLight.h"
#include "Editor.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "PropertyCustomizationHelpers.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"

#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "STimeManagerWidget"

namespace TimeManagerEditorColors
{
	static const FLinearColor SpeedActive = FLinearColor(0.05f, 0.55f, 0.10f, 1.f);
	static const FLinearColor SpeedInactive = FLinearColor(0.15f, 0.15f, 0.18f, 1.f);
	static const FLinearColor PauseActive = FLinearColor(0.65f, 0.35f, 0.05f, 1.f);
	static const FLinearColor Connected = FLinearColor(0.05f, 0.65f, 0.15f, 1.f);
	static const FLinearColor Disconnected = FLinearColor(0.65f, 0.15f, 0.05f, 1.f);
	static const FLinearColor SectionTitle = FLinearColor(0.72f, 0.72f, 0.72f, 1.f);
}

void STimeManagerWidget::Construct(const FArguments& InArgs)
{
	LoadStartingDateFromSettings();
	LoadSpeedSettingsFromSettings();
	LoadCalendarFromSettings();
	LoadSunDayLengthFromSettings();

	RegisterActiveTimer(0.1f,
		FWidgetActiveTimerDelegate::CreateSP(this, &STimeManagerWidget::RefreshDisplay));

	ChildSlot
	[
		SNew(SScrollBox)
		+ SScrollBox::Slot()
		.Padding(0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(12.f, 12.f, 12.f, 4.f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("Title", "TIME MANAGER"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
				.Justification(ETextJustify::Center)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(12.f, 0.f, 12.f, 10.f)
			[
				SNew(SSeparator)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(12.f, 0.f, 12.f, 8.f)
			[
				MakeStatusSection()
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(12.f, 0.f, 12.f, 8.f)
			[
				MakeSunSetupSection()
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(12.f, 0.f, 12.f, 8.f)
			[
				MakeSunDayLengthSection()
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(12.f, 0.f, 12.f, 8.f)
			[
				MakeTimeDisplaySection()
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(12.f, 0.f, 12.f, 8.f)
			[
				MakeSpeedSection()
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(12.f, 0.f, 12.f, 8.f)
			[
				MakeAddTimeSection()
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(12.f, 0.f, 12.f, 8.f)
			[
				MakeStartingDateSection()
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(12.f, 0.f, 12.f, 8.f)
			[
				MakeSpeedSettingsSection()
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(12.f, 0.f, 12.f, 12.f)
			[
				MakeCalendarEditorSection()
			]
		]
	];

	RebuildMonthList();
}

TSharedRef<SWidget> STimeManagerWidget::MakeStatusSection()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(FMargin(10.f, 8.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)
			[
				SNew(SBox)
				.WidthOverride(10.f)
				.HeightOverride(10.f)
				[
					SNew(SBorder)
					.BorderImage(FAppStyle::GetBrush("WhiteBrush"))
					.BorderBackgroundColor_Lambda([this]() { return GetStatusColor(); })
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { return GetStatusText(); })
				.ColorAndOpacity_Lambda([this]() { return GetStatusColor(); })
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
			]
		];
}

TSharedRef<SWidget> STimeManagerWidget::MakeTimeDisplaySection()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(FMargin(10.f, 10.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("DateTimeLabel", "CURRENT DATE & TIME"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
				.ColorAndOpacity(TimeManagerEditorColors::SectionTitle)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 2.f)
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { return GetTimeText(); })
				.Font(FCoreStyle::GetDefaultFontStyle("Mono", 28))
				.Justification(ETextJustify::Center)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { return GetDateText(); })
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 11))
				.ColorAndOpacity(FLinearColor(0.8f, 0.8f, 0.8f, 1.f))
				.Justification(ETextJustify::Center)
			]
		];
}

TSharedRef<SWidget> STimeManagerWidget::MakeSunSetupSection()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(FMargin(10.f, 10.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("SunSetupLabel", "SUN SETUP"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
				.ColorAndOpacity(TimeManagerEditorColors::SectionTitle)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { return GetSunRotatorStatusText(); })
				.ColorAndOpacity_Lambda([this]() { return GetSunRotatorStatusColor(); })
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { return GetDirectionalLightStatusText(); })
				.ColorAndOpacity_Lambda([this]() { return GetDirectionalLightStatusColor(); })
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SButton)
				.IsEnabled_Lambda([this]() { return GetEditorWorld() != nullptr && !HasSunRotatorInLevel(); })
				.OnClicked(this, &STimeManagerWidget::OnSpawnSunRotatorClicked)
				.ContentPadding(FMargin(12.f, 4.f))
				[
					SNew(STextBlock)
					.Text(LOCTEXT("SpawnSunRotatorBtn", "Spawn Sun Rotator"))
				]
			]
		];
}

TSharedRef<SWidget> STimeManagerWidget::MakeSpeedSection()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(FMargin(10.f, 10.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("SpeedLabel", "TIME SPEED"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
				.ColorAndOpacity(TimeManagerEditorColors::SectionTitle)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 3.f, 0.f)[MakeSpeedButton(ETimeSpeed::Paused, LOCTEXT("PauseBtn", "PAUSE"))]
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 3.f, 0.f)[MakeSpeedButton(ETimeSpeed::Speed1, LOCTEXT("Speed1Btn", "1x"))]
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 3.f, 0.f)[MakeSpeedButton(ETimeSpeed::Speed2, LOCTEXT("Speed2Btn", "2x"))]
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 3.f, 0.f)[MakeSpeedButton(ETimeSpeed::Speed3, LOCTEXT("Speed3Btn", "3x"))]
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 3.f, 0.f)[MakeSpeedButton(ETimeSpeed::Speed4, LOCTEXT("Speed4Btn", "4x"))]
				+ SHorizontalBox::Slot().FillWidth(1.f)[MakeSpeedButton(ETimeSpeed::Speed5, LOCTEXT("Speed5Btn", "5x"))]
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { return GetSpeedInfoText(); })
				.Font(FCoreStyle::GetDefaultFontStyle("Italic", 8))
				.ColorAndOpacity(FLinearColor(0.6f, 0.6f, 0.6f, 1.f))
				.Justification(ETextJustify::Center)
			]
		];
}

TSharedRef<SWidget> STimeManagerWidget::MakeSunDayLengthSection()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(FMargin(10.f, 10.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("SunDayLengthLabel", "SUN DAY LENGTH"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
				.ColorAndOpacity(TimeManagerEditorColors::SectionTitle)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
			[
				SNew(SCheckBox)
				.IsChecked(this, &STimeManagerWidget::GetUseDayLengthCurveState)
				.OnCheckStateChanged(this, &STimeManagerWidget::OnUseDayLengthCurveChanged)
				[
					SNew(STextBlock)
					.Text(LOCTEXT("UseDayLengthCurve", "Use curve (X = day, Y = daylight hours)"))
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
			[
				SNew(SNumericEntryBox<float>)
				.AllowSpin(true)
				.MinValue(0.0f)
				.MaxValue(24.0f)
				.Delta(0.25f)
				.Value_Lambda([this]() -> TOptional<float> { return EditFlatDayDurationHours; })
				.OnValueChanged_Lambda([this](float V) { EditFlatDayDurationHours = FMath::Clamp(V, 0.0f, 24.0f); })
				.Label()[SNew(STextBlock).Text(LOCTEXT("FlatDayDurationHours", " Flat day duration (hours) ")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
			[
				SNew(SObjectPropertyEntryBox)
				.AllowedClass(UCurveFloat::StaticClass())
				.ObjectPath_Lambda([this]() { return EditDayLengthCurvePath.ToString(); })
				.OnObjectChanged(this, &STimeManagerWidget::OnDayLengthCurveChanged)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("SunCurveHelp", "Curve X range is mapped to your configured days/year. Y is clamped to 0..24."))
				.Font(FCoreStyle::GetDefaultFontStyle("Italic", 8))
				.ColorAndOpacity(FLinearColor(0.7f, 0.7f, 0.7f, 1.f))
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SButton)
				.OnClicked(this, &STimeManagerWidget::OnSaveSunDayLengthClicked)
				.ContentPadding(FMargin(12.f, 4.f))
				[SNew(STextBlock).Text(LOCTEXT("SaveSunDayLength", "Save Sun Day Length Settings"))]
			]
		];
}

TSharedRef<SWidget> STimeManagerWidget::MakeAddTimeSection()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(FMargin(10.f, 10.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("AddTimeLabel", "ADD GAME TIME"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
				.ColorAndOpacity(TimeManagerEditorColors::SectionTitle)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)
				[
					SNew(SNumericEntryBox<float>)
					.IsEnabled(false)
					.AllowSpin(true)
					.MinValue(1.f)
					.MaxSliderValue(86400.f)
					.Delta(60.f)
					.Value_Lambda([this]() { return GetAddTimeValue(); })
					.OnValueCommitted(this, &STimeManagerWidget::OnAddTimeChanged)
					.OnValueChanged(this, &STimeManagerWidget::OnAddTimeChangedSpin)
					.Label()[SNew(STextBlock).Text(LOCTEXT("SecondsLabel", " Seconds ")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SButton)
					.IsEnabled(false)
					.OnClicked(this, &STimeManagerWidget::OnAddTimeClicked)
					.ContentPadding(FMargin(14.f, 4.f))
					[SNew(STextBlock).Text(LOCTEXT("AddBtn", "Add Time")).Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))]
				]
			]
		];
}

TSharedRef<SWidget> STimeManagerWidget::MakeStartingDateSection()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(FMargin(10.f, 10.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("StartLabel", "STARTING DATE & TIME"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
				.ColorAndOpacity(TimeManagerEditorColors::SectionTitle)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 6.f, 0.f)
				[
					SNew(SNumericEntryBox<int32>)
					.AllowSpin(true)
					.MinValue(1)
					.Value_Lambda([this]() -> TOptional<int32> { return EditStartYear; })
					.OnValueChanged_Lambda([this](int32 V) { EditStartYear = FMath::Max(1, V); })
					.Label()[SNew(STextBlock).Text(LOCTEXT("StartYear", " Year ")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 6.f, 0.f)
				[
					SNew(SNumericEntryBox<int32>)
					.AllowSpin(true)
					.MinValue(1)
					.Value_Lambda([this]() -> TOptional<int32> { return EditStartMonth; })
					.OnValueChanged_Lambda([this](int32 V) { EditStartMonth = FMath::Max(1, V); })
					.Label()[SNew(STextBlock).Text(LOCTEXT("StartMonth", " Month ")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SNumericEntryBox<int32>)
					.AllowSpin(true)
					.MinValue(1)
					.Value_Lambda([this]() -> TOptional<int32> { return EditStartDay; })
					.OnValueChanged_Lambda([this](int32 V) { EditStartDay = FMath::Max(1, V); })
					.Label()[SNew(STextBlock).Text(LOCTEXT("StartDay", " Day ")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 6.f, 0.f)
				[
					SNew(SNumericEntryBox<int32>)
					.AllowSpin(true)
					.MinValue(0)
					.Value_Lambda([this]() -> TOptional<int32> { return EditStartHour; })
					.OnValueChanged_Lambda([this](int32 V) { EditStartHour = FMath::Max(0, V); })
					.Label()[SNew(STextBlock).Text(LOCTEXT("StartHour", " Hour ")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SNumericEntryBox<int32>)
					.AllowSpin(true)
					.MinValue(0)
					.Value_Lambda([this]() -> TOptional<int32> { return EditStartMinute; })
					.OnValueChanged_Lambda([this](int32 V) { EditStartMinute = FMath::Max(0, V); })
					.Label()[SNew(STextBlock).Text(LOCTEXT("StartMinute", " Minute ")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))]
				]
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
				[
					SNew(SButton)
					.OnClicked(this, &STimeManagerWidget::OnSaveStartDateToSettings)
					.ContentPadding(FMargin(12.f, 4.f))
					[SNew(STextBlock).Text(LOCTEXT("SaveStartDateBtn", "Save as Project Start Date"))]
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SButton)
					.IsEnabled(false)
					.OnClicked(this, &STimeManagerWidget::OnApplyStartDateToSubsystem)
					.ContentPadding(FMargin(12.f, 4.f))
					[SNew(STextBlock).Text(LOCTEXT("ApplyNowBtn", "Apply to Running Game"))]
				]
			]
		];
}

TSharedRef<SWidget> STimeManagerWidget::MakeSpeedSettingsSection()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(FMargin(10.f, 10.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("SpeedSettingsLabel", "SPEED SETTINGS"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
				.ColorAndOpacity(TimeManagerEditorColors::SectionTitle)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { return GetNormalSpeedSummaryText(); })
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))
				.ColorAndOpacity(FLinearColor(0.8f, 0.8f, 0.8f, 1.f))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
			[
				SNew(SNumericEntryBox<float>)
				.AllowSpin(true)
				.MinValue(0.001f)
				.Delta(1.f)
				.Value_Lambda([this]() -> TOptional<float> { return EditSpeed1Multiplier; })
				.OnValueChanged_Lambda([this](float V) { EditSpeed1Multiplier = FMath::Max(0.001f, V); })
				.Label()[SNew(STextBlock).Text(LOCTEXT("Speed1Mult", " Speed 1 multiplier ")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
			[
				SNew(SNumericEntryBox<float>)
				.AllowSpin(true)
				.MinValue(0.001f)
				.Delta(1.f)
				.Value_Lambda([this]() -> TOptional<float> { return EditSpeed2Multiplier; })
				.OnValueChanged_Lambda([this](float V) { EditSpeed2Multiplier = FMath::Max(0.001f, V); })
				.Label()[SNew(STextBlock).Text(LOCTEXT("Speed2Mult", " Speed 2 multiplier ")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
			[
				SNew(SNumericEntryBox<float>)
				.AllowSpin(true)
				.MinValue(0.001f)
				.Delta(1.f)
				.Value_Lambda([this]() -> TOptional<float> { return EditSpeed3Multiplier; })
				.OnValueChanged_Lambda([this](float V) { EditSpeed3Multiplier = FMath::Max(0.001f, V); })
				.Label()[SNew(STextBlock).Text(LOCTEXT("Speed3Mult", " Speed 3 multiplier ")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
			[
				SNew(SNumericEntryBox<float>)
				.AllowSpin(true)
				.MinValue(0.001f)
				.Delta(1.f)
				.Value_Lambda([this]() -> TOptional<float> { return EditSpeed4Multiplier; })
				.OnValueChanged_Lambda([this](float V) { EditSpeed4Multiplier = FMath::Max(0.001f, V); })
				.Label()[SNew(STextBlock).Text(LOCTEXT("Speed4Mult", " Speed 4 multiplier ")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[
				SNew(SNumericEntryBox<float>)
				.AllowSpin(true)
				.MinValue(0.001f)
				.Delta(1.f)
				.Value_Lambda([this]() -> TOptional<float> { return EditSpeed5Multiplier; })
				.OnValueChanged_Lambda([this](float V) { EditSpeed5Multiplier = FMath::Max(0.001f, V); })
				.Label()[SNew(STextBlock).Text(LOCTEXT("Speed5Mult", " Speed 5 multiplier ")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))]
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SButton)
				.OnClicked(this, &STimeManagerWidget::OnSaveSpeedSettingsClicked)
				.ContentPadding(FMargin(12.f, 4.f))
				[SNew(STextBlock).Text(LOCTEXT("SaveSpeedSettings", "Save Speed Settings"))]
			]
		];
}

TSharedRef<SWidget> STimeManagerWidget::MakeCalendarEditorSection()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(FMargin(10.f, 10.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("CalLabel", "CALENDAR EDITOR"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
				.ColorAndOpacity(TimeManagerEditorColors::SectionTitle)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 6.f, 0.f)
				[
					SNew(SNumericEntryBox<int32>)
					.AllowSpin(true)
					.MinValue(1)
					.Value_Lambda([this]() -> TOptional<int32> { return EditHoursPerDay; })
					.OnValueChanged_Lambda([this](int32 V) { EditHoursPerDay = FMath::Max(1, V); })
					.Label()[SNew(STextBlock).Text(LOCTEXT("HoursPerDay", " Hours/Day ")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 6.f, 0.f)
				[
					SNew(SNumericEntryBox<int32>)
					.AllowSpin(true)
					.MinValue(1)
					.Value_Lambda([this]() -> TOptional<int32> { return EditMinutesPerHour; })
					.OnValueChanged_Lambda([this](int32 V) { EditMinutesPerHour = FMath::Max(1, V); })
					.Label()[SNew(STextBlock).Text(LOCTEXT("MinutesPerHour", " Minutes/Hour ")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SNumericEntryBox<int32>)
					.AllowSpin(true)
					.MinValue(1)
					.Value_Lambda([this]() -> TOptional<int32> { return EditSecondsPerMinute; })
					.OnValueChanged_Lambda([this](int32 V) { EditSecondsPerMinute = FMath::Max(1, V); })
					.Label()[SNew(STextBlock).Text(LOCTEXT("SecondsPerMinute", " Seconds/Minute ")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
			[
				SNew(STextBlock)
				.Text_Lambda([this]() { return GetCalendarSummaryText(); })
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))
				.ColorAndOpacity(FLinearColor(0.8f, 0.8f, 0.8f, 1.f))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
			[
				SAssignNew(MonthListContainer, SVerticalBox)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
				[
					SNew(SButton)
					.OnClicked(this, &STimeManagerWidget::OnAddMonthClicked)
					.ContentPadding(FMargin(12.f, 4.f))
					[SNew(STextBlock).Text(LOCTEXT("AddMonth", "Add Month"))]
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SButton)
					.OnClicked(this, &STimeManagerWidget::OnSaveCalendarClicked)
					.ContentPadding(FMargin(12.f, 4.f))
					[SNew(STextBlock).Text(LOCTEXT("SaveCalendar", "Save Calendar"))]
				]
			]
		];
}

void STimeManagerWidget::RebuildMonthList()
{
	if (!MonthListContainer.IsValid())
	{
		return;
	}

	MonthListContainer->ClearChildren();

	for (int32 Index = 0; Index < MonthRows.Num(); ++Index)
	{
		const TSharedPtr<FMonthRowData> Row = MonthRows[Index];
		if (!Row.IsValid())
		{
			continue;
		}

		MonthListContainer->AddSlot()
		.AutoHeight()
		.Padding(0.f, 1.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(2.f).Padding(0.f, 0.f, 6.f, 0.f)
			[
				SNew(SEditableTextBox)
				.Text_Lambda([Row]() { return FText::FromString(Row->Name); })
				.OnTextChanged_Lambda([Row](const FText& NewText) { Row->Name = NewText.ToString(); })
				.OnTextCommitted_Lambda([Row](const FText& NewText, ETextCommit::Type) { Row->Name = NewText.ToString(); })
				.SelectAllTextWhenFocused(true)
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 6.f, 0.f)
			[
				SNew(SNumericEntryBox<int32>)
				.AllowSpin(true)
				.MinValue(1)
				.Value_Lambda([Row]() -> TOptional<int32> { return Row->Days; })
				.OnValueChanged_Lambda([Row](int32 V) { Row->Days = FMath::Max(1, V); })
				.Label()[SNew(STextBlock).Text(LOCTEXT("DaysShort", " Days ")).Font(FCoreStyle::GetDefaultFontStyle("Regular", 8))]
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SButton)
				.ContentPadding(FMargin(8.f, 2.f))
				.OnClicked_Lambda([this, Row]()
				{
					MonthRows.Remove(Row);
					if (MonthRows.Num() == 0)
					{
						MonthRows.Add(MakeShared<FMonthRowData>(TEXT("Month 1"), 30));
					}
					RebuildMonthList();
					return FReply::Handled();
				})
				[SNew(STextBlock).Text(LOCTEXT("RemoveMonth", "Remove"))]
			]
		];
	}
}

TSharedRef<SWidget> STimeManagerWidget::MakeSpeedButton(ETimeSpeed Speed, const FText& Label)
{
	return SNew(SButton)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.ContentPadding(FMargin(4.f, 6.f))
		.IsEnabled_Lambda([this]() { return IsControlsEnabled(); })
		.ButtonColorAndOpacity_Lambda([this, Speed]() { return GetSpeedButtonColor(Speed); })
		.OnClicked_Lambda([this, Speed]() { return OnSpeedClicked(Speed); })
		[
			SNew(STextBlock)
			.Text_Lambda([Speed, Label]()
			{
				if (Speed == ETimeSpeed::Paused) return Label;
				const float Rate = GetDefault<UTimeManagerSettings>()->GetMultiplierForSpeed(Speed);
				return FText::FromString(FString::SanitizeFloat(Rate, 0) + TEXT("x"));
			})
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 9))
			.ColorAndOpacity(FLinearColor::White)
		];
}

EActiveTimerReturnType STimeManagerWidget::RefreshDisplay(double, float)
{
	Invalidate(EInvalidateWidgetReason::Paint);
	return EActiveTimerReturnType::Continue;
}

UTimeManagerSubsystem* STimeManagerWidget::GetSubsystem() const
{
	if (GEditor && GEditor->PlayWorld)
	{
		if (UGameInstance* GI = GEditor->PlayWorld->GetGameInstance())
		{
			return GI->GetSubsystem<UTimeManagerSubsystem>();
		}
	}
	return nullptr;
}

bool STimeManagerWidget::IsControlsEnabled() const
{
	return GetSubsystem() != nullptr;
}

UWorld* STimeManagerWidget::GetEditorWorld() const
{
	if (GEditor && GEditor->GetEditorWorldContext().World())
	{
		return GEditor->GetEditorWorldContext().World();
	}

	if (GEditor && GEditor->PlayWorld)
	{
		return GEditor->PlayWorld;
	}

	return nullptr;
}

bool STimeManagerWidget::HasSunRotatorInLevel() const
{
	if (UWorld* World = GetEditorWorld())
	{
		return UGameplayStatics::GetActorOfClass(World, ASunRotator::StaticClass()) != nullptr;
	}

	return false;
}

bool STimeManagerWidget::HasDirectionalLightInLevel() const
{
	if (UWorld* World = GetEditorWorld())
	{
		return UGameplayStatics::GetActorOfClass(World, ADirectionalLight::StaticClass()) != nullptr;
	}

	return false;
}

FText STimeManagerWidget::GetStatusText() const
{
	return GetSubsystem()
		? LOCTEXT("StatusPIE", "PIE Running - controls are live")
		: LOCTEXT("StatusNoPIE", "Not running - start Play-In-Editor to control time");
}

FSlateColor STimeManagerWidget::GetStatusColor() const
{
	return GetSubsystem() ? FSlateColor(TimeManagerEditorColors::Connected) : FSlateColor(TimeManagerEditorColors::Disconnected);
}

FText STimeManagerWidget::GetTimeText() const
{
	if (UTimeManagerSubsystem* TM = GetSubsystem())
	{
		return FText::FromString(TM->GetFormattedTime());
	}
	return LOCTEXT("NoTime", "--:--");
}

FText STimeManagerWidget::GetDateText() const
{
	if (UTimeManagerSubsystem* TM = GetSubsystem())
	{
		return FText::FromString(TM->GetFormattedDate());
	}
	return LOCTEXT("NoDate", "-- --- --");
}

FText STimeManagerWidget::GetSpeedInfoText() const
{
	if (UTimeManagerSubsystem* TM = GetSubsystem())
	{
		const float Mult = TM->GetSimulationSpeedMultiplier();
		if (Mult <= 0.f)
		{
			return LOCTEXT("SpeedPaused", "Time is paused");
		}
		return FText::FromString(FString::Printf(TEXT("Simulation speed %.2fx"), Mult));
	}
	return LOCTEXT("SpeedNA", "N/A");
}

FText STimeManagerWidget::GetSunRotatorStatusText() const
{
	return HasSunRotatorInLevel()
		? LOCTEXT("SunRotatorFound", "Sun Rotator: found in level")
		: LOCTEXT("SunRotatorMissing", "Sun Rotator: missing");
}

FSlateColor STimeManagerWidget::GetSunRotatorStatusColor() const
{
	return HasSunRotatorInLevel()
		? FSlateColor(TimeManagerEditorColors::Connected)
		: FSlateColor(TimeManagerEditorColors::Disconnected);
}

FText STimeManagerWidget::GetDirectionalLightStatusText() const
{
	if (UWorld* World = GetEditorWorld())
	{
		AActor* FoundSunRotatorActor = UGameplayStatics::GetActorOfClass(World, ASunRotator::StaticClass());
		if (const ASunRotator* SunRotator = Cast<ASunRotator>(FoundSunRotatorActor))
		{
			if (const ADirectionalLight* AssignedLight = SunRotator->GetAssignedDirectionalLight())
			{
				return FText::FromString(FString::Printf(TEXT("Directional Light: assigned to %s"), *AssignedLight->GetName()));
			}
		}
	}

	return HasDirectionalLightInLevel()
		? LOCTEXT("DirectionalLightFound", "Directional Light: found in level")
		: LOCTEXT("DirectionalLightMissing", "Directional Light: missing");
}

FSlateColor STimeManagerWidget::GetDirectionalLightStatusColor() const
{
	return HasDirectionalLightInLevel()
		? FSlateColor(TimeManagerEditorColors::Connected)
		: FSlateColor(TimeManagerEditorColors::Disconnected);
}

FText STimeManagerWidget::GetCalendarSummaryText() const
{
	int32 TotalDays = 0;
	for (const TSharedPtr<FMonthRowData>& Row : MonthRows)
	{
		if (Row.IsValid())
		{
			TotalDays += FMath::Max(1, Row->Days);
		}
	}

	return FText::FromString(FString::Printf(TEXT("Months: %d   Days/Year: %d"), MonthRows.Num(), FMath::Max(1, TotalDays)));
}

FSlateColor STimeManagerWidget::GetSpeedButtonColor(ETimeSpeed Speed) const
{
	const UTimeManagerSubsystem* TM = GetSubsystem();
	if (!TM)
	{
		return FSlateColor(TimeManagerEditorColors::SpeedInactive);
	}

	const bool bActive = (TM->GetCurrentSpeed() == Speed);
	if (Speed == ETimeSpeed::Paused)
	{
		return FSlateColor(bActive ? TimeManagerEditorColors::PauseActive : TimeManagerEditorColors::SpeedInactive);
	}
	return FSlateColor(bActive ? TimeManagerEditorColors::SpeedActive : TimeManagerEditorColors::SpeedInactive);
}

FReply STimeManagerWidget::OnSpeedClicked(ETimeSpeed Speed)
{
	if (UTimeManagerSubsystem* TM = GetSubsystem())
	{
		TM->SetTimeSpeed(Speed);
	}
	return FReply::Handled();
}

FReply STimeManagerWidget::OnSpawnSunRotatorClicked()
{
	UWorld* World = GetEditorWorld();
	if (!World || HasSunRotatorInLevel())
	{
		return FReply::Handled();
	}

	const FTransform SpawnTransform(FRotator::ZeroRotator, FVector::ZeroVector);
	FActorSpawnParameters SpawnParams;
	SpawnParams.Name = MakeUniqueObjectName(World, ASunRotator::StaticClass(), TEXT("SunRotator"));

	ASunRotator* SpawnedSunRotator = World->SpawnActor<ASunRotator>(ASunRotator::StaticClass(), SpawnTransform, SpawnParams);
	if (SpawnedSunRotator)
	{
		AActor* FoundDirectionalLightActor = UGameplayStatics::GetActorOfClass(World, ADirectionalLight::StaticClass());
		if (ADirectionalLight* DirectionalLight = Cast<ADirectionalLight>(FoundDirectionalLightActor))
		{
			SpawnedSunRotator->AssignDirectionalLight(DirectionalLight);
		}
	}

	if (SpawnedSunRotator && GEditor)
	{
		GEditor->SelectNone(false, true, false);
		GEditor->SelectActor(SpawnedSunRotator, true, true, true);
	}

	return FReply::Handled();
}

FReply STimeManagerWidget::OnAddTimeClicked()
{
	if (UTimeManagerSubsystem* TM = GetSubsystem())
	{
		TM->AddGameSeconds(AddTimeSeconds);
	}
	return FReply::Handled();
}

void STimeManagerWidget::SaveSettingsToProjectConfig(UTimeManagerSettings* Settings) const
{
	if (!Settings)
	{
		return;
	}

	const FString DefaultConfigFilename = Settings->GetDefaultConfigFilename();
	Settings->SaveConfig(CPF_Config, *DefaultConfigFilename);

	if (GConfig)
	{
		GConfig->Flush(false, DefaultConfigFilename);
	}
}

void STimeManagerWidget::LoadStartingDateFromSettings()
{
	const UTimeManagerSettings* Settings = GetDefault<UTimeManagerSettings>();
	EditStartYear = FMath::Max(1, Settings->StartYear);
	EditStartMonth = FMath::Max(1, Settings->StartMonth);
	EditStartDay = FMath::Max(1, Settings->StartDay);
	EditStartHour = FMath::Max(0, Settings->StartHour);
	EditStartMinute = FMath::Max(0, Settings->StartMinute);
}

FReply STimeManagerWidget::OnApplyStartDateToSubsystem()
{
	if (UTimeManagerSubsystem* TM = GetSubsystem())
	{
		FGameDateTime DT;
		DT.Year = FMath::Max(1, EditStartYear);
		DT.Month = FMath::Max(1, EditStartMonth);
		DT.Day = FMath::Max(1, EditStartDay);
		DT.Hour = FMath::Max(0, EditStartHour);
		DT.Minute = FMath::Max(0, EditStartMinute);
		DT.Second = 0.f;
		TM->SetDateTime(DT);
	}
	return FReply::Handled();
}

FReply STimeManagerWidget::OnSaveStartDateToSettings()
{
	UTimeManagerSettings* Settings = GetMutableDefault<UTimeManagerSettings>();
	const int32 SafeMonthCount = FMath::Max(1, Settings->Months.Num());

	Settings->StartYear = FMath::Max(1, EditStartYear);
	Settings->StartMonth = FMath::Clamp(EditStartMonth, 1, SafeMonthCount);
	Settings->StartHour = FMath::Max(0, EditStartHour);
	Settings->StartMinute = FMath::Max(0, EditStartMinute);

	int32 MaxDay = 1;
	if (Settings->Months.IsValidIndex(Settings->StartMonth - 1))
	{
		MaxDay = FMath::Max(1, Settings->Months[Settings->StartMonth - 1].DaysInMonth);
	}
	Settings->StartDay = FMath::Clamp(EditStartDay, 1, MaxDay);

	SaveSettingsToProjectConfig(Settings);
	LoadStartingDateFromSettings();
	return FReply::Handled();
}

void STimeManagerWidget::LoadSpeedSettingsFromSettings()
{
	const UTimeManagerSettings* Settings = GetDefault<UTimeManagerSettings>();

	const auto& Multipliers = Settings->SimulationSpeeds;
	EditSpeed1Multiplier = Multipliers.IsValidIndex(0) ? FMath::Max(0.001f, Multipliers[0]) : 1.f;
	EditSpeed2Multiplier = Multipliers.IsValidIndex(1) ? FMath::Max(0.001f, Multipliers[1]) : 2.f;
	EditSpeed3Multiplier = Multipliers.IsValidIndex(2) ? FMath::Max(0.001f, Multipliers[2]) : 3.f;
	EditSpeed4Multiplier = Multipliers.IsValidIndex(3) ? FMath::Max(0.001f, Multipliers[3]) : 4.f;
	EditSpeed5Multiplier = Multipliers.IsValidIndex(4) ? FMath::Max(0.001f, Multipliers[4]) : 5.f;
}

FReply STimeManagerWidget::OnSaveSpeedSettingsClicked()
{
	UTimeManagerSettings* Settings = GetMutableDefault<UTimeManagerSettings>();
	Settings->SimulationSpeeds =
	{
		FMath::Max(0.001f, EditSpeed1Multiplier),
		FMath::Max(0.001f, EditSpeed2Multiplier),
		FMath::Max(0.001f, EditSpeed3Multiplier),
		FMath::Max(0.001f, EditSpeed4Multiplier),
		FMath::Max(0.001f, EditSpeed5Multiplier)
	};
	SaveSettingsToProjectConfig(Settings);
	if (UTimeManagerSubsystem* Clock = GetSubsystem())
	{
		Clock->SetTimeSpeed(Clock->GetCurrentSpeed());
	}
	LoadSpeedSettingsFromSettings();
	return FReply::Handled();
}

FText STimeManagerWidget::GetNormalSpeedSummaryText() const
{
	return FText::FromString(FString::Printf(
		TEXT("Normal simulation speed %.2fx"),
		FMath::Max(0.001f, EditSpeed1Multiplier)));
}

void STimeManagerWidget::LoadCalendarFromSettings()
{
	const UTimeManagerSettings* Settings = GetDefault<UTimeManagerSettings>();

	EditHoursPerDay = FMath::Max(1, Settings->HoursPerDay);
	EditMinutesPerHour = FMath::Max(1, Settings->MinutesPerHour);
	EditSecondsPerMinute = FMath::Max(1, Settings->SecondsPerMinute);

	MonthRows.Reset();
	for (const FMonthDefinition& Month : Settings->Months)
	{
		MonthRows.Add(MakeShared<FMonthRowData>(Month.MonthName, FMath::Max(1, Month.DaysInMonth)));
	}
	if (MonthRows.Num() == 0)
	{
		MonthRows.Add(MakeShared<FMonthRowData>(TEXT("Month 1"), 30));
	}
}

FReply STimeManagerWidget::OnAddMonthClicked()
{
	const int32 NewIndex = MonthRows.Num() + 1;
	MonthRows.Add(MakeShared<FMonthRowData>(FString::Printf(TEXT("Month %d"), NewIndex), 30));
	RebuildMonthList();
	return FReply::Handled();
}

FReply STimeManagerWidget::OnSaveCalendarClicked()
{
	UTimeManagerSettings* Settings = GetMutableDefault<UTimeManagerSettings>();
	Settings->HoursPerDay = FMath::Max(1, EditHoursPerDay);
	Settings->MinutesPerHour = FMath::Max(1, EditMinutesPerHour);
	Settings->SecondsPerMinute = FMath::Max(1, EditSecondsPerMinute);

	Settings->Months.Reset();
	for (const TSharedPtr<FMonthRowData>& Row : MonthRows)
	{
		if (!Row.IsValid())
		{
			continue;
		}

		FMonthDefinition Month;
		Month.MonthName = Row->Name.IsEmpty() ? TEXT("Month") : Row->Name;
		Month.DaysInMonth = FMath::Max(1, Row->Days);
		Settings->Months.Add(Month);
	}

	if (Settings->Months.Num() == 0)
	{
		Settings->Months.Add({ TEXT("Month 1"), 30 });
	}

	Settings->StartMonth = FMath::Clamp(Settings->StartMonth, 1, Settings->Months.Num());
	Settings->StartDay = FMath::Clamp(Settings->StartDay, 1, Settings->GetDaysInMonth(Settings->StartMonth - 1));

	SaveSettingsToProjectConfig(Settings);
	LoadCalendarFromSettings();
	RebuildMonthList();
	LoadStartingDateFromSettings();
	return FReply::Handled();
}

void STimeManagerWidget::LoadSunDayLengthFromSettings()
{
	const UTimeManagerSettings* Settings = GetDefault<UTimeManagerSettings>();
	EditUseDayLengthCurve = Settings->bUseDayLengthCurve;
	EditFlatDayDurationHours = FMath::Clamp(Settings->FlatDayDurationHours, 0.0f, 24.0f);
	EditDayLengthCurvePath = Settings->DayLengthByDayCurve.ToSoftObjectPath();
}

FReply STimeManagerWidget::OnSaveSunDayLengthClicked()
{
	UTimeManagerSettings* Settings = GetMutableDefault<UTimeManagerSettings>();
	Settings->bUseDayLengthCurve = EditUseDayLengthCurve;
	Settings->FlatDayDurationHours = FMath::Clamp(EditFlatDayDurationHours, 0.0f, 24.0f);
	Settings->DayLengthByDayCurve = TSoftObjectPtr<UCurveFloat>(EditDayLengthCurvePath);

	SaveSettingsToProjectConfig(Settings);
	LoadSunDayLengthFromSettings();
	return FReply::Handled();
}

ECheckBoxState STimeManagerWidget::GetUseDayLengthCurveState() const
{
	return EditUseDayLengthCurve ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
}

void STimeManagerWidget::OnUseDayLengthCurveChanged(ECheckBoxState NewState)
{
	EditUseDayLengthCurve = (NewState == ECheckBoxState::Checked);
}

void STimeManagerWidget::OnDayLengthCurveChanged(const FAssetData& InAssetData)
{
	EditDayLengthCurvePath = InAssetData.IsValid() ? InAssetData.ToSoftObjectPath() : FSoftObjectPath();
}

#undef LOCTEXT_NAMESPACE

