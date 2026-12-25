#pragma once

#include "augs/misc/imgui/imgui_control_wrappers.h"
#include "augs/string/localization.h"
#include "application/gui/client/demo_player_gui.h"
#include "augs/misc/imgui/maybe_different.h"
#include "augs/templates/chrono_templates.h"
#include "augs/window_framework/window.h"
#include "augs/misc/imgui/imgui_enum_radio.h"

inline void demo_player_gui::perform(
	augs::window& window,
	client_demo_player& player
) {
	using namespace augs::imgui;

	auto scope = make_scoped_window();

	if (!scope) {
		return;
	}

	checkbox(augs::localization::tr("demo.show_spectator", "Show spectator overlay"), show_spectator_overlay);
	checkbox(augs::localization::tr("demo.enemy_silhouettes", "Draw enemy silhouettes"), draw_enemy_silhouettes);
	text(augs::localization::tr("demo.pov", "POV:")); ImGui::SameLine();

	if (enum_radio(shown_arena_type, true)) {
		pending_interpolation_snap = true;
	}

	ImGui::SameLine();
	text_disabled("(?)");

	if (ImGui::IsItemHovered()) {
		auto scope = scoped_tooltip();

		text_color(augs::localization::tr("demo.referential", "Referential"), yellow);
		ImGui::SameLine();
		text("رویدادها رو دقیقاً همون‌طور که روی سرور اتفاق افتادن نشون می‌ده.");

		text_color("پیش‌بینی‌شده", yellow);
		ImGui::SameLine();
		text("رویدادها رو از دید بازیکنی که بازپخش رو ضبط کرده نشون می‌ده؛\nتأخیر شبکه هم دقیقاً مثل زمان بازی بازسازی می‌شه.");
	}

	{
		auto scope = maybe_disabled_cols({}, player.get_current_step() == 0);

		if (augs::imgui::button("عقب‌بردن")) {
			player.seek_to(0);
		}

		ImGui::SameLine();
	}

	{
		auto scope = maybe_disabled_cols({}, player.is_paused());

		if (augs::imgui::button("مکث")) {
			player.pause();
		}

		ImGui::SameLine();
	}

	{
		auto scope = maybe_disabled_cols({}, !player.is_paused());

		if (augs::imgui::button("ادامه")) {
			player.resume();
		}
	}

	text_disabled("در حال بازپخش:");
	ImGui::SameLine();

#if !PLATFORM_WEB
	{
		const auto demo_path = player.source_path.string();
		text_color(demo_path, cyan);

		ImGui::SameLine();

		if (augs::imgui::button("نمایش در فایل‌منیجر")) {
			window.reveal_in_explorer(demo_path);
		}
	}
#else
	(void)window;
#endif

	const auto current = player.get_current_secs();

	if (player.get_total_steps() > 0) {
		auto mult = static_cast<float>(player.get_current_step()) / player.get_total_steps();
		mult = std::clamp(mult, 0.f, 1.f);

		if (slider(augs::localization::tr("demo.position", "Player position"), mult, 0.f, 1.f)) {
			mult = std::clamp(mult, 0.f, 1.f);

			const auto target_step = player.get_total_steps() * mult;
			player.seek_to(target_step);
		}

		ImGui::ProgressBar(mult);
	}

	{
		auto step_str = std::to_string(player.get_current_step());

		text(augs::localization::tr("demo.current_step", "Current step:"));
		ImGui::SameLine();

		auto scope = scoped_item_width(ImGui::CalcTextSize("9").x * 15);

		if (input_text<256>("##Current step", step_str, ImGuiInputTextFlags_CharsDecimal | ImGuiInputTextFlags_EnterReturnsTrue)) {
			const auto changed_step = std::atoi(step_str.c_str());

			player.seek_to(changed_step);
		}
	}

	ImGui::SameLine();
	text("/%x", player.get_total_steps());
	text(augs::localization::tr("demo.current_time", "Current time: %x"), ::format_mins_secs_ms(current));
	text(augs::localization::tr("demo.playback_speed", "Playback speed: %xx"), player.speed);

	text_disabled(augs::localization::tr("demo.toggle_hint", "Press Alt+P to toggle this window visibility.\n"));

	const auto hotkeys = R"(Hotkeys:

Left/Right - Seek backward/forward 5 seconds
Shift + Left/Right - Seek backward/forward 1 second
Up/Down - Seek backward/forward 10 seconds
Space - Pause/Resume
L - Resume
Esc - Pause
Numpad keys control speed (0 resets to 1x)
)";

	text_disabled(hotkeys);

#if DEBUG_DESYNCS
	if (augs::imgui::button("ذخیرهٔ وضعیت")) {
		pending_dump = true;
	}
#endif
}
