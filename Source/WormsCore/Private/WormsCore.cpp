#include "WormsCore.h"
#include "WormsCoreTags.h"
#include "Modules/ModuleManager.h"
#include "GameplayTagsManager.h"

DEFINE_LOG_CATEGORY(LogWormsCore);

class FWormsCoreModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		// Native tags registered via UE_DEFINE_GAMEPLAY_TAG (static init, before CDO construction)
		// Status effects (Paket B) - still manual registration
		UGameplayTagsManager& TagManager = UGameplayTagsManager::Get();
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