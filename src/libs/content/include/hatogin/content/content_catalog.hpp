#pragma once

#include <hatogin/content/content_id.hpp>

#include <cstddef>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace hatogin::content {

struct ContentEntry {
    ContentId content_id;
    std::string category;
    std::string id;
    std::string raw_json;
};

// Immutable-after-load registry for game definitions read from <content_dir>/<category>/<id>.json.
// Ids are given in registration order; load_directory registers files sorted by category, then id.
class ContentCatalog {
  public:
    bool register_entry(std::string category, std::string id, std::string raw_json);
    [[nodiscard]] bool load_directory(const std::filesystem::path& root_dir,
                                      std::string& error_out);

    [[nodiscard]] const ContentEntry* find(std::string_view category, std::string_view id) const;
    [[nodiscard]] std::size_t count(std::string_view category) const;
    [[nodiscard]] std::size_t total_count() const;
    [[nodiscard]] std::optional<ContentId> id_of(std::string_view category,
                                                 std::string_view id) const;
    [[nodiscard]] const ContentEntry* get(ContentId id) const;

  private:
    std::map<std::string, std::map<std::string, ContentEntry, std::less<>>, std::less<>>
        categories_;
    // (category, id) per ContentId, indexed by value - 1.
    std::vector<std::pair<std::string, std::string>> keys_by_id_;
};

} // namespace hatogin::content
