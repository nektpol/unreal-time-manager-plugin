// Copyright Neko Creative Technologies. All Rights Reserved.

#include "TimeManagerEditor.h"
#include "STimeManagerWidget.h"
#include "Widgets/Docking/SDockTab.h"
#include "Framework/Docking/TabManager.h"
#include "Styling/AppStyle.h"
#include "ToolMenus.h"
#include "WorkspaceMenuStructure.h"
#include "WorkspaceMenuStructureModule.h"

#define LOCTEXT_NAMESPACE "FTimeManagerEditorModule"

const FName FTimeManagerEditorModule::TimeManagerTabName = TEXT("TimeManagerPanel");

void FTimeManagerEditorModule::StartupModule()
{
	// Register the panel as a nomad tab so it can be spawned from the Window menu
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(
		TimeManagerTabName,
		FOnSpawnTab::CreateRaw(this, &FTimeManagerEditorModule::OnSpawnTab))
		.SetDisplayName(LOCTEXT("TabTitle",   "Time Manager"))
		.SetTooltipText(LOCTEXT("TabTooltip", "Open the Time Manager control panel"))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.GameSettings"))
		.SetGroup(WorkspaceMenu::GetMenuStructure().GetToolsCategory());

	// Register menu entry in Window menu for easy access
	UToolMenus::RegisterStartupCallback(
		FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FTimeManagerEditorModule::RegisterMenus));
}

void FTimeManagerEditorModule::ShutdownModule()
{
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);
	FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(TimeManagerTabName);
}

void FTimeManagerEditorModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window");
	FToolMenuSection& Section = Menu->FindOrAddSection("WindowGlobalTabSpawners");
	Section.AddMenuEntry(
		"TimeManagerPanel",
		LOCTEXT("MenuEntry",        "Time Manager"),
		LOCTEXT("MenuEntryTooltip", "Open the Time Manager panel"),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.GameSettings"),
		FUIAction(FExecuteAction::CreateLambda([]()
		{
			FGlobalTabmanager::Get()->TryInvokeTab(FTimeManagerEditorModule::TimeManagerTabName);
		})));
}

TSharedRef<SDockTab> FTimeManagerEditorModule::OnSpawnTab(const FSpawnTabArgs& SpawnTabArgs)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			SNew(STimeManagerWidget)
		];
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FTimeManagerEditorModule, TimeManagerEditor)

