#pragma once

#include <string>

#if defined(__ANDROID__)
namespace android_bridge {
std::string http_request(const std::string& method, const std::string& url, const std::string& json_body = {}, const std::string& bearer_token = {});
std::string load_session_json();
bool save_session_json(const std::string& session_json);
bool clear_session_json();
bool open_registration_url();
}
#endif
