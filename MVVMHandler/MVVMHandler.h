#pragma once

#include "CoreMinimal.h"
#include "Types/MVVMViewModelCollection.h"
#include "UObject/NoExportTypes.h"
#include "MVVMGameSubsystem.h"
#include "MVVMViewModelBase.h"
#include "Core/Configuration/Settings.h"
#include "MVVMHandler.generated.h"

/**
 * Quick tools to operate on your favorite VM
 */
UCLASS()
class XYZ_API UVMHandler : public UObject
{
	GENERATED_BODY()

public:
	// Return the main VM collection that can be used to add/find/delete a specific VM from the global memory.
	static const UMVVMViewModelCollectionObject* GetViewModelCollection(const UGameInstance* GameInstance);

	/**
	*   Will check and return a specific Viewmodel if it exists in the global collection 
	 * @tparam T a type which parent is UMVVMViewModelBase
	 * @param GameInstance Currently game instance
	 * @param WorldContextObject Can be anything that exist in the world
	 * @param VMContextName function will look for the VM with that specific ContextName, in other case will create new VM with that ContextName 
	 * @return Same type of ViewModel if existed, in other case will return nullptr
	 */
	template <typename T>
	static T* GetViewModelFromCollection(const UGameInstance* GameInstance, const UObject* WorldContextObject,
	                                     const FName& VMContextName)
	{
		static_assert(std::is_base_of_v<UMVVMViewModelBase, T>, "T must inherit UMVVMViewModelBase");

		if (!IsValid(GameInstance) || !IsValid(WorldContextObject))
		{
			return nullptr;
		}

		UMVVMGameSubsystem* ViewModelSubsystem = GameInstance->GetSubsystem<UMVVMGameSubsystem>();

		const auto& ViewModelCollection = ViewModelSubsystem->GetViewModelCollection();

		FMVVMViewModelContext Context;
		Context.ContextName = VMContextName;
		Context.ContextClass = T::StaticClass();

		if (auto ViewModel = ViewModelCollection->FindViewModelInstance(Context))
		{
			if (auto TViewModel = Cast<T>(ViewModel))
			{
				return TViewModel;
			}
		}

		return nullptr;
	}

	/**
	* Will check in the global collection for a specific VM of the provided context name and type. If the instance does not exist, it will create a new instance of the object class and add it to the global collection.
	* If you won't provide VMContextName, the function will try to gather it from settings. When we won't find, we will return nullptr
	 * @tparam T a type which parent is UMVVMViewModelBase
	 * @param GameInstance Currently game instance
	 * @param WorldContextObject Can be anything that exist in the world
	 * @param VMContextName OPTIONAL: function will look for the VM with that specific ContextName, in other case will create new VM with that ContextName.
	 * @return Already existed or a new created instance of the VM
	 */
	template <typename T>
	static T* InitViewModel(const UGameInstance* GameInstance,
	                          UObject* WorldContextObject, const FName& VMContextName)
	{
		static_assert(std::is_base_of_v<UMVVMViewModelBase, T>, "T must inherit UMVVMViewModelBase");

		if (!IsValid(GameInstance) || !IsValid(WorldContextObject))
		{
			return nullptr;
		}

		UMVVMGameSubsystem* ViewModelSubsystem = GameInstance->GetSubsystem<UMVVMGameSubsystem>();

		const auto& ViewModelCollection = ViewModelSubsystem->GetViewModelCollection();

		FMVVMViewModelContext Context;
		Context.ContextName = VMContextName;
		Context.ContextClass = T::StaticClass();

		if (auto ViewModel = ViewModelCollection->FindViewModelInstance(Context))
		{
			if (auto TViewModel = Cast<T>(ViewModel))
			{
				return TViewModel;
			}
		}

		UMVVMViewModelBase* ViewModelBase = NewObject<UMVVMViewModelBase>(WorldContextObject, T::StaticClass());

		if (IsValid(ViewModelBase))
		{
			if (auto TViewModel = Cast<T>(ViewModelBase))
			{
				ViewModelCollection->AddViewModelInstance(Context, TViewModel);

				return TViewModel;
			}
		}

		return nullptr;
	};
	template <typename T>
	static T* InitViewModel(const UGameInstance* GameInstance,
	                          UObject* WorldContextObject)
	{
		const UVCSettings* GameSettings = UVCSettings::GetSettings();
		if (const FName* VMContextName = GameSettings->ViewModelGlobalBaseInstancesContextNames.Find(T::StaticClass()))
		{
			return InitViewModel<T>(GameInstance, WorldContextObject, *VMContextName);
		}
		
		return nullptr;
	}
	                          
	
};
