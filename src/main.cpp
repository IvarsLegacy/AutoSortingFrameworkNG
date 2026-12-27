// AutoSortingFrameworkNG - rule-based sorting of the player inventory into containers.
// Copyright (C) 2026 lencevioX
//
// This program is free software: you can redistribute it and/or modify it under
// the terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later version.
// This program is distributed WITHOUT ANY WARRANTY. See LICENSE for details.

#include "pch.h"

#include "RuleEngine.h"

#include <spdlog/sinks/basic_file_sink.h>

#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

using namespace RuleEngine;

namespace
{
    // =====================================================
    // DEBUG FLAGS  (Data\SKSE\Plugins\AutoSortingFrameworkNG.ini, [Debug])
    // =====================================================

    bool g_dbgGeneral = false;      // overall flow
    bool g_dbgSubProfiles = false;  // start/end per subprofile
    bool g_dbgRules = false;        // rule details, also "NoMatch" with ItemsBlocked
    bool g_dbgItemsMoved = false;   // each moved stack
    bool g_dbgItemsBlocked = false; // quest / equipped / hotkey / no match
    bool g_dbgResolve = false;      // missing files, plugins, containers

    void Log(bool on, const char* tag, const std::string& msg)
    {
        if (on)
            spdlog::info("[{}] {}", tag, msg);
    }

    void SetupLog()
    {
        auto path = SKSE::log::log_directory();
        if (!path)
            SKSE::stl::report_and_fail("Failed to find log directory");
        *path /= "AutoSortingFrameworkNG.log";

        auto logger = std::make_shared<spdlog::logger>("AutoSortingFrameworkNG",
            std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true));
        logger->set_pattern("[%H:%M:%S] [%l] %v");
        logger->set_level(spdlog::level::info);
        logger->flush_on(spdlog::level::info);
        spdlog::set_default_logger(std::move(logger));
    }

    void LoadPluginINI()
    {
        const char* ini = "Data\\SKSE\\Plugins\\AutoSortingFrameworkNG.ini";
        g_dbgGeneral = GetPrivateProfileIntA("Debug", "General", 0, ini) != 0;
        g_dbgSubProfiles = GetPrivateProfileIntA("Debug", "SubProfiles", 0, ini) != 0;
        g_dbgRules = GetPrivateProfileIntA("Debug", "Rules", 0, ini) != 0;
        g_dbgItemsMoved = GetPrivateProfileIntA("Debug", "ItemsMoved", 0, ini) != 0;
        g_dbgItemsBlocked = GetPrivateProfileIntA("Debug", "ItemsBlocked", 0, ini) != 0;
        g_dbgResolve = GetPrivateProfileIntA("Debug", "Resolve", 0, ini) != 0;
    }

    // =====================================================
    // PATHS
    // =====================================================

    std::string ProfileDir(const std::string& profile)
    {
        return "Data\\SKSE\\Plugins\\AutoSortingFrameworkNG\\Profiles\\" + profile + "\\";
    }

    // =====================================================
    // EQUIPPED SNAPSHOT
    // Moving a stack can unequip the worn copy; put it back afterwards.
    // =====================================================

    using EquipMap = std::unordered_map<RE::TESBoundObject*, std::int32_t>;

    EquipMap CountEquipped(RE::PlayerCharacter* player)
    {
        EquipMap out;
        auto     inv = player->GetInventory();
        for (auto& [bound, data] : inv) {
            auto* entry = data.second.get();
            if (!bound || !entry || !entry->extraLists)
                continue;
            std::int32_t n = 0;
            for (auto* x : *entry->extraLists)
                if (ExtraListIsEquipped(x))
                    n += ExtraListCount(x);
            if (n > 0)
                out[bound] = n;
        }
        return out;
    }

    void RestoreEquipped(RE::PlayerCharacter* player, const EquipMap& wanted)
    {
        auto* equipMan = RE::ActorEquipManager::GetSingleton();
        if (wanted.empty() || !equipMan)
            return;

        const auto now = CountEquipped(player);
        for (auto& [bound, want] : wanted) {
            const auto it = now.find(bound);
            const std::int32_t cur = it != now.end() ? it->second : 0;
            if (cur >= want)
                continue;
            const std::int32_t have = player->GetItemCount(bound);
            const std::int32_t missing = (std::min)(want - cur, have - cur);
            for (std::int32_t i = 0; i < missing; ++i)
                equipMan->EquipObject(player, bound, nullptr, 1, nullptr, false, true, false);
        }
    }

    // =====================================================
    // SORT
    // =====================================================

    std::mutex g_runLock;

    bool SortOneSubProfile(RE::PlayerCharacter* player, const std::string& profile, const std::string& sub)
    {
        const std::string path = ProfileDir(profile) + sub + ".ini";
        auto              sp = Get(path);
        if (!sp) {
            Log(g_dbgResolve, "RESOLVE", "Subprofile not found: " + path);
            return false;
        }
        if (!sp->hasTarget) {
            Log(g_dbgResolve, "RESOLVE", "Subprofile missing [Target] Plugin/ChestFormID: " + path);
            return false;
        }
        auto* chest = ResolveREFR(sp->targetPlugin, sp->targetFormID);
        if (!chest) {
            Log(g_dbgResolve, "RESOLVE", "Container not found: " + sp->targetPlugin + " " + std::to_string(sp->targetFormID) + " (" + path + ")");
            return false;
        }

        MoveCallbacks cb;
        if (g_dbgItemsBlocked)
            cb.blocked = [](const char* reason, RE::TESForm* f) {
                if (std::string_view(reason) != "NoMatch" || g_dbgRules)
                    Log(true, "BLOCK", std::string(reason) + ": " + NameOf(f));
            };
        if (g_dbgItemsMoved)
            cb.moved = [](RE::TESForm* f, std::int32_t n) { Log(true, "MOVE", "Moved " + std::to_string(n) + "x " + NameOf(f)); };

        const auto moved = MoveMatching(player, chest, sp->rules, cb);
        Log(g_dbgSubProfiles, "SUB", profile + " :: " + sub + " moved " + std::to_string(moved));
        return true;
    }

    bool SortList(const std::string& profile, const std::vector<std::string>& subs)
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player || subs.empty())
            return false;

        std::scoped_lock guard(g_runLock);
        const auto snapshot = CountEquipped(player);
        for (auto& sub : subs)
            SortOneSubProfile(player, profile, sub);
        RestoreEquipped(player, snapshot);
        return true;
    }

    // =====================================================
    // PAPYRUS
    // =====================================================

    bool Papyrus_SortAll(RE::StaticFunctionTag*, RE::BSFixedString profile)
    {
        const std::string p = profile.c_str();
        std::string       subList;
        if (!ReadIniString(ProfileDir(p) + "config.ini", "General", "SubProfiles", subList)) {
            Log(g_dbgResolve, "RESOLVE", "Main config missing [General] SubProfiles: " + ProfileDir(p) + "config.ini");
            return false;
        }
        Log(g_dbgGeneral, "GEN", "SortAll " + p);
        return SortList(p, SplitCSV(subList));
    }

    bool Papyrus_SortProfile(RE::StaticFunctionTag*, RE::BSFixedString profile, RE::BSFixedString subProfile)
    {
        Log(g_dbgGeneral, "GEN", std::string("SortProfile ") + profile.c_str() + " :: " + subProfile.c_str());
        return SortList(profile.c_str(), { std::string(subProfile.c_str()) });
    }

    bool Papyrus_SortSubProfiles(RE::StaticFunctionTag*, RE::BSFixedString profile, RE::BSFixedString csv)
    {
        Log(g_dbgGeneral, "GEN", std::string("SortSubProfiles ") + profile.c_str() + " :: " + csv.c_str());
        return SortList(profile.c_str(), SplitCSV(csv.c_str()));
    }

    bool RegisterPapyrus(RE::BSScript::IVirtualMachine* vm)
    {
        vm->RegisterFunction("SortAll", "AutoSortingFrameworkNG", Papyrus_SortAll);
        vm->RegisterFunction("SortProfile", "AutoSortingFrameworkNG", Papyrus_SortProfile);
        vm->RegisterFunction("SortSubProfiles", "AutoSortingFrameworkNG", Papyrus_SortSubProfiles);
        return true;
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* skse)
{
    SKSE::Init(skse);
    SetupLog();
    LoadPluginINI();

    if (auto* papyrus = SKSE::GetPapyrusInterface(); papyrus && papyrus->Register(RegisterPapyrus))
        spdlog::info("Papyrus functions registered.");
    else
        spdlog::error("Papyrus interface not available, functions NOT registered.");

    spdlog::info("AutoSortingFrameworkNG {} loaded.", Plugin::VERSION.string());
    return true;
}
