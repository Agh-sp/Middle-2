#pragma once

#include <cstdint>

namespace survival_balance {
	inline constexpr float tile_size = 768.f;
	inline constexpr float island_radius_x = 16000.f;
	inline constexpr float island_radius_y = 12000.f;
	inline constexpr float ocean_half_extent = 26000.f;
	inline constexpr float respawn_delay_ms = 3500.f;
	inline constexpr uint32_t tree_hits = 10;
	inline constexpr float tree_damage_per_hit = 1.f;
	inline constexpr uint32_t wood_wall_cost = 3;
	inline constexpr uint32_t stone_upgrade_cost = 2;
	inline constexpr uint32_t door_wood_cost = 2;
	inline constexpr uint32_t door_stone_cost = 1;
	inline constexpr float wall_upgrade_range = 64.f;
	inline constexpr uint32_t wood_drop_count = 3;
	inline constexpr uint32_t tool_wood_cost = 2;
	inline constexpr uint32_t tool_stone_cost = 1;
}
