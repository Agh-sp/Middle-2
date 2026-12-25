#pragma once
#include "augs/templates/enum_introspect.h"
#include "augs/misc/imgui/imgui_scope_wrappers.h"
#include "augs/string/arabic_text.h"
#include "augs/string/localization.h"

namespace augs {
	namespace imgui {
		template <class T, class... Args>
		auto enum_combo(const std::string& label, T& into, const std::string& overridden_label = "", Args&&... args) {
			auto visible = [](const std::string& value) {
				return augs::arabic_text::shape_utf8(augs::localization::visible_text(value.c_str()));
			};
			const auto current_str = visible(overridden_label.empty() ? format_enum(into) : overridden_label);
			const auto visible_label = visible(label);
			const auto current = into;

			const ImGuiID id = ImGui::GetCurrentWindow()->GetID(label.c_str());

			if (auto combo = scoped_combo(visible_label.c_str(), current_str.c_str(), std::forward<Args>(args)...)) {
				for_each_enum_except_bounds([&](const T e) {
					const auto enum_label = visible(format_enum(e));
					bool is_selected = e == current;

					if (ImGui::Selectable(enum_label.c_str(), is_selected)) {
						into = e;
					}

					if (is_selected) {
						ImGui::SetItemDefaultFocus();
					}
				});

				// To detect that the same combo has been modified in editor
				ImGui::GetCurrentContext()->LastActiveId = id;
			}

			return current != into;
		}

		template <class T, T... Values>
		auto enum_combo_constrained(const std::string& label, T& into, const std::string& overridden_label = "") {
			auto visible = [](const std::string& value) {
				return augs::arabic_text::shape_utf8(augs::localization::visible_text(value.c_str()));
			};
			const auto current_str = visible(overridden_label.empty() ? format_enum(into) : overridden_label);
			const auto visible_label = visible(label);
			const auto current = into;

			const ImGuiID id = ImGui::GetCurrentWindow()->GetID(label.c_str());

			if (auto combo = scoped_combo(visible_label.c_str(), current_str.c_str())) {
				auto lbd = [&](const T e) {
					const auto enum_label = visible(format_enum(e));
					bool is_selected = e == current;

					if (ImGui::Selectable(enum_label.c_str(), is_selected)) {
						into = e;
					}

					if (is_selected) {
						ImGui::SetItemDefaultFocus();
					}
				};

				(lbd(Values), ...);

				// To detect that the same combo has been modified in editor
				ImGui::GetCurrentContext()->LastActiveId = id;
			}

			return current != into;
		}
	}
}
