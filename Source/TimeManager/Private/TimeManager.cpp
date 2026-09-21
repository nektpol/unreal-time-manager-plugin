// Copyright Epic Games, Inc. All Rights Reserved.

#include "TimeManager.h"

#define LOCTEXT_NAMESPACE "FTimeManagerModule"

void FTimeManagerModule::StartupModule()
{
	// Plugin initialization - occurs when the module is loaded into memory.
	// Additional setup can be performed here if needed in the future.
}

void FTimeManagerModule::ShutdownModule()
{
	// Plugin cleanup - occurs when the module is unloaded.
	// Additional teardown can be performed here if needed in the future.
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FTimeManagerModule, TimeManager)