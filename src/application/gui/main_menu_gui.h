#pragma once
#include <cstddef>
#include "augs/misc/machine_entropy.h"
#include "augs/gui/formatted_string.h"
#include "augs/string/format_enum.h"
#include "augs/templates/enum_introspect.h"

#include "view/necessary_resources.h"

#include "application/gui/main_menu_button_type.h"
#include "application/gui/menu/menu_context.h"

using main_menu_context = menu_context<false, main_menu_button_type>;
using const_main_menu_context = menu_context<true, main_menu_button_type>;
using viewing_main_menu_context = viewing_menu_context<main_menu_button_type>;

struct main_menu_gui {
	bool show = true;

	main_menu_context::tree_type tree;
	main_menu_context::root_type root;
	main_menu_context::rect_world_type world;

	main_menu_gui() {
		for (auto& m : root.buttons) {
			m.hover_highlight_maximum_distance = 10.f;
			m.hover_highlight_duration_ms = 300.f;
			m.hide = true;
		}

		root.buttons[main_menu_button_type::SURVIVAL_MODE].hide = false;
		root.buttons[main_menu_button_type::SURVIVAL_MODE].special_image = assets::necessary_image_id::MAIN_MENU_SURVIVAL;

#if !WEB_LOWEND
		root.buttons[main_menu_button_type::CONNECT_TO_SERVER].hide = false;
		root.buttons[main_menu_button_type::CONNECT_TO_SERVER].special_image = assets::necessary_image_id::MAIN_MENU_CONNECT;
#else
		root.buttons[main_menu_button_type::BROWSE_SERVERS].hide = false;
		root.buttons[main_menu_button_type::BROWSE_SERVERS].special_image = assets::necessary_image_id::MAIN_MENU_CONNECT;
#endif

		root.buttons[main_menu_button_type::QUICK_PLAY].hide = false;
		root.buttons[main_menu_button_type::QUICK_PLAY].special_image = assets::necessary_image_id::MAIN_MENU_QUICK_PLAY;
	}

	auto create_context(
		const vec2i screen_size,
		const augs::event::state input_state,
		const menu_context_dependencies deps
	) {
		return main_menu_context {
			{ world, tree, screen_size, input_state },
			root,
			deps
		};
	}

	template <class B>
	auto control(
		const main_menu_context context,
		const augs::event::change change,
		B button_callback
	) {
		if (change.was_pressed(augs::event::keys::key::D)) {
			button_callback(main_menu_button_type::DOWNLOAD_MAPS);
			return true;
		}

#if !WEB_CRAZYGAMES
		if (change.was_pressed(augs::event::keys::key::E)) {
			button_callback(main_menu_button_type::EDITOR);
			return true;
		}
#endif

		if (change.was_pressed(augs::event::keys::key::L)) {
			button_callback(main_menu_button_type::SHOOTING_RANGE);
			return true;
		}

		if (change.was_pressed(augs::event::keys::key::T)) {
			button_callback(main_menu_button_type::TUTORIAL);
			return true;
		}

		if (change.was_pressed(augs::event::keys::key::S)) {
			button_callback(main_menu_button_type::SETTINGS);
			return true;
		}

		if (change.was_pressed(augs::event::keys::key::P)) {
			button_callback(main_menu_button_type::QUICK_PLAY);
			return true;
		}

#if WEB_LOWEND
		/*
			No Connect to server here - C plays at once.
		*/

		if (change.was_pressed(augs::event::keys::key::C)) {
			button_callback(main_menu_button_type::QUICK_PLAY);
			return true;
		}
#else
		if (change.was_pressed(augs::event::keys::key::C)) {
			button_callback(main_menu_button_type::CONNECT_TO_SERVER);
			return true;
		}
#endif

		if (change.was_pressed(augs::event::keys::key::B)) {
			button_callback(main_menu_button_type::BROWSE_SERVERS);
			return true;
		}

		if (change.was_pressed(augs::event::keys::key::H)) {
			button_callback(main_menu_button_type::HOST_SERVER);
			return true;
		}

#if !PLATFORM_WEB
		if (change.was_pressed(augs::event::keys::key::Q)) {
			button_callback(main_menu_button_type::QUIT);
			return true;
		}
#endif

		const auto gui_entropies = 
			world.consume_raw_input_and_generate_gui_events(
				context, 
				change
			)
		;

		world.respond_to_events(context, gui_entropies);

		augs::for_each_enum_except_bounds([&](const main_menu_button_type t) {
			if (root.buttons[t].click_callback_required) {
				root.buttons[t].click_callback_required = false;

				button_callback(t);
			}
		});

		if (!gui_entropies.empty()) {
			return true;
		}

		return false;
	}

	void advance(
		const main_menu_context context,
		const augs::delta vdt
	) {
		const auto& gui_font = context.get_gui_font();

		root.set_menu_buttons_colors(menu_buttons_colors);
		root.buttons[std::size_t(main_menu_button_type::DOWNLOAD_MAPS)].colorize = rgba(download_maps_color).mult_brightness(1.2f);
		root.buttons[std::size_t(main_menu_button_type::QUICK_PLAY)].colorize = rgba(quick_play_color).mult_brightness(1.4f);
		root.buttons[main_menu_button_type::SURVIVAL_MODE].colorize = rgba{ 135, 135, 135, 255 };
		root.buttons[main_menu_button_type::QUICK_PLAY].colorize = white;
#if !WEB_LOWEND
		root.buttons[main_menu_button_type::CONNECT_TO_SERVER].colorize = white;
#else
		root.buttons[main_menu_button_type::BROWSE_SERVERS].colorize = white;
#endif

		root.set_menu_buttons_sizes(context.get_necessary_images(), gui_font, { 1000, 1000 });

		for (std::size_t i = 0; i < root.buttons.size(); ++i) {
			const auto e = static_cast<main_menu_button_type>(i);
			const char* caption = nullptr;

			switch (e) {
			case main_menu_button_type::STEAM: caption = "استیم"; break;
			case main_menu_button_type::DISCORD: caption = "دیسکورد"; break;
			case main_menu_button_type::TELEGRAM: caption = "تلگرام"; break;
			case main_menu_button_type::GITHUB: caption = "گیت‌هاب"; break;
			case main_menu_button_type::QUICK_PLAY: caption = "بازی سریع"; break;
			case main_menu_button_type::DOWNLOAD_MAPS: caption = "دریافت نقشه‌ها"; break;
			case main_menu_button_type::BROWSE_SERVERS: caption = "مرور اتاق‌ها"; break;
			case main_menu_button_type::HOST_SERVER: caption = "میزبانی سرور"; break;
#if !WEB_LOWEND
			case main_menu_button_type::CONNECT_TO_SERVER: caption = "اتاق‌های فعال"; break;
#endif
			case main_menu_button_type::SHOOTING_RANGE: caption = "میدان تیراندازی"; break;
			case main_menu_button_type::TUTORIAL: caption = "آموزش"; break;
#if !WEB_CRAZYGAMES
			case main_menu_button_type::EDITOR: caption = "ویرایشگر"; break;
#endif
			case main_menu_button_type::SETTINGS: caption = "تنظیمات"; break;
			case main_menu_button_type::SURVIVAL_MODE: caption = "حالت بقا"; break;
#if !WEB_LOWEND
			case main_menu_button_type::CREDITS: caption = "دست‌اندرکاران"; break;
#endif
#if !PLATFORM_WEB
			case main_menu_button_type::QUIT: caption = "خروج"; break;
#endif
			default: break;
			}

			if (caption) {
				root.buttons[i].set_complete_caption(caption);
			}
			else {
				root.buttons[i].set_complete_caption(format_enum(e));
			}
		}

		root.buttons[int(main_menu_button_type::STEAM)].special_image = assets::necessary_image_id::STEAM_BUTTON;
		root.buttons[int(main_menu_button_type::DISCORD)].special_image = assets::necessary_image_id::DISCORD_BUTTON;
		root.buttons[int(main_menu_button_type::TELEGRAM)].special_image = assets::necessary_image_id::TELEGRAM_BUTTON;
		root.buttons[int(main_menu_button_type::GITHUB)].special_image = assets::necessary_image_id::GITHUB_BUTTON;

		root.buttons[int(main_menu_button_type::STEAM)].colorize = white * menu_buttons_colors;
		root.buttons[int(main_menu_button_type::DISCORD)].colorize = white * menu_buttons_colors;
		root.buttons[int(main_menu_button_type::TELEGRAM)].colorize = white * menu_buttons_colors;
		root.buttons[int(main_menu_button_type::GITHUB)].colorize = white * menu_buttons_colors;

		world.advance_elements(context, vdt);
		world.rebuild_layouts(context);
		world.build_tree_data_into(context);
	}

	auto draw(const viewing_main_menu_context context) const {
		if (!show) {
			return assets::necessary_image_id::INVALID;
		}

		const auto output = context.get_output();
		const auto screen_size = context.get_screen_size();

		const bool draw_overlay = true;

		if (draw_overlay) {
			output.color_overlay(screen_size, rgba{ 0, 0, 0, 30 });
		}

		world.draw(context);

		auto determined_cursor = assets::necessary_image_id::GUI_CURSOR;

		if (context.alive(world.rect_hovered)) {
			determined_cursor = assets::necessary_image_id::GUI_CURSOR_HOVER;
		}

		return determined_cursor;
	}
};
