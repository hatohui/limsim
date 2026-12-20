#include <hatogin/content/content_catalog.hpp>

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

#ifndef _WIN32
#  include <unistd.h>
#endif

TEST_CASE("content catalog registers, looks up, and loads directory entries") {
    hatogin::content::ContentCatalog catalog;
    CHECK(catalog.total_count() == 0);
    CHECK(catalog.count("substances") == 0);
    CHECK(catalog.find("substances", "water") == nullptr);

    CHECK(!catalog.register_entry("", "water", "{}"));
    CHECK(!catalog.register_entry("substances", "", "{}"));
    CHECK(!catalog.register_entry("substances", "water", ""));
    CHECK(catalog.register_entry("substances", "water", R"({"name":"Water"})"));
    CHECK(!catalog.register_entry("substances", "water", R"({"name":"Dup"})"));

    CHECK(catalog.total_count() == 1);
    CHECK(catalog.count("substances") == 1);
    CHECK(catalog.find("substances", "missing") == nullptr);
    const auto* water = catalog.find("substances", "water");
    REQUIRE(water != nullptr);
    CHECK(water->raw_json == R"({"name":"Water"})");

    const auto temp_dir = std::filesystem::temp_directory_path() / "hatogin_content_catalog_test";
    std::filesystem::remove_all(temp_dir);
    std::filesystem::create_directories(temp_dir / "quests" / "nested");
    {
        std::ofstream out(temp_dir / "README.txt");
        out << "ignored";
    }
    {
        std::ofstream out(temp_dir / "quests" / "notes.txt");
        out << "ignored";
    }
    {
        std::ofstream out(temp_dir / "quests" / "safety_check.json");
        out << R"({"id":"safety_check"})";
    }

    std::string error;
    CHECK(catalog.load_directory(temp_dir / "does_not_exist", error));
    CHECK(!catalog.load_directory(temp_dir / "README.txt", error));
    CHECK(!error.empty());

    CHECK(catalog.load_directory(temp_dir, error));
    CHECK(error.empty());
    CHECK(catalog.count("quests") == 1);
    REQUIRE(catalog.find("quests", "safety_check") != nullptr);

    // Loading the same directory again detects duplicate entry.
    CHECK(!catalog.load_directory(temp_dir, error));
    CHECK(!error.empty());

    // Empty JSON file is rejected.
    const auto empty_dir =
        std::filesystem::temp_directory_path() / "hatogin_content_catalog_empty_test";
    std::filesystem::remove_all(empty_dir);
    std::filesystem::create_directories(empty_dir / "items");
    std::ofstream(empty_dir / "items" / "empty.json").close();
    CHECK(!catalog.load_directory(empty_dir, error));
    CHECK(!error.empty());

    std::filesystem::remove_all(empty_dir);
    std::filesystem::remove_all(temp_dir);
}

namespace {

void write_file(const std::filesystem::path& path, std::string_view text) {
    std::filesystem::create_directories(path.parent_path());
    std::ofstream out(path);
    out << text;
}

} // namespace

TEST_CASE("ids follow sorted category/id order") {
    const auto dir = std::filesystem::temp_directory_path() / "hatogin_content_id_order_test";
    std::filesystem::remove_all(dir);
    write_file(dir / "b" / "z.json", "{}");
    write_file(dir / "a" / "y.json", "{}");
    write_file(dir / "b" / "a.json", "{}");

    hatogin::content::ContentCatalog catalog;
    std::string error;
    REQUIRE(catalog.load_directory(dir, error));

    REQUIRE(catalog.id_of("a", "y").has_value());
    REQUIRE(catalog.id_of("b", "a").has_value());
    REQUIRE(catalog.id_of("b", "z").has_value());
    CHECK(catalog.id_of("a", "y")->value == 1);
    CHECK(catalog.id_of("b", "a")->value == 2);
    CHECK(catalog.id_of("b", "z")->value == 3);

    const auto* entry = catalog.get(*catalog.id_of("b", "a"));
    REQUIRE(entry != nullptr);
    CHECK(entry->id == "a");
    CHECK(entry->content_id == *catalog.id_of("b", "a"));
    CHECK(!catalog.id_of("b", "missing").has_value());
    CHECK(!hatogin::content::ContentId{}.valid());
    CHECK(catalog.get(hatogin::content::ContentId{}) == nullptr);
    CHECK(catalog.get(hatogin::content::ContentId{99}) == nullptr);

    std::filesystem::remove_all(dir);
}

TEST_CASE("duplicate entry error names the file path") {
    const auto dir = std::filesystem::temp_directory_path() / "hatogin_content_duplicate_test";
    std::filesystem::remove_all(dir);
    write_file(dir / "substances" / "water.json", R"({"name":"Water"})");

    hatogin::content::ContentCatalog catalog;
    REQUIRE(catalog.register_entry("substances", "water", "{}"));
    std::string error;
    CHECK(!catalog.load_directory(dir, error));
    CHECK(error.find("water.json") != std::string::npos);

    std::filesystem::remove_all(dir);
}

#ifndef _WIN32
TEST_CASE("unreadable category directory fails the load") {
    if (::geteuid() == 0) {
        return; // root ignores directory permissions
    }
    const auto dir = std::filesystem::temp_directory_path() / "hatogin_content_unreadable_test";
    std::filesystem::remove_all(dir);
    write_file(dir / "locked" / "a.json", "{}");
    std::filesystem::permissions(dir / "locked", std::filesystem::perms::none);

    hatogin::content::ContentCatalog catalog;
    std::string error;
    CHECK(!catalog.load_directory(dir, error));
    CHECK(error.find("locked") != std::string::npos);

    std::filesystem::permissions(dir / "locked", std::filesystem::perms::owner_all);
    std::filesystem::remove_all(dir);
}
#endif
