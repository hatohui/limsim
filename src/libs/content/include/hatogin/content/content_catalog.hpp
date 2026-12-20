#pragma once

#include <cstddef>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>

namespace hatogin::content {

struct ContentEntry {
    std::string category;
    std::string id;
    std::string raw_json;
};

// Immutable-after-load registry for game definitions read from <content_dir>/<category>/<id>.json.
class ContentCatalog {
  public:
    bool register_entry(std::string category, std::string id, std::string raw_json);
    [[nodiscard]] bool load_directory(const std::filesystem::path& root_dir,
                                      std::string& error_out);

    [[nodiscard]] const ContentEntry* find(std::string_view category, std::string_view id) const;
    [[nodiscard]] std::size_t count(std::string_view category) const;
    [[nodiscard]] std::size_t total_count() const;

  private:
    std::map<std::string, std::map<std::string, ContentEntry, std::less<>>, std::less<>>
        categories_;
    std::size_t total_count_ = 0;
};

} // namespace hatogin::content
