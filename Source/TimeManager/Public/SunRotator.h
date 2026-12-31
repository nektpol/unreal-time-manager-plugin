// Copyright Neko Creative Technologies. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SunRotator.generated.h"

class ADirectionalLight;
class UTimeManagerSubsystem;

UCLASS()
class TIMEMANAGER_API ASunRotator : public AActor
{
	GENERATED_BODY()
	
public:
	ASunRotator();
	virtual void Tick(float DeltaTime) override;

	void SetTimeOfDayHours(float NewTimeOfDayHours);
	void AssignDirectionalLight(ADirectionalLight* InDirectionalLight);
	const ADirectionalLight* GetAssignedDirectionalLight() const { return DirectionalLightActor; }

	/** Returns true from sunrise (inclusive) to sunset (exclusive) for the current daylight duration. */
	UFUNCTION(BlueprintPure, Category = "Sun Rotator")
	bool IsDaytime() const;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sun Rotator")
	ADirectionalLight* DirectionalLightActor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sun Rotator")
	float SunYaw;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sun Rotator")
	bool bAutoFindDirectionalLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sun Rotator")
	bool bUseTimeManagerSubsystem;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sun Rotator", meta = (EditCondition = "!bUseTimeManagerSubsystem", ClampMin = "0.1"))
	float RealSecondsPerFullDay;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sun Rotator", meta = (ClampMin = "0.0", ClampMax = "24.0"))
	float TimeOfDayHours;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sun Rotator", meta = (EditCondition = "!bUseTimeManagerSubsystem"))
	bool bRunCycle;

private:
	void ApplySunRotation() const;
	void TryFindDirectionalLight();
	bool SyncFromTimeManager();
	void RefreshDayDurationFromSettings();

	TWeakObjectPtr<UTimeManagerSubsystem> CachedTimeManagerSubsystem;
	float DayDurationHours;
};
