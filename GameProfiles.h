#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include "../Config/GameConfigManager.h"

enum class AntiCheatType {
    NONE,
    EAC,          // Easy Anti-Cheat
    BATTLEYE,
    VANGUARD,     // Riot Vanguard
    VAC,          // Valve Anti-Cheat
    FACEIT,
    UNKNOWN
};

struct GameProfile {
    std::string name;
    std::string executable;
    AntiCheatType antiCheat;
    std::vector<std::string> threadNames;
    std::vector<std::string> processesToSuspend;
    std::string recommendedAffinity;
    int recommendedPriority;
    bool requiresSpecialHandling;
};

class GameProfiles {
public:
    GameProfiles();
    ~GameProfiles();

    // Supported games
    static std::vector<std::string> GetSupportedGames();
    static const int SUPPORTED_GAMES_COUNT = 100;

    // Profile access
    static GameProfile GetProfile(const std::string& gameName);
    static GameProfile GetDefaultProfile(const std::string& gameName);
    static bool HasProfile(const std::string& gameName);

    // Anti-cheat detection
    static AntiCheatType DetectAntiCheat(const std::string& gameName);
    static bool IsAntiCheatCompatible(AntiCheatType antiCheat, bool kernelMode);

private:
    static void InitializeProfiles();
    static std::unordered_map<std::string, GameProfile> profiles_;
    static bool profilesInitialized_;

    // Profile definitions
    static GameProfile CreateFortniteProfile();
    static GameProfile CreateCS2Profile();
    static GameProfile CreateValorantProfile();
    static GameProfile CreateApexProfile();
    static GameProfile CreateWarzoneProfile();
    // ... more games
};

