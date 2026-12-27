#pragma once
#include <algorithm>
#include <functional>
#include <type_traits>
#include <vector>
#include "augs/templates/enum_introspect.h"
#include "augs/misc/imgui/imgui_scope_wrappers.h"
#include "augs/string/format_enum.h"
#include "augs/string/arabic_text.h"
#include "augs/string/localization.h"

/*
	Only the first num_shown tabs are shown - a way to hide the trailing ones.
*/

template <class E, class F>
void do_pretty_tabs(E& active_pane, F custom_name, const int num_shown, const std::type_identity_t<std::function<void(E)>>& after_tab = nullptr) {
	using namespace augs::imgui;

	{
		auto style = scoped_style_var(ImGuiStyleVar_FramePadding, []() { auto padding = ImGui::GetStyle().FramePadding; padding.x *= 4; return padding; }());

		{
			static auto labels = [custom_name]() {
				static augs::enum_array<std::string, E> label_strs;
				augs::enum_array<const char*, E> c_strs;

				augs::for_each_enum_except_bounds([&c_strs, custom_name](const E s) {
					const auto custom = custom_name(s);

					label_strs[s] = custom.has_value() ? *custom : format_enum(s);
					c_strs[s] = label_strs[s].c_str();
				});

				return c_strs;
			}();

			const auto count = std::min(num_shown, static_cast<int>(labels.size()));
			std::vector<std::string> shaped_labels;
			std::vector<const char*> visual_labels;
			shaped_labels.reserve(count);
			visual_labels.reserve(count);

			for (int i = count - 1; i >= 0; --i) {
				const auto translated = augs::localization::visible_text(labels[static_cast<E>(i)]);
				shaped_labels.push_back(augs::arabic_text::shape_utf8(translated));
			}
			for (const auto& label : shaped_labels) {
				visual_labels.push_back(label.c_str());
			}

			auto index = static_cast<int>(active_pane);
			int visual_index = index < count ? count - 1 - index : 0;
			const auto after = [&after_tab, count](const int i) {
				if (after_tab && i >= 0 && i < count) {
					after_tab(static_cast<E>(count - 1 - i));
				}
			};

			ImGui::TabLabels(visual_labels.data(), count, visual_index, nullptr, after);
			index = count - 1 - visual_index;
			active_pane = static_cast<E>(index);
		}
	}

	{
		auto scope = scoped_style_color(ImGuiCol_Separator, ImGui::GetStyle().Colors[ImGuiCol_Button]);
		ImGui::Separator();
	}
}

template <class E, class F>
void do_pretty_tabs(E& active_pane, F custom_name) {
	do_pretty_tabs(active_pane, custom_name, static_cast<int>(E::COUNT));
}

template <class E>
void do_pretty_tabs(E& active_pane) {
	do_pretty_tabs(active_pane, [](const E) -> std::optional<std::string> { return std::nullopt; });
}

