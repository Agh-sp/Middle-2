#pragma once

#include "augs/misc/imgui/imgui_control_wrappers.h"
#include "application/gui/do_server_vars.h"
#include "application/gui/client/rcon_gui.h"
#include "application/gui/pretty_tabs.h"
#include "augs/misc/imgui/imgui_utils.h"
#include "augs/misc/imgui/maybe_different.h"

template <class F>
void do_pending_rcon_payloads(
	rcon_gui_state& state, 
	F&& on_new_payload
) {
	auto& custom_commands = state.custom_commands_text;

	if (state.request_execute_custom_game_commands) {
		on_new_payload(custom_commands);
		state.request_execute_custom_game_commands = false;
	}
}

struct rcon_gui_player {
	mode_player_id id;
	std::string nickname;
};

/*
	The players of the arena the rcon GUI can kick or ban.
*/

template <class A>
std::vector<rcon_gui_player> make_rcon_gui_players(const A& arena) {
	auto out = std::vector<rcon_gui_player>();

	arena.on_mode(
		[&](const auto& mode) {
			mode.for_each_player_id([&](const auto id) {
				if (const auto p = mode.find(id)) {
					out.push_back({ id, p->get_nickname() });
				}

				return callback_result::CONTINUE;
			});
		}
	);

	return out;
}

template <class F>
void perform_rcon_gui(
	rcon_gui_state& state, 
	const bool is_remote_server,
	const bool during_ranked,
	F&& on_new_payload,
	const std::vector<rcon_gui_player>& players = {}
) {
	const server_runtime_info* runtime_info = nullptr;

	if (is_remote_server) {
		runtime_info = &state.runtime_info;
	}

	(void)during_ranked;
	using namespace augs::imgui;

	const bool has_maintenance_tab = is_remote_server;

	const auto window_name = is_remote_server ? "کنترل سرور (RCON)" : "کنترل سرور";

	center_next_window(vec2::square(0.55f), ImGuiCond_Once);

	auto window = scoped_window(window_name, nullptr, ImGuiWindowFlags_NoTitleBar);
	centered_text(window_name);

	const auto level = state.level;
	auto& custom_commands = state.custom_commands_text;

	if (level == rcon_level_type::INTEGRATED_ONLY) {
		text_color("این سرور داخل بازی میزبانی شده و فقط میزبان به RCON دسترسی داره.", red);
		ImGui::Separator();
	}
	else if (level == rcon_level_type::DENIED) {
		text_color("دسترسی رد شد.", red);
		ImGui::Separator();
	}
#if IS_PRODUCTION_BUILD
	else if (during_ranked) {
		text_color("RCON هنگام مسابقه‌های رده‌بندی در دسترس نیست.", red);
		ImGui::Separator();
	}
#endif
	else {
		do_pretty_tabs(state.active_pane);

		using RS = server_maintenance_command;

		auto do_command_button = [&](const std::string& label, const auto cmd) {
			if (augs::imgui::button(label.c_str())) {
				on_new_payload(cmd);
				return true;
			}

			return false;
		};

		auto do_server_vars_panel = [&](
			auto& edited,
			auto& last_saved,
			auto& applying_flag,
			const auto pane
		) { 
			{
				auto child = scoped_child("settings view", ImVec2(0, -(ImGui::GetFrameHeightWithSpacing() + 4)));
				auto width = scoped_item_width(ImGui::GetWindowWidth() * 0.35f);


				do_server_vars(
					edited,
					last_saved,
					pane,
					runtime_info
				);
			}

			{
				auto scope = scoped_child("save revert");

				ImGui::Separator();

				if (applying_flag) {
					text_color("در حال اعمال تغییرات...", yellow);
				}
				else if (last_saved != edited) {
					if (augs::imgui::button("اعمال و ذخیره")) {
						applying_flag = true;

						on_new_payload(edited);
					}

					ImGui::SameLine();

					if (augs::imgui::button("لغو همهٔ تغییرات")) {
						edited = last_saved;
					}
				}
			}
		};

		switch (state.active_pane) {
			case rcon_pane::VARS:
				/*
					BASIC changes what is played (Arenas), not the server's settings - the server takes nothing else from it.
				*/

				if (level == rcon_level_type::BASIC) {
					text_disabled("سطح دسترسی RCON شما فقط اجازهٔ تغییر میدان و چرخش نقشه‌ها رو می‌ده.");
					break;
				}

				/*
					Several instances of a host: only the first of each kind saves its changes - for all of that kind,
					from the next restart of the server.
				*/

				if (!state.instance_label.empty() && state.instance_label[0] == 't') {
					text_disabled("مسابقهٔ تورنمنتیه؛ تغییرها تا پایان مسابقه باقی می‌مونن.");
				}
				else if (!state.instance_label.empty()) {
					const bool first_of_kind = state.instance_label == "c1" || state.instance_label == "r1";
					const bool ranked = state.instance_label[0] == 'r';

					if (first_of_kind) {
						text_disabled(typesafe_sprintf(
							"برای هر %x نمونهٔ این سرور ذخیره شد.\nبقیه بعد از راه‌اندازی دوباره تغییرها رو اعمال می‌کنن.",
							ranked ? "ranked" : "casual"
						));
					}
					else {
						text_disabled(typesafe_sprintf(
							"فقط برای همین نمونه (%x) و تا راه‌اندازی دوباره.\nبرای تغییر هر %x نمونه، تنظیمات رو در %x عوض کن.",
							state.instance_label,
							ranked ? "ranked" : "casual",
							ranked ? "r1" : "c1"
						));
					}
				}

				[[fallthrough]];

			case rcon_pane::ARENAS:
				do_server_vars_panel(
					state.edited_sv_vars, 
					state.last_applied_sv_vars, 
					state.applying_sv_vars,
					state.active_pane
				);

				break;

			case rcon_pane::MATCH:
				using MC = match_command;

				augs::for_each_enum_except_bounds([&](const MC cmd) {
					do_command_button(format_enum(cmd), cmd);
				});

				ImGui::Separator();

				text_color("اجرای فرمان‌های دلخواه بازی", yellow);

				input_multiline_text("##CommandsArea", custom_commands, 10);

				{
					const auto len = custom_commands.length();
					const bool len_valid = len > 0 && len <= default_max_std_string_length_v;
						
					auto scope = maybe_disabled_cols({}, !len_valid);

					if (augs::imgui::button("اجرا") || state.request_execute_custom_game_commands) {
						on_new_payload(custom_commands);
						state.request_execute_custom_game_commands = false;
					}
				}

				break;

			case rcon_pane::PLAYERS:
				if (players.empty()) {
					text_disabled("بازیکنی نیست.");
				}

				for (const auto& p : players) {
					auto id_scope = scoped_id(static_cast<int>(p.id.value));

					text(p.nickname);
					ImGui::SameLine();

					auto player_command = [&](const rcon_player_action action, const uint32_t minutes) {
						on_new_payload(rcon_player_command { p.id, action, minutes });
					};

					if (augs::imgui::button("اخراج")) {
						player_command(rcon_player_action::KICK, 0);
					}

					ImGui::SameLine();

					if (augs::imgui::button("مسدودکردن برای ۱ ساعت")) {
						player_command(rcon_player_action::BAN, 60);
					}

					ImGui::SameLine();

					if (augs::imgui::button("مسدودکردن برای ۱ روز")) {
						player_command(rcon_player_action::BAN, 60 * 24);
					}

					ImGui::SameLine();

					if (augs::imgui::button("مسدودکردن همیشگی")) {
						player_command(rcon_player_action::BAN, 0);
					}
				}

				ImGui::Separator();
				text_disabled("مسدودسازی، حساب و نشانی بازیکن رو می‌بنده.\nفهرست مسدودها در فایل server_bans.json پوشهٔ کاربری سروره.");

				break;

			case rcon_pane::MAINTENANCE:
				{
					/*
						A tournament's round: its matches still waiting for their players decided now, on all its servers -
						as its time to enter running out would.
					*/

					if (runtime_info && runtime_info->can_close_bracket_round) {
						if (do_command_button("بستن راند", RS::CLOSE_ROUND)) {
							LOG("Requesting the tournament to close the round");
						}

						text_disabled("همه نرسیدن؟ تکلیف مسابقه‌های منتظر همین حالا در همهٔ سرورها مشخص می‌شه:\nتیمی که هیچ‌کس ازش نیاد حذف می‌شه؛ اگر از هر دو تیم بازیکن بیاد، با همون‌ها بازی می‌کنن.\nراند اول برای همه آزاده؛ هرکس تنها منتظر بمونه صعود می‌کنه. مسابقه‌های درحال‌برگزاری ادامه پیدا می‌کنن.");
						ImGui::Separator();
					}

					if (has_maintenance_tab) {
						if (do_command_button("تازه‌سازی فهرست نقشه‌ها", RS::REQUEST_RUNTIME_INFO)) {
							LOG("Requesting the server refresh the map list.");
						}

						if (do_command_button("خاموش‌کردن سرور", RS::SHUTDOWN)) {
							LOG("Requesting the server to shut down");
						}

						if (do_command_button("راه‌اندازی دوبارهٔ سرور", RS::RESTART)) {
							LOG("Requesting the server to restart");
						}

						if (do_command_button("بررسی و نصب به‌روزرسانی‌ها", RS::CHECK_FOR_UPDATES_NOW)) {
							LOG("Requesting the server to restart");
						}

						do_command_button("دریافت گزارش‌ها", RS::DOWNLOAD_LOGS);

						if (runtime_info) {
							ImGui::Separator();
							text_color("تنظیمات RCON تغییر کرد", yellow);
							ImGui::Separator();

							auto prefs = runtime_info->runtime_prefs;
							input_multiline_text("##RconJson", prefs, 10, ImGuiInputTextFlags_ReadOnly);

							/*
								Undoing the settings changed through RCON is changing settings - MASTER only.
							*/

							auto disabled = maybe_disabled_cols({}, level == rcon_level_type::BASIC);
							do_command_button("پاک‌کردن همه", RS::CLEAR_RUNTIME_PREFS);
						}
					}
					else {
						text_color("در سرور داخلی چیزی برای مدیریت نیست!", orange);
					}
				}

				break;

			default: break;
		}
	}

	ImGui::Separator();
}
