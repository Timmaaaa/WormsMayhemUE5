#include "WormsCore.h"
#include "Modules/ModuleManager.h"
#include "GameplayTagsManager.h"

DEFINE_LOG_CATEGORY(LogWormsCore);

class FWormsCoreModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		UGameplayTagsManager& TagManager = UGameplayTagsManager::Get();
		TagManager.AddNativeGameplayTag(FName("Worms.Turn.Aim"));
		TagManager.AddNativeGameplayTag(FName("Worms.Turn.Retreat"));
		TagManager.AddNativeGameplayTag(FName("Worms.Turn.PostActionResolve"));
		TagManager.AddNativeGameplayTag(FName("Worms.Turn.TurnStart"));
		TagManager.AddNativeGameplayTag(FName("Worms.Turn.TurnEnd"));
		TagManager.AddNativeGameplayTag(FName("Turn.Phase.TurnStart"));
		TagManager.AddNativeGameplayTag(FName("Turn.Phase.TurnEnd"));

		// Status effects (Paket B)
		TagManager.AddNativeGameplayTag(FName("Worms.Status.Poison"));
		TagManager.AddNativeGameplayTag(FName("Worms.Status.Fire"));

		UE_LOG(LogWormsCore, Log, TEXT("WormsCore module started."));
	}

	virtual void ShutdownModule() override
	{
		UE_LOG(LogWormsCore, Log, TEXT("WormsCore module shutdown."));
	}
};

IMPLEMENT_MODULE(FWormsCoreModule, WormsCore)