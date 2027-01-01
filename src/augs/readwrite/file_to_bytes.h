#pragma once
#include <cstddef>
#include <cstring>
#include <string>

#include "augs/filesystem/md2_json_encryption.h"

namespace augs {
	inline auto file_to_bytes(const path_type& path, std::vector<std::byte>& output) {
		auto file = with_exceptions<std::ifstream>();
		file.open(path, std::ios::binary | std::ios::ate);

		const std::streamsize size = file.tellg();
		file.seekg(0, std::ios::beg);

		resize_no_init(output, static_cast<std::size_t>(size));
		file.read(reinterpret_cast<byte_type_for_t<std::ifstream>*>(output.data()), size);
		if (output.size() >= augs::md2_json_encryption::magic.size() &&
			std::memcmp(output.data(), augs::md2_json_encryption::magic.data(), augs::md2_json_encryption::magic.size()) == 0) {
			const std::string encoded(reinterpret_cast<const char*>(output.data()), output.size());
			const auto plain = augs::md2_json_encryption::decode(encoded);
			output.resize(plain.size());
			if (!plain.empty()) std::memcpy(output.data(), plain.data(), plain.size());
		}
		return output;
	}

	inline auto file_to_bytes(const path_type& path) {
		std::vector<std::byte> output;
		file_to_bytes(path, output);
		return output;
	}
}
