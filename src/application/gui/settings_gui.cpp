#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <algorithm>
#include <array>
#include <random>

#include "augs/string/constant_time_equal.h"
#include "augs/log.h"
#include "augs/log_path_getters.h"
#include "augs/window_framework/shell.h"
#include "augs/filesystem/file.h"
#include "augs/templates/introspect.h"
#include "augs/graphics/renderer.h"
#include "augs/templates/enum_introspect.h"
#include "augs/string/format_enum.h"
#include "augs/misc/enum/enum_array.h"
#include "augs/filesystem/directory.h"

#include "augs/misc/imgui/imgui_control_wrappers.h"
#include "augs/misc/imgui/imgui_enum_combo.h"
#include "augs/misc/imgui/imgui_enum_radio.h"
#include "augs/misc/imgui/imgui_utils.h"
#include "augs/misc/imgui/maybe_different.h"
#include "augs/audio/audio_context.h"

#include "augs/window_framework/platform_utils.h"
#include "augs/window_framework/window.h"
#include "augs/misc/httplib_utils.h"
#include "augs/misc/async_get.h"
#include "augs/templates/thread_templates.h"
#include "augs/misc/secure_hash.h"
#include "augs/misc/date_time.h"
#include "augs/readwrite/json_readwrite.h"

#include "game/modes/logic_speed.h"
#include "game/modes/zoom_override.h"
#include "view/necessary_resources.h"

#include "all_paths.h"
#include "application/config_json_table.h"
#include "application/main/auth_provider_type.h"
#include "application/main/identity_key.h"
#include "application/main/flatpak_build.h"
#include "application/main/server_key.h"
#include "application/main/ranked_match_record.h"
#include "augs/misc/imgui/imgui_status_icons.h"
#include "augs/templates/thread_templates.h"
#include "augs/window_framework/window.h"
#include "augs/misc/imgui/imgui_game_image.h"
#include "augs/image/image.h"
#include "augs/string/base64.h"
#include "application/gui/settings_gui.h"
#include "augs/string/localization.h"
#include "augs/network/network_types.h"
#include "augs/audio/sound_sizes.h"
#include "application/gui/config_nvp.h"
#include "application/gui/do_server_vars.h"
#include "application/gui/bot_quota_widget.h"
#include "application/gui/pretty_tabs.h"
#include "application/setups/editor/editor_paths.h"
#include "augs/string/typesafe_sscanf.h"
#include "augs/window_framework/platform_utils.h"
#include "make_canon_config.hpp"

static std::optional<std::string> persian_settings_tab_name(const std::string& name) {
	if (name == "Account") return "حساب کاربری";
	if (name == "General") return "عمومی";
	if (name == "Controls") return "کنترل‌ها";
	if (name == "Interface") return "رابط کاربری";
	if (name == "Graphics") return "گرافیک";
	if (name == "Audio") return "صدا";
	if (name == "Client") return "کارخواه";
	if (name == "Server") return "سرور";
	if (name == "Editor") return "ویرایشگر";
	if (name == "Advanced") return "پیشرفته";
	if (name == "Gameplay") return "گیم‌پلی";
	if (name == augs::localization::tr("settings.info", "Info")) return "اطلاعات";
	if (name == "Link with Steam") return "پیوند به استیم";
	if (name == "Backup") return "پشتیبان‌گیری";
	if (name == "Volume") return "بلندی صدا";
	if (name == "Spatialization") return "مکان‌مندی صدا";
	if (name == "HRTF") return "اچ‌آر‌تی‌اف";
	if (name == "Quality") return "کیفیت";
	if (name == "Rendering") return "رندر";
	if (name == "Lighting") return "نورپردازی";
	if (name == "Effects") return "جلوه‌ها";
	if (name == "Mouse") return "ماوس";
	if (name == "Keybindings") return "کلیدهای میانبر";
	if (name == "Camera") return "دوربین";
	if (name == "Inventory") return "کوله‌پشتی";
	if (name == "Layout") return "چیدمان";
	if (name == "HUD") return "نمایشگر بازی";
	if (name == "Laser") return "لیزر";
	if (name == "Crosshair") return "نشانه‌گیر";
	if (name == "Minimap") return "نقشهٔ کوچک";
	if (name == "Fog of war") return "مه جنگ";
	if (name == "Chat") return "گفت‌وگو";
	if (name == "HUD skin") return "پوستهٔ نمایشگر";
	if (name == "Style editor") return "ویرایشگر سبک";
	if (name == "Lag compensation") return "جبران تأخیر";
	if (name == "Game") return "بازی";
	if (name == "Map cycle") return "چرخهٔ نقشه";
	if (name == "Server list") return "فهرست سرورها";
	if (name == "Network") return "شبکه";
	if (name == "Time limits") return "محدودیت‌های زمانی";
	if (name == "Ranked") return "رتبه‌بندی";
	if (name == "Passwords") return "گذرواژه‌ها";
	if (name == "System") return "سامانه";
	if (name == "Performance") return "کارایی";
	if (name == augs::localization::tr("settings.debug", "Debug")) return "عیب‌یابی";
	if (name == "Autosave") return "ذخیرهٔ خودکار";
	if (name == "Nodes") return "گره‌ها";
	if (name == "Grid") return "شبکهٔ راهنما";
	if (name == "Notifications") return "آگاه‌سازی‌ها";
	if (name == "Uploading") return "بارگذاری";
	if (name == "Updates") return "به‌روزرسانی‌ها";
	if (name == "Identity") return "هویت";
	if (name == "Signing in") return "ورود به حساب";
	if (name == "Steam") return "استیم";
	if (name == "Account linking") return "پیوند حساب";
	if (name == "Diagnostics") return "گزارش‌های فنی";
	if (name == "Sound") return "صدا";
	if (name == "Music") return "موسیقی";
	if (name == "Miscellaneous") return "سایر موارد";
	return std::nullopt;
}

void configuration_subscribers::sync_back_into(config_json_table& into) const {
	window.sync_back_into(into.window);
}

void configuration_subscribers::apply(const config_json_table& new_config) const {
	DEBUG_DRAWING = new_config.debug_drawing;
	
	audio_context.apply(new_config.audio);
}

void configuration_subscribers::apply_screen_size(const vec2i screen_size) const {
	fbos.apply(screen_size);
}

bool settings_gui_state::should_hijack_key() const {
	return hijacking.for_idx.has_value();
}

void settings_gui_state::set_hijacked_key(const augs::event::keys::key k) {
	hijacking.captured = k;
}

/*
	This budget covers the long-lived threads only. The content loading pool -
	atlas blitting, neon map regeneration and sound decoding - deliberately lives
	outside it and overcommits the machine while it runs: a load is short and rare,
	and finishing it sooner is worth a briefly choppier frame. See
	content_regeneration_settings::get_default_resource_workers.

	Note that a machine with four logical cores or fewer ends up with zero workers,
	and that this is intended rather than a degenerate case. The threads subtracted
	below are the high-priority ones, and a gap in the audio is far worse than a
	slower frame. No work is lost: with an empty pool, help_until_no_tasks() simply
	runs every job on the thread that posted it.
*/
int performance_settings::get_default_num_pool_workers() {
#if PLATFORM_WEB
	return 1;
#endif

	const auto concurrency = static_cast<int>(std::thread::hardware_concurrency());

	/*
		rendering_threads is the thread running GL, main_threads the one running the game logic.
		When GL has a thread of its own (gl_thread.h), the window's thread is left out: it waits for window messages
		almost all the time (on Linux it checks every millisecond) - a negligible load. Except where mouse messages
		are slow, the case that thread exists for: there it is busy for as long as the mouse moves.
	*/

	const auto audio_threads = 1;
	const auto openal_threads = 1;
	const auto rendering_threads = 1;
	const auto main_threads = 1;

	const auto total_other_threads =
		audio_threads
		+ rendering_threads
		+ main_threads
		+ openal_threads
	;

	return std::max(0, concurrency - total_other_threads);
}

int performance_settings::get_num_pool_workers() const {
	if (custom_num_pool_workers.is_enabled) {
		return std::max(0, custom_num_pool_workers.value);
	}

	return get_default_num_pool_workers();
}

unsigned content_regeneration_settings::get_default_resource_workers() {
	/*
		Content is loaded asynchronously, on threads of its own, and only when it
		actually changes - so unlike the render-frame pool this one is free to take
		most of the machine. The thread that asked for the work helps too, so the
		count below is the number of helpers on top of it.

		Measured on a 24-thread machine over 1557 sprites: the atlas blitting stage
		takes ~160 ms sequentially, ~90 ms on 2, ~48 ms on 4 and ~32 ms on 8
		participants, after which it flattens out. Hence the ceiling of 8 - past that
		the pool would grow for no gain. Spawning them costs under 0.2 ms.

		No headroom is left for the rest of the game on purpose. A load is not
		exclusive to loading screens - changing the map re-bakes, and so does
		alt-tabbing back in with rescan_assets_on_window_focus - but it is short and
		rare, so finishing it sooner beats keeping the frame smooth while it runs.
	*/
	const auto concurrency = std::thread::hardware_concurrency();

	if (concurrency <= 1) {
		return 0;
	}

	return std::min(8u, concurrency) - 1;
}

unsigned content_regeneration_settings::get_resource_workers() const {
	if (custom_resource_workers.is_enabled) {
		return custom_resource_workers.value;
	}

	return get_default_resource_workers();
}

#if BUILD_NATIVE_SOCKETS
#include "augs/network/netcode_utils.h"
#include "augs/templates/container_templates.h"

void stun_server_tester::advance() {
	constexpr auto max_num_sessions = 1;
	constexpr auto request_interval = 0.1;
	constexpr auto timeout = 0.4;

	while (current_sessions.size() < max_num_sessions) {
		if (provider.current_stun_server < static_cast<int>(provider.servers.size())) {
			current_sessions.emplace_back(std::make_unique<stun_session>(provider.get_next(), [](const std::string&){}));
		}
		else {
			break;
		}
	}

	auto handle = [&](const netcode_address_t&, uint8_t* packet_buffer, const int packet_bytes) {
		for (auto& session : current_sessions) {
			if (session->handle_packet(reinterpret_cast<const std::byte*>(packet_buffer), packet_bytes)) {
				return;
			}
		}
	};

	::receive_netcode_packets(socket.socket, handle);

	erase_if(current_sessions, [&](auto& session_ptr) {
		auto& session = *session_ptr;
		const auto state = session.get_current_state();

		if (auto new_packet = session.advance(request_interval, rng)) {
			packet_queue(*new_packet);
			packet_queue.send_one(socket.socket, make_LOG());
		}
		
		if (state == stun_session::state::COMPLETED) {
			const auto resolved_stun_host = *session.get_resolved_stun_host();
			const auto resolved_my_address = *session.query_result();

			bool duplicate = false;

			if (found_in(resolved_stun_hosts, resolved_stun_host)) {
				++num_duplicate_servers;
				duplicate = true;
			}
			else if (found_in(resolved_my_addresses, resolved_my_address)) {
				++num_duplicate_resolved_addresses;
				duplicate = true;
			}
			
			if (!duplicate) {
				auto new_one = std::tuple<double, std::string, std::string>();
				std::get<0>(new_one) = session.get_ping_seconds();
				std::get<1>(new_one) = session.host.address;
				std::get<2>(new_one) = ::ToString(resolved_my_address);

				resolved_servers.emplace(new_one);
				resolved_stun_hosts.emplace(resolved_stun_host);
				resolved_my_addresses.emplace(resolved_my_address);
			}

			return true;
		}
		else {
			if (session.has_timed_out(timeout)) {
				++num_failed_servers;
				return true;
			}

			if (state == stun_session::state::COULD_NOT_RESOLVE_STUN_HOST) {
				++num_failed_servers;
				return true;
			}
		}

		return false;
	});
}

stun_server_tester::stun_server_tester(const stun_server_provider& provider, port_type port) : socket(port), provider(provider) {

}

void stun_manager_window::perform() {
	using namespace augs::imgui;

	if (tester.has_value()) {
		tester->advance();
	}

	centered_size_mult = vec2(0.6f, 0.8f);

	auto manager = make_scoped_window(ImGuiWindowFlags_NoDocking);

	if (!manager) {
		return;
	}

	if (all_candidates == std::nullopt) {
		all_candidates.emplace(augs::path_type(DETAIL_DIR / "web/candidate_stun_servers.txt"));
	}

	if (augs::imgui::button("شروع بررسی")) {
		if (all_candidates.has_value()) {
			tester.reset();
			auto rng = randomization::from_random_device();
			tester.emplace(*all_candidates, rng.randval(1024, 60000));
		}
	}

	std::string all_resolved_servers;
	std::string all_latencies;
	std::string all_ports;

	if (tester.has_value()) {
		for (const auto& resolved : tester->resolved_servers) {
			all_resolved_servers += std::get<1>(resolved) + "\n";
		}

		for (const auto& resolved : tester->resolved_servers) {
			all_latencies += typesafe_sprintf("%x ms", int(std::get<0>(resolved) * 1000)) + "\n";
		}

		for (const auto& resolved : tester->resolved_servers) {
			all_ports += typesafe_sprintf("%x", std::get<2>(resolved)) + "\n";
		}
	}

	ImGui::Columns(3);
	text(augs::localization::tr("settings.resolved_servers", "Resolved servers"));

	{
		auto width = scoped_item_width(-1.0f);
		input_multiline_text<200000>("##Resolved servers", all_resolved_servers, 20, ImGuiInputTextFlags_ReadOnly);
	}

	ImGui::NextColumn();

	text(augs::localization::tr("settings.latencies", "Latencies"));

	{
		auto width = scoped_item_width(-1.0f);
		input_multiline_text<100000>("##Latencies", all_latencies, 20, ImGuiInputTextFlags_ReadOnly);
	}

	ImGui::NextColumn();

	text(augs::localization::tr("settings.resolved_ports", "Resolved ports"));

	{
		auto width = scoped_item_width(-1.0f);
		input_multiline_text<100000>("##Ports", all_ports, 20, ImGuiInputTextFlags_ReadOnly);
	}

	ImGui::NextColumn();

	if (tester.has_value()) {
		const auto processed = tester->num_duplicate_resolved_addresses + tester->num_failed_servers + tester->num_duplicate_servers + tester->resolved_servers.size();

		text(augs::localization::tr("settings.source_port", "Chosen source port: %x"), tester->socket.socket.address.port);
		text(augs::localization::tr("settings.processed_servers", "Processed %x out of %x servers."), processed, tester->provider.servers.size());
		text(augs::localization::tr("settings.resolved_count", "Resolved %x servers."), tester->resolved_servers.size());
		text(augs::localization::tr("settings.failed_resolve", "Failed to resolve %x servers."), tester->num_failed_servers);
		text(augs::localization::tr("settings.duplicate_servers", "Duplicate servers: %x"), tester->num_duplicate_servers);
		text(augs::localization::tr("settings.duplicate_addresses", "Servers with duplicate resolved addresses: %x"), tester->num_duplicate_resolved_addresses);
	}
}
#endif

std::string get_custom_binding_name(const game_intent_type intent) {
	switch (intent) {
		case game_intent_type::SHOOT:
			return augs::localization::tr("settings.shoot", "Shoot");
		case game_intent_type::SHOOT_SECONDARY:
			return augs::localization::tr("settings.shoot_secondary", "Shoot secondary/Weapon function");
		default:
			return "";
	}
}

std::string get_custom_binding_name(const general_gui_intent_type) {
	return "";
}

std::string get_custom_binding_name(const inventory_gui_intent_type) {
	return "";
}

std::string get_custom_binding_name(const app_intent_type) {
	return "";
}

#if PLATFORM_WEB
#include <emscripten.h>

/*
	0 when the browser's storage is written, 1 when another tab writes it, 2 when it failed to load.
*/

EM_JS(int, web_storage_state, (), {
	return Module.idbfs_readonly ? 1 : (Module.idbfs_failed ? 2 : 0);
});

/*
	1 when this browser may clear the game's storage after days without a visit (Safari, storage not persisted).
*/

EM_JS(int, web_storage_may_be_cleared, (), {
	return Module.hs_storage_may_be_cleared ? 1 : 0;
});

EM_JS(int, web_tab_was_blocked, (), {
	return Module.hs_tab_blocked ? 1 : 0;
});

/*
	A blocked tab opens on the next click (common.js) - not after the player called the whole thing off.
*/

EM_JS(void, web_forget_blocked_tab, (), {
	Module.hs_blocked_url = null;
	Module.hs_tab_blocked = false;
});

/*
	Choosing a file in the browser: its text is kept for the game to take - the length (-1 while nothing came), then the text.
*/

EM_JS(void, web_pick_text_file, (), {
	const input = document.createElement("input");
	input.type = "file";
	input.accept = ".key,.txt,text/plain";

	input.onchange = () => {
		const file = input.files && input.files[0];

		if (!file) {
			return;
		}

		/* Too large to be a key: an empty text, so the game says it is not one. */
		if (file.size > 4096) {
			Module.hs_picked_text = "";
			return;
		}

		/* Saved by Notepad as UTF-16 too - the game reads such files natively as well. */
		file.arrayBuffer().then(buffer => {
			const bytes = new Uint8Array(buffer);
			const encoding =
				bytes.length >= 2 && bytes[0] === 0xFF && bytes[1] === 0xFE ? "utf-16le" :
				bytes.length >= 2 && bytes[0] === 0xFE && bytes[1] === 0xFF ? "utf-16be" :
				"utf-8"
			;

			Module.hs_picked_text = new TextDecoder(encoding).decode(bytes);
		}).catch(() => { Module.hs_picked_text = ""; });
	};

	input.click();
});

EM_JS(int, web_picked_file_length, (), {
	return typeof Module.hs_picked_text === "string" ? lengthBytesUTF8(Module.hs_picked_text) : -1;
});

EM_JS(void, web_take_picked_file, (char* out, int size), {
	stringToUTF8(Module.hs_picked_text, out, size);
	Module.hs_picked_text = undefined;
});

/*
	Saves the text as a file through the browser's download.
*/

EM_JS(void, web_download_text, (const char* file_name, const char* text), {
	const blob = new Blob([UTF8ToString(text) + "\n"], { type: "text/plain" });
	const url = URL.createObjectURL(blob);
	const a = document.createElement("a");
	a.href = url;
	a.download = UTF8ToString(file_name);
	document.body.appendChild(a);
	a.click();
	a.remove();
	setTimeout(() => URL.revokeObjectURL(url), 10000);
});
#endif

static std::string steam_profile_url(const std::string& steam_account) {
	const auto id64 = steam_account.rfind("steam_", 0) == 0 ? steam_account.substr(6) : steam_account;
	return "https://steamcommunity.com/profiles/" + id64;
}

/*
	A modal centered on the screen, with the screen behind it dimmed by ImGui.
*/

static void center_next_modal() {
	const auto display = ImGui::GetIO().DisplaySize;
	ImGui::SetNextWindowPos(ImVec2(display.x / 2, display.y / 2), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
}

void settings_gui_state::perform_account_message_modal() {
	using namespace augs::imgui;

	if (!account_message.has_value()) {
		return;
	}

	/*
		Waits for any other account modal - two open at once would close each other every frame.
	*/

	if (account_modal_open(false)) {
		return;
	}

	::center_next_modal();
	ImGui::OpenPopup(augs::localization::tr("account.title", "Account##Message"));

	if (ImGui::BeginPopupModal(augs::localization::tr("account.title", "Account##Message"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
		text(*account_message);
		ImGui::Separator();

		if (augs::imgui::button("تأیید##AccountMessage", ImVec2(120, 0))) {
			account_message.reset();
			ImGui::CloseCurrentPopup();
		}

		ImGui::EndPopup();
	}
}

void settings_gui_state::cancel_link_flow_if_hidden() {
	/*
		Settings closed while waiting for the sign-in through Steam: the link is given up - not finished by itself
		the next time the pane is opened.
	*/

	if (show) {
		return;
	}

	/*
		Whether the linked Steam account is theirs is never left unanswered - Settings open again with the question.
	*/

	if (link_flow == link_flow_type::CONFIRM || link_flow == link_flow_type::CONFIRM_UNLINKING) {
		open();
		active_pane = settings_pane::ACCOUNT;
		active_account_pane = account_settings_pane::LINK_WITH_STEAM;
		return;
	}

	const bool waiting = link_flow == link_flow_type::CHECKING_BEFORE || link_flow == link_flow_type::NEEDS_STEAM_SIGN_IN;

	if (waiting) {
		const bool page_was_open = link_flow == link_flow_type::NEEDS_STEAM_SIGN_IN;

		link_flow = link_flow_type::IDLE;
		link_flow_message.clear();
		steam_link_state.clear();

		if (identity != nullptr) {
			identity->clear_link_check();

			/*
				The page may still be confirmed in the browser - asked quietly in a while (and at every start).
			*/

			if (page_was_open) {
				identity->recheck_link_quietly();
			}
		}
	}
}

void settings_gui_state::ask_whether_link_is_theirs() {
	open();
	active_pane = settings_pane::ACCOUNT;
	active_account_pane = account_settings_pane::LINK_WITH_STEAM;

	link_flow = link_flow_type::CONFIRM;
	link_found_elsewhere = true;
	link_confirm_profile_wanted = true;
	link_confirm_error.clear();
}

bool settings_gui_state::account_modal_open(const bool with_message) const {
	const bool any =
		import_modal_open
		|| import_to_confirm.has_value()
		|| link_flow != link_flow_type::IDLE
		|| confirm_unlink
		|| confirm_forget_key
		|| reveal_private_key_open
	;

	return any || (with_message && account_message.has_value());
}

std::optional<augs::ed25519_public_key_type> settings_gui_state::current_public_key() const {
	if (const auto seed = current_account_seed()) {
		return augs::ed25519_public_key(*seed);
	}

	return std::nullopt;
}

bool settings_gui_state::is_key_linked() const {
	if (identity == nullptr) {
		return false;
	}

	const bool signed_in_to_steam = identity->has_valid_cert(augs::steady_secs()) && current_account_id.rfind("steam_", 0) == 0;
	return identity->has_saved_cert() || signed_in_to_steam;
}

std::optional<std::string> settings_gui_state::account_change_blocked() const {
#if PLATFORM_WEB
	switch (::web_storage_state()) {
		case 1:
			return std::string(augs::localization::tr("account.blocked_other_tab", "The game is open in another tab - change your account there."));
		case 2:
			return std::string(augs::localization::tr("account.browser_storage_missing", "This browser's storage did not load - reload the page first."));
		default:
			break;
	}
#endif

	if (in_ranked_match) {
		return std::string(augs::localization::tr("account.blocked_ranked", "Not during a ranked match."));
	}

	if (const auto record = ranked_match_record::load(RANKED_MATCH_PATH); record.has_value() && record->valid_now()) {
		const auto secs_left = record->rejoin_until - static_cast<int64_t>(augs::date_time::secs_since_epoch());
		const auto mins_left = std::max<int64_t>(1, (secs_left + 59) / 60);

		return typesafe_sprintf(augs::localization::tr("account.blocked_rejoin", "Not while you can still rejoin your ranked match\n(for %x more %x)."), mins_left, mins_left == 1 ? "minute" : "minutes");
	}

	return std::nullopt;
}

std::optional<augs::ed25519_seed_type> settings_gui_state::current_account_seed() const {
	/*
		The key the game plays with - the game reads the file, the settings never do.
	*/

	return identity != nullptr ? identity->key_seed_if_loaded() : std::nullopt;
}

#if !WEB_CRAZYGAMES
static auto danger_button_colors(const rgba col) {
	using namespace augs::imgui;

	const auto increment = rgba(25, 20, 0, 0);

	return std::make_tuple(
		scoped_style_color(ImGuiCol_Button, col),
		scoped_style_color(ImGuiCol_ButtonHovered, col + increment),
		scoped_style_color(ImGuiCol_ButtonActive, col + increment + increment)
	);
}

/*
	Text and buttons whose words differ in color - e.g. "private key" in orange.
*/

using colored_segments = std::vector<std::pair<std::string, rgba>>;

static float segments_width(const colored_segments& segments) {
	auto width = 0.0f;

	for (const auto& segment : segments) {
		width += ImGui::CalcTextSize(segment.first.c_str()).x;
	}

	return width;
}

static void draw_segments(ImVec2 pos, const colored_segments& segments) {
	auto* const draw_list = ImGui::GetWindowDrawList();

	for (const auto& segment : segments) {
		draw_list->AddText(pos, ImGui::GetColorU32(ImVec4(segment.second)), segment.first.c_str());
		pos.x += ImGui::CalcTextSize(segment.first.c_str()).x;
	}
}

static void colored_text(const colored_segments& segments) {
	const auto pos = ImGui::GetCursorScreenPos();
	ImGui::Dummy(ImVec2(segments_width(segments), ImGui::GetTextLineHeight()));
	draw_segments(pos, segments);
}

static bool colored_button(const std::string& id, const colored_segments& segments) {
	const auto padding = ImGui::GetStyle().FramePadding;
	const auto clicked = augs::imgui::button(("##" + id).c_str(), ImVec2(segments_width(segments) + padding.x * 2, ImGui::GetFrameHeight()));
	const auto min = ImGui::GetItemRectMin();

	draw_segments(ImVec2(min.x + padding.x, min.y + padding.y), segments);
	return clicked;
}

/*
	"Key account: 0x8aed41f2..." with a copy icon - on top of Link with Steam and Backup.
*/

static void local_key_line(const std::optional<augs::ed25519_public_key_type>& public_key) {
	using namespace augs::imgui;

	if (!public_key.has_value()) {
		return;
	}

	text(identity_key::account_kind_name() + ":");
	ImGui::SameLine();
	text(identity_key::short_form(*public_key));
	ImGui::SameLine();
	copy_icon_button("LocalKey", identity_key::full_form(*public_key));
	ImGui::Separator();
}

bool settings_gui_state::upload_link_avatar(const std::vector<std::byte>& bytes) {
	if (bytes.empty()) {
		return false;
	}

	try {
		auto image = augs::image();
		image.from_bytes_stbi(bytes, "link avatar");
		image.scale(vec2u::square(static_cast<unsigned>(max_avatar_side_v)));

		link_avatar_to_upload = std::move(image);
		return true;
	}
	catch (...) {
		LOG("Could not read the avatar of the Steam account.");
		return false;
	}
}

/*
	The avatar (LINK_AVATAR - or another uploaded one) with the name beside it, as in the link, unlink and import modals.
*/

static void link_avatar_and_name(
	const std::string& name,
	const bool has_avatar,
	const augs::imgui_atlas_type atlas = augs::imgui_atlas_type::LINK_AVATAR
) {
	using namespace augs::imgui;

	if (has_avatar) {
		augs::atlas_entry entry;
		entry.atlas_space = xywh(0, 0, 1, 1);
		const auto size = vec2::square(ImGui::GetTextLineHeight() * 2);

		/*
			game_image only draws - the space it took is taken by the Dummy.
		*/

		game_image(entry, size, white, vec2::zero, atlas);
		ImGui::Dummy(ImVec2(size.x, size.y));
		ImGui::SameLine();
		ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (size.y - ImGui::GetTextLineHeight()) / 2);
	}

	text(name);
}

bool settings_gui_state::apply_imported_profile(
	const identity_session::account_profile& profile,
	config_json_table& config,
	config_json_table& last_saved_config
) {
	auto change = [&](const auto& setter) {
		setter(config.client);
		setter(last_saved_config.client);
	};

	bool changed = false;

	if (!profile.name.empty()) {
		change([&](auto& client) {
			client.nickname = profile.name;
		});

		changed = true;
	}

	if (!profile.avatar.empty()) {
		try {
			auto image = augs::image();
			image.from_bytes_stbi(profile.avatar, "imported avatar");
			image.scale(vec2u::square(static_cast<unsigned>(max_avatar_side_v)));
			image.save_as_png(CACHED_AVATAR);

			change([&](auto& client) {
				client.avatar_image_path = CACHED_AVATAR;
			});

			avatar_changed = true;
			changed = true;
		}
		catch (...) {
			LOG("Could not read the imported key's avatar.");
		}
	}

	return changed;
}

void settings_gui_state::tell_unlinked(const std::string& steam_name) {
	open();
	active_pane = settings_pane::ACCOUNT;

	const auto unlinked = steam_name.empty() ? std::string(augs::localization::tr("account.unlinked", "Your key was unlinked from its Steam account.")) : augs::localization::tr("account.unlinked_from", "Your key was unlinked from the Steam account:\n    ") + steam_name;

	account_message =
		unlinked + "\n\n"
		+ augs::localization::tr("account.progress_local", "Your progress now counts towards your ") + identity_key::account_kind_name_lowercase() + ".\n"
		+ augs::localization::tr("account.relink_hint", "To link it again: Link with Steam.")
	;
}

void settings_gui_state::perform_import_modal(
	config_json_table& config,
	config_json_table& last_saved_config,
	const config_json_table& canon_config_with_confd,
	const augs::path_type& config_path_for_saving
) {
	using namespace augs::imgui;

	/*
		The import itself is done (a green check right away); the answer of hypersomnia.io, whether the key is linked,
		comes in place - [OK] waits for it, so the player confirms where progress goes.
	*/

	if (!import_modal_open) {
		return;
	}

	::center_next_modal();

	/*
		At least as wide as its title - a short result (augs::localization::tr("account.key_restored", "Key restored")) would cut it.
	*/

	ImGui::SetNextWindowSizeConstraints(ImVec2(ImGui::CalcTextSize("Restore from private key").x + ImGui::GetStyle().WindowPadding.x * 2 + 40, 0), ImVec2(FLT_MAX, FLT_MAX));
	ImGui::OpenPopup(augs::localization::tr("account.restore_modal", "Restore from private key##Modal"));

	if (!ImGui::BeginPopupModal(augs::localization::tr("account.restore_modal", "Restore from private key##Modal"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
		return;
	}

	const auto check = identity != nullptr ? identity->get_link_check() : identity_session::link_check_state::FAILED;
	const auto& profile = identity != nullptr ? identity->get_link_check_profile() : identity_session::account_profile();
	using L = identity_session::link_check_state;

	checkmark_line(augs::localization::tr("account.key_restored", "Key restored"), green);

	auto welcome_back = [&](const std::string& name, const bool avatar_shown) {
		if (name.empty()) {
			return;
		}

		ImGui::Separator();
		text(augs::localization::tr("settings.welcome_back", "Welcome back,"));
		::link_avatar_and_name(name, avatar_shown, augs::imgui_atlas_type::AVATAR_PREVIEW);
	};

	bool may_close = false;

	if (check == L::PENDING) {
		spinner_line(augs::localization::tr("account.fetching", "Fetching account data from hypersomnia.io..."), white);
	}
	else if (check == L::LINKED) {
		/*
			The player's own key restored - its Steam account is theirs, nothing to ask.
		*/

		if (!import_profile_applied) {
			import_profile_applied = true;
			account_profile_wanted = true;

			if (identity != nullptr) {
				identity->confirm_link();
			}
		}

		checkmark_line(augs::localization::tr("account.linked_steam", "Linked to your Steam account"), green);
		welcome_back(profile.name, account_avatar_previewed);
		may_close = true;
	}
	else if (check == L::NOT_LINKED) {
		/*
			The nickname and avatar the key last played with, written to the config once - only here, on import.
		*/

		if (!import_profile_applied) {
			import_profile_applied = true;

			/*
				Saved right away, without the other unsaved changes of the settings.
			*/

			if (apply_imported_profile(profile, config, last_saved_config)) {
				last_saved_config.save_patch(canon_config_with_confd, config_path_for_saving, true);
			}

			if (identity != nullptr) {
				identity->imported_profile_applied();
			}
		}

		/*
			The avatar shown is the one just written for the key - with none, the old one would still be in the preview.
		*/

		welcome_back(profile.name, !profile.avatar.empty());
		may_close = true;
	}
	else {
		text_color(augs::localization::tr("settings.account_link_check_failed", "Couldn't check whether this key is linked to a Steam account."), orange);

		if (identity != nullptr && !identity->get_link_check_error().empty()) {
			text_color(identity->get_link_check_error(), orange);
		}
		text("\nProgress will count towards:\n");
		text("    " + identity_key::account_kind_name() + " (" + (identity != nullptr ? identity_key::short_form(identity->public_key()) : std::string()) + ")\n");

		if (augs::imgui::button("تلاش دوباره##ImportCheck") && identity != nullptr) {
			identity->start_link_check(identity_input.broker_url);
		}

		ImGui::SameLine();

		if (augs::imgui::button("ادامه بدون پیوند") && identity != nullptr) {
			identity->clear_link_check();
			identity->recheck_link_quietly();
			import_modal_open = false;
			ImGui::CloseCurrentPopup();
		}
	}

	if (check != L::FAILED) {
		ImGui::Separator();

		auto scope = maybe_disabled_cols({}, !may_close);

		if (augs::imgui::button("تأیید##Import", ImVec2(120, 0)) && may_close) {
			identity->clear_link_check();
			import_modal_open = false;
			ImGui::CloseCurrentPopup();
		}
	}

	ImGui::EndPopup();
}

/*
	Backup: only what reads or replaces the private key - backing it up, restoring one, starting a new account.
*/

void settings_gui_state::perform_account_manage_pane(augs::window& window) {
	using namespace augs::imgui;

	const auto key_path = KEYS_DIR / identity_key::file_name;
	const auto keys_dir = KEYS_DIR;

	const auto seed = current_account_seed();

	const auto public_key = current_public_key();

	/*
		Backups of several accounts told apart by the start of the key.
	*/

	const auto backup_file_name = public_key.has_value()
		? "hypersomnia-account-0x" + augs::bytes_to_hex(*public_key).substr(0, 8) + ".key"
		: std::string("hypersomnia-account.key")
	;

	::local_key_line(public_key);

#if !PLATFORM_WEB
	if (valid_and_is_ready(chosen_key_copy_path)) {
		if (const auto to = chosen_key_copy_path.get()) {
			/*
				The key the game plays with - not the file, which may be damaged.
			*/

			if (seed.has_value() && identity_key::save_copy(*to, *seed)) {
				account_message = augs::localization::tr("account.saved_copy", "Saved a copy of your private key:\n    ") + augs::string_windows_friendly(*to);
			}
			else {
				account_message = std::string(augs::localization::tr("account.save_copy_failed", "Could not save the copy.\n\nSee the logs."));
			}

			reveal_private_key_open = false;
		}
	}
#endif

	/*
		A key linked to Steam never has to leave this computer - every computer can link its own key.
		Copying, revealing, importing over or forgetting it only risks someone playing on the Steam account,
		so it is unlinked first.
	*/

	{
		const bool linked = is_key_linked();

		if (linked) {
			text(augs::localization::tr("settings.steam_backup", "Your progress is on your Steam account - nothing to back up.\nOn another computer, link it with Steam too.\nTo restore another key or start a new account, unlink first."));

			/*
				Linked meanwhile (e.g. in the browser): the modals below are no longer drawn - closed,
				or they would stay open unseen and block the rest.
			*/

			reveal_private_key_open = false;
			confirm_forget_key = false;
			import_to_confirm.reset();

#if PLATFORM_WEB
			if (::web_picked_file_length() >= 0) {
				auto discarded = std::string(static_cast<std::size_t>(::web_picked_file_length()) + 1, '\0');
				::web_take_picked_file(discarded.data(), static_cast<int>(discarded.size()));
			}
#else
			if (valid_and_is_ready(chosen_key_file)) {
				(void)chosen_key_file.get();
			}
#endif
			return;
		}
	}

	if (public_key.has_value()) {
		key_unreadable_since = -1.0;
	}
	else {
		/*
			Right after Forget the game makes the new key - a moment without one is not an error.
		*/

		const auto now = augs::steady_secs();

		if (key_unreadable_since < 0.0) {
			key_unreadable_since = now;
		}

		if (augs::exists(key_path) && (key_damaged || now - key_unreadable_since > 2.0)) {
#if WEB_ITCH
			text_color(augs::localization::tr("settings.key_damaged_browser", "Your account key in this browser is damaged.\nStart a new account."), red);
#elif PLATFORM_WEB
			text_color(augs::localization::tr("settings.key_restore_browser", "Your account key in this browser is damaged.\nRestore from your private key file, or start a new account."), red);
#else
			text_color(augs::localization::tr("settings.key_damaged_file", "Your account.key file is damaged.\nRestore from your private key file, put back a copy you backed up and start the game again,\nor start a new account (the damaged file is kept as a backup)."), red);

			if (augs::imgui::button(augs::localization::tr("settings.show_key_file", "Show key file in folder##Damaged"))) {
				window.reveal_in_explorer(key_path);
			}
#endif
		}
		else {
			text_disabled(augs::localization::tr("settings.creating_key", "Creating the key..."));
		}
	}

	auto import_now = [&](const augs::ed25519_seed_type& imported) {
		/*
			The key read anew only once the new one is saved - a failed save keeps the one in use (never a new one
			made for a file the failure left missing).
		*/

		if (identity_key::save_replacing(key_path, imported).has_value()) {
			key_file_changed = true;

			/*
				Asked right away whether the key is linked - the import modal waits for the answer.
			*/

			if (identity != nullptr) {
				identity->set_key(imported, keys_dir);
				identity->mark_imported();
				identity->start_link_check(identity_input.broker_url);
			}

			import_modal_open = true;
			import_profile_applied = false;
		}
		else {
			account_message = augs::localization::tr("account.save_key_failed", "Could not save the key - your previous key was kept.\n\nSee the logs.");
		}
	};

	/*
		The private key itself only behind its own button - with the warning, and its file to back up.
		First: the most common action, and a safe one.
	*/

	if (public_key.has_value() && ::colored_button("RevealThePrivateKey", { { augs::localization::tr("account.backup_button_prefix", "Back up "), white }, { augs::localization::tr("account.private_key", "private key"), orange }, { augs::localization::tr("account.ellipsis", "..."), white } })) {
		reveal_private_key_open = true;
	}

	ImGui::Separator();

	/*
		The key only ever as a file - backed up by copying the file (or downloading it on the web), restored by choosing it.
		Never through the clipboard: its history, a cloud sync or a paste into a chat would keep it.
	*/

	const bool import_clicked = [&]() {
#if WEB_ITCH
		/*
			Never on itch.io: every itch.io game reads the browser storage the key would go to.
		*/

		return false;
#else
		/*
			Not greyed during ranked - clicked, it says why it can not be done now, as the other buttons do.
		*/

		return ::colored_button("ImportPrivateKey", { { augs::localization::tr("account.restore_button_prefix", "Restore from "), white }, { augs::localization::tr("account.private_key", "private key"), orange }, { augs::localization::tr("account.file_suffix", " file..."), white } });
#endif
	}();

	const auto import_blocked = import_clicked ? account_change_blocked() : std::nullopt;

	if (import_blocked.has_value()) {
		account_message = *import_blocked;
	}
	else if (import_clicked) {
#if PLATFORM_WEB
		::web_pick_text_file();
#else
		if (!window.has_file_dialog()) {
			account_message = ::get_no_file_dialog_notice() + augs::localization::tr("account.manual_restore_hint", "\nTo restore by hand, put your key file in place of account.key\n(Back up private key - Show key file in folder) - the game notices it.");
		}
		else if (!chosen_key_file.valid()) {
			chosen_key_file = launch_async(
				[&window]() -> std::optional<std::string> {
					const std::vector<augs::window::file_dialog_filter> filters = { { "Key file", "*.key;*.txt;*.key.bak-*" }, { "All files", "*" } };

					if (const auto path = window.open_file_dialog(filters, augs::localization::tr("account.choose_key_file", "Choose your private key file"))) {
						try {
							/*
								A key file is under a hundred bytes - a large one is not it (and is not read whole).
							*/

							if (std::filesystem::file_size(*path) > 4096) {
								return std::string();
							}

							return augs::file_to_string(*path);
						}
						catch (...) {
							return std::string();
						}
					}

					return std::nullopt;
				}
			);
		}
#endif
	}

	const auto chosen_key_text = [&]() -> std::optional<std::string> {
#if PLATFORM_WEB
		if (const auto length = ::web_picked_file_length(); length >= 0) {
			auto text = std::string(static_cast<std::size_t>(length) + 1, '\0');
			::web_take_picked_file(text.data(), length + 1);
			text.resize(static_cast<std::size_t>(length));
			return text;
		}
#else
		if (valid_and_is_ready(chosen_key_file)) {
			return chosen_key_file.get();
		}
#endif
		return std::nullopt;
	}();

	if (chosen_key_text.has_value()) {
		if (const auto imported = identity_key::from_export_string(*chosen_key_text)) {
			if (seed.has_value() && *seed == *imported) {
				account_message = augs::localization::tr("account.already_key", "That is already your key.");
			}
			else if (seed.has_value()) {
				import_to_confirm = *imported;
			}
			else {
				import_now(*imported);
			}
		}
		else {
			account_message = augs::localization::tr("account.not_private_key", "That file is not a private key.\n\nA key file holds a line starting with hypersomnia-key-v1:");
		}
	}

	tooltip_on_hover(
		augs::localization::tr("account.restore_help", "Restore your account from its private key file -\none you backed up (Backup -> Back up private key).\n\nWhoever has this file plays as you, for good.\nTo play on several computers with Steam, link each of them instead -\nyou can unlink one later.")
	);

	/*
		Restoring switches the account - confirmed first, in case the wrong file was chosen.
	*/

	if (import_to_confirm.has_value() && public_key.has_value()) {
		::center_next_modal();
		ImGui::OpenPopup(augs::localization::tr("account.switch_modal", "Switch account?##Import"));

		if (ImGui::BeginPopupModal(augs::localization::tr("account.switch_modal", "Switch account?##Import"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
			text(augs::localization::tr("settings.switch_account", "Switch your account\n"));

			/*
				Both keys in one column.
			*/

			{
				const auto key_column = ImGui::GetCursorPosX() + ImGui::CalcTextSize("    from ").x;

				const auto new_public_key = *augs::ed25519_public_key(*import_to_confirm);

				text("    from");
				ImGui::SameLine(key_column);
				text(identity_key::short_form(*public_key));
				ImGui::SameLine();
				copy_icon_button("SwitchFrom", identity_key::full_form(*public_key));

				text("    to");
				ImGui::SameLine(key_column);
				text(identity_key::short_form(new_public_key) + "?");
				ImGui::SameLine();
				copy_icon_button("SwitchTo", identity_key::full_form(new_public_key));
			}

			text("\nOnly restore a key you backed up yourself -\nwhoever gave you a key can play as you.\n");

#if PLATFORM_WEB
			text(typesafe_sprintf(augs::localization::tr("account.keep_progress_download", "To keep the progress of %x, download its private key first."), identity_key::short_form(*public_key)));
#else
			text(augs::localization::tr("settings.backup_nearby", "The current key is kept as a backup file next to it."));
#endif

#if PLATFORM_WEB
			if (seed.has_value() && ::colored_button("DownloadBeforeSwitch", { { augs::localization::tr("account.download_current", "Download current "), white }, { augs::localization::tr("account.private_key", "private key"), orange } })) {
				::web_download_text(backup_file_name.c_str(), identity_key::to_export_string(*seed).c_str());
			}
#endif

			ImGui::Separator();

			if (augs::imgui::button("تغییر حساب", ImVec2(160, 0))) {
				const auto imported = *import_to_confirm;
				import_to_confirm.reset();
				ImGui::CloseCurrentPopup();

				/*
					A ranked match may have started while this was open.
				*/

				if (const auto reason = account_change_blocked()) {
					account_message = *reason;
				}
				else {
					import_now(imported);
				}
			}

			ImGui::SameLine();

			if (augs::imgui::button("لغو##Import", ImVec2(120, 0))) {
				import_to_confirm.reset();
				ImGui::CloseCurrentPopup();
			}

			ImGui::EndPopup();
		}
	}


	if (reveal_private_key_open && public_key.has_value()) {
		::center_next_modal();
		ImGui::OpenPopup(augs::localization::tr("account.backup_modal", "Back up your account##Modal"));

		if (ImGui::BeginPopupModal(augs::localization::tr("account.backup_modal", "Back up your account##Modal"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
			::colored_text({ { augs::localization::tr("account.whoever_has", "Whoever has your "), white }, { augs::localization::tr("account.private_key", "private key"), orange }, { augs::localization::tr("account.plays_as_you", " plays as you:"), white } });
			text_color(augs::localization::tr("settings.never_share", "NEVER share it!"), red);
			text("");

#if !PLATFORM_WEB
			text(augs::localization::tr("settings.private_key_file", "Your private key is the file account.key.\nCopy it somewhere safe (e.g. a USB stick) - with it you restore your account.\n"));

			const bool save_copy_clicked = ::colored_button("SaveKeyCopy", { { augs::localization::tr("account.save_copy", "Save a copy..."), white } });

			if (save_copy_clicked && !window.has_file_dialog()) {
				/*
					Said here, next to Show key file in folder - a message of its own would close this window.
				*/

				no_save_dialog_note = true;
			}
			else if (save_copy_clicked && !chosen_key_copy_path.valid()) {
				chosen_key_copy_path = launch_async(
					[&window]() -> std::optional<augs::path_type> {
						const std::vector<augs::window::file_dialog_filter> filters = { { "Key file", "*.key" } };

						/*
							Named as the game's own file - where to put it back is plain then.
						*/

						if (auto path = window.save_file_dialog(filters, augs::localization::tr("settings.save_copy_dialog", "Save a copy of your private key"), std::string(identity_key::file_name))) {
							return path;
						}

						return std::nullopt;
					}
				);
			}

			ImGui::SameLine();

			if (augs::imgui::button("نمایش فایل کلید در پوشه")) {
				window.reveal_in_explorer(augs::exists(key_path) ? key_path : keys_dir);
			}

			if (no_save_dialog_note) {
				text_color(::get_no_file_dialog_notice() + "\nCopy account.key yourself (Show key file in folder).", orange);
			}
#else
			(void)window;

			/*
				The browser has no folder to show - the key is saved as a file instead.
			*/

			if (::colored_button("DownloadPrivateKey", { { augs::localization::tr("account.download_prefix", "Download "), white }, { augs::localization::tr("account.private_key", "private key"), orange }, { augs::localization::tr("account.as_file", " as a file"), white } })) {
				::web_download_text(backup_file_name.c_str(), identity_key::to_export_string(*seed).c_str());
			}

			tooltip_on_hover(augs::localization::tr("account.backup_tip", "Keep the file somewhere safe - it lets you restore your account\n(Backup -> Restore from private key file)."));
#endif

			ImGui::Separator();

			if (augs::imgui::button("بستن##PrivateKey", ImVec2(120, 0))) {
				reveal_private_key_open = false;
				no_save_dialog_note = false;
				ImGui::CloseCurrentPopup();
			}

			ImGui::EndPopup();
		}
	}

	if (augs::exists(key_path)) {
		{
			const auto cols = ::danger_button_colors(rgba(200, 80, 0, 255));

			if (augs::imgui::button("ساخت حساب جدید...")) {
				if (const auto reason = account_change_blocked()) {
					account_message = *reason;
				}
				else {
					confirm_forget_key = true;
				}
			}
		}

	}

	if (confirm_forget_key) {
		::center_next_modal();
		ImGui::OpenPopup(augs::localization::tr("account.new_modal", "Start a new account?##Modal"));

		if (ImGui::BeginPopupModal(augs::localization::tr("account.new_modal", "Start a new account?##Modal"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
			text(augs::localization::tr("settings.new_account_confirm", "Start a new account in place of this one?\n"));

			if (public_key.has_value()) {
				text("    " + identity_key::short_form(*public_key));
				ImGui::SameLine();
				copy_icon_button("ForgetKey", identity_key::full_form(*public_key));
			}

			text("");

#if PLATFORM_WEB
			if (public_key.has_value()) {
				text(typesafe_sprintf(augs::localization::tr("account.keep_progress_download", "To keep the progress of %x, download its private key first."), identity_key::short_form(*public_key)));
			}
#else
			::colored_text({ { augs::localization::tr("account.old_prefix", "The old "), white }, { augs::localization::tr("account.private_key", "private key"), orange }, { augs::localization::tr("account.backup_suffix", " file is kept next to the new one as a backup -"), white } });
			text(augs::localization::tr("settings.delete_old_key", "delete it yourself to remove it for good."));
#endif

#if PLATFORM_WEB
			if (seed.has_value() && ::colored_button("DownloadBeforeForget", { { augs::localization::tr("account.download_current", "Download current "), white }, { augs::localization::tr("account.private_key", "private key"), orange } })) {
				::web_download_text(backup_file_name.c_str(), identity_key::to_export_string(*seed).c_str());
			}
#endif

			ImGui::Separator();

			{
				const auto cols = ::danger_button_colors(rgba(200, 40, 0, 255));

				const bool clicked = augs::imgui::button("ساخت حساب جدید");

				/*
					A ranked match may have started while this was open.
				*/

				if (const auto reason = clicked ? account_change_blocked() : std::nullopt) {
					account_message = *reason;
					confirm_forget_key = false;
					ImGui::CloseCurrentPopup();
				}
				else if (clicked) {
					key_file_changed = true;
					key_unreadable_since = -1.0;

					if (const auto backup = identity_key::forget(key_path)) {
#if PLATFORM_WEB
						(void)backup;
						account_message = std::string(augs::localization::tr("account.new_immediately", "A new account is made right away."));
#else
						/*
							Only the file's name - the whole path does not fit; it is next to account.key (Show key file in folder).
						*/

						account_message = typesafe_sprintf(
							augs::localization::tr("account.new_backup_file", "A new account is made right away.\n\nThe old key is kept next to account.key as:\n    %x"),
							augs::string_windows_friendly(backup->filename())
						);
#endif
					}
					else {
						account_message = augs::localization::tr("account.new_failed", "Could not start a new account.\n\nSee the logs.");
					}

					confirm_forget_key = false;
					ImGui::CloseCurrentPopup();
				}
			}

			ImGui::SameLine();

			if (augs::imgui::button("لغو##Forget", ImVec2(120, 0))) {
				confirm_forget_key = false;
				ImGui::CloseCurrentPopup();
			}

			ImGui::EndPopup();
		}
	}
}

/*
	Link with Steam: the status, [Link to your Steam account] running the whole flow in one modal, and [Unlink...].
*/

void settings_gui_state::perform_account_link_pane(const std::string& website_url) {
	using namespace augs::imgui;
	using F = link_flow_type;
	using L = identity_session::link_check_state;

	const auto seed = current_account_seed();

	const auto public_key = current_public_key();

	const bool has_key = seed.has_value() && public_key.has_value();
	const auto now = augs::steady_secs();
	const bool linked = is_key_linked();
	const auto steam_name = identity != nullptr ? identity->get_profile().name : std::string();
	const auto steam_account = identity != nullptr && identity->get_cert().has_value() ? identity->get_cert()->account : std::string();

	/*
		All through GET requests without redirects, as the web build can only make those.
	*/

	auto get_from_website = [&](const std::string& location) {
		return augs::async_get(website_url, location, {}, nullptr, false);
	};

	auto finish = [&](const bool succeeded, const std::string& message) {
		link_flow = F::DONE;
		link_flow_succeeded = succeeded;
		link_flow_message = message;

		if (succeeded) {
			account_profile_wanted = true;
		}
	};

	/*
		Linked: asked whether that Steam account is the player's - its avatar and name as the broker has them.
	*/

	auto ask_to_confirm = [&](const bool found_elsewhere) {
		link_has_avatar = upload_link_avatar(identity->get_link_check_profile().avatar);
		linked_name = identity->get_link_check_profile().name;
		linked_account = identity->get_account_to_confirm();
		link_found_elsewhere = found_elsewhere;
		link_confirm_error.clear();
		link_flow = F::CONFIRM;
	};

	/*
		Asked at the start (ask_whether_link_is_theirs) - the account as this session has it.
	*/

	if (std::exchange(link_confirm_profile_wanted, false) && identity != nullptr) {
		link_has_avatar = upload_link_avatar(identity->get_profile_to_confirm().avatar);
		linked_name = identity->get_profile_to_confirm().name;
		linked_account = identity->get_account_to_confirm();
	}

	/*
		A random state only this game knows - the page in the browser is signed in through Steam anew for it.
	*/

	auto make_browser_state = []() -> std::optional<std::string> {
		auto state_bytes = std::array<uint8_t, 16>();

		if (!augs::secure_random_bytes(state_bytes.data(), state_bytes.size())) {
			return std::nullopt;
		}

		return augs::bytes_to_hex(state_bytes);
	};

	/*
		Unlinking is one request signed by the key, answered at once - no browser.
	*/

	auto start_unlink = [&]() {
		const auto unix_time = static_cast<int64_t>(augs::date_time::secs_since_epoch());
		const auto signature = has_key ? augs::ed25519_sign(*seed, identity_key::unlink_message(unix_time)) : std::nullopt;

		if (!signature.has_value()) {
			unlink_succeeded = false;
			unlink_result = std::string(augs::localization::tr("account.unlink_sign_failed", "Couldn't sign the unlink with your key.\n\nSee the logs."));
			return;
		}

		unlink_request = get_from_website(typesafe_sprintf(
			"/link_key/unlink?t=%x&key=%x&sig=%x",
			unix_time,
			augs::bytes_to_hex(*public_key),
			augs::bytes_to_hex(*signature)
		));
	};

	::local_key_line(public_key);

	/*
		The status.
	*/

	if (linked) {
		checkmark_line(augs::localization::tr("account.linked_status", "This key is linked to your Steam account") + (steam_name.empty() ? std::string(".") : ": " + steam_name + "."), green);

		/*
			Linked, but not signed in right now - progress goes to the local key until it is.
		*/

		if (identity != nullptr && identity->sign_in_failed(identity_input, now)) {
			text_color(augs::localization::tr("settings.steam_signin_error", "Couldn't sign in to Steam - until then, progress counts towards your ") + identity_key::account_kind_name_lowercase() + ".", orange);
			ImGui::SameLine();

			if (augs::imgui::button("تلاش دوباره##LinkPaneSignIn")) {
				sign_in_retry_wanted = true;
			}
		}
		else {
			text_disabled(augs::localization::tr("settings.steam_progress", "All progress counts towards this Steam account."));
		}

		if (!unlinking() && has_key && augs::imgui::button("قطع پیوند با استیم...")) {
			/*
				Not during a ranked match: its rejoin is on the Steam account.
			*/

			if (const auto reason = account_change_blocked()) {
				account_message = *reason;
			}
			else {
				confirm_unlink = true;
				link_has_avatar = identity != nullptr && upload_link_avatar(identity->get_profile().avatar);
			}
		}
	}
	else {
		if (augs::imgui::button("پیوند به استیم...")) {
			if (const auto reason = account_change_blocked()) {
				account_message = *reason;
			}
			else if (has_key && identity != nullptr) {
				identity->start_link_check(identity_input.broker_url);
				link_flow = F::CHECKING_BEFORE;
				link_has_avatar = false;
				link_flow_message.clear();
			}
			else {
				account_message = augs::localization::tr("account.no_key_to_link", "There is no key to link yet.");
			}
		}

		text_disabled(augs::localization::tr("settings.link_note", "Once linked, progress counts towards the Steam account.\nThis key's progress so far stays with the key."));
	}

	/*
		The sign-in through Steam in the browser, with a random state only this game knows, signed with the key once, and
		the device (kept for the account's /profile). Confirmed there, the key is linked - the game sees it in its /cert.
		"Open it again" opens the same page.
	*/

	auto open_steam_sign_in = [&]() {
		augs::open_url(steam_link_url_cached);
	};

	auto start_steam_sign_in = [&]() {
		steam_link_state = make_browser_state().value_or(std::string());
		link_checked_at = augs::steady_secs();

		steam_link_time = static_cast<int64_t>(augs::date_time::secs_since_epoch());

		const auto signature =
			has_key && !steam_link_state.empty() ?
			augs::ed25519_sign(*seed, identity_key::link_message(steam_link_state, steam_link_time)) :
			std::nullopt
		;

		if (!signature.has_value()) {
			finish(false, augs::localization::tr("account.link_sign_failed", "Couldn't sign the link with your key.\n\nSee the logs."));
			return;
		}

		steam_link_url_cached = typesafe_sprintf(
			"%x/link_key/start?state=%x&t=%x&key=%x&sig=%x%x",
			website_url,
			steam_link_state,
			steam_link_time,
			augs::bytes_to_hex(*public_key),
			augs::bytes_to_hex(*signature),
			identity != nullptr ? identity->device_query() : std::string()
		);

		open_steam_sign_in();
	};

	/*
		The answers.
	*/

	if (identity != nullptr && link_flow == F::CHECKING_BEFORE) {
		const auto check = identity->get_link_check();

		if (check == L::LINKED) {
			/*
				Linked before this click - here, or by someone else.
			*/

			ask_to_confirm(true);
			identity->clear_link_check();
		}
		else if (check == L::NOT_LINKED) {
			identity->clear_link_check();

			link_flow = F::NEEDS_STEAM_SIGN_IN;
			start_steam_sign_in();
		}
		else if (check == L::FAILED) {
			identity->clear_link_check();

			if (const auto& refusal = identity->get_link_check_error(); !refusal.empty()) {
				finish(false, refusal);
			}
			else {
				finish(false, typesafe_sprintf(augs::localization::tr("account.broker_unreachable", "Couldn't reach %x.\n\nTry again later."), identity_input.broker_url));
			}
		}
		else if (check == L::NONE) {
			/*
				The check was dropped on the way (e.g. the key changed) - never a modal waiting forever.
			*/

			finish(false, augs::localization::tr("account.check_interrupted", "The check was interrupted. Try again."));
		}
	}

	/*
		While the browser is out: the cert asked every 3 s - a cert for the Steam account is the link done. A refusal
		on the page (another account's key, too many keys) is told there only; a banned account is told here too.
		The page is good for 3 minutes (see link_key.js) - then the wait ends.
	*/

	if (identity != nullptr && link_flow == F::NEEDS_STEAM_SIGN_IN && !steam_link_state.empty()) {
		const auto check = identity->get_link_check();
		const auto page_age = static_cast<int64_t>(augs::date_time::secs_since_epoch()) - steam_link_time;

		if (check == L::LINKED) {
			ask_to_confirm(false);
			identity->clear_link_check();
			steam_link_state.clear();
		}
		else if (check == L::FAILED && !identity->get_link_check_error().empty()) {
			const auto refusal = identity->get_link_check_error();
			identity->clear_link_check();
			steam_link_state.clear();
			finish(false, refusal);
		}
		else if (page_age > identity_key::link_page_lifetime_secs) {
			/*
				Its last moments may have been confirmed while this tab or window slept - found quietly then.
			*/

			identity->clear_link_check();
			identity->recheck_link_quietly();
			steam_link_state.clear();
			finish(false, augs::localization::tr("account.page_expired", "The page in the browser is too old now. Try again."));
		}
		else if (check != L::PENDING && now - link_checked_at >= 3.0) {
			/*
				Not linked yet, or no answer this time - asked again.
			*/

			identity->clear_link_check();
			link_checked_at = now;
			identity->start_link_check(identity_input.broker_url);
		}
	}

	/*
		The unlink's answer: {"unlinked": true} or {"error"}.
	*/

	if (augs::is_ready(unlink_request)) {
		const auto response = augs::get_once(unlink_request);

		const auto error = [&]() -> std::string {
			try {
				const auto doc = augs::json_document_from(response.body);

				if (response.status == 200 && doc.IsObject() && doc.HasMember("unlinked")) {
					return std::string();
				}

				if (doc.IsObject() && doc.HasMember("error") && doc["error"].IsString()) {
					return doc["error"].GetString();
				}
			}
			catch (...) {
				LOG("Unreadable answer for the unlink: %x", response.body);
			}

			return typesafe_sprintf(augs::localization::tr("account.website_unreachable", "Couldn't reach %x.\n\nTry again later."), website_url);
		}();

		if (error.empty()) {
			unlink_succeeded = true;
			unlink_result = std::string(augs::localization::tr("account.unlinked_done", "Unlinked"));

			if (identity != nullptr) {
				identity->on_unlinked();
			}
		}
		else {
			unlink_succeeded = false;
			unlink_result = typesafe_sprintf(augs::localization::tr("account.unlink_failed", "Unlinking failed:\n%x"), error);
		}

		/*
			Cancelled in the question whether the account is theirs.
		*/

		if (link_flow == F::CONFIRM_UNLINKING) {
			link_flow = error.empty() ? F::DECLINED : F::CONFIRM;
			link_confirm_error = error.empty() ? std::string() : typesafe_sprintf(augs::localization::tr("account.unlinking_failed", "Unlinking failed: %x"), error.substr(0, error.find('\n')));
			unlink_result.reset();
		}
	}

	/*
		The whole linking in one modal.
	*/

	if (link_flow != F::IDLE) {
		::center_next_modal();
		ImGui::OpenPopup(augs::localization::tr("account.link_modal", "Link to your Steam account##Modal"));

		if (ImGui::BeginPopupModal(augs::localization::tr("account.link_modal", "Link to your Steam account##Modal"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
			auto close = [&]() {
				const bool page_was_open = link_flow == F::NEEDS_STEAM_SIGN_IN;

				link_flow = F::IDLE;
				link_flow_message.clear();

				steam_link_state.clear();

				if (identity != nullptr) {
					identity->clear_link_check();

					/*
						Cancelled with the page still open in the browser - confirmed there later, it is found quietly
						in a while (and at every start).
					*/

					if (page_was_open) {
						identity->recheck_link_quietly();
					}
				}

				ImGui::CloseCurrentPopup();
			};

			if (link_flow == F::CHECKING_BEFORE) {
				spinner_line(augs::localization::tr("account.checking_website", "Checking with hypersomnia.io..."), white);
				ImGui::Separator();

				if (augs::imgui::button("لغو##LinkChecking", ImVec2(120, 0))) {
					close();
				}
			}
			else if (link_flow == F::NEEDS_STEAM_SIGN_IN) {
#if PLATFORM_WEB
				/*
					The tab opens a moment after the click, once hypersomnia.io answered - a browser may block it then.
				*/

				/*
					Its address is never shown - whoever sees it could confirm it with their own Steam account.
				*/

				if (::web_tab_was_blocked() != 0) {
					text_color(augs::localization::tr("settings.browser_blocked", "The browser blocked the new tab - click Open it again,\nor copy the page's address and open it yourself:"), orange);
					ImGui::SameLine();
					copy_icon_button("LinkUrl", steam_link_url_cached);
				}
				else {
					spinner_line(augs::localization::tr("account.continue_new_tab", "Continue in the new tab: sign in with Steam, then click Link."), white);
				}
#else
				spinner_line(augs::localization::tr("account.continue_browser", "Continue in your browser: sign in with Steam, then click Link."), white);
#endif
				text_disabled(augs::localization::tr("settings.continues", "The game continues by itself."));

				ImGui::Separator();

				if (augs::imgui::button("بازکردن دوباره##LinkFlow")) {
					open_steam_sign_in();
				}

				ImGui::SameLine();

				if (augs::imgui::button("لغو##LinkFlow", ImVec2(120, 0))) {
#if PLATFORM_WEB
					web_forget_blocked_tab();
#endif
					close();
				}
			}
			else if (
				link_flow == F::CONFIRM
				|| link_flow == F::CONFIRM_UNLINKING
				|| link_flow == F::DECLINED
				|| (link_flow == F::DONE && link_flow_succeeded)
			) {
				/*
					The question whether the Steam account is theirs, the unlink on Cancel, and both results in one
					layout: a line above the avatar and the name, two lines below, the buttons - only the texts change,
					never the modal's size, and the modal never closes in between.
				*/

				const auto question = std::string(
					link_found_elsewhere ?
					augs::localization::tr("account.question_existing", "This key is linked to a Steam account - is it yours?") :
					augs::localization::tr("account.question_link", "Link to this Steam account?")
				);

				const auto check_profile = std::string(augs::localization::tr("account.open_profile", "Open this Steam profile to make sure!"));
				const auto if_yours = std::string(augs::localization::tr("account.profile_hint", "If it's yours, it says \"Edit Profile\"."));
				const auto counts_there = std::string(augs::localization::tr("account.progress_steam", "Progress now counts towards your Steam account."));
				const auto counts_here = typesafe_sprintf(augs::localization::tr("account.progress_local_again", "Progress counts towards your %x again."), identity_key::account_kind_name_lowercase());

				{
					auto widest = 0.0f;

					for (const auto& line : { question, check_profile, if_yours, counts_there, counts_here, link_flow_message }) {
						widest = std::max(widest, ImGui::CalcTextSize(line.c_str()).x + ImGui::GetTextLineHeight() * 2);
					}

					ImGui::Dummy(ImVec2(widest, 0));
				}

				const bool confirming = link_flow == F::CONFIRM || link_flow == F::CONFIRM_UNLINKING;

				if (link_flow == F::CONFIRM) {
					text(question);
				}
				else if (link_flow == F::CONFIRM_UNLINKING) {
					spinner_line(augs::localization::tr("account.unlinking", "Unlinking..."), white);
				}
				else if (link_flow == F::DECLINED) {
					checkmark_line(augs::localization::tr("account.unlinked_done", "Unlinked"), green);
				}
				else {
					checkmark_line(augs::localization::tr("account.linked_done", "Successfully linked"), green);
				}

				/*
					No name known (hypersomnia.io could not ask Steam): the account's id.
				*/

				const auto shown_linked_name =
					linked_name.empty() ?
					"Steam ID " + linked_account.substr(linked_account.rfind('_') + 1) :
					linked_name
				;

				::link_avatar_and_name(shown_linked_name, link_has_avatar);

				if (confirming) {
					if (external_link("LinkCheckProfile", check_profile, ::steam_profile_url(linked_account), ImGui::GetColorU32(ImGuiCol_Text))) {
						augs::open_url(::steam_profile_url(linked_account));
					}

					if (!link_confirm_error.empty()) {
						text_color(link_confirm_error, orange);
					}
					else {
						text_disabled(if_yours);
					}
				}
				else if (link_flow == F::DECLINED) {
					text(counts_here);
					text(" ");
				}
				else {
					text(link_flow_message);

					text(" ");
				}

				ImGui::Separator();

				if (confirming) {
					{
						auto scope = maybe_disabled_cols(link_flow == F::CONFIRM_UNLINKING);

						if (augs::imgui::button("پیوند##LinkConfirm", ImVec2(120, 0)) && link_flow == F::CONFIRM) {
							if (identity != nullptr) {
								identity->confirm_link();
							}

							finish(true, counts_there);
						}
					}

					ImGui::SameLine();

					{
						auto scope = maybe_disabled_cols(link_flow == F::CONFIRM_UNLINKING);

						if (augs::imgui::button("لغو##LinkConfirm", ImVec2(120, 0)) && link_flow == F::CONFIRM) {
							if (const auto reason = account_change_blocked()) {
								link_confirm_error = *reason;
							}
							else {
								link_flow = F::CONFIRM_UNLINKING;
								link_confirm_error.clear();
								start_unlink();

								if (!unlinking()) {
									link_flow = F::CONFIRM;
									link_confirm_error = augs::localization::tr("account.unlink_retry", "Unlinking failed - try again.");
									unlink_result.reset();
								}
							}
						}
					}

					/*
						Unlinking failed (no connection, a clock far off): the question may wait - the key plays as
						itself this run and is asked again at the next start. Never stuck with Link as the only way out.
					*/

					if (!link_confirm_error.empty() && link_flow == F::CONFIRM) {
						ImGui::SameLine();

						if (augs::imgui::button("فعلاً نه##LinkConfirm", ImVec2(120, 0))) {
							if (identity != nullptr) {
								identity->drop_unconfirmed_link();
							}

							close();
						}
					}
				}
				else if (augs::imgui::button("تأیید##LinkFlow", ImVec2(120, 0))) {
					close();
				}
			}
			else if (link_flow == F::DONE) {
				text_color(link_flow_message, orange);

				ImGui::Separator();

				if (augs::imgui::button("تأیید##LinkFlow", ImVec2(120, 0))) {
					close();
				}

			}

			ImGui::EndPopup();
		}
	}

	if (confirm_unlink) {
		::center_next_modal();
		ImGui::OpenPopup(augs::localization::tr("account.unlink_modal", "Unlink?##Modal"));

		if (ImGui::BeginPopupModal(augs::localization::tr("account.unlink_modal", "Unlink?##Modal"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
			/*
				The question, then augs::localization::tr("account.unlinking", "Unlinking...") and the result in its place - the avatar and the rest stay where they are.
			*/

			const auto shown_name = unlinked_name.empty() ? (steam_name.empty() ? steam_account : steam_name) : unlinked_name;
			const auto key_counts_line = typesafe_sprintf(
				augs::localization::tr("account.progress_key_again", "\nProgress will count towards your %x (%x) again."),
				identity_key::account_kind_name_lowercase(),
				has_key ? identity_key::short_form(*public_key) : std::string()
			);

			auto close_unlink = [&]() {
				confirm_unlink = false;
				unlink_request.reset();
				unlink_result.reset();
				unlinked_name.clear();
				ImGui::CloseCurrentPopup();
			};

			if (unlink_result.has_value() && !unlink_succeeded) {
				text_color(*unlink_result, orange);
				ImGui::Separator();

				if (augs::imgui::button("تأیید##Unlink", ImVec2(120, 0))) {
					close_unlink();
				}
			}
			else if (unlinking()) {
				spinner_line(augs::localization::tr("account.unlinking", "Unlinking..."), white);
				::link_avatar_and_name(shown_name, link_has_avatar);
			}
			else if (unlink_result.has_value()) {
				checkmark_line(*unlink_result, green);
				::link_avatar_and_name(shown_name, link_has_avatar);

				text(typesafe_sprintf(augs::localization::tr("account.progress_key_now", "\nProgress now counts towards your %x (%x)."), identity_key::account_kind_name_lowercase(), has_key ? identity_key::short_form(*public_key) : std::string()));

				ImGui::Separator();

				if (augs::imgui::button("تأیید##Unlink", ImVec2(120, 0))) {
					close_unlink();
				}
			}
			else {
				text(augs::localization::tr("settings.unlink_confirm", "Unlink this game from your Steam account?"));
				::link_avatar_and_name(shown_name, link_has_avatar);
				text(key_counts_line);

				ImGui::Separator();

				{
					const auto cols = ::danger_button_colors(rgba(200, 40, 0, 255));

					if (augs::imgui::button("قطع پیوند", ImVec2(120, 0))) {
						/*
							The name stays as it was asked about - the linked account is gone a moment later.
						*/

						if (const auto reason = account_change_blocked()) {
							/*
								A ranked match may have started while this was open.
							*/

							account_message = *reason;
							close_unlink();
						}
						else {
							unlinked_name = shown_name;
							start_unlink();
						}
					}
				}

				ImGui::SameLine();

				if (augs::imgui::button("لغو##Unlink", ImVec2(120, 0))) {
#if PLATFORM_WEB
					web_forget_blocked_tab();
#endif
					close_unlink();
				}
			}

			ImGui::EndPopup();
		}
	}
}
#endif

void settings_gui_state::perform(
	augs::window& window,
	const augs::audio_context& audio,
	const augs::path_type& config_path_for_saving,
	const config_json_table& canon_config,
	const config_json_table& canon_config_with_confd,
	config_json_table& config,
	config_json_table& last_saved_config,
	vec2i screen_size
) {
	(void)window;

#if BUILD_NATIVE_SOCKETS
	stun_manager.perform();
#endif

	auto for_each_input_map = [&](auto callback) {
		callback(config.app_controls);
		callback(config.game_controls);
		callback(config.general_gui_controls);
		callback(config.inventory_gui_controls);
	};

	if (already_bound_popup) {
		const auto buttons = std::vector<simple_popup::button> {
			{
				"Reassign",
				rgba(200, 80, 0, 255),
				rgba(25, 20, 0, 255),
			},

			{
				"لغو",
				rgba::zero,
				rgba::zero,
			}
		};

		if (const auto result = already_bound_popup->perform(buttons)) {
			if (result == 1) {
				for_each_input_map([&](auto& m) {
					m.erase(*reassignment_request.captured);
				});

				hijacking = reassignment_request;
				reassignment_request = {};
			}

			already_bound_popup = std::nullopt;
		}
	}

	using namespace augs::imgui;

	centered_size_mult = vec2::square(0.65f);

	/*
		A damaged account.key: Backup in a modal over everything - restore the key, start a new account or quit -
		the only thing to do until the key reads. Then the Account settings show how it went (e.g. the restored key).
	*/

#if !WEB_CRAZYGAMES
	/*
		Not on CrazyGames: its account is the token's - a damaged key is replaced by a new one right away (work.cpp).
	*/

	if (key_damaged) {
		was_key_damaged = true;

		::center_next_modal();
		ImGui::OpenPopup(augs::localization::tr("account.damaged_title", "Your account key is damaged##Modal"));

		if (ImGui::BeginPopupModal(augs::localization::tr("account.damaged_title", "Your account key is damaged##Modal"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
			perform_account_manage_pane(window);

			/*
				What went wrong (a file that is no key, a save that failed, the game open in another tab) - here, as no
				other modal can open over this one.
			*/

			if (account_message.has_value()) {
				ImGui::Separator();
				text_color(*account_message, orange);

				if (augs::imgui::button("تأیید##DamagedMessage")) {
					account_message.reset();
				}
			}

#if !PLATFORM_WEB
			ImGui::Separator();

			if (augs::imgui::button("خروج از بازی##Damaged")) {
				quit_requested = true;
			}
#endif

			ImGui::EndPopup();
		}

		return;
	}

	if (std::exchange(was_key_damaged, false)) {
		open();
		active_pane = settings_pane::ACCOUNT;
		active_account_pane = account_settings_pane::BACKUP;
	}
#endif

	auto settings = make_scoped_window(ImGuiWindowFlags_NoDocking);

	if (!settings) {
		return;
	}

	{
		auto child = scoped_child("settings view", ImVec2(0, -(ImGui::GetFrameHeightWithSpacing() + 4)));
		auto width = scoped_item_width(ImGui::GetWindowWidth() * 0.35f);

		int field_id = 0;

		do_pretty_tabs(active_pane, [](const settings_pane pane) -> std::optional<std::string> {
			return persian_settings_tab_name(format_enum(pane));
		});

		auto revert = make_revert_button_lambda(config, last_saved_config);

		auto revertable_checkbox = [&](auto l, auto& f, auto&&... args) {
			bool result = checkbox(l, f, std::forward<decltype(args)>(args)...);
			bool rresult = revert(f);

			return result || rresult;
		};

		auto revertable_slider = [&](auto l, auto& f, auto&&... args) {
			bool result = slider(l, f, std::forward<decltype(args)>(args)...);
			bool rresult = revert(f);
			return result || rresult;
		};

		auto revertable_drag_rect_bounded_vec2i = [&](auto l, auto& f, auto&&... args) {
			drag_rect_bounded_vec2i(l, f, std::forward<decltype(args)>(args)...);
			revert(f);
		};
		(void)revertable_drag_rect_bounded_vec2i;

		auto revertable_drag = [&](auto l, auto& f, auto&&... args) {
			drag(l, f, std::forward<decltype(args)>(args)...);
			revert(f);
		};
		(void)revertable_drag;

		auto revertable_drag_vec2 = [&](auto l, auto& f, auto&&... args) {
			drag_vec2(l, f, std::forward<decltype(args)>(args)...);
			revert(f);
		};

		auto revertable_color_edit = [&](auto l, auto& f, auto&&... args) {
			color_edit(l, f, std::forward<decltype(args)>(args)...);
			revert(f);
		};

		auto revertable_enum = [&](auto l, auto& f, auto&&... args) {
			enum_combo(l, f, std::forward<decltype(args)>(args)...);
			revert(f);
		};

		auto revertable_enum_rev = [&](auto l, auto& f, auto&&... args) {
			text(l);
			ImGui::SameLine();

			auto scope = scoped_item_width(150);
			enum_combo(std::string("###") + l, f, std::forward<decltype(args)>(args)...);
			revert(f);
		};

		auto revertable_enum_radio = [&](auto l, auto& f, auto&&... args) {
			std::string ss = l;
			cut_trailing(ss, "#0123456789");
			text(ss);

			auto scope = scoped_indent();

			enum_radio(f, std::forward<decltype(args)>(args)...);
			//revert(f);
		};

		auto revertable_input_text = [&](auto l, auto& f, auto&&... args) {
			input_text(l, f, std::forward<decltype(args)>(args)...);
			revert(f);
		};

		auto do_lag_simulator = [&](auto& sim) {
			//#if !IS_PRODUCTION_BUILD
			revertable_checkbox(augs::localization::tr("settings.lag_simulator", "Enable lag simulator"), sim.is_enabled);

			if (sim.is_enabled) {
				auto& scope_cfg = sim.value;
				auto indent = scoped_indent();

				revertable_slider(SCOPE_CFG_NVP(latency_ms), 0.f, 200.f);
				revertable_slider(SCOPE_CFG_NVP(jitter_ms), 0.f, 100.f);
				revertable_slider(SCOPE_CFG_NVP(loss_percent), 0.f, 100.f);
				revertable_slider(SCOPE_CFG_NVP(duplicates_percent), 0.f, 99.f);
			}

			//#else
			// text_disabled("The network simulation is always disabled in production builds.");
			(void)sim;
			//#endif
		};

		auto do_server_settings = [&]() {
			/*
				The key players' games know this host's servers by (server.key) - read once, made if there is none yet
				or it can not be read (see server_key::obtain).
			*/

			if (!server_public_key_read) {
				server_public_key_read = true;

				try {
					server_public_key = augs::ed25519_public_key(server_key::obtain(server_key::path()));
				}
				catch (const std::exception& err) {
					LOG("Could not show the server key: %x", err.what());
				}
			}

			if (server_public_key.has_value()) {
				text(augs::localization::tr("settings.server_public_key", "Server public key:"));
				ImGui::SameLine();
				text(identity_key::short_form(*server_public_key));
				ImGui::SameLine();
				copy_icon_button("ServerKey", identity_key::full_form(*server_public_key));
				tooltip_on_hover(typesafe_sprintf(augs::localization::tr("settings.key_scheme_help", "An %x key - separate from your player account."), std::string(augs::key_scheme_name)));
				ImGui::Separator();
			}

			do_pretty_tabs(active_server_pane, [](const server_settings_pane p) { return persian_settings_tab_name(format_enum(p)); });

			auto do_section = [&](const server_vars_section section) {
				::do_server_vars_section(config.server, last_saved_config.server, section);
			};

			switch (active_server_pane) {
				case server_settings_pane::GAME: {
					text_disabled(augs::localization::tr("settings.key_note", "Used when hosting a server."));

					do_section(server_vars_section::ARENA);

					text_disabled("\n");

					do_section(server_vars_section::GAMEPLAY);
					break;
				}
				case server_settings_pane::MAP_CYCLE: {
					do_section(server_vars_section::MAP_CYCLE);
					break;
				}
				case server_settings_pane::SERVER_LIST: {
					do_section(server_vars_section::SERVER_LIST);
					break;
				}
				case server_settings_pane::NETWORK: {
					do_section(server_vars_section::NETWORK);
					break;
				}
				case server_settings_pane::TIME_LIMITS: {
					do_section(server_vars_section::TIME_LIMITS);
					break;
				}
				case server_settings_pane::RANKED: {
					do_section(server_vars_section::RANKED);
					break;
				}
				case server_settings_pane::PASSWORDS: {
					auto& scope_cfg = config.server_private;

					{
						thread_local bool show = false;
						const auto flags = show ? 0 : ImGuiInputTextFlags_Password;

						input_text(SCOPE_CFG_NVP(server_password), flags); ImGui::SameLine(); checkbox(augs::localization::tr("settings.show_pw", "Show##server_password"), show); revert(scope_cfg.server_password);
						text_disabled(augs::localization::tr("settings.server_pw_help", "If set, clients must provide this password to connect to the server.\nLeave empty to allow anyone to join."));
					}

					text_disabled(augs::localization::tr("settings.rcon_help", "Hosting from the game, only you have RCON.\nA dedicated server gives it by admin_profiles in its config: account ids (steam_..., key_...)\nwith their level - see README_SERVER.md."));

					break;
				}
				default: {
					break;
				}
			}
		};
		(void)do_server_settings;

		switch (active_pane) {
			case settings_pane::GENERAL: {
#if !PLATFORM_WEB
				text("هنگام شروع، اجرا شود..."); ImGui::SameLine();
				revertable_enum("##LaunchAtStartup", config.launch_at_startup);
#endif

				const auto streamer_hotkey = [&]() -> std::string {
					const auto found_k = key_or_default(config.app_controls, app_intent_type::TOGGLE_STREAMER_MODE);

					if (found_k == augs::event::keys::key()) {
						return "(تعیین‌نشده)";
					}

					return key_to_string(found_k);
				}();

				auto label = std::string("حالت پخش زنده");

				if (streamer_hotkey != "(تعیین‌نشده)") {
					label += "(" + streamer_hotkey + ")";
				}

				revertable_checkbox(label, config.streamer_mode);

				tooltip_on_hover(typesafe_sprintf("هر زمان با %x آن را سریع روشن یا خاموش کنید.\nبرای جلوگیری از نمایش محتوای نامناسب هنگام پخش زنده، محتوای ارسالی بازیکنان را سانسور می‌کند.\n\nهشدار!\nسرورهای اجتماعی ممکن است نقشه‌های سفارشی با تصویرها یا صداهای نامناسب داشته باشند.\nبرای اطمینان کامل، فقط در سرورهای رسمی یا سرورهای افراد مورداعتماد بازی کنید.", streamer_hotkey));

				if (config.streamer_mode) {
					auto ind = scoped_indent();

					auto& scope_cfg = config.streamer_mode_flags;

					text("سانسور:");
					revertable_checkbox(SCOPE_CFG_NVP(chat));
					tooltip_on_hover("همهٔ پیام‌ها و نام‌های بازیکنان دیگر.");
					revertable_checkbox("گفت‌وگو (هنگام بازشدن)", scope_cfg.chat_open);
					tooltip_on_hover("اگر خاموش باشد، پس از بازکردن گفت‌وگو با Y یا U، پیام‌ها بدون سانسور نمایش داده می‌شوند.");

					revertable_checkbox("نام بازیکنان بالای شخصیت‌ها", scope_cfg.inworld_hud);
					tooltip_on_hover("نام بازیکنان بالای سر هم‌تیمی‌ها نمایش داده می‌شود.");

					revertable_checkbox("جدول امتیازها", scope_cfg.scoreboard);
					tooltip_on_hover("نام‌ها و تصویر بازیکنان در جدول امتیازها (با کلید Tab).");
					revertable_checkbox("رابط تماشاگر", scope_cfg.spectator_ui);
					tooltip_on_hover("نام و تصویر بازیکنی که تماشا می‌کنید.");
					revertable_checkbox("اعلان‌های کشتار", scope_cfg.kill_notifications);
					tooltip_on_hover("نام بازیکنان در اعلان‌های کشتار در گوشهٔ بالا سمت چپ.");
					revertable_checkbox("خلاصهٔ مرگ", scope_cfg.death_summary);
					tooltip_on_hover("نام و تصویر بازیکنی که شما را کشته است.");
					revertable_checkbox("سرورهای اجتماعی", scope_cfg.community_servers);
					tooltip_on_hover("نام سرورها، نقشه‌های سفارشی و حالت‌های بازی.");
					revertable_checkbox("فهرست نقشه‌ها", scope_cfg.map_catalogue);
					tooltip_on_hover("توضیحات نقشه‌ها و نام سازندگان در فهرست.");
				}

				if (config.streamer_mode) {
					ImGui::Separator();
				}

#if !WEB_CRAZYGAMES
				revertable_checkbox("خشونت تصویری", config.gore);
				tooltip_on_hover("نمایش خون و صحنه‌های خشن را فعال می‌کند.");
#endif

#if !PLATFORM_WEB
				revertable_checkbox("تمام‌صفحه", config.window.fullscreen);

				if (!config.window.fullscreen) {
					auto indent = scoped_indent();

					{
						thread_local std::string width;
						thread_local std::string height;

						if (width.empty()) {
							width = std::to_string(config.window.size.x);
						}

						if (height.empty()) {
							height = std::to_string(config.window.size.y);
						}

						text("ابعاد");
						ImGui::SameLine();

						ImGui::PushItemWidth(ImGui::CalcTextSize("999999").x);

						if (input_text<10>("##Window width", width, ImGuiInputTextFlags_CharsDecimal)) {
						}

						ImGui::SameLine();

						text("x");

						ImGui::SameLine();

						if (input_text<10>("##Window height", height, ImGuiInputTextFlags_CharsDecimal)) {
						}

						ImGui::PopItemWidth();

						int cx = 0;
						int cy = 0;

						typesafe_sscanf(width, "%x", cx);
						typesafe_sscanf(height, "%x", cy);

						if (vec2i(cx, cy) != config.window.size) {
							ImGui::SameLine();

							if (augs::imgui::button("اعمال")) {
								config.window.size.set(cx, cy);

								if (config.window.size.x < 300) {
									config.window.size.x = 300;
								}

								if (config.window.size.y < 300) {
									config.window.size.y = 300;
								}
							}
						}
					}

					{
						thread_local std::string posx;
						thread_local std::string posy;

						if (posx.empty()) {
							posx = std::to_string(config.window.position.x);
						}

						if (posy.empty()) {
							posy = std::to_string(config.window.position.y);
						}

						text("موقعیت");
						ImGui::SameLine();

						ImGui::PushItemWidth(ImGui::CalcTextSize("999999").x);

						if (input_text<10>("##Window posx", posx, ImGuiInputTextFlags_CharsDecimal)) {
						}

						ImGui::SameLine();

						if (input_text<10>("##Window posy", posy, ImGuiInputTextFlags_CharsDecimal)) {
						}

						ImGui::PopItemWidth();

						int cx = 0;
						int cy = 0;

						typesafe_sscanf(posx, "%x", cx);
						typesafe_sscanf(posy, "%x", cy);

						if (vec2i(cx, cy) != config.window.position) {
							ImGui::SameLine();

							const auto sz = display_size_for_clipping;

							if (augs::imgui::button("اعمال##Pos")) {
								config.window.position.set(cx, cy);

								config.window.position.x = std::clamp(config.window.position.x, 0, sz.x - 100);
								config.window.position.y = std::clamp(config.window.position.y, 0, sz.y - 100);
							}
						}
					}

					revertable_checkbox("حاشیهٔ پنجره", config.window.border);
				}


#endif

				//input_text<100>(CONFIG_NVP(window.name), ImGuiInputTextFlags_EnterReturnsTrue); revert(config.window.name);

#if DEPRECATED
				revertable_checkbox(augs::localization::tr("settings.auto_zoom", "Auto-zoom"), config.drawing.auto_zoom);

				tooltip_on_hover(augs::localization::tr("settings.auto_zoom_help", "The game will automatically zoom in or out\nto match the height of the player's field of vision.\n(1920x1080 on most maps)."));

				if (!config.drawing.auto_zoom) {
					auto indent = scoped_indent();

					revertable_slider("بزرگ‌نمایی دلخواه", config.drawing.custom_zoom, 1.0f, 10.0f, "%.1f");
				}
#endif

				revertable_enum_rev("همگام‌سازی عمودی:", config.window.vsync_mode);

#if !PLATFORM_WEB
				{
					auto& mf = config.window.max_fps;

					revertable_checkbox("محدودکردن بیشینهٔ نرخ فریم", mf.is_enabled);

					if (mf.is_enabled) {
						auto scope = scoped_indent();

						revertable_slider("بیشینهٔ نرخ فریم", mf.value, 15, 400);
						revertable_enum("روش", config.window.max_fps_method);
					}
				}
#endif

				revertable_checkbox("پنهان‌کردن این پنجره هنگام بازی", config.session.hide_settings_ingame);

				ImGui::Separator();

				{
					text_disabled("میدان تیراندازی، آموزش و آزمایش بازی در ویرایشگر:");

					const bool game_speed_changed = revertable_slider("سرعت بازی تک‌نفره", config.singleplayer_game_speed, min_logic_speed_v, max_logic_speed_slider_v, "%.2fx");
					config.singleplayer_game_speed = ::sanitize_logic_speed(config.singleplayer_game_speed);
					::do_original_speed_badge(config.singleplayer_game_speed, config.singleplayer_bullet_speed);

					::do_bullet_speed_slider(
						"سرعت گلوله در حالت تک‌نفره",
						config.singleplayer_game_speed,
						config.singleplayer_bullet_speed,
						game_speed_changed
					);

					tooltip_on_hover("تا زمانی که سرعت بازی را تغییر نداده‌اید، از سرعت بازی تک‌نفره پیروی می‌کند.\nبا تغییر دوبارهٔ سرعت بازی، سرعت گلوله نیز دوباره از آن پیروی خواهد کرد.");
					revert(config.singleplayer_bullet_speed);
				}

				text("\n");
				ImGui::Separator();

#if !PLATFORM_WEB
				if (augs::imgui::button("بازکردن پوشهٔ کاربر")) {
					const auto config_path = USER_DIR / "config.json";

					if (!augs::exists(config_path)) {
						LOG("%x doesn't exist, create a stub", config_path);
						augs::save_as_text(config_path, "return {}");
					}

					window.reveal_in_explorer(config_path);
				}
#endif

				{
					auto bcol = rgba(200, 80, 0, 255);
					auto bincrement = rgba(25, 20, 0, 255);

					const auto cols = std::make_tuple(
						scoped_style_color(ImGuiCol_Button, bcol),
						scoped_style_color(ImGuiCol_ButtonHovered, bcol + bincrement), 
						scoped_style_color(ImGuiCol_ButtonActive, bcol + bincrement + bincrement)
					);

					if (augs::imgui::button("بازنشانی همهٔ تنظیمات به پیش‌فرض کارخانه")) {
						auto cvars = config.client;

						config = config_json_table(augs::path_type("default_config.json"));
						::make_canon_config(config, false);

#if IS_PRODUCTION_BUILD
						/*
							Don't break the currently signed in identity,
							although that is reassigned every frame.
						*/
						config.client.signed_in = cvars.signed_in;
						config.client.avatar_image_path = cvars.avatar_image_path;

#else
						(void)cvars;
#endif
					}
				}

				break;
			}
			case settings_pane::GRAPHICS: {
				do_pretty_tabs(active_graphics_pane, [](const graphics_settings_pane p) { return persian_settings_tab_name(format_enum(p)); });

				switch (active_graphics_pane) {
					case graphics_settings_pane::RENDERING: {
						text_color("فیلترگذاری", yellow);

						ImGui::Separator();

						enum_combo("فیلترگذاری پیش‌فرض", config.renderer.default_filtering);

						{
							auto scope = scoped_indent();

							text_disabled(
								"فیلتر همسایهٔ نزدیک، حال‌وهوای نوستالژیک هنر پیکسلی می‌دهد.\n"
								"فیلتر خطی چشم‌نوازتر است.\n"
								"هنگام کوچک‌نمایی دوربین، فیلتر خطی به‌طور خودکار فعال می‌شود."
							);
						}

						revertable_checkbox("هم‌ترازی دوربین با پیکسل‌های صفحه", config.drawing.snap_camera_to_screen_pixels);
						tooltip_on_hover("اگر فعال باشد، دوربین و شخصیت شما حتی هنگام کوچک‌نمایی به‌اندازهٔ پیکسل‌های کامل صفحه حرکت می‌کنند؛\nدر نتیجه الگوهای ظریفی مثل کاشی کف هنگام حرکت نمی‌لرزند.\nاگر غیرفعال باشد، دوربین با فیلتر خطی نرم حرکت می‌کند.\nاین گزینه هزینهٔ پردازشی ندارد.");

				
						text_color("درون‌یابی", yellow);

						{
							auto scope = scoped_indent();

							const auto uniform_mode = config.interpolation.modes.find_uniform();

							const auto preview =
								uniform_mode.has_value() ?
								format_enum(*uniform_mode) :
								std::string("(سفارشی)")
							;

							if (auto combo = scoped_combo("روش##interpolation", preview.c_str())) {
								augs::for_each_enum_except_bounds([&](const interpolation_mode mode) {
									if (ImGui::Selectable(format_enum(mode).c_str(), uniform_mode == mode)) {
										config.interpolation.modes.set_all(mode);
									}
								});
							}

							/* Only the modes - the smoothing speed below has its own. */
							revert(config.interpolation.modes);

							if (auto node = scoped_tree_node("پیشرفته")) {
								revertable_enum("موقعیت شخصیت تحت کنترل", config.interpolation.modes.controlled_character_position);
								revertable_enum("چرخش شخصیت تحت کنترل", config.interpolation.modes.controlled_character_rotation);
								revertable_enum("موقعیت شخصیت‌های دیگر", config.interpolation.modes.other_characters_position);
								revertable_enum("چرخش شخصیت‌های دیگر", config.interpolation.modes.other_characters_rotation);
								revertable_enum("گلوله‌ها", config.interpolation.modes.bullets);
								revertable_enum("سایر موارد", config.interpolation.modes.everything_else);
							}

							revertable_slider("سرعت هموارسازی پیش‌بینی نادرست", config.interpolation.misprediction_smoothing_speed, 50.f, 1000.f);
						}

						//revertable_checkbox("Highlight hovered world items", config.drawing.draw_aabb_highlighter);

						break;
					}
					case graphics_settings_pane::LIGHTING: {
						{
							auto& scope_cfg = config.performance;

							text_color("سایه‌های خورشید", yellow);

							ImGui::Separator();

							revertable_enum_radio(std::string(augs::localization::tr("settings.quality_id", "Quality##")) + std::to_string(field_id++), scope_cfg.sun_shadows.quality);

							{
								auto scope = scoped_indent();
								auto& sun = scope_cfg.sun_shadows;

								text_disabled(
									"سایه‌هایی در راستای خورشید نقشه که دیوارها و اشیایی ایجاد می‌کنند که گلوله از رویشان عبور نمی‌کند.\n"
									"کیفیت پایین اصلاح سمت روشن اجسام بلند را نادیده می‌گیرد؛ کمی سریع‌تر اما اندکی کم‌دقت‌تر است."
								);

								if (sun.quality != shadow_quality_type::NONE) {
									revertable_checkbox("اشیای پیش‌زمینه##sun_shadows", sun.foreground);
									tooltip_on_hover("سایهٔ تصویرهای پیش‌زمینه‌ای که سایه می‌اندازند، مانند گیاهان و حشرات.");

									revertable_checkbox("اشیای پس‌زمینه##sun_shadows", sun.background);
									tooltip_on_hover("سایهٔ تصویرهای روی زمین که سایه می‌اندازند، مانند ماهی‌ها یا گلدان‌ها.");

									revertable_slider("شدت##sun_shadows", sun.strength_mult, 0.f, 2.f);
									tooltip_on_hover("تیرگی سایه‌های خورشید را نسبت به تنظیم نقشه تعیین می‌کند.\nصفر آن‌ها را کاملاً غیرفعال می‌کند؛ مانند گزینهٔ هیچ‌کدام.");

									revertable_slider("نرمی##sun_shadows", sun.smoothness_mult, 0.f, 1.f);
									tooltip_on_hover("میزان محوشدن سایه‌های خورشید در امتداد طولشان را نسبت به تنظیم نقشه تعیین می‌کند.\nصفر لبه‌ها را تیز می‌کند؛ تیرگی میانگین ثابت می‌ماند.\nبر کارایی اثری ندارد.");
								}
							}

							ImGui::Separator();

							text_color("سایه‌های نور نقطه‌ای", yellow);

							ImGui::Separator();

							{
								auto scope = scoped_indent();
								auto& point = scope_cfg.point_light_shadows;

								revertable_checkbox("لبه‌های نرم##point_light_shadows", point.soft);
								tooltip_on_hover("اگر غیرفعال باشد، سایه‌های نورهای نقطه‌ای صرف‌نظر از تنظیم نقشه لبه‌های تیز خواهند داشت.");

								if (point.soft) {
									revertable_slider("نرمی##point_light_shadows", point.smoothness_mult, 0.f, 1.f);
									tooltip_on_hover("نرمی لبهٔ سایه‌های نور نقطه‌ای را نسبت به تنظیم نقشه تعیین می‌کند.\nصفر لبه‌ها را تیز می‌کند.\nبر کارایی اثری ندارد.");
								}

								revertable_checkbox("ارتفاع‌ها##point_light_shadows", point.heights);
								tooltip_on_hover("اگر غیرفعال باشد، نور نقطه‌ای ارتفاع نور خود را نادیده می‌گیرد:\nهر سایه تا انتهای نور امتداد می‌یابد که از چندضلعی دید محاسبه می‌شود.");
							}

							ImGui::Separator();

							text_color("نورهای نئونی", yellow);

							ImGui::Separator();

							revertable_checkbox("گسسته‌سازی نورهای نئونی", scope_cfg.quantize_neons);
							tooltip_on_hover("اگر فعال باشد، نور نقشه‌های نئونی، زره برقی و درخشش دهانهٔ سلاح صحنه را با چند نوار گسسته روشن می‌کنند.\nدر نقشه‌های دارای نورهای قدیمیِ روشن‌کننده، همهٔ نورها از پیش نواربندی شده‌اند.");
						}

						break;
					}
					case graphics_settings_pane::EFFECTS: {
						text_color("جلوه‌های عمومی", yellow);

						ImGui::Separator();

						revertable_enum("رد گلوله", config.drawing.bullet_trails);
						tooltip_on_hover("فقط نور: دنبالهٔ نئونی بلند گلوله‌ها.\nذرات و نور: دنبالهٔ ذرات نیز افزوده می‌شود.");
						revertable_checkbox("نمایش سایهٔ گلوله‌ها", config.drawing.draw_bullet_shadows);
						tooltip_on_hover("همچنین سایهٔ اشیای پرتاب‌شده یا افتاده، نارنجک‌ها و پوکه‌های در حال پرواز.");

						{
							auto& scope_cfg = config.performance.special_effects;
							revertable_slider(SCOPE_CFG_NVP(muzzle_flash_intensity), 0.f, 1.f);
							revertable_slider(SCOPE_CFG_NVP(muzzle_flash_falloff), 0.f, 1.f);
							tooltip_on_hover(augs::localization::tr("settings.muzzle_shape_help", "Shape of muzzle flashes - the same for every gun at 0.5.\nLower spreads them further out, higher concentrates them near the muzzle."));
							revertable_slider(SCOPE_CFG_NVP(particle_stream_amount), 0.f, 1.f);
							revertable_slider(SCOPE_CFG_NVP(particle_burst_amount), 0.f, 1.f);
#if !IS_PRODUCTION_BUILD
							/*
								Developer builds only. Like revertable_enum_rev, but with the tooltip on the combo,
								not on the Revert button after it.
							*/

							text(augs::localization::tr("settings.portal_effects", "Portal effects:"));
							ImGui::SameLine();

							{
								auto scope = scoped_item_width(150);
								enum_combo("###Portal effects", scope_cfg.portal_effects);
							}

							tooltip_on_hover(augs::localization::tr("settings.portal_mode_tip", "Developer builds only, for making new portal effects.\nPARTICLES: the real pixel particles - the most expensive.\nSHADER: a shader approximating them with formulas.\nSHADER_WITH_DATA: a shader approximating them with the particles' statistics from a texture - the game's."));
							revert(scope_cfg.portal_effects);

							if (scope_cfg.portal_effects == portal_effects_type::PARTICLES) {
								revertable_slider(SCOPE_CFG_NVP(portal_particle_amount), 0.f, 2.f);
								tooltip_on_hover(augs::localization::tr("settings.portal_scale_help", "Scales the pixel particles of every portal.\nAll the portals in view still share at most 20000."));
							}
#endif
						}

						ImGui::Separator();

						text_color("جلوه‌های انفجار", yellow);

						ImGui::Separator();

						{
							auto& scope_cfg = config.performance.special_effects.explosions;

							revertable_slider(SCOPE_CFG_NVP(sparkle_amount), 0.f, 1.f);
							revertable_slider(SCOPE_CFG_NVP(thunder_amount), 0.f, 1.f);
							revertable_slider(SCOPE_CFG_NVP(smoke_amount), 0.f, 1.f);

							revertable_slider(SCOPE_CFG_NVP(max_particles_per_explosion), 0, 4000);
							tooltip_on_hover(augs::localization::tr("settings.explosion_particles_help", "For an explosion the size of a force grenade's. Smaller explosions spawn proportionally fewer."));

							auto particle_sliders = [&](const auto& label, auto& scope_cfg) {
								if (auto node = scoped_tree_node(label)) {
									revertable_slider(SCOPE_CFG_NVP(particle_jitter_radius), 0.f, 50.f);
									revertable_slider(SCOPE_CFG_NVP(particle_jitter_degrees), 0.f, 90.f);
									revertable_slider(SCOPE_CFG_NVP(particle_tangential_speed_min), 0.f, 5000.f);
									revertable_slider(SCOPE_CFG_NVP(particle_tangential_speed_max), 0.f, 5000.f);
									revertable_slider(SCOPE_CFG_NVP(particle_random_acceleration_min), 0.f, 20000.f);
									revertable_slider(SCOPE_CFG_NVP(particle_random_acceleration_max), 0.f, 20000.f);
									revertable_slider(SCOPE_CFG_NVP(particle_size_mult), 0.5f, 5.f);
									revertable_slider(SCOPE_CFG_NVP(particle_lifetime_mult_min), 0.1f, 4.f);
									revertable_slider(SCOPE_CFG_NVP(particle_lifetime_mult_max), 0.1f, 4.f);
									revertable_slider(SCOPE_CFG_NVP(particle_hot_fraction), 0.f, 1.f);
									revertable_slider(SCOPE_CFG_NVP(particle_cool_from_fraction), 0.f, 2.f);
									revertable_slider(SCOPE_CFG_NVP(particle_cool_brightness), 0.f, 1.f);
									revertable_slider(SCOPE_CFG_NVP(particle_cool_duration_fraction), 0.f, 2.f);
									revertable_slider(SCOPE_CFG_NVP(particle_palette_duration_fraction), 0.05f, 3.f);
									revertable_slider(SCOPE_CFG_NVP(particle_ease_out), 0.f, 2.f);
									revertable_slider(SCOPE_CFG_NVP(particle_ember_fraction), 0.f, 0.5f);
									revertable_slider(SCOPE_CFG_NVP(particle_ember_lifetime_mult), 1.f, 8.f);
									revertable_slider(SCOPE_CFG_NVP(thin_ring_thickness), 0.f, 50.f);
									revertable_slider(SCOPE_CFG_NVP(light_brightness_mult), 0.f, 2.f);
								}
							};

							if (auto node = scoped_tree_node(augs::localization::tr("settings.advanced_explosion_id", "Advanced##ExplosionParticles"))) {
								particle_sliders(augs::localization::tr("settings.fire_particles", "Fire particles (force grenades, skull rockets, bombs)"), scope_cfg.fire_particles);
								particle_sliders(augs::localization::tr("settings.standard_particles", "Standard particles (other explosions)"), scope_cfg.standard_particles);
							}
						}

						break;
					}
					default: {
						break;
					}
				}

				break;
			}
			case settings_pane::AUDIO: {
				do_pretty_tabs(active_audio_pane, [](const audio_settings_pane p) -> std::optional<std::string> {
					return persian_settings_tab_name(format_enum(p));
				});

				switch (active_audio_pane) {
					case audio_settings_pane::VOLUME: {
						{
							auto& scope_cfg = config.audio_volume;

							revertable_slider(SCOPE_CFG_NVP(master), 0.f, 1.f);
							revertable_slider(SCOPE_CFG_NVP(sound_effects), 0.f, 1.f);
							revertable_slider(SCOPE_CFG_NVP(music), 0.f, 1.f);

							revertable_checkbox("بی‌صداکردن موسیقی پس‌زمینهٔ منو", config.audio.mute_main_menu_background);
						}

						break;
					}
					case audio_settings_pane::SPATIALIZATION: {
						revertable_enum(augs::localization::tr("settings.output_mode", "Output mode"), config.audio.output_mode);

						text("برای بلندگوها این گزینه را غیرفعال کنید!\nبرای هدفون، HRTF بهترین انتخاب است.");

#if !PLATFORM_WEB
						{
							auto scope = scoped_indent(); 

							text(" وضعیت خروجی صدا:");
							ImGui::SameLine();
							text_color(audio.get_device().get_output_mode(), gray4);
						}
#endif

						ImGui::Separator();
						text_color("شنونده", yellow);
						ImGui::Separator();

						{
							auto& scope_cfg = config.sound;

							revertable_enum_radio(augs::localization::tr("settings.local_listener", "Keep listener position at:"), scope_cfg.listener_reference);
							revertable_checkbox("هم‌جهت‌کردن شنونده با شخصیت", scope_cfg.set_listener_orientation_to_character_orientation);
						}

						ImGui::Separator();
						text_color("فیزیک صدا", yellow);
						ImGui::Separator();

						revertable_slider("سرعت صوت (متر بر ثانیه)", config.audio.sound_meters_per_second, 50.f, 400.f);
						revertable_slider("بیشینهٔ سرعت جسم برای محاسبهٔ داپلر", config.sound.max_speed_for_doppler_calculation, 0.f, 10000.f);

						break;
					}
					case audio_settings_pane::HRTF: {
						if (config.audio.output_mode != audio_output_mode::STEREO_HRTF) {
							text_color("برای اعمال این گزینه‌ها، حالت خروجی را در بخش مکان‌مندی صدا روی HRTF بگذارید.", orange);
						}

						{
							auto scope = scoped_indent(); 

							const auto stat = audio.get_device().get_hrtf_status();
							text(" وضعیت HRTF دستگاه:");
							ImGui::SameLine();

							const auto col = stat.success ? green : red;
							text_color(stat.message, col);
#if !PLATFORM_WEB
							if (stat.success) {
								text(" HRTF بارگذاری‌شده:");
								ImGui::SameLine();
								text_color(audio.get_device().get_hrtf_name(), gray4);
							}
#endif
						}

#if !PLATFORM_WEB
						{
							auto& audio_cfg = config.audio;

							const auto built_in_label = std::string("Built-in (MIT KEMAR)");

							const auto current_preset_label = [&]() {
								if (audio_cfg.hrtf_preset.empty()) {
									return built_in_label;
								}

								return audio_cfg.hrtf_preset + (audio_cfg.hrtf_preset_is_user ? " (User)" : "");
							}();

							/* Presets only matter with HRTF output. */
							ImGui::BeginDisabled(audio_cfg.output_mode != audio_output_mode::STEREO_HRTF);

							if (auto combo = scoped_combo(augs::localization::tr("settings.hrtf_preset", "HRTF preset"), current_preset_label.c_str(), ImGuiComboFlags_HeightLargest)) {
								if (ImGui::IsWindowAppearing()) {
									auto presets = augs::find_hrtf_presets(audio.get_device().get_paths());

									official_hrtf_presets = std::move(presets.official);
									user_hrtf_presets = std::move(presets.user);
								}

								auto preset_selectable = [&](const std::string& label, const std::string& preset, const bool is_user) {
									const bool is_current = 
										audio_cfg.hrtf_preset == preset 
										&& (preset.empty() || audio_cfg.hrtf_preset_is_user == is_user)
									;

									if (ImGui::Selectable(label.c_str(), is_current)) {
										audio_cfg.hrtf_preset = preset;
										audio_cfg.hrtf_preset_is_user = is_user;
									}
								};

								auto preset_section = [&](const auto& header, const auto& stems, const bool is_user) {
									ImGui::Separator();
									text_disabled(header);

									if (!is_user) {
										/* Built into OpenAL Soft, so it's not in the official folder. */
										preset_selectable(built_in_label, "", false);
									}
									else if (stems.empty()) {
										text_disabled("  (خالی)");
									}

									for (const auto& stem : stems) {
										/* The same name can be in both folders. */
										const auto label = stem + (is_user ? "##user" : "##official");
										preset_selectable(label, stem, is_user);
									}
								};

								preset_section("(Official presets)", official_hrtf_presets, false);
								preset_section("(User presets)", user_hrtf_presets, true);
							}

							{
								const auto& last_saved_audio = last_saved_config.audio;

								const bool preset_changed = 
									audio_cfg.hrtf_preset != last_saved_audio.hrtf_preset
									|| audio_cfg.hrtf_preset_is_user != last_saved_audio.hrtf_preset_is_user
								;

								if (preset_changed) {
									auto id = scoped_id("hrtf_preset_revert");
									ImGui::SameLine();

									if (augs::imgui::button("بازگردانی")) {
										audio_cfg.hrtf_preset = last_saved_audio.hrtf_preset;
										audio_cfg.hrtf_preset_is_user = last_saved_audio.hrtf_preset_is_user;
									}
								}
							}

							ImGui::EndDisabled();

							if (augs::imgui::button("بازکردن پوشهٔ پیش‌تنظیم‌های HRTF کاربر")) {
								window.reveal_in_explorer(USER_HRTFS_DIR);
							}

							text_disabled("شنوایی هر فرد در تشخیص جهت صدا متفاوت است؛ چند پیش‌تنظیم را امتحان کنید\nتا بهترین گزینه را برای تشخیص بالا، پایین، چپ و راست بیابید.\nپیش‌تنظیم‌های کاربر فایل‌های .mhr از OpenAL Soft هستند.");
						}
#endif

						{
							auto& scope_cfg = config.sound;

							/* Elevation and front/back sound the same without HRTF. */
							ImGui::BeginDisabled(config.audio.output_mode != audio_output_mode::STEREO_HRTF);
							revertable_enum(augs::localization::tr("settings.vertical_as", "Hear screen up/down as"), scope_cfg.screen_vertical_as);
							ImGui::EndDisabled();
						}

						break;
					}
					case audio_settings_pane::QUALITY: {
#if !PLATFORM_WEB
						text_color("تأخیر", yellow);
						ImGui::Separator();

						{
							auto& audio_cfg = config.audio;
							const auto& device = audio.get_device();

							revertable_slider("بازهٔ صدا (نمونه)", audio_cfg.period_size, 64u, 2048u);

							text_disabled("مقدار کمتر پاسخ‌گویی را بهتر می‌کند؛ اما اگر بیش از حد کم باشد و پردازنده نرسد، صدا خش‌خش می‌کند.");

							if (const auto latency_ms = device.get_latency_ms(); latency_ms.has_value()) {
								text_disabled(typesafe_sprintf("تأخیر فعلی خروجی: %2f میلی‌ثانیه", *latency_ms));
							}

							if (audio_cfg.period_size != device.get_period_size_at_launch()) {
								text_color("برای اعمال بازهٔ جدید، بازی را دوباره اجرا کنید.", orange);
							}
						}

						text_disabled("\n");

						ImGui::Separator();
#endif
						text_color("کیفیت صدا", yellow);
						ImGui::Separator();

						{
							auto& scope_cfg = config.sound;

#if WEB_SINGLETHREAD
							revertable_slider(SCOPE_CFG_NVP(max_audio_commands_per_frame_ms), 0.5f, 10.f);
#endif
							revertable_enum_radio(SCOPE_CFG_NVP(processing_frequency));

							if (scope_cfg.processing_frequency == sound_processing_frequency::PERIODIC) {
								auto indent = scoped_indent();

								revertable_slider("هرتز", scope_cfg.custom_processing_frequency, 1, 60);
							}

							revertable_slider(SCOPE_CFG_NVP(max_simultaneous_bullet_trace_sounds), 0, 20);
							revertable_slider(SCOPE_CFG_NVP(max_short_sounds), 0, static_cast<int>(SOUNDS_SOURCES_IN_POOL));

							if (auto shell_sounds_node = scoped_tree_node(augs::localization::tr("settings.shell_sounds", "Shell sounds"))) {
								revertable_slider("بهره", scope_cfg.shell_sounds_gain, 0.f, 1.f);
								revertable_slider("بیشینهٔ برخورد پوکه با زمین برای هر سلاح", scope_cfg.max_shell_sounds_per_gun, 0, 7);
								revertable_slider("بیشینهٔ غلتیدن پوکه برای هر سلاح", scope_cfg.max_shell_roll_sounds_per_gun, 0, 7);
							}

#if 0
							revertable_slider(SCOPE_CFG_NVP(missile_impact_sound_cooldown_duration), 1.f, 100.f);
							revertable_slider(SCOPE_CFG_NVP(missile_impact_occurences_before_cooldown), 0, 10);
#endif
						}

						break;
					}
					default: {
						break;
					}
				}

				break;
			}

			case settings_pane::CONTROLS: {
				do_pretty_tabs(active_controls_pane, [](const controls_settings_pane p) { return persian_settings_tab_name(format_enum(p)); });

				switch (active_controls_pane) {
					case controls_settings_pane::MOUSE: {
						{
							auto& scope_cfg = config.input.character;

							if (separate_sensitivity_axes == std::nullopt) {
								separate_sensitivity_axes = scope_cfg.crosshair_sensitivity.x != scope_cfg.crosshair_sensitivity.y;
							}

							auto& separate_axes = *separate_sensitivity_axes;

							if (separate_axes) {
								revertable_slider("حساسیت افقی", scope_cfg.crosshair_sensitivity.x, 0.1f, 5.0f, "%.3f");
								revertable_slider("حساسیت عمودی", scope_cfg.crosshair_sensitivity.y, 0.1f, 5.0f, "%.3f");
							}
							else {
								if (revertable_slider("حساسیت ماوس", scope_cfg.crosshair_sensitivity.x, 0.1f, 5.0f, "%.3f")) {
									scope_cfg.crosshair_sensitivity.y = scope_cfg.crosshair_sensitivity.x;
								}
							}

							if (checkbox("تنظیم جداگانهٔ حساسیت افقی و عمودی", separate_axes)) {
								if (separate_axes == false) {
									scope_cfg.crosshair_sensitivity.y = scope_cfg.crosshair_sensitivity.x;
								}
							}

							revertable_checkbox(SCOPE_CFG_NVP(forward_moves_towards_crosshair));
						}

						{
							auto& scope_cfg = config.input;
							revertable_checkbox(SCOPE_CFG_NVP(swap_mouse_buttons_in_akimbo));
						}

						break;
					}
					case controls_settings_pane::KEYBINDINGS: {
						const auto binding_text_color = rgba(255, 255, 255, 255);
						const auto bindings_title_color = rgba(255, 255, 0, 255);

						int control_i = 0;
						int map_i = 0;

						auto do_bindings_map = [&](const auto& preffix, auto& m) {
							auto id = scoped_id(map_i++);
							using K = typename remove_cref<decltype(m)>::key_type;
							using A = typename remove_cref<decltype(m)>::mapped_type;

							thread_local std::unordered_map<A, std::vector<K>> action_to_keys;
							action_to_keys.clear();

							for (auto&& ka : m) {
								action_to_keys[ka.second].push_back(ka.first);
							}

							ImGui::Separator();
							text_color(preffix, bindings_title_color);
							ImGui::NextColumn();
							ImGui::NextColumn();
							ImGui::NextColumn();
							ImGui::Separator();
							(void)m;

							augs::for_each_enum_except_bounds([&](const A a) {
								auto id = scoped_id(static_cast<int>(a));

								auto find_already_assigned_action_in = [&](const auto& mm, const auto key) -> std::optional<std::string> {
									if (const auto found = mapped_or_nullptr(mm, key)) {
										return format_enum(*found);
									}

									return std::nullopt;
								};

								auto find_already_assigned_action = [&](const auto key) -> std::optional<std::string> {
									if (const auto found = find_already_assigned_action_in(config.app_controls, key)) {
										return *found;
									}

									if (const auto found = find_already_assigned_action_in(config.game_controls, key)) {
										return *found;
									}

									if (const auto found = find_already_assigned_action_in(config.general_gui_controls, key)) {
										return *found;
									}

									if (const auto found = find_already_assigned_action_in(config.inventory_gui_controls, key)) {
										return *found;
									}

									return std::nullopt;
								};

								const bool capturing_this_action = hijacking.for_idx == control_i;
								const auto label = [&]() {
									const auto custom_name = get_custom_binding_name(a);

									if (custom_name != "") {
										return custom_name;
									}

									return format_enum(a);
								}();

								{
									auto scope = scoped_style_color(ImGuiCol_Text, binding_text_color);
									text(label);
								}

								ImGui::NextColumn();

								auto& bindings = action_to_keys[a];

								const auto first_key = [&]() -> std::optional<K> {
									if (bindings.size() > 0) {
										return bindings[0];
									}

									return std::nullopt;
								}();

								const auto second_key = [&]() -> std::optional<K> {
									if (bindings.size() > 1) {
										return bindings[1];
									}

									return std::nullopt;
								}();

								auto do_button = [&](const auto key, bool is_secondary) {
									const bool captured = capturing_this_action && is_secondary == hijacking.for_secondary;

									const auto label = [&]() -> std::string {
										if (captured) {
											return "کلیدی را فشار دهید؛ ESC برای لغو، Enter برای پاک‌کردن...";
										}

										return key ? key_to_string(*key) : "(تعیین‌نشده)";
									}();

									const auto captured_bg_col = rgba(255, 20, 0, 80);

									const auto text_color = [&]() {
										if (captured) {
											return rgba(255, 40, 0, 255);
										}

										if (key) {
											return white;
										}

										return rgba(255, 255, 255, 120);
									}();

									const auto colors = std::make_tuple(
										cond_scoped_style_color(captured, ImGuiCol_Header, captured_bg_col),
										cond_scoped_style_color(captured, ImGuiCol_HeaderHovered, captured_bg_col),
										cond_scoped_style_color(captured, ImGuiCol_HeaderActive, captured_bg_col),
										scoped_style_color(ImGuiCol_Text, text_color)
									);

									if (ImGui::Selectable(label.c_str(), captured)) {
										if (!should_hijack_key()) {
											hijacking.for_idx = control_i;
											hijacking.for_secondary = is_secondary;
										}
									}
								};

								do_button(first_key, false);
								ImGui::NextColumn();
								do_button(second_key, true);
								ImGui::NextColumn();

								const bool captured_successfully = hijacking.for_idx && hijacking.captured;

								if (capturing_this_action && captured_successfully) {
									const auto new_key = *hijacking.captured;

									if (new_key != augs::event::keys::key::ESC) {
										const bool should_clear = new_key == augs::event::keys::key::ENTER;
										const auto found = find_already_assigned_action(new_key);

										auto make_popup = [&]() {
											const auto key_name = key_to_string(new_key);
											const auto current_action_str = format_enum(a);

											const auto description = typesafe_sprintf(
												"کلید \"%x\" از قبل به \"%x\" اختصاص دارد!\n\nبرای پاک‌کردن آن از \"%x\" و اختصاصش به \"%x\"،\nگزینهٔ \"تغییر تخصیص\" را بزنید.\n\n",
												key_name, *found, key_name, *found, key_name, current_action_str
											);

											reassignment_request = hijacking;

											already_bound_popup = simple_popup {
												"ناموفق",
												description,
												""
											};
										};

										if (hijacking.for_secondary) {
											if (!should_clear && found) {
												make_popup();
											}
											else {
												if (second_key) {
													m.erase(*second_key);
												}

												if (!should_clear) {
													m[new_key] = a;
												}
											}
										}
										else {
											if (!should_clear && found) {
												make_popup();
											}
											else {
												if (first_key) {
													m.erase(*first_key);
												}

												if (!should_clear) {
													m[new_key] = a;
												}
											}
										}
									}

									hijacking = {};
								}

								++control_i;
							});
						};

						do_pretty_tabs(active_keybindings_pane, [](const keybindings_settings_pane p) -> std::optional<std::string> {
							return persian_settings_tab_name(format_enum(p));
						});

						ImGui::Columns(3);

						text_disabled("عملیات");
						ImGui::NextColumn();

						text_disabled("کلید");
						ImGui::NextColumn();

						text_disabled("کلید جایگزین");
						ImGui::NextColumn();

						/*
							Every map gets its own range of indices,
							so that a key being captured is never attributed to another map's action.
						*/

						switch (active_keybindings_pane) {
							case keybindings_settings_pane::COMBAT: {
								map_i = 0;
								control_i = 0;
								do_bindings_map("کنترل‌های مبارزه", config.game_controls);
								break;
							}
							case keybindings_settings_pane::GUI: {
								map_i = 1;
								control_i = 1000;
								do_bindings_map("کنترل‌های رابط کاربری", config.general_gui_controls);
								break;
							}
							case keybindings_settings_pane::INVENTORY: {
								map_i = 2;
								control_i = 2000;
								do_bindings_map("کنترل‌های کوله‌پشتی", config.inventory_gui_controls);
								break;
							}
							case keybindings_settings_pane::APPLICATION: {
								map_i = 3;
								control_i = 3000;
								do_bindings_map("کنترل‌های عمومی برنامه", config.app_controls);
								break;
							}
							default: {
								break;
							}
						}

						ImGui::Columns(1);

						ImGui::Separator();

						text_disabled("\n");

						if (augs::imgui::button("بازگردانی همهٔ کلیدهای میانبر به پیش‌فرض کارخانه")) {
							config.app_controls = canon_config.app_controls;
							config.game_controls = canon_config.game_controls;
							config.general_gui_controls = canon_config.general_gui_controls;
							config.inventory_gui_controls = canon_config.inventory_gui_controls;
						}

						break;
					}
					case controls_settings_pane::CAMERA: {
						{
							auto& scope_cfg = config.input;

							revertable_checkbox(SCOPE_CFG_NVP(auto_zoom_out_near_screen_edges));
							tooltip_on_hover("اگر فعال باشد، با بردن نشانه‌گیر به بیرون صفحه، دوربین خودکار کوچک‌نمایی می‌کند.\n\nاگر غیرفعال است، گزینهٔ \"تغییر بزرگ‌نمایی دوربین\" را در کلیدهای میانبر تنظیم کنید.");
						}

						auto& scope_cfg = config.camera;

#if 0
						// Disabled to properly synchronize spectator experience across clients

						revertable_slider(SCOPE_CFG_NVP(edge_zoom_out_zone), 0.0f, 0.4f);
						revertable_slider(SCOPE_CFG_NVP(edge_zoom_in_zone_expansion), 1.0f, 6.0f);
						revertable_slider(SCOPE_CFG_NVP(edge_zoom_in_cutoff_mult), 0.0f, 1.0f);
#endif

						revertable_slider(SCOPE_CFG_NVP(look_bound_expand), 0.0f, 0.5f);
						revertable_slider(SCOPE_CFG_NVP(surfing_zoom_out), 1.0f, 2.5f);

						revertable_checkbox(SCOPE_CFG_NVP(enable_smoothing));

						if (scope_cfg.enable_smoothing) {
							auto indent = scoped_indent();

							revertable_slider(SCOPE_CFG_NVP(smoothing.averages_per_sec), 0.f, 100.f);
							revertable_slider(SCOPE_CFG_NVP(smoothing.average_factor), 0.01f, 0.95f);
						}

						break;
					}
					case controls_settings_pane::INVENTORY: {
						{
							auto& scope_cfg = config.input.character;

							revertable_checkbox(SCOPE_CFG_NVP(pickup_swaps_wielded_firearm));
							tooltip_on_hover("هنگام برداشتن سلاحی بیش از حد مجاز:\nروشن: آن را با سلاح دست عوض کنید (اگر دستی نیست، با سلاحی که بیشترین زمان پنهان بوده).\nخاموش: آن را با سلاح بالای کوله‌پشتی عوض کنید و سلاح دست را نگه دارید.");
						}

						{
							auto& scope_cfg = config.hotbar;

							revertable_checkbox(SCOPE_CFG_NVP(hide_unassigned_hotbar_buttons));
							revertable_checkbox(SCOPE_CFG_NVP(show_bomb_in_hotbar));
						}

						{
							auto& scope_cfg = config.input.game_gui;
							revertable_checkbox(SCOPE_CFG_NVP(allow_switching_to_bare_hands_as_previous_wielded_weapon));
						}

						{
							auto& scope_cfg = config.game_gui;

							revertable_checkbox(SCOPE_CFG_NVP(autodrop_magazines_of_dropped_weapons));
							// revertable_checkbox(SCOPE_CFG_NVP(autodrop_holstered_armed_explosives));
						}

						break;
					}
					default: {
						break;
					}
				}

				break;
			}

			case settings_pane::INTERFACE: {
				do_pretty_tabs(active_interface_pane, [](const interface_settings_pane p) -> std::optional<std::string> {
					if (p == interface_settings_pane::STYLE_EDITOR) return std::string("ویرایشگر سبک");
					return persian_settings_tab_name(format_enum(p));
				});

				switch (active_interface_pane) {
					case interface_settings_pane::LAYOUT: {
						revertable_slider("مقیاس رابط کاربری", config.ui_scale, 1.0f, 4.0f);
						config.ui_scale = std::clamp(config.ui_scale, 1.0f, 4.0f);

						{
							auto& scope_cfg = config.arena_mode_gui;
							revertable_checkbox("نمایش راهنمای زمینه‌ای", scope_cfg.context_tip_settings.is_enabled);

#if 0
							if (scope_cfg.context_tip_settings.is_enabled) {
								auto& scope_cfg = config.arena_mode_gui.context_tip_settings.value;
								auto indent = scoped_indent();

								revertable_slider(SCOPE_CFG_NVP(tip_offset_mult), 0.f, 1.f);

								revertable_color_edit(SCOPE_CFG_NVP(tip_text_color));
								revertable_color_edit(SCOPE_CFG_NVP(bound_key_color));
							}
#endif
						}

						revertable_enum("موقعیت نقشهٔ کوچک", config.drawing.minimap.position);
						revertable_enum("موقعیت نشانگرهای ناک‌اوت", config.arena_mode_gui.knockout_indicators_position);

						break;
					}
					case interface_settings_pane::HUD: {
						auto& scope_cfg = config.drawing;

						revertable_checkbox("حالت سینمایی", config.drawing.cinematic_mode);

						if (config.drawing.cinematic_mode) {
							text_disabled("(نمایشگر بازی را مستقل از گزینه‌های زیر پنهان می‌کند)");
						}

						ImGui::Separator();

						revertable_color_edit("رنگ دشمن", config.drawing.enemy_color);
						revertable_color_edit("رنگ هم‌تیمی", config.drawing.friendly_color);
						revertable_color_edit("رنگ نارنجک نوری", config.drawing.flashbang_color, ImGuiColorEditFlags_NoAlpha);
						tooltip_on_hover("رنگ صفحه هنگام کورشدن با نارنجک نوری.");

						revertable_checkbox("رنگی‌کردن دشمنان", config.drawing.colorize_enemies);
						revertable_checkbox("رنگی‌کردن هم‌تیمی‌ها", config.drawing.colorize_teammates);
						revertable_checkbox("رنگی‌کردن شخصیت خود", config.drawing.colorize_yourself);

						/*
							Clamped also after the slider - Ctrl+click would let any number be typed in.
						*/

						auto border_width_slider = [&](const auto label, int& width) {
							auto indent = scoped_indent();
							revertable_slider(label, width, min_character_border_width_v, max_character_border_width_v);
							width = std::clamp(width, min_character_border_width_v, max_character_border_width_v);
						};

						if (config.drawing.colorize_enemies) {
							border_width_slider("ضخامت حاشیهٔ دشمن", config.drawing.enemy_border_width);
						}

						if (config.drawing.colorize_teammates || config.drawing.colorize_yourself) {
							border_width_slider("ضخامت حاشیهٔ هم‌تیمی", config.drawing.teammate_border_width);
						}

						revertable_slider("تیرگی دشمن", config.drawing.enemy_darkening, 0.0f, 0.8f, "%.2f");
						revertable_slider("تیرگی هم‌تیمی", config.drawing.teammate_darkening, 0.0f, 0.8f, "%.2f");

						revertable_enum("هم‌تیمی‌ها پشت دیوار", config.drawing.teammates_behind_walls);
						revertable_checkbox("نمایش سایهٔ دشمنان برای تماشاگر", config.drawing.draw_enemy_silhouettes_in_spectator);

						revertable_enum("حالت نمایش هم‌تیمی‌ها", config.drawing.teammate_hud_mode);

						if (config.drawing.teammate_hud_mode == teammate_hud_type::MINIMAL) {
							auto indent = scoped_indent();
							revertable_enum("موقعیت نام هم‌تیمی", config.drawing.teammate_nickname_position);
							revertable_slider("فاصلهٔ نام هم‌تیمی", config.drawing.teammate_nickname_offset, -30, 30);
						}

						revertable_slider("فاصلهٔ نوار سلامتی کوچک", config.drawing.small_health_bar_offset, -30, 30);
						text_disabled("(برای دشمنان و هم‌تیمی‌ها)");

						ImGui::Separator();

						revertable_checkbox(SCOPE_CFG_NVP(draw_inventory));
						revertable_checkbox(SCOPE_CFG_NVP(draw_hotbar));

						revertable_checkbox("نمایش نوار سلامتی و مهمات", config.drawing.draw_hp_bar);
						revertable_checkbox("نمایش نوار انرژی شخصی", config.drawing.draw_pe_bar);
						revertable_checkbox("نمایش نوار هوشیاری", config.drawing.draw_cp_bar);
						revertable_slider("بالابردن نوار پول و سلامتی", config.drawing.right_bottom_bars_raise, 0, 800);
						text_disabled("(برحسب پیکسل؛ مثلاً برای بازکردن جا برای دوربین چهره)");
						revertable_checkbox("نمایش وضعیت شخصیت", config.drawing.draw_character_status);
						revertable_checkbox("نمایش مهمات باقی‌مانده", config.drawing.draw_remaining_ammo);
						revertable_checkbox("نمایش نشانگرهای آسیب", config.drawing.draw_damage_indicators);

						revertable_checkbox(SCOPE_CFG_NVP(draw_crosshairs));
						revertable_checkbox(SCOPE_CFG_NVP(draw_nicknames));
						revertable_checkbox(SCOPE_CFG_NVP(draw_health_numbers));
						revertable_checkbox(SCOPE_CFG_NVP(draw_small_health_bars));

						revertable_checkbox("نمایش نشانگرهای هم‌تیمی", config.drawing.draw_teammate_indicators.is_enabled);

						if (config.drawing.draw_teammate_indicators.is_enabled) {
							auto indent = scoped_indent();
							revertable_slider(augs::localization::tr("settings.alpha_id_colors", "Alpha##colors"), config.drawing.draw_teammate_indicators.value, 0.f, 1.f);
						}

						revertable_checkbox("نمایش نشانگرهای تاکتیکی", config.drawing.draw_tactical_indicators.is_enabled);
						text_disabled("(برای نمونه، محل بمبِ رهاشده)");

						if (config.drawing.draw_tactical_indicators.is_enabled) {
							auto indent = scoped_indent();
							revertable_slider(augs::localization::tr("settings.alpha_id_colors2", "Alpha##colors2"), config.drawing.draw_tactical_indicators.value, 0.f, 1.f);
						}

						revertable_checkbox("نمایش نشانگرهای خطر", config.drawing.draw_danger_indicators.is_enabled);

						if (config.drawing.draw_danger_indicators.is_enabled) {
							auto indent = scoped_indent();
							revertable_color_edit(augs::localization::tr("settings.color", "Color"), config.drawing.draw_danger_indicators.value);
						}

						revertable_checkbox(SCOPE_CFG_NVP(draw_offscreen_indicators));

						if (scope_cfg.draw_offscreen_indicators) {
							auto indent = scoped_indent();

							revertable_enum_radio(SCOPE_CFG_NVP(offscreen_reference_mode));
							revertable_checkbox(SCOPE_CFG_NVP(draw_offscreen_callouts));

							revertable_slider(SCOPE_CFG_NVP(nickname_characters_for_offscreen_indicators), 0, static_cast<int>(max_nickname_length_v));

							revertable_slider(SCOPE_CFG_NVP(show_danger_indicator_for_seconds), 0.f, 20.f);
							revertable_slider(SCOPE_CFG_NVP(fade_danger_indicator_for_seconds), 0.f, 20.f);

							revertable_slider(SCOPE_CFG_NVP(show_death_indicator_for_seconds), 0.f, 20.f);
							revertable_slider(SCOPE_CFG_NVP(fade_death_indicator_for_seconds), 0.f, 20.f);
						}

						revertable_checkbox("نمایش نشانگرهای فراخوان", config.drawing.draw_callout_indicators.is_enabled);
						revertable_checkbox("نمایش فراخوان شخصیت فعلی", config.drawing.print_current_character_callout);

						if (config.drawing.draw_callout_indicators.is_enabled) {
							auto indent = scoped_indent();
							revertable_slider(augs::localization::tr("settings.alpha_id_callouts", "Alpha##callouts"), config.drawing.draw_callout_indicators.value, 0.f, 1.f);
						}

						revertable_checkbox("نمایش نشانگرهای ناحیه", config.drawing.draw_area_markers.is_enabled);

						if (config.drawing.draw_area_markers.is_enabled) {
							auto indent = scoped_indent();
							revertable_slider(augs::localization::tr("settings.alpha_id_markers", "Alpha##markers"), config.drawing.draw_area_markers.value, 0.f, 1.f);
						}

						if (auto tutorial_bar_node = scoped_tree_node("نوار پیشرفت آموزش")) {
							revertable_checkbox("نمایش مقدار", config.drawing.draw_value_on_aura_bar);

							if (config.drawing.draw_value_on_aura_bar) {
								auto indent = scoped_indent();

								revertable_checkbox("به‌صورت درصد", config.drawing.aura_bar_value_as_percent);

								if (config.drawing.aura_bar_value_as_percent) {
									revertable_slider("رقم‌های اعشار", config.drawing.aura_bar_percent_decimal_places, 0, 3);
								}
							}
						}

						//revertable_drag_vec2(SCOPE_CFG_NVP(radar_pos));

#if 0
						{
							auto& scope_cfg = config;
							revertable_checkbox("نمایش پیام‌های رابط بازی", scope_cfg.hud_messages.is_enabled);

							if (scope_cfg.hud_messages.is_enabled) {
								auto& scope_cfg = config.hud_messages.value;
								auto indent = scoped_indent();

								revertable_slider(SCOPE_CFG_NVP(offset_mult), 0.f, 1.f);

								revertable_color_edit(SCOPE_CFG_NVP(text_color));
								revertable_slider(SCOPE_CFG_NVP(message_lifetime_secs), 1.0f, 20.0f);
								revertable_slider(SCOPE_CFG_NVP(message_fading_secs), 0.0f, 2.f);
								revertable_slider(SCOPE_CFG_NVP(max_simultaneous_messages), 1, 10);
							}
						}
#endif

						break;
					}
					case interface_settings_pane::CROSSHAIR: {
						auto& scope_cfg = config.drawing.crosshair;

						revertable_enum_radio(SCOPE_CFG_NVP(type));

						revertable_slider(SCOPE_CFG_NVP(scale), 0, 20);
						revertable_slider(SCOPE_CFG_NVP(border_width), 0, 20);

						revertable_checkbox(SCOPE_CFG_NVP(show_dot));

						if (scope_cfg.show_dot)
						{
							revertable_slider(SCOPE_CFG_NVP(dot_size), 0.f, 20.f);
						}

						revertable_slider(SCOPE_CFG_NVP(segment_length), 0.f, 200.f);
						revertable_slider(SCOPE_CFG_NVP(segment_thickness), 0.f, 20.f);
						revertable_slider(SCOPE_CFG_NVP(recoil_expansion_base), 0.f, 200.f);
						revertable_slider(SCOPE_CFG_NVP(recoil_expansion_mult), 0.f, 100.f);

						revertable_color_edit(SCOPE_CFG_NVP(inside_color));
						revertable_color_edit(SCOPE_CFG_NVP(border_color));

						if (scope_cfg.type == crosshair_type::CIRCULAR) {
							revertable_color_edit(SCOPE_CFG_NVP(background_color));
						}

						break;
					}
					case interface_settings_pane::MINIMAP: {
						auto& scope_cfg = config.drawing.minimap;

						revertable_checkbox(SCOPE_CFG_NVP(enabled));

						if (scope_cfg.enabled) {
							/*
								One block of sliders per state the minimap can be in.
								A zeroed gameplay alpha hides the minimap
								until the scoreboard is held.
							*/

							auto do_appearance = [&](const minimap_state_type state) {
								auto& scope_cfg = config.drawing.minimap.appearances[state];

								revertable_slider(SCOPE_CFG_NVP(master_alpha), 0.f, 1.f);
								revertable_slider(SCOPE_CFG_NVP(background_alpha), 0.f, 1.f);
								revertable_slider(SCOPE_CFG_NVP(size), 100, 600);
								tooltip_on_hover(augs::localization::tr("settings.minimap_pixels", "In pixels at 1080p - the minimap scales with the screen height."));
							};

							/*
								The gameplay appearance is what one tunes the most,
								so it stays in the open - only the scoreboard's
								is folded away.
							*/

							do_appearance(minimap_state_type::NORMAL);

							if (auto under_tab_node = scoped_tree_node(augs::localization::tr("settings.under_tab", "Under TAB"))) {
								do_appearance(minimap_state_type::UNDER_TAB);

								revertable_enum_radio(SCOPE_CFG_NVP(tab_behavior));

								if (scope_cfg.tab_behavior == minimap_tab_behavior_type::ZOOM_OUT) {
									auto indent = scoped_indent();
									revertable_slider(SCOPE_CFG_NVP(scoreboard_range_mult), 1.f, 4.f);
								}
							}

							revertable_slider(SCOPE_CFG_NVP(border_thickness), 1, 10);
							revertable_slider(SCOPE_CFG_NVP(dot_size_mult), 0.5f, 3.f);
							revertable_slider(SCOPE_CFG_NVP(range_mult), 0.5f, 4.f);
							revertable_slider(SCOPE_CFG_NVP(show_entire_map_if_fits_mult), 0.f, 4.f);
							tooltip_on_hover(augs::localization::tr("settings.minimap_fov", "Shows the whole map if it fits within this many fields of view.\n0 disables it."));

							if (auto colors_node = scoped_tree_node(augs::localization::tr("settings.colors", "Colors"))) {
								revertable_color_edit(SCOPE_CFG_NVP(background_color));
								revertable_color_edit(SCOPE_CFG_NVP(border_color));
								revertable_color_edit(SCOPE_CFG_NVP(obstacle_color));
								revertable_color_edit(SCOPE_CFG_NVP(portal_color));
								revertable_color_edit(SCOPE_CFG_NVP(hazard_color));
								revertable_color_edit(SCOPE_CFG_NVP(marker_color));
								revertable_color_edit(SCOPE_CFG_NVP(fog_of_war_color));
								tooltip_on_hover(augs::localization::tr("settings.fog_alpha", "Zero alpha disables the fog of war overlay."));
								revertable_color_edit(SCOPE_CFG_NVP(player_color));
								revertable_color_edit(SCOPE_CFG_NVP(teammate_color));
								revertable_color_edit(SCOPE_CFG_NVP(enemy_color));
							}

							revertable_checkbox(SCOPE_CFG_NVP(clamp_important_to_border));
							revertable_checkbox(SCOPE_CFG_NVP(draw_viewed_player_ring));
						}

						break;
					}
					case interface_settings_pane::LASER: {
						auto& scope_cfg = config.drawing;

						const auto laser_hotkey = [&]() -> std::string {
							const auto found_k = key_or_default(config.general_gui_controls, general_gui_intent_type::TOGGLE_WEAPON_LASER);

							if (found_k == augs::event::keys::key()) {
								return "(تعیین‌نشده)";
							}

							return key_to_string(found_k);
						}();

						text_disabled(typesafe_sprintf("لیزر را در بازی با %x روشن یا خاموش کنید.", laser_hotkey));

						auto trajectory_options = [&](const auto label, bool& drawn, throw_trajectory_mode& mode) {
							revertable_checkbox(label, drawn);
							tooltip_on_hover(augs::localization::tr("settings.throw_trajectory", "Shows where it would fly if thrown right now, bouncing off the walls.\nOtherwise it gets a straight laser like guns."));

							if (drawn) {
								auto indent = scoped_indent();
								revertable_enum(std::string(augs::localization::tr("settings.style_label", "Style##")) + label, mode);
							}
						};

						trajectory_options("مسیر پرتاب نارنجک", scope_cfg.draw_grenade_trajectories, scope_cfg.grenade_trajectory_mode);
						trajectory_options("مسیر پرتاب سلاح سرد", scope_cfg.draw_melee_trajectories, scope_cfg.melee_trajectory_mode);

						const bool any_trajectories = scope_cfg.draw_grenade_trajectories || scope_cfg.draw_melee_trajectories;

						const bool any_silhouettes =
							(scope_cfg.draw_grenade_trajectories && scope_cfg.grenade_trajectory_mode == throw_trajectory_mode::SILHOUETTES)
							|| (scope_cfg.draw_melee_trajectories && scope_cfg.melee_trajectory_mode == throw_trajectory_mode::SILHOUETTES)
						;

						if (any_trajectories) {
							ImGui::Separator();

							if (scope_cfg.draw_grenade_trajectories) {
								revertable_checkbox("نمایش مسیر پیش از پرتاب نارنجک، حتی با لیزر خاموش", scope_cfg.draw_grenade_trajectory_when_throwing);
								tooltip_on_hover("برای نارنجک آمادهٔ پرتاب.");
							}

							if (scope_cfg.draw_melee_trajectories) {
								revertable_checkbox("نمایش مسیر پیش از پرتاب سلاح سرد، حتی با لیزر خاموش", scope_cfg.draw_melee_trajectory_when_throwing);
								tooltip_on_hover("برای سلاح سردی که قرار است پرتاب شود.");
							}

							if (any_silhouettes) {
								revertable_checkbox("هنگام پرتاب با سلاح در دست دیگر، سایه‌ها حفظ شوند", scope_cfg.draw_throw_trajectories_during_side_throws);
								tooltip_on_hover(augs::localization::tr("settings.trajectory_laser_tip", "Otherwise the trajectory is drawn as a laser for that short moment,\nin place of the laser of the gun."));

								revertable_slider("شفافیت سایه", scope_cfg.throw_trajectory_alpha, 0.f, 1.f);
								revertable_slider("فاصلهٔ سایه‌ها", scope_cfg.throw_trajectory_gap, 0.f, 5.f);
								tooltip_on_hover(augs::localization::tr("settings.between_silhouettes", "Between the silhouettes, in their radii."));
							}

							revertable_slider("شفافیت سایهٔ محل فرود", scope_cfg.throw_trajectory_end_alpha, 0.f, 1.f);
						}

						ImGui::Separator();

						{
							auto& scope_cfg = config.drawing.minimap;

							revertable_checkbox("نمایش لیزرها روی نقشهٔ کوچک", scope_cfg.draw_lasers);

							if (scope_cfg.draw_lasers) {
								auto indent = scoped_indent();
								revertable_checkbox("متحرک‌کردن خط‌چین‌ها", scope_cfg.animate_laser_dashes);
							}
						}

						break;
					}
					case interface_settings_pane::FOG_OF_WAR: {
						auto& scope_cfg = config.drawing.fog_of_war_appearance;

						revertable_color_edit("رنگ پوشش میدان دید", scope_cfg.overlay_color);

						text("نمایش رنگ پوشش روی:");

						{
							auto indent = scoped_indent();

							auto& f = scope_cfg.overlay_color_on_visible;
							if (ImGui::RadioButton("ناحیهٔ قابل‌دید", f)) {
								f = true;
							}

							if (ImGui::RadioButton("مهِ پوشاننده", !f)) {
								f = false;
							}
							text("\n");
							revert(f);
						}

						break;
					}
					case interface_settings_pane::CHAT: {
						auto& scope_cfg = config.client.client_chat;

						revertable_slider(SCOPE_CFG_NVP(chat_window_width), 100u, 500u);
#if 0
						revertable_drag_rect_bounded_vec2i(SCOPE_CFG_NVP(chat_window_offset), 0.3f, -vec2i(screen_size), vec2i(screen_size));
#endif

						revertable_slider(SCOPE_CFG_NVP(show_recent_chat_messages_num), 0u, 30u);
						revertable_slider(SCOPE_CFG_NVP(keep_recent_chat_messages_for_seconds), 0.f, 30.f);

						break;
					}
					case interface_settings_pane::HUD_SKIN: {
						if (auto node = scoped_tree_node("جدول امتیازها")) {
							auto scope = scoped_indent();
							auto& scope_cfg = config.arena_mode_gui.scoreboard_settings;

							revertable_slider(SCOPE_CFG_NVP(cell_bg_alpha), 0.f, 1.f);

							revertable_drag_vec2(SCOPE_CFG_NVP(player_row_inner_padding), 1.f, 0, 20);

							revertable_color_edit(SCOPE_CFG_NVP(background_color));
							revertable_color_edit(SCOPE_CFG_NVP(border_color));

							revertable_slider(SCOPE_CFG_NVP(bg_lumi_mult), 0.f, 5.f);
							revertable_slider(SCOPE_CFG_NVP(text_lumi_mult), 0.f, 5.f);
							revertable_slider(SCOPE_CFG_NVP(current_player_bg_lumi_mult), 0.f, 5.f);
							revertable_slider(SCOPE_CFG_NVP(current_player_text_lumi_mult), 0.f, 5.f);
							revertable_slider(SCOPE_CFG_NVP(dead_player_bg_lumi_mult), 0.f, 1.f);
							revertable_slider(SCOPE_CFG_NVP(dead_player_bg_alpha_mult), 0.f, 1.f);
							revertable_slider(SCOPE_CFG_NVP(dead_player_text_alpha_mult), 0.f, 1.f);
							revertable_slider(SCOPE_CFG_NVP(dead_player_text_lumi_mult), 0.f, 1.f);

							revertable_slider(SCOPE_CFG_NVP(text_stroke_lumi_mult), 0.f, 1.f);
							revertable_slider(SCOPE_CFG_NVP(faction_logo_alpha), 0.f, 1.f);
							revertable_checkbox(SCOPE_CFG_NVP(dark_color_overlay_under_score));
						}

						if (auto node = scoped_tree_node("فهرست خرید")) {
							auto scope = scoped_indent();
							auto& scope_cfg = config.arena_mode_gui.buy_menu_settings;

							revertable_color_edit(SCOPE_CFG_NVP(disabled_bg));
							revertable_color_edit(SCOPE_CFG_NVP(disabled_active_bg));

							revertable_color_edit(SCOPE_CFG_NVP(already_owns_bg));
							revertable_color_edit(SCOPE_CFG_NVP(already_owns_active_bg));

							revertable_color_edit(SCOPE_CFG_NVP(already_owns_other_type_bg));
							revertable_color_edit(SCOPE_CFG_NVP(already_owns_other_type_active_bg));

							revertable_color_edit(SCOPE_CFG_NVP(make_room_bg));
							revertable_color_edit(SCOPE_CFG_NVP(make_room_active_bg));
							tooltip_on_hover(augs::localization::tr("settings.purchase_overflow", "A purchase that is made anyway - the oldest items fall out to make room."));
						}

						auto& scope_cfg = config.arena_mode_gui;

						if (auto node = scoped_tree_node("نشانگرهای ناک‌اوت")) {
							auto scope = scoped_indent();

							revertable_slider(SCOPE_CFG_NVP(between_knockout_boxes_pad), 0u, 20u);
							revertable_slider(SCOPE_CFG_NVP(inside_knockout_box_pad), 0u, 20u);
							revertable_slider(SCOPE_CFG_NVP(weapon_icon_horizontal_pad), 0u, 20u);
							revertable_slider(SCOPE_CFG_NVP(show_recent_knockouts_num), 0u, 20u);
							revertable_slider(SCOPE_CFG_NVP(keep_recent_knockouts_for_seconds), 0.f, 20.f);
							revertable_slider(augs::localization::tr("settings.weapon_icon_height", "Max weapon icon height (0 for no limit)"), scope_cfg.max_weapon_icon_height, 0u, 100u);
						}

						if (auto node = scoped_tree_node("نشانگر پول")) {
							auto scope = scoped_indent();

							drag(augs::localization::tr("settings.money_x", "Money indicator position X"), scope_cfg.money_indicator_pos.x, 0.3f, -vec2i(screen_size).x, vec2i(screen_size).x);
							drag(augs::localization::tr("settings.money_y", "Money indicator position Y"), scope_cfg.money_indicator_pos.y, 0.3f, -vec2i(screen_size).y, vec2i(screen_size).y);

							revertable_color_edit(augs::localization::tr("settings.money_color", "Money indicator color"), scope_cfg.money_indicator_color);
							revertable_color_edit(augs::localization::tr("settings.money_bar", "Money bar color"), scope_cfg.money_bar_color);
							revertable_color_edit(augs::localization::tr("settings.award_color", "Award indicator color"), scope_cfg.award_indicator_color);
							revertable_slider(SCOPE_CFG_NVP(show_recent_awards_num), 0u, 20u);
							revertable_slider(SCOPE_CFG_NVP(keep_recent_awards_for_seconds), 0.f, 20.f);
						}

						break;
					}
					case interface_settings_pane::STYLE_EDITOR: {
						text(
							"این ابزار تغییر سبکِ ImGui است.\n"
							"برای ذخیرهٔ تغییرات در پروندهٔ پیکربندی محلی،\n"
							"ابتدا «ذخیرهٔ مرجع» و سپس دکمهٔ ذخیرهٔ تنظیمات در پایین را بزنید."
						);

						ImGui::Separator();
						ImGui::ShowStyleEditor(&config.gui_style);

						break;
					}
					default: {
						break;
					}
				}

				break;
			}
			case settings_pane::ACCOUNT: {
				/*
					The Steam, CrazyGames and itch.io builds have no key to link or manage here - only Info.
					itch.io: every itch.io game shares the browser storage, so its key stays for casual play only.
				*/

				// The localized build keeps account details local and does not expose
				// the original site's Steam-linking or cloud-backup panes.
				const int num_account_panes = 1;

				if (static_cast<int>(active_account_pane) >= num_account_panes) {
					active_account_pane = account_settings_pane::INFO;
				}

				const auto steam_icon_room = std::string("     ");

				/*
					No tab row for a single pane (the Steam build, CrazyGames, itch.io) - just its content.
				*/

				if (num_account_panes > 1) {
					do_pretty_tabs(
						active_account_pane,
						[steam_icon_room](const account_settings_pane p) -> std::optional<std::string> {
							if (p == account_settings_pane::LINK_WITH_STEAM) {
								return steam_icon_room + "پیوند به استیم";
							}

							return persian_settings_tab_name(format_enum(p));
						},
						num_account_panes,
						[this](const account_settings_pane p) {
							if (p != account_settings_pane::LINK_WITH_STEAM || necessary_images == nullptr) {
								return;
							}

							/*
								The Steam logo in the room left for it before the label.
							*/

							const auto& entry = (*necessary_images)[assets::necessary_image_id::STEAM_BUTTON];
							const auto min = ImGui::GetItemRectMin();
							const auto max = ImGui::GetItemRectMax();
							const auto side = (max.y - min.y) * 0.6f;
							const auto room = ImGui::CalcTextSize("     ").x;

							/*
								Its padding is wide - the logo ends a third of its side before the label.
							*/

							const auto label_x = (min.x + max.x) / 2 - ImGui::CalcTextSize(("     " + std::string("Link with Steam")).c_str()).x / 2 + room;

							auto cursor = scoped_preserve_cursor();
							ImGui::SetCursorScreenPos(ImVec2(label_x - side - side / 3, min.y + (max.y - min.y - side) / 2));
							game_image(entry, vec2::square(side), white, vec2::zero, augs::imgui_atlas_type::GAME);
						}
					);
				}

				auto& scope_cfg = config.client;

				switch (active_account_pane) {
					case account_settings_pane::INFO: {
						/*
							The profile: the avatar, the nickname and the clan - the account's while it is signed in
							and "Use my Steam name and avatar" is on, one's own otherwise.
						*/

						const auto& signed_in = scope_cfg.signed_in;
						const bool account_profile_in_effect = !signed_in.nickname.empty();

						{
							augs::atlas_entry entry;
							entry.atlas_space = xywh(0, 0, 1, 1);
							const auto avatar_size = vec2::square(max_avatar_side_v);

							const auto pos = ImGui::GetCursorScreenPos();
							game_image(entry, avatar_size, white, vec2::zero, augs::imgui_atlas_type::AVATAR_PREVIEW);

							/*
								One's own avatar is changed by clicking it - the account's comes from the account.
							*/

#if !PLATFORM_WEB
							if (signed_in.avatar_image_path.empty()) {
								const auto tooltip = typesafe_sprintf(augs::localization::tr("settings.change_avatar", "Change avatar\n\nAny image - scaled down to %xx%x."), max_avatar_side_v, max_avatar_side_v);

								const bool avatar_clicked = editable_image_overlay("Avatar", pos, ImVec2(avatar_size.x, avatar_size.y), tooltip);

								if (avatar_clicked && !window.has_file_dialog()) {
									account_message = ::get_no_file_dialog_notice();
								}
								else if (avatar_clicked && !chosen_avatar.valid()) {
									chosen_avatar = launch_async(
										[&window]() -> std::optional<augs::path_type> {
											const std::vector<augs::window::file_dialog_filter> filters = {
												{ augs::localization::tr("settings.avatar_file", "Image file"), "*.png;*.jpg;*.jpeg;*.bmp;*.tga" },
												{ "All files", "*" }
											};
		
											const auto path = window.open_file_dialog(filters, augs::localization::tr("settings.choose_avatar", "Choose avatar image"));
		
											if (!path.has_value()) {
												return std::nullopt;
											}
		
											try {
												auto image = augs::image();
												image.from_file(*path);
		
												const auto max_side = static_cast<unsigned>(max_avatar_side_v);
												auto size = image.get_size();
		
												if (size.x > max_side || size.y > max_side) {
													size.x = std::min(size.x, max_side);
													size.y = std::min(size.y, max_side);
													image.scale(size);
												}
		
												image.save_as_png(CACHED_AVATAR);
												return augs::path_type(CACHED_AVATAR);
											}
											catch (...) {
												return std::nullopt;
											}
										}
									);
								}
							}
							else {
								ImGui::Dummy(ImVec2(avatar_size.x, avatar_size.y));
							}
#else
							(void)pos;
							ImGui::Dummy(ImVec2(avatar_size.x, avatar_size.y));
#endif
							ImGui::SameLine();
						}

						ImGui::BeginGroup();

						{
#if WEB_CRAZYGAMES
							const auto label = std::string(augs::localization::tr("settings.guest_nickname", "Nickname (guest)"));
#else
							const auto label = typesafe_sprintf(augs::localization::tr("settings.nickname_length", "Nickname (%x-%x characters)"), min_nickname_length_v, max_nickname_length_v);
#endif

							if (account_profile_in_effect) {
								auto shown = std::string(signed_in.nickname);
								auto scope = maybe_disabled_cols({}, true);
								input_text(label, shown, ImGuiInputTextFlags_ReadOnly);
								tooltip_on_hover(typesafe_sprintf(augs::localization::tr("settings.use_profile_tip", "Uncheck \"Use my %x name and avatar\" to use your own."), signed_in.provider_label));
							}
							else if (const auto* const account_nickname = std::getenv("MD2_ACCOUNT_NICKNAME"); account_nickname != nullptr && *account_nickname != '\0') {
								auto shown = std::string(account_nickname);
								auto scope = maybe_disabled_cols({}, true);
								input_text(label, shown, ImGuiInputTextFlags_ReadOnly);
							}
							else {
								revertable_input_text(label, scope_cfg.nickname);
							}
						}

						/*
							Not while it is being typed - deleting the last letter must not put augs::localization::tr("settings.player", "Player") under the cursor.
						*/

						if (scope_cfg.nickname.length() < min_nickname_length_v && !ImGui::IsAnyItemActive()) {
							scope_cfg.nickname = augs::localization::tr("settings.player", "Player");
						}

						revertable_input_text(augs::localization::tr("settings.clan", "Clan"), scope_cfg.clan);
						tooltip_on_hover(augs::localization::tr("settings.nickname_scoreboard_tip", "Displayed e.g. in scoreboard.\n\nUp to 20 characters."));

#if !PLATFORM_WEB
						if (signed_in.avatar_image_path.empty()) {
							if (valid_and_is_ready(chosen_avatar)) {
								if (const auto chosen = chosen_avatar.get()) {
									scope_cfg.avatar_image_path = *chosen;
									avatar_changed = true;
								}
							}
						}
#endif

						if (const auto& provider = signed_in.provider_label; !provider.empty()) {
							checkbox(typesafe_sprintf(augs::localization::tr("settings.use_profile", "Use my %x name and avatar"), provider), scope_cfg.use_account_profile);
						}

						ImGui::EndGroup();

						ImGui::Separator();

						/*
							The account, its id to copy (e.g. for a server admin) and its profile on hypersomnia.io.
						*/

						if (!current_account_seed().has_value()) {
#if PLATFORM_WEB
							text_color("حسابی پیدا نشد؛ کلید حساب در این مرورگر آسیب دیده است. بخش پشتیبان‌گیری را ببینید.", orange);
#else
							text_color("حسابی پیدا نشد؛ پروندهٔ account.key آسیب دیده است. بخش پشتیبان‌گیری را ببینید.", orange);
#endif
						}
						else if (current_account_id.empty()) {
							spinner_line("در حال ورود...", white);
						}
						else {
							const bool is_key = identity_cert::is_key_account(current_account_id);
							const auto& provider = signed_in.provider_label;

							/*
								The account as one reads it - "Key account", "Steam: name" - and under it its id,
								with the copy icon a tournament's organizer or a server's admin asks for.
							*/

							const auto label = [&]() -> std::string {
								if (is_key) {
									return "حساب محلی";
								}

								const auto name = identity != nullptr ? identity->get_profile().name : std::string();
								return "حساب کاربری: " + (name.empty() ? current_account_id : name);
							}();

							const auto copied_id = is_key ? "0x" + current_account_id.substr(4) : current_account_id;
							const auto shown_id = is_key ? identity_key::short_form_of_account(current_account_id) : current_account_id;

							text("حساب:");
							ImGui::SameLine();
							text_color(label, is_key ? rgba(white) : rgba(green));

							text("شناسهٔ حساب:");
							ImGui::SameLine();
							text_disabled(shown_id);
							ImGui::SameLine();
							copy_icon_button("AccountId", copied_id, "کپی شناسهٔ حساب");

							if (is_key && !signed_in.provider_label.empty()) {
								/*
									The account is Steam's or CrazyGames' - only not signed in right now.
								*/

								text_disabled(typesafe_sprintf("تا پیش از ورود، پیشرفت بازی برای %x ثبت می‌شود.", signed_in.provider_label, identity_key::account_kind_name_lowercase()));
							}
							else if (is_key) {
#if WEB_CRAZYGAMES
								text_disabled("برای نگه‌داشتن پیشرفت و بازی رتبه‌ای وارد حساب شوید.");

								if (augs::imgui::button("ورود")) {
									wants_crazygames_sign_in = true;
								}
#elif WEB_ITCH
								text_disabled("پیشرفت فقط در این مرورگر ذخیره می‌شود.\nبرای بازی رتبه‌ای، سرور رتبه‌ای را پیکربندی کنید.");
#endif

#if PLATFORM_WEB && !WEB_CRAZYGAMES
								if (::web_storage_may_be_cleared() != 0) {
#if WEB_ITCH
									text_color("اگر چند روز بازی نکنید، ممکن است مرورگر حساب شما را پاک کند؛ از آن نسخهٔ پشتیبان بگیرید.", orange);
#else
									text_color("اگر چند روز بازی نکنید، ممکن است مرورگر حساب شما را پاک کند؛\nاز آن نسخهٔ پشتیبان بگیرید.", orange);
#endif
								}
#endif
							}
						}

						if (identity != nullptr && identity->sign_in_failed(identity_input, augs::steady_secs())) {
							if (identity->is_requesting()) {
								spinner_line(typesafe_sprintf("در حال ورود به حساب کاربری...", signed_in.provider_label), white);
							}
							else {
								text_color(typesafe_sprintf("ورود به حساب کاربری ناموفق بود.", signed_in.provider_label), orange);
								ImGui::SameLine();

								if (augs::imgui::button("تلاش دوباره##SignIn")) {
									sign_in_retry_wanted = true;
								}

								/*
									Why - a ban, no broker set - right under it, not only on hover.
								*/

								if (!identity_error.empty()) {
									text_disabled(identity_error);
								}
							}
						}

						break;
					}
#if !WEB_CRAZYGAMES
					case account_settings_pane::LINK_WITH_STEAM: {
						perform_account_link_pane(config.website_url);
						break;
					}
					case account_settings_pane::BACKUP: {
						perform_account_manage_pane(window);
						break;
					}
#endif
					default: break;
				}

#if !WEB_CRAZYGAMES
				perform_import_modal(config, last_saved_config, canon_config_with_confd, config_path_for_saving);
#endif

				if (account_profile_wanted) {
					/*
						Saved right away, without the other unsaved changes of the settings.
					*/

					account_profile_wanted = false;
					config.client.use_account_profile = true;
					last_saved_config.client.use_account_profile = true;
					last_saved_config.save_patch(canon_config_with_confd, config_path_for_saving, true);
				}
				perform_account_message_modal();

				break;
			}
			case settings_pane::CLIENT: {
				do_pretty_tabs(active_client_pane, [](const client_settings_pane p) { return persian_settings_tab_name(format_enum(p)); });

				auto& scope_cfg = config.client;

				switch (active_client_pane) {
					case client_settings_pane::GENERAL: {
						revertable_checkbox(augs::localization::tr("settings.record_demo", "Record demo"), scope_cfg.record_demo);

#if 0
						if (scope_cfg.demo_recording_path.is_enabled) {
							auto scope = scoped_indent();
					
							revertable_slider(SCOPE_CFG_NVP(flush_demo_to_disk_once_every_secs), 1u, 120u);
						}
#endif

#if 0
						{
							auto& scope_cfg = config.arena_mode_gui;
							revertable_checkbox(SCOPE_CFG_NVP(show_client_resyncing_notifier));
						}
#endif

#if 0
						if (auto node = scoped_tree_node("پیشرفته")) {
							revertable_enum_radio(augs::localization::tr("settings.spectate", "Spectate:"), scope_cfg.spectated_arena_type, true);
							revertable_slider(SCOPE_CFG_NVP(max_buffered_server_commands), 0u, 10000u);
							revertable_slider(SCOPE_CFG_NVP(max_predicted_client_commands), 0u, 3000u);
						}
#endif

						revertable_slider(augs::localization::tr("settings.max_bandwidth", "Max direct file bandwidth (per second)"), scope_cfg.max_direct_file_bandwidth, 0.0f, 2.f, "%.2f MB");

						tooltip_on_hover(augs::localization::tr("settings.external_fallback_tip", "If the external provider does not have the hosted map,\nthe client will download it directly through UDP as a fallback mechanism.\nNote this will always be the case with Editor playtesting."));

						break;
					}
					case client_settings_pane::LAG_COMPENSATION: {
						do_lag_simulator(config.client.network_simulator);

						{
							auto& scope_cfg = config.simulation_receiver;
							revertable_slider(SCOPE_CFG_NVP(misprediction_smoothing_multiplier), 0.f, 3.f);
						}

						{
							auto& scope_cfg = config.lag_compensation;
							revertable_checkbox(SCOPE_CFG_NVP(simulate_decorative_organisms_during_reconciliation));
						}

						ImGui::Separator();

						text_color(augs::localization::tr("settings.prediction", "Prediction settings"), yellow);

						ImGui::Separator();

						{
							auto& lag = config.lag_compensation;
							auto& effects = lag.effect_prediction;

							revertable_enum(augs::localization::tr("settings.death_local", "Local player death"), lag.local_player_death);
							revertable_enum(augs::localization::tr("settings.death_particles", "Death particles of killed players"), effects.death_particles);
							revertable_enum(augs::localization::tr("settings.death_sounds", "Death sounds of killed players"), effects.death_sounds);
							revertable_enum(augs::localization::tr("settings.item_drop_sounds", "Item drop sounds of killed players"), effects.item_drop_sounds);
							revertable_enum(augs::localization::tr("settings.body_drop_sounds", "Body drop sounds of killed players"), effects.body_drop_sounds);
						}

						ImGui::Separator();

						text_color(augs::localization::tr("settings.jitter", "Jitter compensation"), yellow);

						ImGui::Separator();

						{
							auto& scope_cfg = config.client.net.jitter;

							revertable_slider(SCOPE_CFG_NVP(buffer_at_least_steps), 0u, 10u);
							revertable_slider(SCOPE_CFG_NVP(buffer_at_least_ms), 0u, 100u);
							revertable_slider(SCOPE_CFG_NVP(max_commands_to_squash_at_once), uint8_t(0), uint8_t(255));
						}

						break;
					}
					default: {
						break;
					}
				}

				break;
			}
#if !WEB_LOWEND
			case settings_pane::SERVER: {
				do_server_settings();
				break;
			}
			case settings_pane::EDITOR: {
				do_pretty_tabs(active_editor_pane, [](const editor_settings_pane p) { return persian_settings_tab_name(format_enum(p)); });

				switch (active_editor_pane) {
					case editor_settings_pane::AUTOSAVE: {
						revertable_checkbox(augs::localization::tr("settings.autosave_focus", "Autosave when window loses focus"), config.editor.autosave.on_lost_focus);
						revertable_checkbox(augs::localization::tr("settings.autosave_periodic", "Autosave periodically"), config.editor.autosave.periodically);

						if (config.editor.autosave.periodically) {
							auto scope = scoped_indent();
							text(augs::localization::tr("settings.autosave_period", "Autosave once per"));
							ImGui::SameLine();
							revertable_drag("minutes", config.editor.autosave.once_every_min, 0.002, 0.05, 2000.0);
						}

						text_disabled("(Note that when you exit the editor with unsaved changes,\nyour work will ALWAYS be autosaved)");

#if TODO
						text(augs::localization::tr("settings.remember_last", "Remember last"));
						ImGui::SameLine();

						revertable_drag("commands for undoing", config.editor.remember_last_n_commands, 1, 10, 2000);
#endif

						ImGui::Separator();

						text(augs::localization::tr("settings.autosave_loaded", "If loaded autosave, show: "));
						ImGui::SameLine();
						revertable_enum("##WhenAutosave", config.editor.autosave.if_loaded_autosave_show);
						revertable_checkbox(augs::localization::tr("settings.autosave_alert", "Alert when loaded autosave"), config.editor.autosave.alert_when_loaded_autosave);

						if (config.editor.autosave.if_loaded_autosave_show == editor_autosave_load_option::AUTOSAVED_VERSION) {
							tooltip_on_hover(augs::localization::tr("settings.autosave_popup_tip", "Whenever you open a project that has autosaved changes,\nthis will show a popup that forces you to click OK so that\nyou never miss the fact you've opened an autosave.\n\nYou can safely untick it if the popup annoys you."));
						}
						else {
							tooltip_on_hover(augs::localization::tr("settings.autosave_available_tip", "Whenever you open a project that has autosaved changes,\nthis will show a popup that forces you to click OK so that\nyou never miss the fact autosave is available.\n\nYou can safely untick it if the popup annoys you."));
						}

						break;
					}
					case editor_settings_pane::NODES: {
						revertable_checkbox(augs::localization::tr("settings.warp_cursor", "Warp cursor when moving nodes with T"), config.editor.warp_cursor_when_moving_nodes);

						{
							auto& scope_cfg = config.editor;
							revertable_checkbox(SCOPE_CFG_NVP(keep_source_nodes_selected_on_mirroring));
						}

						ImGui::Separator();
						text_color(augs::localization::tr("settings.highlights", "Highlights"), yellow);
						ImGui::Separator();

						{
							auto& scope_cfg = config.editor.entity_selector;

							revertable_color_edit(SCOPE_CFG_NVP(hovered_color));
							revertable_color_edit(SCOPE_CFG_NVP(hovered_dashed_line_color));

							revertable_color_edit(SCOPE_CFG_NVP(selected_color));
							revertable_color_edit(SCOPE_CFG_NVP(held_color));
						}

#if 0
						{
							auto& scope_cfg = config.editor;

							revertable_color_edit(SCOPE_CFG_NVP(controlled_entity_color));
							revertable_color_edit(SCOPE_CFG_NVP(matched_entity_color));
						}
#endif

						break;
					}
					case editor_settings_pane::GRID: {
						auto& scope_cfg = config.editor.grid.render;

						if (auto lines = scoped_tree_node(augs::localization::tr("settings.line_colors", "Line colors"))) {
							for (std::size_t i = 0; i < scope_cfg.line_colors.size(); ++i) {
								revertable_color_edit(std::to_string(i), scope_cfg.line_colors[i]);
							}
						}

						{
							auto& po2 = scope_cfg.maximum_power_of_two;

							revertable_slider(augs::localization::tr("settings.max_power_two", "Maximum power of 2"), po2, 3u, 20u);
							ImGui::SameLine();
							text(typesafe_sprintf("(Max grid size: %x)", 1 << po2));
						}

						revertable_slider(augs::localization::tr("settings.alpha", "Alpha"), scope_cfg.alpha_multiplier, 0.f, 1.f);
						revertable_slider(SCOPE_CFG_NVP(hide_grids_smaller_than), 0u, 128u);

						break;
					}
					case editor_settings_pane::CAMERA: {
						revertable_drag("Panning speed", config.editor.camera.panning_speed, 0.001f, -10.f, 10.f);

#if 0
						if (auto node = scoped_tree_node(augs::localization::tr("settings.goto_dialogs", "\"Go to\" dialogs"))) {
							revertable_slider(augs::localization::tr("settings.width", "Width"), config.editor.go_to.dialog_width, 30u, static_cast<unsigned>(screen_size.x));
							revertable_slider(augs::localization::tr("settings.lines_to_show", "Number of lines to show"), config.editor.go_to.num_lines, 1u, 300u);
						}
#endif

						break;
					}
					case editor_settings_pane::NOTIFICATIONS: {
						auto& scope_cfg = config.editor.action_notification;

						revertable_checkbox(SCOPE_CFG_NVP(enabled));

						if (scope_cfg.enabled) {
							revertable_slider(SCOPE_CFG_NVP(show_for_ms), 0u, 20000u);
							revertable_drag(SCOPE_CFG_NVP(offset.y));

							revertable_color_edit(SCOPE_CFG_NVP(bg_color));
							revertable_color_edit(SCOPE_CFG_NVP(bg_border_color));

							revertable_slider(SCOPE_CFG_NVP(max_width), 10u, 1000u);
							revertable_drag_vec2(SCOPE_CFG_NVP(text_padding));
						}

						break;
					}
					case editor_settings_pane::UPLOADING: {
						auto& scope_cfg = config.editor;

						thread_local bool show = false;
						const auto flags = show ? 0 : ImGuiInputTextFlags_Password;

						input_text(augs::localization::tr("settings.upload_api_key", "Upload API key"), scope_cfg.upload_api_key, flags); ImGui::SameLine(); checkbox(augs::localization::tr("settings.show", "Show"), show); revert(scope_cfg.upload_api_key);

						revertable_input_text(augs::localization::tr("settings.upload_url", "Upload URL"), scope_cfg.upload_url);

						break;
					}
					default: {
						break;
					}
				}

#if 0
				if (auto node = scoped_tree_node(augs::localization::tr("settings.appearance", "Appearance"))) {
					if (auto node = scoped_tree_node(augs::localization::tr("settings.property_editor", "Property editor"))) {
						auto& scope_cfg = config.editor.property_editor;

						revertable_color_edit(SCOPE_CFG_NVP(different_values_frame_bg));
						revertable_color_edit(SCOPE_CFG_NVP(different_values_frame_hovered_bg));
						revertable_color_edit(SCOPE_CFG_NVP(different_values_frame_active_bg));
					}

					auto& scope_cfg = config.editor;

					revertable_color_edit(SCOPE_CFG_NVP(tutorial_text_color));
					revertable_color_edit(SCOPE_CFG_NVP(rectangular_selection_color));
					revertable_color_edit(SCOPE_CFG_NVP(rectangular_selection_border_color));
				}

				if (auto node = scoped_tree_node(augs::localization::tr("settings.player", "Player"))) {
					auto& scope_cfg = config.editor.player;

					revertable_slider(SCOPE_CFG_NVP(snapshot_interval_in_steps), 400u, 5000u);
				}

				if (auto node = scoped_tree_node(augs::localization::tr("settings.debug", "Debug"))) {
					auto& scope_cfg = config.editor;

					revertable_checkbox(SCOPE_CFG_NVP(save_entropies_to_live_file));
				}
#endif

				break;
			}
#endif

			case settings_pane::ADVANCED: {
				do_pretty_tabs(active_advanced_pane, [](const advanced_settings_pane p) { return persian_settings_tab_name(format_enum(p)); });

				switch (active_advanced_pane) {
					case advanced_settings_pane::SYSTEM: {
#if !PLATFORM_WEB
						revertable_checkbox(augs::localization::tr("settings.draw_cursor_fullscreen", "Draw own cursor in fullscreen"), config.window.draw_own_cursor_in_fullscreen);

#if 0
						tooltip_on_hover(augs::localization::tr("settings.cursor_help", "Try this if the cursor malfunctions for any reason.\nE.g. sometimes the system cursor disappears in fullscreen on Windows,\nor it breaks with fractional scaling on Wayland."));
#else
						tooltip_on_hover(augs::localization::tr("settings.cursor_experimental", "Experiment if the cursor malfunctions for any reason."));
#endif
#endif

#if PLATFORM_UNIX
						revertable_checkbox(augs::localization::tr("settings.map_caps", "Map CAPS LOCK to ESC"), config.window.map_caps_lock_to_esc);
#endif

#if !PLATFORM_WEB
						ImGui::Separator();

						text_color(augs::localization::tr("settings.auto_updates", "Automatic updates"), yellow);

						ImGui::Separator();

						{
							auto& scope_cfg = config.self_update;

							revertable_checkbox(augs::localization::tr("settings.update_on_launch", "Automatically update when the game starts"), scope_cfg.update_on_launch);
							revertable_slider(SCOPE_CFG_NVP(update_connection_timeout_secs), 1, 3600);

							input_text<100>(SCOPE_CFG_NVP(update_host), ImGuiInputTextFlags_EnterReturnsTrue); revert(config.self_update.update_host);
							input_text<100>(SCOPE_CFG_NVP(update_path), ImGuiInputTextFlags_EnterReturnsTrue); revert(config.self_update.update_path);
						}

						ImGui::Separator();

						text_color(augs::localization::tr("settings.info", "Info"), yellow);

						ImGui::Separator();

						const auto cwd = augs::get_current_working_directory();
						text(augs::localization::tr("settings.workdir", "Working directory: %x"), cwd, std::filesystem::absolute(cwd));
						text(augs::localization::tr("settings.cache_location", "Cache folder location: %x (%x)"), CACHE_DIR, std::filesystem::absolute(CACHE_DIR));
						text(augs::localization::tr("settings.user_location", "User folder location: %x (%x)"), USER_DIR, std::filesystem::absolute(USER_DIR));

						if (augs::imgui::button("ذخیرهٔ گزارش خطایابی")) {
							const auto logs = program_log::get_current().get_complete();
							auto dumped_log_path = get_dumped_log_path();

							augs::save_as_text(dumped_log_path, logs);

							augs::open_text_editor(dumped_log_path);
							augs::open_text_editor(dumped_log_path.replace_filename(""));
						}
#endif

						break;
					}
					case advanced_settings_pane::NETWORK: {
						input_text(augs::localization::tr("settings.server_list_provider", "Server list provider"), config.server_list_provider, ImGuiInputTextFlags_EnterReturnsTrue); revert(config.server_list_provider);
						input_text(augs::localization::tr("settings.signalling_server", "WebRTC signalling server"), config.webrtc_signalling_server_url, ImGuiInputTextFlags_EnterReturnsTrue); revert(config.webrtc_signalling_server_url);
						input_text(augs::localization::tr("settings.identity_broker", "Identity broker"), config.identity_broker_url, ImGuiInputTextFlags_EnterReturnsTrue); revert(config.identity_broker_url);
						input_text(augs::localization::tr("settings.website", "Website"), config.website_url, ImGuiInputTextFlags_EnterReturnsTrue); revert(config.website_url);

						if (!identity_error.empty()) {
							text_color(augs::localization::tr("settings.signing_in", "Signing in: ") + identity_error, orange);
						}

#if 0
						input_text(augs::localization::tr("settings.port_probe_host", "Port probing host"), config.nat_detection.port_probing.host.address, ImGuiInputTextFlags_EnterReturnsTrue); revert(config.nat_detection.port_probing.host.address);
#endif

#if BUILD_NATIVE_SOCKETS
						if (augs::imgui::button("بازکردن مدیریت STUN")) {
							stun_manager.open();
						}
#endif

						break;
					}
					case advanced_settings_pane::RENDERING: {
						revertable_checkbox(augs::localization::tr("settings.stencil_light", "Stencil before light pass"), config.drawing.stencil_before_light_pass);
						tooltip_on_hover(augs::localization::tr("settings.fov_tip", "If your field of view is glitched (disappearing enemies),\ntry toggling on and off."));

						{
							auto& scope_cfg = config.drawing;
							revertable_checkbox(SCOPE_CFG_NVP(occlude_neons_under_sentiences));
						}

						break;
					}
					case advanced_settings_pane::PERFORMANCE: {
						auto& scope_cfg = config.performance;

#if !PLATFORM_WEB
						revertable_enum_radio(SCOPE_CFG_NVP(swap_window_buffers_when));

						const auto concurrency = static_cast<int>(std::thread::hardware_concurrency());

						text(augs::localization::tr("settings.concurrent_threads", "Concurrent hardware threads:"));
						ImGui::SameLine();
						text_color(typesafe_sprintf("%x\n", concurrency), green);

						text_disabled("(Both counts below are workers on top of the thread that posts the work,\nwhich takes part itself - so 0 means it runs everything alone.)\n");

						/*
							Both pools are configured the same way: an automatic count derived
							from the hardware, with an optional override.
						*/
						auto worker_count = [&](
							const char* const label,
							const auto default_count,
							auto& custom,
							const auto max_count,
							const char* const note = nullptr
						) {
							auto id = scoped_id(label);

							text("%x:", label);
							ImGui::SameLine();
							text_color(typesafe_sprintf("%x", default_count), default_count == 0 ? red : green);

							if (note != nullptr) {
								text_disabled(note);
							}

							revertable_checkbox(augs::localization::tr("settings.override", "Override"), custom.is_enabled);

							if (custom.is_enabled) {
								auto indent = scoped_indent();
								revertable_slider("##Count", custom.value, decltype(custom.value)(0), max_count);
							}

							text("\n");
						};

						worker_count(
							"Frame job workers",
							performance_settings::get_default_num_pool_workers(),
							scope_cfg.custom_num_pool_workers,
							concurrency * 3
						);

						worker_count(
							"Content loading workers",
							content_regeneration_settings::get_default_resource_workers(),
							config.content_regeneration.custom_resource_workers,
							static_cast<unsigned>(concurrency) * 2,
							"(Applied on the next launch.)"
						);

						revertable_slider(SCOPE_CFG_NVP(max_particles_in_single_job), 1000, 20000);
#else
						(void)scope_cfg;
						text_disabled(augs::localization::tr("settings.browser_config", "Not configurable in the browser."));
#endif

						break;
					}
					case advanced_settings_pane::DEBUG: {
						revertable_checkbox(augs::localization::tr("settings.show_fps", "Show FPS"), config.session.show_fps);
						revertable_checkbox(augs::localization::tr("settings.show_performance", "Show performance"), config.session.show_performance);
						revertable_checkbox(augs::localization::tr("settings.show_logs", "Show logs"), config.session.show_logs);
						revertable_checkbox(augs::localization::tr("settings.log_keys", "Log keystrokes"), config.window.log_keystrokes);

						{
							auto& scope_cfg = config.debug;
							revertable_checkbox(SCOPE_CFG_NVP(log_solvable_hashes));
							revertable_checkbox(SCOPE_CFG_NVP(measure_atlas_uploading));
						}

#if PLATFORM_WEB || !IS_PRODUCTION_BUILD
						revertable_checkbox(augs::localization::tr("settings.suppress_webhooks", "Suppress client webhooks"), config.client.suppress_webhooks);
#endif
						revertable_slider(augs::localization::tr("settings.camera_query", "Camera query aabb add"), config.session.camera_query_aabb_add, 0.f, 500.f);
						
						revertable_checkbox(augs::localization::tr("settings.debug_lines", "Draw debug lines"), config.debug_drawing.enabled);

						if (config.debug_drawing.enabled) {
							auto indent = scoped_indent();

							augs::introspect(
								[&](const std::string& label, auto& field){
									if (label != "enabled") {
										revertable_checkbox(format_field_name(label), field);
									}
								},
								config.debug_drawing
							); 
						}

#if BUILD_TEST_SCENES
						text("Test scenes (%x)", augs::localization::tr("settings.builtin_scenes", "built-in"));
#else
						text("Test scenes (%x)", augs::localization::tr("settings.external_scenes", "not built-in"));
#endif

						{
							auto indent = scoped_indent();

							revertable_checkbox(augs::localization::tr("settings.create_minimal", "Create minimal"), config.test_scene.create_minimal);
							revertable_slider(augs::localization::tr("settings.tickrate", "Tickrate"), config.test_scene.scene_tickrate, 10u, 300u);
						}

#if !PLATFORM_WEB
						text(augs::localization::tr("settings.content_regen", "Content regeneration"));

						{
							auto indent = scoped_indent();
							auto& scope_cfg = config.content_regeneration;
							revertable_checkbox(SCOPE_CFG_NVP(regenerate_every_time));
							revertable_checkbox(SCOPE_CFG_NVP(rescan_assets_on_window_focus));
						}
#endif

#if !PLATFORM_WINDOWS
						{
							auto s = std::basic_string<char8_t>(u8"Test: いい товарищ żółćńźś");

							std::string u8str;

							for (auto c : s) {
								u8str += c;
							}

							text_disabled(u8str);
						}
#endif

						break;
					}
					default: {
						break;
					}
				}

				break;
			}
			default: {
				ensure(false && "Unknown settings pane type");
				break;
			}
		}
	}

	{
		auto scope = scoped_child("save revert");

		ImGui::Separator();

		if (config != last_saved_config) {
			if (augs::imgui::button("ذخیرهٔ تغییرات")) {
				augs::timer save_timer;
				last_saved_config = config;
				config.save_patch(canon_config_with_confd, config_path_for_saving, true);
				LOG("Saved new config in: %x ms", save_timer.get<std::chrono::milliseconds>());
			}

			ImGui::SameLine();

			if (augs::imgui::button("بازگردانی تغییرات")) {
				config = last_saved_config;
				ImGui::GetStyle() = config.gui_style;
			}
		}
	}
}

#include "application/gui/arena_chooser.h"
#include "application/arena/arena_paths.h"
#include "application/gui/config_nvp.h"
#include "application/setups/editor/resources/editor_game_mode_resource.h"

bool perform_game_mode_chooser(game_mode_name_type& current_arena, const std::string& caption = "Game mode");

bool perform_game_mode_chooser(
	game_mode_name_type& current_mode,
	const std::string& caption
) {
	const auto displayed_str = current_mode.empty() ? std::string("(Map default)") : std::string(current_mode);

	bool chosen = false;

	if (auto combo = augs::imgui::scoped_combo(caption.c_str(), displayed_str.c_str(), ImGuiComboFlags_HeightLargest)) {
		auto do_entry = [&](const std::string& value, const std::string& displayed_value) {
			const bool is_current = value == current_mode;

			if (ImGui::Selectable(displayed_value.c_str(), is_current)) {
				ImGui::CloseCurrentPopup();

				current_mode = value;
				chosen = true;

				LOG("Mode selected: %x", displayed_value);
			}
		};

		do_entry("", "(Map default)");

		for_each_type_in_list<editor_all_game_modes>([&]<typename M>(M) {
			do_entry(M::get_identifier(), M::get_display_name());
		});
	}

	return chosen;
}

bool perform_arena_chooser(
	arena_identifier& current_arena,
	const server_runtime_info* info
) {
	thread_local arena_chooser chooser;

	bool changed = false;

	chooser.perform(
		"نقشه",
		current_arena,
		OFFICIAL_ARENAS_DIR,
		DOWNLOADED_ARENAS_DIR,
		EDITOR_PROJECTS_DIR,
		info,
		[&](const auto& chosen_arena_path) {
			current_arena = chosen_arena_path.filename().string();
			changed = true;
		}
	);

	return changed;
}

bool do_bullet_speed_slider(
	const char* const label,
	const real32 game_speed,
	augs::maybe<real32>& bullet_speed,
	const bool game_speed_changed
) {
	using namespace augs::imgui;

	if (game_speed_changed) {
		bullet_speed.is_enabled = false;
	}

	auto shown_speed = bullet_speed.is_enabled ? bullet_speed.value : game_speed;
	const bool moved = slider(label, shown_speed, min_logic_speed_v, max_logic_speed_slider_v, "%.2fx");

	if (moved) {
		bullet_speed = augs::maybe<real32>::enabled(::sanitize_logic_speed(shown_speed));
	}

	return moved;
}

bool do_zoom_slider(const char* const label, augs::maybe<real32>& zoom) {
	using namespace augs::imgui;

	/*
		Unset, the slider rests at the far left.
	*/

	auto shown_zoom = zoom.is_enabled ? zoom.value : min_zoom_override_v;
	const bool moved = slider(label, shown_zoom, min_zoom_override_v, max_zoom_override_v, zoom.is_enabled ? "%.2fx" : augs::localization::tr("settings.map_default", "Map default"));

	if (moved) {
		zoom = augs::maybe<real32>::enabled(::sanitize_zoom_override(shown_zoom));
	}

	tooltip_on_hover(augs::localization::tr("settings.zoom_help", "Overrides the map's default zoom - the camera zoom areas still apply.\nLess shows more of the map.\nChanged here, applies right away - a live ranked match keeps its zoom until it ends.\n\nType \"/zoom 0.9\" to adjust in-game -\napplies right away in warmup and freeze time, otherwise from the next round."));

	if (zoom.is_enabled) {
		ImGui::SameLine();

		if (ImGui::SmallButton((std::string(augs::localization::tr("settings.map_default_button", "Map default##")) + label).c_str())) {
			zoom.is_enabled = false;
			return true;
		}
	}

	return moved;
}

void do_game_speed_tooltip() {
	augs::imgui::tooltip_on_hover(
		augs::localization::tr("settings.game_speed_help", "Slows down the entire game:\nmovement, physics, bullets, reloads, bots.\nFire rates and recoil stay the same.\n\nCtrl+click to type up to 1.5x.\nType \"/speed 0.7\" to adjust in-game.")
	);
}

void do_original_speed_badge(const real32 game_speed, const augs::maybe<real32>& bullet_speed) {
	using namespace augs::imgui;

	const auto effective_bullet_speed = bullet_speed.is_enabled ? bullet_speed.value : game_speed;

	if (game_speed == 1.f && effective_bullet_speed == 1.f) {
		ImGui::SameLine();
		star_line("Original Middle 2", green);
	}
}

void do_bullet_speed_tooltip() {
	augs::imgui::tooltip_on_hover(
		augs::localization::tr("settings.bullet_speed_help", "Separate setting for bullet speeds.\n\nCtrl+click to type up to 1.5x.\nType \"/bspeed 0.8\" to adjust in-game.")
	);
}

void do_server_vars_section(
	server_vars& vars,
	server_vars& last_saved_vars,
	const server_vars_section section,
	const server_runtime_info* runtime_info
) {
	using namespace augs::imgui;

	auto revert = make_revert_button_lambda(vars, last_saved_vars);

	auto revertable_enum = [&](auto l, auto& f, auto&&... args) {
		enum_combo(l, f, std::forward<decltype(args)>(args)...);
		revert(f);
	};

	auto revertable_checkbox = [&](auto l, auto& f, auto&&... args) {
		checkbox(l, f, std::forward<decltype(args)>(args)...);
		revert(f);
	};

	auto revertable_slider = [&](auto l, auto& f, auto&&... args) {
		const bool result = slider(l, f, std::forward<decltype(args)>(args)...);
		const bool reverted = revert(f);
		return result || reverted;
	};

	auto revertable_input_text = [&](auto l, auto& f, auto&&... args) {
		input_text(l, f, std::forward<decltype(args)>(args)...);
		revert(f);
	};

	int field_id = 999998;
	auto& scope_cfg = vars;

	switch (section) {
		case server_vars_section::ARENA: {
			if (perform_arena_chooser(vars.map, runtime_info)) {
				vars.game_mode = "";
			}

			revert(vars.map);

			perform_game_mode_chooser(vars.game_mode);
			revert(vars.game_mode);

			break;
		}
		case server_vars_section::MAP_CYCLE: {
			/*
				The arenas that follow each other - one alone, or none, and the arena stays; "*" - all on disk.
			*/

			text(augs::localization::tr("settings.force_mode", "Force a specific game mode when cycling"));
			ImGui::SameLine();
			perform_game_mode_chooser(vars.map_cycle_game_mode_always, "##ForceChooser");

			revert(vars.map_cycle_game_mode_always);

			revertable_checkbox(augs::localization::tr("settings.randomize_order", "Randomize order"), vars.map_cycle_random);
			revertable_slider(augs::localization::tr("settings.idle_map_change", "When idle, change map once every minutes"), vars.when_idle_change_maps_once_every_mins, float(0.0f), float(120.0f));
			tooltip_on_hover("0 disables changing on idle.");

			ImGui::Separator();
			text_color(augs::localization::tr("settings.arena_list", "Cycle arena list"), yellow);
			text_disabled(augs::localization::tr("settings.arena_cycle_hint", "Empty or one arena: the arena stays - unless the custom maps are added to it."));
			ImGui::Separator();

			std::optional<std::size_t> to_remove;

			if (augs::imgui::button("افزودن میدان به فهرست")) {
				vars.map_cycle.push_back("de_cyberaqua");
			}

			ImGui::SameLine();

			if (augs::imgui::button("همهٔ میدان‌های ذخیره‌شده")) {
				vars.map_cycle = { "*" };
			}

			ImGui::SameLine();

			if (augs::imgui::button("پاک‌کردن فهرست")) {
				vars.map_cycle.clear();
			}

			for (std::size_t i = 0; i < vars.map_cycle.size(); ++i) {
				auto scope = scoped_id(i);

				auto& entry = vars.map_cycle[i];

				if (augs::imgui::button("-")) {
					to_remove = i;
				}

				ImGui::SameLine();

				if (entry == "*") {
					text("همهٔ میدان‌های ذخیره‌شده");
					continue;
				}

				bool modified = false;

				auto arena = arena_identifier(::get_first_word(entry));
				auto mode = game_mode_name_type(::get_second_word(entry));

				/*
					The game mode under the tall arena frame, aligned with it.
				*/

				const auto chooser_x = ImGui::GetCursorPosX();

				if (perform_arena_chooser(arena, runtime_info)) {
					mode = "";

					modified = true;
				}

				ImGui::SetCursorPosX(chooser_x);

				if (perform_game_mode_chooser(mode)) {
					modified = true;
				}

				if (modified) {
					if (mode.empty()) {
						entry = arena.operator std::string();
					}
					else {
						entry = typesafe_sprintf("%x %x", arena, mode);
					}
				}
			}

			if (to_remove.has_value()) {
				vars.map_cycle.erase(vars.map_cycle.begin() + *to_remove);
			}

			break;
		}
		case server_vars_section::GAMEPLAY: {
			revertable_checkbox(augs::localization::tr("settings.enable_bots", "Enable bots"), vars.bots);

			if (vars.bots) {
				auto bind = scoped_indent();

				revertable_enum(augs::localization::tr("settings.difficulty", "Difficulty"), vars.bot_difficulty);

				if (vars.bot_difficulty != difficulty_type::PROGRESSIVE) {
					text(augs::localization::tr("settings.bot_quota", "Bot quota:"));
					edit_bot_quota_widget(vars.bot_quota);
					revert(vars.bot_quota);
				}
				else {
					text_disabled(augs::localization::tr("server.progressive_help", "\"Progressive\" uses the map's default bot quota."));
				}
			}

			const bool game_speed_changed = revertable_slider(augs::localization::tr("settings.game_speed", "Game speed"), vars.game_speed, min_logic_speed_v, max_logic_speed_slider_v, "%.2fx");
			vars.game_speed = ::sanitize_logic_speed(vars.game_speed);
			::do_game_speed_tooltip();
			::do_original_speed_badge(vars.game_speed, vars.bullet_speed);

			::do_bullet_speed_slider(augs::localization::tr("settings.bullet_speed", "Bullet speed"), vars.game_speed, vars.bullet_speed, game_speed_changed);
			::do_bullet_speed_tooltip();
			revert(vars.bullet_speed);

			::do_zoom_slider(augs::localization::tr("settings.zoom", "Zoom"), vars.zoom_override);
			revert(vars.zoom_override);

			revertable_checkbox(augs::localization::tr("settings.allow_speed", "Allow /speed command"), vars.allow_setting_speed);
			revertable_checkbox(augs::localization::tr("settings.allow_zoom", "Allow /zoom command"), vars.allow_setting_zoom);
			revertable_checkbox(augs::localization::tr("settings.friendly_fire", "Friendly fire"), vars.friendly_fire);
			revertable_checkbox(augs::localization::tr("settings.freeze_time", "Freeze time"), vars.freeze_time);
			tooltip_on_hover(augs::localization::tr("server.freeze_help", "Disabled, rounds start right away, without the freeze time.\nApplies from the next round - a live ranked match keeps its freeze time until it ends."));

			revertable_checkbox(augs::localization::tr("settings.overtime", "Allow overtime"), vars.allow_overtime);
			tooltip_on_hover(augs::localization::tr("server.overtime_help", "A tie at (max team score - 1) each plays out into overtime\nuntil one team leads by two rounds (e.g. 17:15, then 18:16...)."));

			{
				bool override_max_team_score = vars.max_team_score.is_enabled;

				if (checkbox(augs::localization::tr("settings.override_score", "Override max team score"), override_max_team_score)) {
					vars.max_team_score.is_enabled = override_max_team_score;
				}

				revert(vars.max_team_score.is_enabled);
				tooltip_on_hover(augs::localization::tr("server.score_override_help", "Overrides the map's max team score (number of rounds)\nand the short-match for browser players."));

				if (vars.max_team_score.is_enabled) {
					auto scope = scoped_indent();

					revertable_slider(augs::localization::tr("settings.max_team_score", "Max team score"), vars.max_team_score.value, 2u, 100u);
				}
			}

			break;
		}
		case server_vars_section::SERVER_LIST: {
			revertable_input_text(SCOPE_CFG_NVP(server_name));
			revertable_checkbox(augs::localization::tr("settings.serverlist_visible", "Show on server list"), vars.show_on_server_list);
			revertable_input_text(SCOPE_CFG_NVP(notified_server_list));

#if !IS_PRODUCTION_BUILD
			revertable_slider(augs::localization::tr("settings.heartbeat_interval", "Heartbeat interval (secs)"), vars.send_heartbeat_to_server_list_once_every_secs, 1u, 50u);
#endif


			break;
		}
		case server_vars_section::NETWORK: {
			revertable_checkbox(augs::localization::tr("settings.behind_router", "I'm behind router"), scope_cfg.is_behind_nat);

			revertable_input_text(SCOPE_CFG_NVP(external_arena_files_provider));
			tooltip_on_hover(augs::localization::tr("server.direct_download_tip", "Clients will first try to download missing files from this URL.\nIf for any reason the download fails or the files are out of date,\nthe clients will request a direct UDP transfer."));

			revertable_slider(augs::localization::tr("settings.max_bandwidth", "Max direct file bandwidth (per second)"), scope_cfg.max_direct_file_bandwidth, 0.0f, 2.f, "%.2f MB");
			tooltip_on_hover(augs::localization::tr("server.direct_fallback_tip", "If the external provider does not have the hosted map,\nclients will download it directly through UDP as a fallback mechanism.\nNote this will always be the case with Editor playtesting."));


			break;
		}
		case server_vars_section::TIME_LIMITS: {
			revertable_slider(SCOPE_CFG_NVP(move_to_spectators_if_afk_for_secs), 10u, 6000u);
			revertable_slider(SCOPE_CFG_NVP(kick_if_afk_for_secs), 10u, 2 * 3600u);
			revertable_slider(SCOPE_CFG_NVP(client_network_timeout_secs), 0.2f, 10.0f);
			revertable_slider(augs::localization::tr("settings.timeout_web", "Client network timeout secs (WEB clients)"), scope_cfg.web_client_network_timeout_secs, 0.2f, 10.0f);
			revertable_slider(SCOPE_CFG_NVP(time_limit_to_enter_game_since_connection), 5u, 300u);


			break;
		}
		case server_vars_section::RANKED: {
			revertable_slider(augs::localization::tr("settings.countdown", "Countdown time"), vars.ranked.countdown_time, uint16_t(3u), uint16_t(300u));
			revertable_slider(augs::localization::tr("settings.rejoin_limit", "Rejoin time limit"), vars.ranked.rejoin_time_limit, uint16_t(0u), uint16_t(600u));
			revertable_slider(augs::localization::tr("settings.max_rejoins", "Max rejoins"), vars.ranked.max_rejoins, uint8_t(0u), uint8_t(20u));

			revertable_checkbox(augs::localization::tr("settings.freeze_on_disconnect", "Freeze match on disconnect"), vars.ranked.freeze_match_on_disconnect);

			revertable_checkbox(augs::localization::tr("settings.auth_nicknames", "Authenticate with nicknames"), vars.authenticate_with_nicknames);
			tooltip_on_hover(augs::localization::tr("server.nickname_auth_help", "Players are told apart by their nicknames instead of Steam accounts,\nso anyone can play without Steam - but anyone with the same nickname\ncan take the place of a disconnected player.\nOtherwise, authenticating Steam players needs a Steam Web API key in the server config."));


			break;
		}
		case server_vars_section::DEDICATED_SERVER: {
			revertable_checkbox(SCOPE_CFG_NVP(daily_autoupdate));

			if (scope_cfg.daily_autoupdate) {
				auto scope = scoped_indent();
				revertable_input_text(SCOPE_CFG_NVP(daily_autoupdate_hour));
			}

			revertable_slider(SCOPE_CFG_NVP(sleep_mult), 0.0f, 0.9f);
			revertable_checkbox(SCOPE_CFG_NVP(sync_all_external_arenas_on_startup));


			break;
		}
		default: {
			break;
		}
	}
}

void do_server_vars(
	server_vars& vars,
	server_vars& last_saved_vars,
	rcon_pane pane,
	const server_runtime_info* runtime_info
) {
	using namespace augs::imgui;

	/*
		Only the rcon calls this - the settings show the sections in tabs.
	*/

	auto do_section = [&](const server_vars_section section) {
		::do_server_vars_section(vars, last_saved_vars, section, runtime_info);
	};

	auto folded_section = [&](const std::string& label, const server_vars_section section) {
		if (auto node = scoped_tree_node_ex(label, ImGuiTreeNodeFlags_DefaultOpen)) {
			do_section(section);
		}
	};

	if (pane == rcon_pane::ARENAS) {
		do_section(server_vars_section::ARENA);
		folded_section(augs::localization::tr("settings.map_cycle_section", "Map cycle"), server_vars_section::MAP_CYCLE);

		text_disabled("\n");
	}
	else if (pane == rcon_pane::VARS) {
		do_section(server_vars_section::GAMEPLAY);

		text_disabled("\n");

		folded_section(augs::localization::tr("settings.server_list_section", "Server list"), server_vars_section::SERVER_LIST);
		folded_section(augs::localization::tr("settings.network_section", "Network"), server_vars_section::NETWORK);
		folded_section(augs::localization::tr("settings.time_limits_section", "Time limits"), server_vars_section::TIME_LIMITS);
		folded_section(augs::localization::tr("settings.ranked_section", "Ranked"), server_vars_section::RANKED);

		folded_section(augs::localization::tr("settings.dedicated_section", "Dedicated server"), server_vars_section::DEDICATED_SERVER);
	}
}

#undef CONFIG_NVP
