#include <hatogin/content/content_catalog.hpp>

#include <algorithm>
#include <cstdint>
#include <expected>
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

[[nodiscard]] std::string read_error(const std::filesystem::path& path, const std::error_code& ec) {
    std::string error = "Cannot read content directory: ";
    error += path.string();
    error += " (";
    error += ec.message();
    error += ')';
    return error;
}

// Lists the entries of one directory, reporting read errors instead of stopping silently.
[[nodiscard]] std::expected<std::vector<std::filesystem::directory_entry>, std::string>
list_directory(const std::filesystem::path& dir) {
    std::vector<std::filesystem::directory_entry> entries;
    std::error_code ec;
    std::filesystem::directory_iterator it(dir, ec);
    while (!ec && it != std::filesystem::directory_iterator{}) {
        entries.push_back(*it);
        it.increment(ec);
    }
    if (ec) {
        return std::unexpected(read_error(dir, ec));
    }
    return entries;
}

// Directory iteration order differs by platform; sorting keeps ContentIds identical everywhere.
[[nodiscard]] std::expected<std::vector<ContentFile>, std::string>
list_content_files(const std::filesystem::path& root_dir) {
    auto category_dirs = list_directory(root_dir);
    if (!category_dirs) {
        return std::unexpected(std::move(category_dirs.error()));
    }
    std::vector<ContentFile> files;
    std::error_code ec;
    for (const auto& category_dir : *category_dirs) {
        if (!category_dir.is_directory(ec)) {
            continue;
        }
        const std::string category = category_dir.path().filename().string();
        auto entries = list_directory(category_dir.path());
        if (!entries) {
            return std::unexpected(std::move(entries.error()));
        }
        for (const auto& entry : *entries) {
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

    auto files = list_content_files(root_dir);
    if (!files) {
        error_out = std::move(files.error());
        return false;
    }
    for (auto& file : *files) {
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
        const std::string path = file.path.string();
        if (!register_entry(std::move(file.category), std::move(file.id), std::move(raw))) {
            error_out = "Duplicate or invalid content entry: ";
            error_out += path;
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
