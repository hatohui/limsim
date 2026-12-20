#include <hatogin/content/content_catalog.hpp>

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <system_error>
#include <tuple>
#include <utility>
#include <vector>

namespace hatogin::content {

namespace {

struct ContentFile {
    std::string category;
    std::string id;
    std::filesystem::path path;
};

// Directory iteration order differs by platform; sorting keeps ContentIds identical everywhere.
[[nodiscard]] std::vector<ContentFile> list_content_files(const std::filesystem::path& root_dir,
                                                          std::error_code& ec) {
    std::vector<ContentFile> files;
    for (const auto& category_dir : std::filesystem::directory_iterator(root_dir, ec)) {
        if (!category_dir.is_directory(ec)) {
            continue;
        }
        const std::string category = category_dir.path().filename().string();
        for (const auto& entry : std::filesystem::directory_iterator(category_dir.path(), ec)) {
            if (!entry.is_regular_file(ec) || entry.path().extension() != ".json") {
                continue;
            }
            files.push_back({
                .category = category,
                .id = entry.path().stem().string(),
                .path = entry.path(),
            });
        }
    }
    std::ranges::sort(files, [](const ContentFile& lhs, const ContentFile& rhs) {
        return std::tie(lhs.category, lhs.id) < std::tie(rhs.category, rhs.id);
    });
    return files;
}

} // namespace

bool ContentCatalog::register_entry(std::string category, std::string id, std::string raw_json) {
    if (category.empty() || id.empty() || raw_json.empty()) {
        return false;
    }

    auto& bucket = categories_[category];
    if (bucket.contains(id)) {
        return false;
    }

    const ContentId content_id{static_cast<std::uint32_t>(keys_by_id_.size() + 1)};
    keys_by_id_.emplace_back(category, id);
    ContentEntry entry{
        .content_id = content_id,
        .category = std::move(category),
        .id = id,
        .raw_json = std::move(raw_json),
    };
    bucket.emplace(std::move(id), std::move(entry));
    return true;
}

bool ContentCatalog::load_directory(const std::filesystem::path& root_dir, std::string& error_out) {
    error_out.clear();
    std::error_code ec;
    if (!std::filesystem::exists(root_dir, ec)) {
        return true;
    }
    if (!std::filesystem::is_directory(root_dir, ec)) {
        error_out = "Content root is not a directory: ";
        error_out += root_dir.string();
        return false;
    }

    for (auto& file : list_content_files(root_dir, ec)) {
        std::ifstream input(file.path);
        std::string raw;
        if (input.is_open()) {
            raw.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
        }
        if (raw.empty()) {
            error_out = "Empty or unreadable content file: ";
            error_out += file.path.string();
            return false;
        }
        if (!register_entry(file.category, file.id, std::move(raw))) {
            error_out = "Duplicate or invalid content entry: ";
            error_out += file.path.string();
            return false;
        }
    }

    return true;
}

const ContentEntry* ContentCatalog::find(std::string_view category, std::string_view id) const {
    const auto cat_it = categories_.find(category);
    if (cat_it == categories_.end()) {
        return nullptr;
    }
    const auto entry_it = cat_it->second.find(id);
    if (entry_it == cat_it->second.end()) {
        return nullptr;
    }
    return &entry_it->second;
}

std::size_t ContentCatalog::count(std::string_view category) const {
    const auto cat_it = categories_.find(category);
    if (cat_it == categories_.end()) {
        return 0;
    }
    return cat_it->second.size();
}

std::size_t ContentCatalog::total_count() const {
    return keys_by_id_.size();
}

std::optional<ContentId> ContentCatalog::id_of(std::string_view category,
                                               std::string_view id) const {
    const auto* entry = find(category, id);
    if (entry == nullptr) {
        return std::nullopt;
    }
    return entry->content_id;
}

const ContentEntry* ContentCatalog::get(ContentId id) const {
    if (!id.valid() || id.value > keys_by_id_.size()) {
        return nullptr;
    }
    const auto& [category, key] = keys_by_id_[id.value - 1];
    return find(category, key);
}

} // namespace hatogin::content
