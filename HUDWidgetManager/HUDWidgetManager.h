#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Shared/Types/VCEnumerations.h"
#include "HUDWidgetManager.generated.h"

class UCommonUserWidget;

/* For defining widgets. */
USTRUCT(BlueprintType)
struct FWidgetConfig
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSoftClassPtr<UCommonUserWidget> Class;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ZOrder;

	// Full-screen / input-blocking menu: while this widget is visible, world interaction (e.g. building placement) is suspended.
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bFullScreen = false;
};

USTRUCT(BlueprintType)
struct FSubWidgets
{
	GENERATED_BODY()
	
	UPROPERTY()
	TArray<UWidget*> SubWidgets;
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnAsyncWidgetLoadedDelegateCPP, EWidgetList, UCommonUserWidget*);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAsyncWidgetLoadedDelegate, EWidgetList, WidgetName, UCommonUserWidget*, LoadedWidget);

/**
 * Covers all aspects of containing and managing widgets by a commands 
 */
UCLASS()
class XYZ_API AHUDWidgetManager : public AHUD
{
	GENERATED_BODY()
#pragma region Delegates
public:
	/* Delegate called when a widget is created. */
	UPROPERTY(BlueprintAssignable, Category = "Widget Management")
	FOnAsyncWidgetLoadedDelegate OnAsyncWidgetLoaded;

	/* C++ version of the above delegate. */
	FOnAsyncWidgetLoadedDelegateCPP OnAsyncWidgetLoadedCPP;
#pragma endregion Delegates

#pragma region Configuration
protected:
	/* Collection of widget class references available for instantiation. Blueprint editable map linking widget types to their respective class references */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Widgets")
	TMap<EWidgetList, FWidgetConfig> WidgetClassesLinkedList;
#pragma endregion Configuration

#pragma region Internal
private:
	// Runtime collection of instantiated widgets
	// Maintains references to all currently created widget instances
	UPROPERTY()
	TMap<EWidgetList, UCommonUserWidget*> CreatedWidgetsLinkedList;

	// Collection of children widgets hooked to parent widget
	UPROPERTY()
	TMap<UWidget*, FSubWidgets> LoadedSubWidgetsList;
#pragma endregion Internal

#pragma region Accesors
public:
	/**
	 * @return HUD widget manager used by the game.
	 */
	UFUNCTION(BlueprintPure, Category = "Widget Management", meta = (WorldContext = "WorldContextObject"))
	static AHUDWidgetManager* GetAHUDWidgetManager(const UObject* WorldContextObject);

	// True if any created widget flagged FWidgetConfig::bFullScreen is currently visible.
	// World systems (e.g. building placement) query this to suspend while a full-screen menu is up.
	UFUNCTION(BlueprintPure, Category = "Widget Management")
	bool IsAnyFullScreenWidgetVisible() const;

	/**
	 * 
	 * @param ParentWidget Widget that those subwidgets are assigned to
	 * @param SubWidgets AllSubWidgets will appear here
	 * @return false if theres no subwidgets to return
	 */
	UFUNCTION(BlueprintPure, Category = "Widget Management")
	bool GetAllSubWidgets(const UWidget* ParentWidget, FSubWidgets& SubWidgets);

	// To add new subwidget to the register collection
	UFUNCTION(BlueprintCallable, Category = "Widget Management")
	void RegisterNewSubWidget(UWidget* SubWidget, UWidget* ParentWidget);
#pragma endregion Accesors

#pragma region WidgetManagement
public:
	/**
	 * Will destroy all subwidgets that are assigned
	 * @param ParentWidget widget that all subwidgets are assigned to
	 */
	void DestroyAllSubWidgets(const UCommonUserWidget* ParentWidget);
	
	/**
	 * Loads or creates a widget instance and makes it visible in the viewport
	 * @param WidgetName Widget identification name that will be used to recognise the widget in system
	 * @param pLoadSynchronously Blocks the game thread until the widget class is loaded, so the widget is in the
	 * viewport before this call returns. Only for widgets that must not miss a single frame (the startup splash
	 * screen); everything else takes the async path to avoid a hitch.
	 */
	UFUNCTION(BlueprintCallable, Category = "Widget Management")
	void LoadWidgetByName(EWidgetList WidgetName, bool pLoadSynchronously = false);

	/** 
	 * Hides the specified widget by setting its visibility to collapsed
	 * @param WidgetName Widget identification name that will be used to recognise the widget in system
	 * @return True if widget was found and hidden successfully
	 */
	UFUNCTION(BlueprintCallable, Category = "Widget Management")
	bool HideWidgetByName(EWidgetList WidgetName);

	/** 
	 * Removes widget from viewport and management system
	 * @param WidgetName Widget identification name that will be used to recognise the widget in system
	 * @return True if widget was found and destroyed successfully
	 */
	UFUNCTION(BlueprintCallable, Category = "Widget Management")
	bool DestroyWidgetByName(EWidgetList WidgetName);

	void DestroyAllWidgets();
	/** 
	 * Retrieves existing widget instance without creating a new one
	 * @param WidgetName Widget identification name that will be used to recognise the widget in system
	 * @return Pointer to the requested widget instance if it exists
	 */
	UFUNCTION(BlueprintCallable, Category = "Widget Management")
	UCommonUserWidget* GetWidgetByName(EWidgetList WidgetName);

	/**
	 * Blueprint overridable event for when any widget is loaded.
	 * @param LoadedWidgetName ID of widget which was loaded.
	 * @param LoadedWidget Actual widget which was loaded.
	 */
	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable,  Category = "Widget Management")
	void OnWidgetLoadedEvent(EWidgetList LoadedWidgetName, const UCommonUserWidget* LoadedWidget);

private:
	/**
	 * Creates new widget instance and adds it to management system
	 * @param WidgetName Widget identification name that will be used to recognise the widget in system
	 * @param pLoadSynchronously Loads the widget class on the game thread instead of streaming it in.
	 */
	void ConstructWidgetByName(EWidgetList WidgetName, bool pLoadSynchronously);

	/**
	 * Callback function when widget class is loaded.
	 * @param WidgetClass This class should now be valid.
	 * @param WidgetName Widget identifier which was loaded.
	 * @param ZOrder Desired Z order of the widget.
	 */
	UFUNCTION()
	void OnConstructWidgetByNameCallback(TSoftClassPtr<UCommonUserWidget> WidgetClass, EWidgetList WidgetName, int32 ZOrder);

public:
	template <class T>
	T* GetWidget(EWidgetList WidgetName)
	{
		return Cast<T>(GetWidgetByName(WidgetName));
	}
#pragma endregion WidgetManagement
};
