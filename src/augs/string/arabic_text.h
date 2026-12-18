#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace augs::arabic_text {
struct forms { char32_t base, isolated, final, initial, medial; };
inline constexpr forms presentation_forms[] = {
 { 0x0621u, 0xFE80u, 0x0000u, 0x0000u, 0x0000u },
 { 0x0622u, 0xFE81u, 0xFE82u, 0x0000u, 0x0000u },
 { 0x0623u, 0xFE83u, 0xFE84u, 0x0000u, 0x0000u },
 { 0x0624u, 0xFE85u, 0xFE86u, 0x0000u, 0x0000u },
 { 0x0625u, 0xFE87u, 0xFE88u, 0x0000u, 0x0000u },
 { 0x0626u, 0xFE89u, 0xFE8Au, 0xFE8Bu, 0xFE8Cu },
 { 0x0627u, 0xFE8Du, 0xFE8Eu, 0x0000u, 0x0000u },
 { 0x0628u, 0xFE8Fu, 0xFE90u, 0xFE91u, 0xFE92u },
 { 0x0629u, 0xFE93u, 0xFE94u, 0x0000u, 0x0000u },
 { 0x062Au, 0xFE95u, 0xFE96u, 0xFE97u, 0xFE98u },
 { 0x062Bu, 0xFE99u, 0xFE9Au, 0xFE9Bu, 0xFE9Cu },
 { 0x062Cu, 0xFE9Du, 0xFE9Eu, 0xFE9Fu, 0xFEA0u },
 { 0x062Du, 0xFEA1u, 0xFEA2u, 0xFEA3u, 0xFEA4u },
 { 0x062Eu, 0xFEA5u, 0xFEA6u, 0xFEA7u, 0xFEA8u },
 { 0x062Fu, 0xFEA9u, 0xFEAAu, 0x0000u, 0x0000u },
 { 0x0630u, 0xFEABu, 0xFEACu, 0x0000u, 0x0000u },
 { 0x0631u, 0xFEADu, 0xFEAEu, 0x0000u, 0x0000u },
 { 0x0632u, 0xFEAFu, 0xFEB0u, 0x0000u, 0x0000u },
 { 0x0633u, 0xFEB1u, 0xFEB2u, 0xFEB3u, 0xFEB4u },
 { 0x0634u, 0xFEB5u, 0xFEB6u, 0xFEB7u, 0xFEB8u },
 { 0x0635u, 0xFEB9u, 0xFEBAu, 0xFEBBu, 0xFEBCu },
 { 0x0636u, 0xFEBDu, 0xFEBEu, 0xFEBFu, 0xFEC0u },
 { 0x0637u, 0xFEC1u, 0xFEC2u, 0xFEC3u, 0xFEC4u },
 { 0x0638u, 0xFEC5u, 0xFEC6u, 0xFEC7u, 0xFEC8u },
 { 0x0639u, 0xFEC9u, 0xFECAu, 0xFECBu, 0xFECCu },
 { 0x063Au, 0xFECDu, 0xFECEu, 0xFECFu, 0xFED0u },
 { 0x0641u, 0xFED1u, 0xFED2u, 0xFED3u, 0xFED4u },
 { 0x0642u, 0xFED5u, 0xFED6u, 0xFED7u, 0xFED8u },
 { 0x0643u, 0xFED9u, 0xFEDAu, 0xFEDBu, 0xFEDCu },
 { 0x0644u, 0xFEDDu, 0xFEDEu, 0xFEDFu, 0xFEE0u },
 { 0x0645u, 0xFEE1u, 0xFEE2u, 0xFEE3u, 0xFEE4u },
 { 0x0646u, 0xFEE5u, 0xFEE6u, 0xFEE7u, 0xFEE8u },
 { 0x0647u, 0xFEE9u, 0xFEEAu, 0xFEEBu, 0xFEECu },
 { 0x0648u, 0xFEEDu, 0xFEEEu, 0x0000u, 0x0000u },
 { 0x0649u, 0xFEEFu, 0xFEF0u, 0xFBE8u, 0xFBE9u },
 { 0x064Au, 0xFEF1u, 0xFEF2u, 0xFEF3u, 0xFEF4u },
 { 0x0671u, 0xFB50u, 0xFB51u, 0x0000u, 0x0000u },
 { 0x0677u, 0xFBDDu, 0x0000u, 0x0000u, 0x0000u },
 { 0x0679u, 0xFB66u, 0xFB67u, 0xFB68u, 0xFB69u },
 { 0x067Au, 0xFB5Eu, 0xFB5Fu, 0xFB60u, 0xFB61u },
 { 0x067Bu, 0xFB52u, 0xFB53u, 0xFB54u, 0xFB55u },
 { 0x067Eu, 0xFB56u, 0xFB57u, 0xFB58u, 0xFB59u },
 { 0x067Fu, 0xFB62u, 0xFB63u, 0xFB64u, 0xFB65u },
 { 0x0680u, 0xFB5Au, 0xFB5Bu, 0xFB5Cu, 0xFB5Du },
 { 0x0683u, 0xFB76u, 0xFB77u, 0xFB78u, 0xFB79u },
 { 0x0684u, 0xFB72u, 0xFB73u, 0xFB74u, 0xFB75u },
 { 0x0686u, 0xFB7Au, 0xFB7Bu, 0xFB7Cu, 0xFB7Du },
 { 0x0687u, 0xFB7Eu, 0xFB7Fu, 0xFB80u, 0xFB81u },
 { 0x0688u, 0xFB88u, 0xFB89u, 0x0000u, 0x0000u },
 { 0x068Cu, 0xFB84u, 0xFB85u, 0x0000u, 0x0000u },
 { 0x068Du, 0xFB82u, 0xFB83u, 0x0000u, 0x0000u },
 { 0x068Eu, 0xFB86u, 0xFB87u, 0x0000u, 0x0000u },
 { 0x0691u, 0xFB8Cu, 0xFB8Du, 0x0000u, 0x0000u },
 { 0x0698u, 0xFB8Au, 0xFB8Bu, 0x0000u, 0x0000u },
 { 0x06A4u, 0xFB6Au, 0xFB6Bu, 0xFB6Cu, 0xFB6Du },
 { 0x06A6u, 0xFB6Eu, 0xFB6Fu, 0xFB70u, 0xFB71u },
 { 0x06A9u, 0xFB8Eu, 0xFB8Fu, 0xFB90u, 0xFB91u },
 { 0x06ADu, 0xFBD3u, 0xFBD4u, 0xFBD5u, 0xFBD6u },
 { 0x06AFu, 0xFB92u, 0xFB93u, 0xFB94u, 0xFB95u },
 { 0x06B1u, 0xFB9Au, 0xFB9Bu, 0xFB9Cu, 0xFB9Du },
 { 0x06B3u, 0xFB96u, 0xFB97u, 0xFB98u, 0xFB99u },
 { 0x06BAu, 0xFB9Eu, 0xFB9Fu, 0x0000u, 0x0000u },
 { 0x06BBu, 0xFBA0u, 0xFBA1u, 0xFBA2u, 0xFBA3u },
 { 0x06BEu, 0xFBAAu, 0xFBABu, 0xFBACu, 0xFBADu },
 { 0x06C0u, 0xFBA4u, 0xFBA5u, 0x0000u, 0x0000u },
 { 0x06C1u, 0xFBA6u, 0xFBA7u, 0xFBA8u, 0xFBA9u },
 { 0x06C5u, 0xFBE0u, 0xFBE1u, 0x0000u, 0x0000u },
 { 0x06C6u, 0xFBD9u, 0xFBDAu, 0x0000u, 0x0000u },
 { 0x06C7u, 0xFBD7u, 0xFBD8u, 0x0000u, 0x0000u },
 { 0x06C8u, 0xFBDBu, 0xFBDCu, 0x0000u, 0x0000u },
 { 0x06C9u, 0xFBE2u, 0xFBE3u, 0x0000u, 0x0000u },
 { 0x06CBu, 0xFBDEu, 0xFBDFu, 0x0000u, 0x0000u },
 { 0x06CCu, 0xFBFCu, 0xFBFDu, 0xFBFEu, 0xFBFFu },
 { 0x06D0u, 0xFBE4u, 0xFBE5u, 0xFBE6u, 0xFBE7u },
 { 0x06D2u, 0xFBAEu, 0xFBAFu, 0x0000u, 0x0000u },
 { 0x06D3u, 0xFBB0u, 0xFBB1u, 0x0000u, 0x0000u },
};

inline const forms* find_forms(const char32_t c) {
 const auto it = std::lower_bound(std::begin(presentation_forms), std::end(presentation_forms), c,
  [](const forms& f, const char32_t v) { return f.base < v; });
 return it != std::end(presentation_forms) && it->base == c ? &*it : nullptr;
}
inline bool is_arabic(const char32_t c) {
 return (c >= 0x0600 && c <= 0x06FF) || (c >= 0x0750 && c <= 0x077F)
  || (c >= 0x08A0 && c <= 0x08FF) || (c >= 0xFB50 && c <= 0xFDFF)
  || (c >= 0xFE70 && c <= 0xFEFF);
}
inline bool is_mark(const char32_t c) {
 return (c >= 0x0300 && c <= 0x036F) || (c >= 0x0610 && c <= 0x061A)
  || (c >= 0x064B && c <= 0x065F) || c == 0x0670
  || (c >= 0x06D6 && c <= 0x06ED) || (c >= 0x08D3 && c <= 0x08FF);
}
inline bool is_ltr(const char32_t c) {
 return (c >= U'A' && c <= U'Z') || (c >= U'a' && c <= U'z')
  || (c >= U'0' && c <= U'9') || (c >= 0x00C0 && c <= 0x02AF);
}
struct rendered_char { char32_t codepoint; std::size_t source_index; };

inline std::vector<rendered_char> to_visual_order(const std::vector<char32_t>& input) {
 std::vector<rendered_char> output;
 output.reserve(input.size());
 std::size_t line_begin = 0;
 while (line_begin < input.size()) {
  auto line_end = line_begin;
  while (line_end < input.size() && input[line_end] != U'\n' && input[line_end] != U'\r') ++line_end;
  bool has_arabic = false;
  for (auto i = line_begin; i < line_end; ++i) has_arabic |= is_arabic(input[i]);
  if (!has_arabic) {
   for (auto i = line_begin; i < line_end; ++i) output.push_back({ input[i], i });
  }
  else {
   std::vector<rendered_char> shaped;
   shaped.reserve(line_end - line_begin);
   for (auto i = line_begin; i < line_end; ++i) {
    const auto cp = input[i];
    const auto f = find_forms(cp);
    if (!f) { shaped.push_back({ cp, i }); continue; }
    // Combining marks do not break a joining sequence. Look for the nearest
    // letter on either side, while keeping the marks in their visual cluster.
    auto prev = i;
    while (prev > line_begin && is_mark(input[prev - 1])) --prev;
    const bool joins_prev = prev > line_begin && f->final != 0
      && find_forms(input[prev - 1]) && find_forms(input[prev - 1])->initial != 0;
    auto next = i + 1;
    while (next < line_end && is_mark(input[next])) ++next;
    const bool joins_next = next < line_end && f->initial != 0
      && find_forms(input[next]) && find_forms(input[next])->final != 0;
    char32_t mapped = f->isolated;
    if (joins_prev && joins_next && f->medial) mapped = f->medial;
    else if (joins_prev && f->final) mapped = f->final;
    else if (joins_next && f->initial) mapped = f->initial;
    shaped.push_back({ mapped, i });
   }
   // Reverse grapheme-like clusters, keeping vowel marks attached to their base.
   std::vector<std::vector<rendered_char>> clusters;
   for (std::size_t i = 0; i < shaped.size();) {
    clusters.push_back({ shaped[i++] });
    while (i < shaped.size() && is_mark(shaped[i].codepoint)) clusters.back().push_back(shaped[i++]);
   }
   std::reverse(clusters.begin(), clusters.end());
   std::vector<rendered_char> visual;
   for (auto& c : clusters) visual.insert(visual.end(), c.begin(), c.end());
   // Latin words and numbers embedded in Persian remain left-to-right.
   for (std::size_t i = 0; i < visual.size();) {
    if (!is_ltr(visual[i].codepoint)) { ++i; continue; }
    auto j = i + 1;
    while (j < visual.size() && is_ltr(visual[j].codepoint)) ++j;
    std::reverse(visual.begin() + i, visual.begin() + j);
    i = j;
   }
   output.insert(output.end(), visual.begin(), visual.end());
  }
  if (line_end < input.size()) output.push_back({ input[line_end], line_end++ });
  line_begin = line_end;
 }
 return output;
}

inline std::vector<char32_t> decode_utf8(const std::string_view s) {
 std::vector<char32_t> out;
 for (std::size_t i = 0; i < s.size();) {
  const auto c = static_cast<unsigned char>(s[i]);
  if (c < 0x80) { out.push_back(c); ++i; continue; }
  unsigned n = c >= 0xF0 ? 4u : c >= 0xE0 ? 3u : c >= 0xC2 ? 2u : 1u;
  if (i + n > s.size() || n == 1) { out.push_back(0xFFFD); ++i; continue; }
  char32_t cp = c & (n == 2 ? 0x1F : n == 3 ? 0x0F : 0x07);
  bool valid = true;
  for (unsigned j = 1; j < n; ++j) {
   const auto t = static_cast<unsigned char>(s[i + j]);
   if ((t & 0xC0) != 0x80) { valid = false; break; }
   cp = (cp << 6) | (t & 0x3F);
  }
  if (!valid) { out.push_back(0xFFFD); ++i; continue; }
  out.push_back(cp); i += n;
 }
 return out;
}
inline void append_utf8(std::string& out, char32_t c) {
 if (c <= 0x7F) out.push_back(static_cast<char>(c));
 else if (c <= 0x7FF) { out.push_back(static_cast<char>(0xC0 | (c >> 6))); out.push_back(static_cast<char>(0x80 | (c & 0x3F))); }
 else if (c <= 0xFFFF) { out.push_back(static_cast<char>(0xE0 | (c >> 12))); out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F))); out.push_back(static_cast<char>(0x80 | (c & 0x3F))); }
 else { out.push_back(static_cast<char>(0xF0 | (c >> 18))); out.push_back(static_cast<char>(0x80 | ((c >> 12) & 0x3F))); out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F))); out.push_back(static_cast<char>(0x80 | (c & 0x3F))); }
}
inline std::string shape_utf8(const std::string_view s) {
 const auto id_suffix = s.find("##");
 const auto visible = s.substr(0, id_suffix);
 const auto codepoints = decode_utf8(visible);
 const auto visual = to_visual_order(codepoints);
 std::string out; out.reserve(s.size());
 for (const auto c : visual) append_utf8(out, c.codepoint);
 if (id_suffix != std::string_view::npos) out.append(s.substr(id_suffix));
 return out;
}
} // namespace augs::arabic_text
