#include <hatogin/server/log_text.hpp>

namespace hatogin::server {

std::string sanitize_for_log(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (const char ch : text) {
        const auto code = static_cast<unsigned char>(ch);
        out.push_back(code < 0x20 || code == 0x7f ? '?' : ch);
    }
    return out;
}

} // namespace hatogin::server
