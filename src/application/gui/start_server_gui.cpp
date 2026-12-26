#include <cstdint>
#include "application/gui/start_server_gui.h"
#include "augs/string/localization.h"

#include "augs/misc/imgui/imgui_control_wrappers.h"
#include "augs/misc/imgui/imgui_utils.h"
#include "augs/misc/imgui/maybe_different.h"
#include "augs/misc/imgui/imgui_enum_radio.h"
#include "application/gui/do_server_vars.h"
#include "application/setups/server/server_vars.h"
#include "application/setups/server/server_slots.h"
#include "application/nat/nat_detection_session.h"
#include "augs/misc/imgui/imgui_enum_combo.h"
#include "augs/misc/imgui/imgui_status_icons.h"
#include "augs/misc/date_time.h"
#include "application/gui/bot_quota_widget.h"
#include "application/gui/changelog_gui.h"
#include "game/modes/logic_speed.h"

#define SCOPE_CFG_NVP(x) format_field_name(std::string(#x)) + "##" + std::to_string(field_id++), scope_cfg.x

std::string censor_ips(std::string text);

bool perform_arena_chooser(
	arena_identifier& current_arena,
	const server_runtime_info* info = nullptr
);

bool perform_game_mode_chooser(game_mode_name_type& current_arena, const std::string& caption = "Game mode");

bool start_server_gui_state::perform(
	server_listen_input& into,
	server_vars& into_vars,
	server_private_vars& into_private_vars,
	const nat_detection_session* nat_detection,
	const port_type currently_bound_port
) {
	(void)into;
	(void)nat_detection;
	(void)currently_bound_port;

	if (!show) {
		return false;
	}

	using namespace augs::imgui;
	centered_size_mult = vec2(0.48f, 0.62f);

	auto window = make_scoped_window(ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
	if (!window) {
		return false;
	}

	{
		auto child = scoped_child("room map", ImVec2(0, -(ImGui::GetFrameHeightWithSpacing() + 4)));
		auto width = scoped_item_width(ImGui::GetWindowWidth() * 0.55f);

		if (std::string(into_vars.map).empty()) {
			const auto first = into_vars.map_cycle.empty() || into_vars.map_cycle[0] == "*" ? std::string("de_cyberaqua") : std::string(into_vars.map_cycle[0]);
			into_vars.map = ::get_first_word(first);
			into_vars.game_mode = ::get_second_word(first);
		}

		if (perform_arena_chooser(into_vars.map)) {
			// An empty mode lets the chosen map use its own default mode.
			into_vars.game_mode = "";
		}
	}

	bool result = false;
	{
		auto child = scoped_child("create room action");
		ImGui::Separator();

		if (augs::imgui::button("ساخت اتاق")) {
			// Rooms created from this panel are public and joinable from the room list.
			into_vars.show_on_server_list = true;
			into_private_vars.server_password.clear();
			into_private_vars.allowed_accounts.clear();

			if (!is_nickname_valid_characters(into_vars.server_name)) {
				into_vars.server_name.clear();
			}

			result = true;
			show = false;
		}

		ImGui::SameLine();
		if (augs::imgui::button("لغو")) {
			show = false;
		}
	}

	return result;
}
