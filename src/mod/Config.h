#pragma once

#include <string>
#include <string_view>

#include <pl/Config.hpp>

namespace privatehome {

struct HomeConfig {
    bool enabled = true;
    int cooldownSeconds = 5;
    int maxHomesPerPlayer = 1;
    int maxWarpsPerPlayer = 10;
    bool opOnly = false;
    bool allowInAllWorlds = true;
};

struct ModConfig {
    int version = 1;
    bool enabled = true;
    HomeConfig home;
};

nlohmann::json makeDefaultConfigJson();
nlohmann::json makeConfigSchemaJson();

} // namespace privatehome

template <> struct pl::config::Schema<privatehome::ModConfig> {
    static constexpr std::string_view title = "PrivateHome Configuration";
    static constexpr std::string_view description = "Private home and warp system for Minecraft Bedrock";

    static constexpr FieldSchema field(std::string_view name) {
        using namespace privatehome;
        if (name == "version")
            return {.title = "Config Version", .description = "", .readOnly = true};
        if (name == "enabled")
            return {.title = "Enabled", .description = "Master toggle for PrivateHome mod."};
        if (name == "home")
            return {.title = "Home Settings", .description = "Home and warp system settings."};
        return {};
    }
};

template <> struct pl::config::Schema<privatehome::HomeConfig> {
    static constexpr std::string_view title = "Home System Settings";
    static constexpr std::string_view description = "Configure home and warp behavior";

    static constexpr FieldSchema field(std::string_view name) {
        if (name == "enabled")
            return {.title = "Enabled", .description = "Master toggle for home system."};
        if (name == "cooldownSeconds")
            return {.title = "Cooldown (seconds)", .description = "Seconds between home/warp uses.", .minimum = 0, .maximum = 3600};
        if (name == "maxHomesPerPlayer")
            return {.title = "Max Homes per Player", .description = "Maximum home points per player.", .minimum = 1, .maximum = 100};
        if (name == "maxWarpsPerPlayer")
            return {.title = "Max Warps per Player", .description = "Maximum named warps per player.", .minimum = 1, .maximum = 100};
        if (name == "opOnly")
            return {.title = "OP Only", .description = "Only OPs can use home/warp commands."};
        if (name == "allowInAllWorlds")
            return {.title = "Allow in All Worlds", .description = "Allow home/warp in all worlds or only overworld."};
        return {};
    }
};