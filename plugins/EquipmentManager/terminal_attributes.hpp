#pragma once
#include <nlohmann/json_fwd.hpp>
#include <string_view>

namespace equipment_manager {
// Frozen reference model for the character terminal "cartridge" shape bonus
// (the extra-shape rule: "for each Type-N drive equipped, <property> +X%").
// It is built from compile-time data in terminal_attributes.cpp, extracted
// from the attributed NTE-Drive-Calculator reference role catalog; there is
// no I/O, network request, or live game access. Values are native fractions
// (10% -> 0.10). See terminal_attributes.md for provenance and consumption.
nlohmann::json TerminalAttributeReference();

// Looks one character up by its game character item ID (decimal string). The
// protagonist's male and female IDs share one logical rule. `out` receives
// {character_id, logical_key, shape_label, grid_count, buffs:{property:raw},
// reference_id, dataset_id, source_path}; returns false when unknown.
bool TerminalShapeBonusFor(std::string_view character_id, nlohmann::json& out);
} // namespace equipment_manager
