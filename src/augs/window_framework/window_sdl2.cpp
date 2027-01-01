#if PLATFORM_ANDROID
#include <SDL.h>
#else
#include <SDL2/SDL.h>
#endif

#include "augs/window_framework/window.h"
#include "augs/log.h"
#include "augs/filesystem/file.h"
#if PLATFORM_ANDROID
#include <unordered_map>
#include <cmath>
#endif

int ImTextCharFromUtf8(unsigned int* out_char, const char* in_text, const char* in_text_end);

#if PLATFORM_WEB
#include <emscripten.h>
#include <emscripten/html5.h>

EM_JS(int, get_canvas_width, (), { return canvas.width; });
EM_JS(int, get_canvas_height, (), { return canvas.height; });

int FilterEvents(void* userdata, SDL_Event *event) {
	(void)userdata;

	if (event->type == SDL_KEYDOWN || event->type == SDL_KEYUP) {
		if (event->key.keysym.sym == SDLK_F11) {
			return 0;
		}
	}

	return 1;
}

#endif

augs::event::keys::key translate_sdl2_key(int);
augs::event::keys::key translate_sdl2_mouse_key(int);

namespace augs {
    struct window::platform_data {
#if PLATFORM_ANDROID
        struct touch_finger {
            int kind = 0; // 1 movement, 2 aim, 3 action button
            float start_x = 0.0f, start_y = 0.0f;
            float x = 0.0f, y = 0.0f;
            event::keys::key action_key = event::keys::key::INVALID;
            bool fire_down = false;
        };
        std::unordered_map<SDL_FingerID, touch_finger> touch_fingers;
        bool touch_w = false, touch_a = false, touch_s = false, touch_d = false;
        bool touch_active_last_frame = false;
#endif
#if PLATFORM_WEB
		int esc_presses;
		augs::timer pointer_lock_ignore_timer;

		bool has_pointer_lock = false;
#endif
        SDL_Window* window = nullptr;
        SDL_GLContext gl_context;
    };

    SDL_Window* get_sdl_window(const window::platform_data& d) {
        return d.window;
    }
#if PLATFORM_ANDROID
    static bool android_touch_controls_active = false;
    void set_android_touch_controls_active(const bool active) { android_touch_controls_active = active; }
#endif
}

#if PLATFORM_WEB
static EM_BOOL Emscripten_HandlePointerLockChange(int eventType, const EmscriptenPointerlockChangeEvent *changeEvent, void *userData)
{
	(void)eventType;

	auto platform = (augs::window::platform_data*)userData;

	platform->has_pointer_lock = changeEvent->isActive;

	if (!changeEvent->isActive) {
		auto& timer = platform->pointer_lock_ignore_timer;

		if (timer.get<std::chrono::milliseconds>() > 50.0) {
			int& esc_presses = platform->esc_presses;
			++esc_presses;
		}
	}

	return 0;
}

static void exit_pointer_lock_also_taken_by_sdl_warp_fallback_regrab() {
	emscripten_exit_pointerlock();
}
#endif

namespace augs {
    window::window(const window_settings& settings)
        : platform(std::make_unique<window::platform_data>()) {
        
		LOG("Calling SDL_Init.");

        if (SDL_Init(SDL_INIT_VIDEO) < 0) {
            throw window_error("SDL_Init failed: " + std::string(SDL_GetError()));
        }

		LOG("Calling SDL_GL_SetAttribute.");

        #if defined(__EMSCRIPTEN__) || PLATFORM_ANDROID
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3); // GLES 3.0 corresponds to WebGL 2.0
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
        #else
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
        #endif

#if PLATFORM_WEB
		emscripten_set_pointerlockchange_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, (void*)platform.get(), 0, Emscripten_HandlePointerLockChange);
#endif

		SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
		SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
		SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 0);

		SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 0);
		SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 0);
		SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

		LOG("Calling SDL_CreateWindow.");

		auto initial_fs = settings.fullscreen ? SDL_WINDOW_FULLSCREEN : 0;

#if PLATFORM_WEB
		/* Let F11 events be handled by the browser. */
		SDL_SetEventFilter(FilterEvents, NULL);
		initial_fs = 0;
#endif

#if PLATFORM_WEB
		const auto window_w = get_canvas_width();
		const auto window_h = get_canvas_height();
#else
		const auto window_w = settings.size.x;
		const auto window_h = settings.size.y;
#endif

        platform->window = SDL_CreateWindow(settings.name.c_str(), 
                                            SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 
                                            window_w, window_h, 
                                            SDL_WINDOW_OPENGL | (settings.border ? 0 : SDL_WINDOW_BORDERLESS) | SDL_WINDOW_SHOWN |
                                            initial_fs);

        if (!platform->window) {
            SDL_Quit();
            throw window_error("SDL_CreateWindow failed: " + std::string(SDL_GetError()));
        }

		LOG("Calling SDL_GL_CreateContext.");

        platform->gl_context = SDL_GL_CreateContext(platform->window);

        if (!platform->gl_context) {
            SDL_DestroyWindow(platform->window);
            SDL_Quit();
            throw window_error("SDL_GL_CreateContext failed: " + std::string(SDL_GetError()));
        }

		LOG("Setting as current.");

		set_as_current();

#if PLATFORM_WEB
		/*
			SDL_GL_SetSwapInterval will call emscripten_set_main_loop_timing
			which needs to be called only after emscripten_set_main_loop.

			Marked as applied, so that only a change of the setting calls it (apply_vsync).
		*/

		applied_vsync = settings.vsync_mode;
#else
		LOG("Calling SDL_GL_SetSwapInterval");

        apply_vsync(settings.vsync_mode);
#endif

        current_settings = settings;
        last_windowed_rect = current_settings.make_window_rect();
        current_rect = get_window_rect_impl();
        last_mouse_pos = current_rect.get_size() / 2;
		LOG("Warping cursor to center.");
        set_cursor_pos(last_mouse_pos);

		LOG("Finished setting up the SDL2 window.");
    }

    void window::set_window_name(const std::string& name) {
        SDL_SetWindowTitle(platform->window, name.c_str());
    }

    void window::set_window_border_enabled(const bool decorated) {
        SDL_SetWindowBordered(platform->window, decorated ? SDL_TRUE : SDL_FALSE);
    }

    bool window::swap_buffers() {
        SDL_GL_SwapWindow(platform->window);
        return true;
    }

    void window::collect_entropy(local_entropy& output) {
        SDL_Event event;

#if PLATFORM_WEB
		if (get_canvas_width() != current_rect.w || get_canvas_height() != current_rect.h) {
			event::change ch;
			ch.msg = event::message::resize;

			if (common_event_handler(ch, output)) {
				output.push_back(ch);
			}

			SDL_SetWindowSize(platform->window, current_rect.w, current_rect.h);
		}
#endif

		auto handle_event = [&](const auto& ch) {
			if (common_event_handler(ch, output)) {
				output.push_back(ch);
			}
		};
#if PLATFORM_ANDROID
        auto emit_touch_key = [&](const event::keys::key key, const bool down) {
            if (key == event::keys::key::INVALID) return;
            event::change change;
            change.msg = down ? event::message::keydown : event::message::keyup;
            change.data.key.key = key;
            handle_event(change);
        };
        auto update_movement_keys = [&]() {
            bool want_w = false, want_a = false, want_s = false, want_d = false;
            for (const auto& item : platform->touch_fingers) {
                const auto& finger = item.second;
                if (finger.kind != 1) continue;
                const float dx = finger.x - finger.start_x, dy = finger.y - finger.start_y;
                want_w = want_w || dy < -0.035f; want_s = want_s || dy > 0.035f;
                want_a = want_a || dx < -0.035f; want_d = want_d || dx > 0.035f;
            }
            const auto key_w = event::keys::key::W, key_a = event::keys::key::A;
            const auto key_s = event::keys::key::S, key_d = event::keys::key::D;
            if (want_w != platform->touch_w) emit_touch_key(key_w, want_w);
            if (want_a != platform->touch_a) emit_touch_key(key_a, want_a);
            if (want_s != platform->touch_s) emit_touch_key(key_s, want_s);
            if (want_d != platform->touch_d) emit_touch_key(key_d, want_d);
            platform->touch_w = want_w; platform->touch_a = want_a;
            platform->touch_s = want_s; platform->touch_d = want_d;
        };
        if (!android_touch_controls_active && platform->touch_active_last_frame) {
            for (const auto& item : platform->touch_fingers) {
                if (item.second.kind == 3) emit_touch_key(item.second.action_key, false);
                if (item.second.fire_down) emit_touch_key(event::keys::key::LMOUSE, false);
            }
            platform->touch_fingers.clear();
            if (platform->touch_w) emit_touch_key(event::keys::key::W, false);
            if (platform->touch_a) emit_touch_key(event::keys::key::A, false);
            if (platform->touch_s) emit_touch_key(event::keys::key::S, false);
            if (platform->touch_d) emit_touch_key(event::keys::key::D, false);
            platform->touch_w = platform->touch_a = platform->touch_s = platform->touch_d = false;
        }
        platform->touch_active_last_frame = android_touch_controls_active;
#endif

        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_KEYDOWN:
                case SDL_KEYUP:
                    {
						if (event.key.repeat != 0) {
							break;
						}

                        event::change ch;
                        ch.msg = event.type == SDL_KEYDOWN ? event::message::keydown : event::message::keyup;
                        ch.data.key.key = translate_sdl2_key(event.key.keysym.sym);
						handle_event(ch);
                    }
                    break;
                case SDL_TEXTINPUT:
                    {
                        event::change ch;
                        ch.msg = event::message::character;
						
						ImTextCharFromUtf8(&ch.data.character.code_point, event.text.text, NULL);

						handle_event(ch);
                    }
                    break;
                case SDL_MOUSEBUTTONDOWN:
                case SDL_MOUSEBUTTONUP:
                    {
                        event::change ch;
                        ch.msg = event.type == SDL_MOUSEBUTTONDOWN ? event::message::keydown : event::message::keyup;
                        ch.data.key.key = translate_sdl2_mouse_key(event.button.button);
						handle_event(ch);
                    }
                    break;
                case SDL_MOUSEWHEEL:
                    {
                        event::change ch;
                        ch.msg = event::message::wheel;
                        ch.data.scroll.amount = event.wheel.y;
						handle_event(ch);
                    }
                    break;
                case SDL_MOUSEMOTION:
					if (SDL_GetRelativeMouseMode()) {
						auto dx = event.motion.xrel;
						auto dy = event.motion.yrel;

						if (is_active() && (current_settings.draws_own_cursor() || mouse_pos_paused)) {
							auto ch = do_raw_motion({
								static_cast<short>(dx),
								static_cast<short>(dy)
							});

							handle_event(ch);
						}
					} 
					else {
						auto new_mouse_pos = vec2d(event.motion.x, event.motion.y);

						const auto new_pos = basic_vec2<short>{
							static_cast<short>(event.motion.x),
							static_cast<short>(event.motion.y)
						};

						if (const auto ch = handle_mousemove(new_pos)) {
							handle_event(*ch);
						}
					}

                    break;
#if PLATFORM_ANDROID
                case SDL_FINGERDOWN:
                case SDL_FINGERMOTION:
                case SDL_FINGERUP:
                    if (android_touch_controls_active && current_rect.w > 0 && current_rect.h > 0) {
                        const auto id = event.tfinger.fingerId;
                        const float x = event.tfinger.x, y = event.tfinger.y;
                        if (event.type == SDL_FINGERDOWN) {
                            window::platform_data::touch_finger finger;
                            finger.start_x = finger.x = x; finger.start_y = finger.y = y;
                            if (x > 0.80f && y < 0.62f) {
                                finger.kind = 3;
                                if (y < 0.14f) finger.action_key = event::keys::key::R;
                                else if (y < 0.255f) finger.action_key = event::keys::key::_1;
                                else if (y < 0.37f) finger.action_key = event::keys::key::MMOUSE;
                                else if (y < 0.485f) finger.action_key = event::keys::key::SPACE;
                                else finger.action_key = event::keys::key::B;
                                emit_touch_key(finger.action_key, true);
                            } else if (x < 0.48f && y > 0.55f) finger.kind = 1;
                            else if (x > 0.48f && y > 0.55f) finger.kind = 2;
                            platform->touch_fingers[id] = finger;
                            update_movement_keys();
                        } else {
                            auto found = platform->touch_fingers.find(id);
                            if (found != platform->touch_fingers.end()) {
                                auto& finger = found->second;
                                if (event.type == SDL_FINGERUP) {
                                    if (finger.kind == 3) emit_touch_key(finger.action_key, false);
                                    if (finger.fire_down) emit_touch_key(event::keys::key::LMOUSE, false);
                                    platform->touch_fingers.erase(found);
                                } else {
                                    const float dx = x - finger.x, dy = y - finger.y;
                                    finger.x = x; finger.y = y;
                                    if (finger.kind == 2) {
                                        event::change motion;
                                        motion.msg = event::message::mousemotion;
                                        motion.data.mouse.rel = { static_cast<short>(dx * current_rect.w * 1.5f), static_cast<short>(dy * current_rect.h * 1.5f) };
                                        motion.data.mouse.pos = { static_cast<short>(x * current_rect.w), static_cast<short>(y * current_rect.h) };
                                        handle_event(motion);
                                        const bool wants_fire = std::hypot(x - finger.start_x, y - finger.start_y) > 0.055f;
                                        if (wants_fire != finger.fire_down) {
                                            emit_touch_key(event::keys::key::LMOUSE, wants_fire);
                                            finger.fire_down = wants_fire;
                                        }
                                    }
                                }
                                update_movement_keys();
                            }
                        }
                    }
                    break;
#endif
                case SDL_WINDOWEVENT:
                    if (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                        event::change ch;
                        ch.msg = event::message::resize;
						handle_event(ch);
                    } else if (event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) {
                        event::change ch;
                        ch.msg = event::message::activate;
						handle_event(ch);
                    } else if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                        event::change ch;
                        ch.msg = event::message::deactivate;
						handle_event(ch);
                    }
                    break;
                case SDL_QUIT:
                    {
                        event::change ch;
                        ch.msg = event::message::close;
						handle_event(ch);
                    }
                    break;
            }
        }

#if PLATFORM_WEB
		auto& esc_presses = platform->esc_presses;

		if (esc_presses > 0) {
			event::change ch;
			ch.data.key.key = event::keys::key::ESC;
			ch.msg = event::message::keyup;

			output.push_back(ch);

			esc_presses = 0;
		}
#endif

    }

    void window::set_window_rect(const xywhi r) {
		(void)r;
#if !PLATFORM_WEB
        SDL_SetWindowPosition(platform->window, r.x, r.y);
        SDL_SetWindowSize(platform->window, r.w, r.h);
#endif
    }


    void window::set_fullscreen_hint(const bool hint) {
#if PLATFORM_WEB
		(void)hint;
		//requestFullscreen(EMSCRIPTEN_FULLSCREEN_SCALE_DEFAULT, EMSCRIPTEN_FULLSCREEN_CANVAS_SCALE_NONE, EMSCRIPTEN_FULLSCREEN_FILTERING_DEFAULT);
#else
		SDL_SetWindowFullscreen(platform->window, hint ? SDL_WINDOW_FULLSCREEN : 0);
#endif
    }

    xywhi window::get_window_rect_impl() const {
        int width=0, height=0, xpos=0, ypos=0;
#if PLATFORM_WEB
		width = get_canvas_width();
		height = get_canvas_height();
#else
		SDL_GetWindowSize(platform->window, &width, &height);
        SDL_GetWindowPosition(platform->window, &xpos, &ypos);
#endif
		//LOG_NVPS( xpos, ypos, width, height );
        return { xpos, ypos, width, height };
    }

    xywhi window::get_display() const {
        SDL_DisplayMode mode;
        if (SDL_GetDesktopDisplayMode(0, &mode) == 0) {
            return { 0, 0, mode.w, mode.h };
        }
        return {};
    }

    void window::destroy() {
        if (platform->gl_context) {
            SDL_GL_DeleteContext(platform->gl_context);
        }
        if (platform->window != nullptr) {
            SDL_DestroyWindow(platform->window);
            SDL_Quit();
            platform->window = nullptr;
        }
    }

    bool window::set_as_current_impl() {
        SDL_GL_MakeCurrent(platform->window, platform->gl_context);
        return true;
    }

    void window::set_current_to_none_impl() {
        SDL_GL_MakeCurrent(nullptr, nullptr);
    }

    void window::set_cursor_pos(const vec2i pos) {
        SDL_WarpMouseInWindow(platform->window, pos.x, pos.y);
        last_mouse_pos = pos;
    }

    void window::set_cursor_visible_impl(bool visible) {
        SDL_ShowCursor(visible ? SDL_ENABLE : SDL_DISABLE);
    }

    bool window::set_cursor_clipping_impl(const bool clip) {
		SDL_bool relative = clip ? SDL_TRUE : SDL_FALSE;

		if (SDL_SetRelativeMouseMode(relative) == 0) {
#if PLATFORM_WEB
			if (!clip) {
				::exit_pointer_lock_also_taken_by_sdl_warp_fallback_regrab();
			}

			platform->pointer_lock_ignore_timer.reset();
#endif
			return true; // Successfully set the relative mouse mode
		}
		else {
			LOG("Error setting relative mouse mode: %s", SDL_GetError());
			return false; // Failed to set the relative mouse mode
		}
	}

    void window::set(const vsync_type mode) {
        SDL_GL_SetSwapInterval(mode == vsync_type::ON ? 1 : 0);
    }

    int window::get_refresh_rate() {
        SDL_DisplayMode mode;
        if (SDL_GetDesktopDisplayMode(0, &mode) == 0) {
            return mode.refresh_rate;
        }
        return -1;
    }

    void window::check_current_context() {

    }

	/*
		The web build renders and takes the input on its one main loop - nothing waits for events.
	*/

	void window::wait_events() {}
	void window::post_empty_event() const {}

	bool window::supports_gl_thread() const {
		return false;
	}

    window::~window() {
        destroy();
    }
}

#include "augs/window_framework/translate_sdl2_enums.hpp"
