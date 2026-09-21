// Copyright Neko Creative Technologies. All Rights Reserved.

#pragma once

#include "Modules/ModuleManager.h"

// Convenience includes so other modules only need to include "TimeManager.h"
#include "TimeManagerTypes.h"
#include "TimeManagerSettings.h"
#include "TimeManagerSubsystem.h"

class FTimeManagerModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
