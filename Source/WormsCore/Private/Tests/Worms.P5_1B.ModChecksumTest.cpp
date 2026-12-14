#if !UE_BUILD_SHIPPING

#include "Misc/AutomationTest.h"
#include "GameMode/WormLobbySubsystem.h"
#include "GameMode/WormPreMatchLobby.h"

// We test the checksum comparison logic here without depending on WormsModSDK.
// The actual hash computation is tested via the lobby's ValidateModChecksums method.

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWormModChecksumTest, "Worms.P5.1B.ModChecksum", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWormModChecksumTest::RunTest(const FString& Parameters)
{
	// Test 1: ValidateModChecksums detects mismatches correctly.
	AWormLobbySubsystem* Lobby = NewObject<AWormLobbySubsystem>();
	if (!TestNotNull(TEXT("Lobby created"), Lobby))
	{
		return false;
	}

	TMap<FString, FString> LocalHashes;
	LocalHashes.Add(TEXT("mod_a"), TEXT("abc123"));
	LocalHashes.Add(TEXT("mod_b"), TEXT("different"));

	TMap<FString, FString> ServerHashes;
	ServerHashes.Add(TEXT("mod_a"), TEXT("abc123"));
	ServerHashes.Add(TEXT("mod_b"), TEXT("def456"));
	ServerHashes.Add(TEXT("mod_c"), TEXT("ghi789"));

	Lobby->ValidateModChecksums(LocalHashes, ServerHashes);

	TestTrue(TEXT("Has checksum warnings"), Lobby->HasChecksumWarnings());
	TestEqual(TEXT("Mismatch count"), Lobby->GetMismatchedModIds().Num(), 2);
	TestTrue(TEXT("mod_b in mismatches"), Lobby->GetMismatchedModIds().Contains(TEXT("mod_b")));
	TestTrue(TEXT("mod_c in mismatches"), Lobby->GetMismatchedModIds().Contains(TEXT("mod_c")));
	TestFalse(TEXT("mod_a not in mismatches"), Lobby->GetMismatchedModIds().Contains(TEXT("mod_a")));

	// Test 2: All match case
	TMap<FString, FString> AllMatchServer;
	AllMatchServer.Add(TEXT("mod_a"), TEXT("abc123"));

	TMap<FString, FString> AllMatchLocal;
	AllMatchLocal.Add(TEXT("mod_a"), TEXT("abc123"));

	Lobby->ValidateModChecksums(AllMatchLocal, AllMatchServer);
	TestFalse(TEXT("No warnings when all match"), Lobby->HasChecksumWarnings());
	TestEqual(TEXT("No mismatches"), Lobby->GetMismatchedModIds().Num(), 0);

	// Test 3: Empty server hashes = no validation
	Lobby->ValidateModChecksums(LocalHashes, TMap<FString, FString>());
	TestFalse(TEXT("No warnings for empty server"), Lobby->HasChecksumWarnings());

	return true;
}

#endif // !UE_BUILD_SHIPPING