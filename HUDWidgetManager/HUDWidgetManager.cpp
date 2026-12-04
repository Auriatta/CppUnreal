/* Class header. */
#include "UI/HUD/HUDWidgetManager.h"

/* Project includes. */
#include "VikingColony/VikingColony.h"

/* Engine includes. */
#include "CommonUserWidget.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"

AHUDWidgetManager* AHUDWidgetManager::GetAHUDWidgetManager(const UObject* WorldContextObject)
{
	if (!IsValid(WorldContextObject) || GEngine == nullptr)
	{
		return nullptr;
	}
    
	auto World = GEngine->GetWorldFromContextObject(WorldContextObject,EGetWorldErrorMode::LogAndReturnNull);
	if (!IsValid(World))
	{
		return nullptr;
	}

	APlayerController* PC = World->GetFirstPlayerController();
	if (!IsValid(PC))
	{
		return nullptr;
	}
	
	return Cast<AHUDWidgetManager>(PC->GetHUD());
}

bool AHUDWidgetManager::IsAnyFullScreenWidgetVisible() const
{
	for (const TPair<EWidgetList, UCommonUserWidget*>& Entry : CreatedWidgetsLinkedList)
	{
		const UCommonUserWidget* Widget = Entry.Value;
		if (!IsValid(Widget) || !Widget->IsVisible())
		{
			continue;
		}

		if (const FWidgetConfig* Config = WidgetClassesLinkedList.Find(Entry.Key))
		{
			if (Config->bFullScreen)
			{
				return true;
			}
		}
	}

	return false;
}

bool AHUDWidgetManager::GetAllSubWidgets(const UWidget* ParentWidget, FSubWidgets& SubWidgets)
{
	if (LoadedSubWidgetsList.Contains(ParentWidget) == false)
		return false;
	
	SubWidgets = *LoadedSubWidgetsList.Find(ParentWidget);
	
	return true;
}

void AHUDWidgetManager::RegisterNewSubWidget(UWidget* SubWidget, UWidget* ParentWidget)
{
	if (IsValid(SubWidget) == false || IsValid(ParentWidget) == false)
		return;

	if (FSubWidgets* SubWidgets = LoadedSubWidgetsList.Find(ParentWidget))
	{
		SubWidgets->SubWidgets.Add(SubWidget);
	}
	else
	{
		FSubWidgets NewSubWidgets;
		NewSubWidgets.SubWidgets.Add(SubWidget);
		LoadedSubWidgetsList.Add(ParentWidget, NewSubWidgets);		
	}
	
}

void AHUDWidgetManager::DestroyAllSubWidgets(const UCommonUserWidget* ParentWidget)
{
	if (FSubWidgets* SubWidgets = LoadedSubWidgetsList.Find(ParentWidget))
	{
		for (UWidget* SubWidget : SubWidgets->SubWidgets)
		{
			SubWidget->RemoveFromParent();
		}
	}
	
	LoadedSubWidgetsList.Remove(ParentWidget);
}

void AHUDWidgetManager::LoadWidgetByName(EWidgetList WidgetName, bool pLoadSynchronously)
{
	if (UCommonUserWidget** ExistingWidget = CreatedWidgetsLinkedList.Find(WidgetName))
	{
		if (UCommonUserWidget* LoadedWidget = *ExistingWidget)
		{
			LoadedWidget->SetVisibility(ESlateVisibility::Visible);
		}
	}
	else
	{
		ConstructWidgetByName(WidgetName, pLoadSynchronously);
	}
}

bool AHUDWidgetManager::HideWidgetByName(EWidgetList WidgetName)
{
	if (UCommonUserWidget** FoundWidget = CreatedWidgetsLinkedList.Find(WidgetName))
	{
		if (UCommonUserWidget* Widget = *FoundWidget)
		{
			if (IsValid(Widget))
			{
				Widget->SetVisibility(ESlateVisibility::Collapsed);
				return true;
			}
		}
		
	}
	return false;
}

bool AHUDWidgetManager::DestroyWidgetByName(EWidgetList WidgetName)
{
	if (UCommonUserWidget** FoundWidget = CreatedWidgetsLinkedList.Find(WidgetName))
	{
		if (FoundWidget != nullptr)
		{
			if (UCommonUserWidget* Widget = *FoundWidget)
			{
				if (IsValid(Widget)) Widget->RemoveFromParent();
				CreatedWidgetsLinkedList.Remove(WidgetName);
				return true;
			}
		}
		
	}

	return false;
}

void AHUDWidgetManager::DestroyAllWidgets()
{
	for (const auto& Widget : CreatedWidgetsLinkedList)
	{
		if (IsValid(Widget.Value))
		{
			Widget.Value->RemoveFromParent();
		}
	}
	CreatedWidgetsLinkedList.Empty();
}

UCommonUserWidget* AHUDWidgetManager::GetWidgetByName(EWidgetList WidgetName)
{
	if (UCommonUserWidget** Found = CreatedWidgetsLinkedList.Find(WidgetName))
	{
		return *Found;
	}
	
	return nullptr;
}

void AHUDWidgetManager::ConstructWidgetByName(EWidgetList WidgetName, bool pLoadSynchronously)
{
	if (FWidgetConfig* WidgetData = WidgetClassesLinkedList.Find(WidgetName))
	{
		if (WidgetData == nullptr)
		{
			ULogger::PrintErrorToLog(FString::Printf(TEXT("[AHUDWidgetManager::ConstructWidgetByName] Widget with ID <%s> has invalid widget path (was it never set?)"), *UEnum::GetValueAsString(WidgetName)));
			return;
		}

		TSoftClassPtr<UCommonUserWidget> WidgetClass = WidgetData->Class;
		if (WidgetClass == nullptr)
		{
			ULogger::PrintErrorToLog(FString::Printf(TEXT("[AHUDWidgetManager::ConstructWidgetByName] Widget with ID <%s> has invalid widget class (was it never set?)"), *UEnum::GetValueAsString(WidgetName)));
			return;
		}

		if (WidgetClass.ToSoftObjectPath().IsValid())
		{
			if (pLoadSynchronously)
			{
				// Same code path as the async callback, just without the frames in between - the widget is in the
				// viewport when this returns, so the caller's frame already shows it.
				WidgetClass.LoadSynchronous();
				OnConstructWidgetByNameCallback(WidgetClass, WidgetName, WidgetData->ZOrder);
				return;
			}

			FStreamableManager& StreamableManager = UAssetManager::GetStreamableManager();
			StreamableManager.RequestAsyncLoad(WidgetClass.ToSoftObjectPath(), FStreamableDelegate::CreateUObject(this, &AHUDWidgetManager::OnConstructWidgetByNameCallback, WidgetClass, WidgetName, WidgetData->ZOrder));
		}
		else
		{
			ULogger::PrintErrorToLog(FString::Printf(TEXT("[AHUDWidgetManager::ConstructWidgetByName] Widget with ID <%s> has invalid widget path (was it never set?)"), *UEnum::GetValueAsString(WidgetName)));
			return;
		}
	}
}

void AHUDWidgetManager::OnConstructWidgetByNameCallback(TSoftClassPtr<UCommonUserWidget> WidgetClass, EWidgetList WidgetName, int32 ZOrder)
{
	// This handles the case where LoadWidget was called multiple times in quick succession and
	// possibly causing a load request to be sent multiple times before the widget was actually loaded.
	if (CreatedWidgetsLinkedList.Contains(WidgetName)) return; 

	if (UClass* LoadedClass = WidgetClass.Get())
	{
		if (UCommonUserWidget* NewWidget = CreateWidget<UCommonUserWidget>(GetOwningPlayerController(), LoadedClass))
		{
			NewWidget->AddToViewport(ZOrder);
			CreatedWidgetsLinkedList.Emplace(WidgetName, NewWidget);
						
			if (OnAsyncWidgetLoaded.IsBound())
			{
				OnAsyncWidgetLoaded.Broadcast(WidgetName, NewWidget);
			}

			if (OnAsyncWidgetLoadedCPP.IsBound())
			{
				OnAsyncWidgetLoadedCPP.Broadcast(WidgetName, NewWidget);
			}

			OnWidgetLoadedEvent(WidgetName, NewWidget);
		}
		else
		{
			ULogger::PrintWarningToLog("[AHUDWidgetManager::ConstructWidgetByName] Couldn't create a widget");
		}
	}
	else
	{
		ULogger::PrintWarningToLog("[AHUDWidgetManager::ConstructWidgetByName] Couldn't load the widget class object");
	}
}
