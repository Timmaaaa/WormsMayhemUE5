#include "WormsCore.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogWormsCore);

class FWormsCoreModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		UE_LOG(LogWormsCore, Log, TEXT("WormsCore module started."));
	}

	virtual void ShutdownModule() override
	{
		UE_LOG(LogWormsCore, Log, TEXT("WormsCore module shutdown."));
	}
};

IMPLEMENT_MODULE(FWormsCoreModule, WormsCore)