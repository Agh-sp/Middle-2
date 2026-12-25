#pragma once

#include <fstream>
#include <iterator>
#include <string>
#include <unordered_map>

#include <rapidjson/document.h>

namespace augs::localization {
	inline auto& translations() {
		static std::unordered_map<std::string, std::string> values;
		return values;
	}

	inline bool load(const std::string& path) {
		try {
			std::ifstream file(path, std::ios::binary);
			if (!file) {
				return false;
			}

			const std::string json((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
			rapidjson::Document document;
			document.Parse(json.c_str());

			if (document.HasParseError() || !document.IsObject()) {
				return false;
			}

			auto& current = translations();
			current.clear();
			for (auto it = document.MemberBegin(); it != document.MemberEnd(); ++it) {
				if (it->name.IsString() && it->value.IsString()) {
					current.emplace(it->name.GetString(), it->value.GetString());
				}
			}
			return true;
		}
		catch (...) {
			return false;
		}
	}

	inline const char* tr(const char* key, const char* fallback_english) {
		const auto& values = translations();
		const auto it = values.find(key);
		return it == values.end() ? fallback_english : it->second.c_str();
	}

	/* Translate plain UI literals too when the locale contains a fallback-text alias. */
	inline const char* visible_text(const char* text) {
		if (text == nullptr) {
			return "";
		}
		const auto& values = translations();
		const auto it = values.find(text);
		return it == values.end() ? text : it->second.c_str();
	}
}
