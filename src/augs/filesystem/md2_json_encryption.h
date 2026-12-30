#pragma once

#include <array>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>

#include <sodium.h>

namespace augs::md2_json_encryption {
	inline constexpr std::string_view magic = "MD2ENC\x01";
	inline constexpr std::string_view key = "MD2-json-obfuscation-key-v1";
	inline constexpr std::size_t mac_size = crypto_auth_hmacsha256_BYTES;

	inline bool has_header(const std::string& bytes) {
		return bytes.size() >= magic.size() && bytes.compare(0, magic.size(), magic.data(), magic.size()) == 0;
	}

	inline std::string decode(const std::string& encoded) {
		if (!has_header(encoded)) return encoded;
		if (encoded.size() < magic.size() + mac_size)
			throw std::runtime_error("MD2ENC JSON header is truncated.");

		const auto body_offset = magic.size() + mac_size;
		std::string plain(encoded.size() - body_offset, '\0');
		for (std::size_t i = 0; i < plain.size(); ++i) {
			const auto key_byte = static_cast<std::uint8_t>(key[i % key.size()]);
			const auto position_mask = static_cast<std::uint8_t>((i * 31u + 0x5au) & 0xffu);
			const auto block_mask = static_cast<std::uint8_t>((i >> 3u) & 0xffu);
			plain[i] = static_cast<char>(static_cast<std::uint8_t>(encoded[body_offset + i]) ^ key_byte ^ position_mask ^ block_mask);
		}

		std::array<unsigned char, mac_size> expected{};
		if (crypto_auth_hmacsha256(
			expected.data(),
			reinterpret_cast<const unsigned char*>(plain.data()),
			static_cast<unsigned long long>(plain.size()),
			reinterpret_cast<const unsigned char*>(key.data())
		) != 0 || sodium_memcmp(expected.data(), encoded.data() + magic.size(), mac_size) != 0) {
			throw std::runtime_error("MD2ENC JSON integrity check failed.");
		}
		return plain;
	}
}
