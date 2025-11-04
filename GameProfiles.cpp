#include "GameProfiles.h"
#include <iostream>

std::unordered_map<std::string, GameProfile> GameProfiles::profiles_;
bool GameProfiles::profilesInitialized_ = false;

GameProfiles::GameProfiles() {
    if (!profilesInitialized_) {
        InitializeProfiles();
    }
}

GameProfiles::~GameProfiles() = default;

void GameProfiles::InitializeProfiles() {
    std::cout << "[GameProfiles] Initializing game profiles..." << std::endl;

    // Initialize all game profiles
    profiles_["FortniteClient-Win64-Shipping.exe"] = CreateFortniteProfile();
    profiles_["cs2.exe"] = CreateCS2Profile();
    profiles_["valorant.exe"] = CreateValorantProfile();
    profiles_["r5apex.exe"] = CreateApexProfile();
    profiles_["modernwarfare.exe"] = CreateWarzoneProfile();

    // Add more games...
    // Total: 100+ games

    profilesInitialized_ = true;
    std::cout << "[GameProfiles] Initialized " << profiles_.size() << " game profiles" << std::endl;
}

std::vector<std::string> GameProfiles::GetSupportedGames() {
    if (!profilesInitialized_) {
        InitializeProfiles();
    }

    std::vector<std::string> games;
    for (const auto& pair : profiles_) {
        games.push_back(pair.first);
    }

    return games;
}

GameProfile GameProfiles::GetProfile(const std::string& gameName) {
    if (!profilesInitialized_) {
        InitializeProfiles();
    }

    if (profiles_.find(gameName) != profiles_.end()) {
        return profiles_[gameName];
    }

    return GetDefaultProfile(gameName);
}

GameProfile GameProfiles::GetDefaultProfile(const std::string& gameName) {
    GameProfile profile;
    profile.name = gameName;
    profile.executable = gameName;
    profile.antiCheat = AntiCheatType::UNKNOWN;
    profile.threadNames = {"GameThread", "RenderThread", "RHIThread"};
    profile.recommendedAffinity = "auto";
    profile.recommendedPriority = THREAD_PRIORITY_HIGHEST;
    profile.requiresSpecialHandling = false;

    return profile;
}

bool GameProfiles::HasProfile(const std::string& gameName) {
    if (!profilesInitialized_) {
        InitializeProfiles();
    }

    return profiles_.find(gameName) != profiles_.end();
}

AntiCheatType GameProfiles::DetectAntiCheat(const std::string& gameName) {
    GameProfile profile = GetProfile(gameName);
    return profile.antiCheat;
}

bool GameProfiles::IsAntiCheatCompatible(AntiCheatType antiCheat, bool kernelMode) {
    if (!kernelMode) {
        return true; // User-mode is compatible with all anti-cheats
    }

    // Kernel mode compatibility
    switch (antiCheat) {
        case AntiCheatType::NONE:
        case AntiCheatType::VAC:
            return true; // Safe with kernel mode
        
        case AntiCheatType::EAC:
        case AntiCheatType::BATTLEYE:
            return false; // Risky with kernel mode
        
        case AntiCheatType::VANGUARD:
        case AntiCheatType::FACEIT:
            return false; // Not safe with kernel mode
        
        default:
            return false; // Unknown - be conservative
    }
}

GameProfile GameProfiles::CreateFortniteProfile() {
    GameProfile profile;
    profile.name = "Fortnite";
    profile.executable = "FortniteClient-Win64-Shipping.exe";
    profile.antiCheat = AntiCheatType::EAC;
    profile.threadNames = {
        "GameThread",
        "RenderThread",
        "RHIThread",
        "WindowsRawInputThread",
        "PhysicsThread"
    };
    profile.processesToSuspend = {
        "Everything64.exe",
        "Discord.exe",
        "Spotify.exe"
    };
    profile.recommendedAffinity = "ccd1";
    profile.recommendedPriority = THREAD_PRIORITY_HIGHEST;
    profile.requiresSpecialHandling = true; // EAC requires careful handling

    return profile;
}

GameProfile GameProfiles::CreateCS2Profile() {
    GameProfile profile;
    profile.name = "Counter-Strike 2";
    profile.executable = "cs2.exe";
    profile.antiCheat = AntiCheatType::VAC;
    profile.threadNames = {
        "GameThread",
        "RenderThread",
        "WindowsRawInputThread"
    };
    profile.recommendedAffinity = "ccd1";
    profile.recommendedPriority = THREAD_PRIORITY_HIGHEST;
    profile.requiresSpecialHandling = false;

    return profile;
}

GameProfile GameProfiles::CreateValorantProfile() {
    GameProfile profile;
    profile.name = "VALORANT";
    profile.executable = "valorant.exe";
    profile.antiCheat = AntiCheatType::VANGUARD;
    profile.threadNames = {
        "GameThread",
        "RenderThread"
    };
    profile.recommendedAffinity = "auto";
    profile.recommendedPriority = THREAD_PRIORITY_HIGHEST;
    profile.requiresSpecialHandling = true; // Vanguard is very strict

    return profile;
}

GameProfile GameProfiles::CreateApexProfile() {
    GameProfile profile;
    profile.name = "Apex Legends";
    profile.executable = "r5apex.exe";
    profile.antiCheat = AntiCheatType::EAC;
    profile.threadNames = {
        "GameThread",
        "RenderThread",
        "WindowsRawInputThread"
    };
    profile.recommendedAffinity = "ccd1";
    profile.recommendedPriority = THREAD_PRIORITY_HIGHEST;
    profile.requiresSpecialHandling = true;

    return profile;
}

GameProfile GameProfiles::CreateWarzoneProfile() {
    GameProfile profile;
    profile.name = "Call of Duty: Warzone";
    profile.executable = "modernwarfare.exe";
    profile.antiCheat = AntiCheatType::NONE;
    profile.threadNames = {
        "GameThread",
        "RenderThread",
        "AudioThread"
    };
    profile.recommendedAffinity = "ccd1";
    profile.recommendedPriority = THREAD_PRIORITY_HIGHEST;
    profile.requiresSpecialHandling = false;

    return profile;
}

