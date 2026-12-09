#include <hatogin/sim/content_catalog.hpp>

#include <fstream>
#include <iterator>
#include <system_error>
#include <utility>

namespace hatogin::sim {

bool ContentCatalog::register_entry(std::string category, std::string id, std::string raw_json) {
    if (category.empty() || id.empty() || raw_json.empty()) {
        return false;
    }

    auto& bucket = categories_[category];
    if (bucket.contains(id)) {
        return false;
    }

    ContentEntry entry{
        .category = std::move(category),
        .id = id,
        .raw_json = std::move(raw_json),
    };
    bucket.emplace(std::move(id), std::move(entry));
    ++total_count_;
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

    for (const auto& category_dir : std::filesystem::directory_iterator(root_dir, ec)) {
        if (!category_dir.is_directory(ec)) {
            continue;
        }
        const std::string category = category_dir.path().filename().string();
        for (const auto& entry : std::filesystem::directory_iterator(category_dir.path(), ec)) {
            if (!entry.is_regular_file(ec) || entry.path().extension() != ".json") {
                continue;
            }
            const std::string id = entry.path().stem().string();
            std::ifstream input(entry.path());
            if (!input.is_open()) {
                error_out = "Failed to open content file: ";
                error_out += entry.path().string();
                return false;
            }
            std::string raw((std::istreambuf_iterator<char>(input)),
                            std::istreambuf_iterator<char>());
            if (raw.empty()) {
                error_out = "Empty content file: ";
                error_out += entry.path().string();
                return false;
            }
            if (!register_entry(category, id, std::move(raw))) {
                error_out = "Duplicate or invalid content entry: ";
                error_out += category;
                error_out += '/';
                error_out += id;
                return false;
            }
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
    return total_count_;
}

} // namespace hatogin::sim
