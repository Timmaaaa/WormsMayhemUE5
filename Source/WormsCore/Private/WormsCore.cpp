#include "WormsCore.h"
#include "WormsCoreTags.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogWormsCore);

class FWormsCoreModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		// All tags registered via UE_DEFINE_GAMEPLAY_TAG (static init, before CDO construction)
		UE_LOG(LogWormsCore, Log, TEXT("WormsCore module started."));
	}

	virtual void ShutdownModule() override
	{
		UE_LOG(LogWormsCore, Log, TEXT("WormsCore module shutdown."));
	}
};

IMPLEMENT_MODULE(FWormsCoreModule, WormsCore)