#include <hatogin/content/content_catalog.hpp>

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <string>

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

    const auto temp_dir =
        std::filesystem::temp_directory_path() / "hatogin_content_catalog_test";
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
