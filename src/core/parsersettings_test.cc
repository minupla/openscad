#include "core/parsersettings.h"

#include <catch2/catch_all.hpp>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <system_error>

#include "io/fileutils.h"
#include "platform/PlatformUtils.h"
#include "utils/scope_guard.hpp"

#ifdef _WIN32
#include <cstdlib>
#endif

#ifndef _WIN32

// A file that can't be inspected because a parent directory has no permissions must be
// reported as not found (empty path), not throw std::filesystem::filesystem_error.
TEST_CASE("find_valid_path treats inaccessible files as not found", "[core][parsersettings]")
{
  const fs::path dir =
    fs::temp_directory_path() / ("openscad-find-valid-path-" + std::to_string(std::random_device{}()));
  const fs::path locked = dir / "locked";
  fs::create_directories(locked);
  std::ofstream(locked / "x.scad") << "cube(1);\n";
  std::ofstream(dir / "ok.scad") << "cube(1);\n";
  fs::permissions(locked, fs::perms::none);

  auto cleanup = sg::make_scope_guard([&]() {
    std::error_code ec;
    fs::permissions(locked, fs::perms::owner_all, ec);
    fs::remove_all(dir, ec);
  });

  // Permissions aren't enforced e.g. when running as root.
  std::error_code ec;
  (void)fs::exists(locked / "x.scad", ec);
  if (!ec) SKIP("directory permissions are not enforced for this user");

  SECTION("an accessible file is still found")
  {
    CHECK(find_valid_path(dir, "ok.scad") == fs::canonical(dir / "ok.scad").generic_string());
  }

  SECTION("relative path")
  {
    fs::path result;
    CHECK_NOTHROW(result = find_valid_path(dir, "locked/x.scad"));
    CHECK(result.empty());
  }

  SECTION("absolute path")
  {
    fs::path result;
    CHECK_NOTHROW(result = find_valid_path(dir, locked / "x.scad"));
    CHECK(result.empty());
  }
}

#endif  // _WIN32

TEST_CASE("PlatformUtils::getenv preserves UTF-8 values", "[core][parsersettings][platform]")
{
  constexpr const char *var_name = "OPENSCAD_UTF8_TEST_VAR";
  constexpr const char *unset_name = "OPENSCAD_UTF8_TEST_UNSET_VAR";
  const std::string expected = "C:\\test-\xD1\xBD-\xE2\x98\xBA";

#ifdef _WIN32
  _wputenv_s(L"OPENSCAD_UTF8_TEST_VAR", L"C:\\test-\u047D-\u263A");
  auto cleanup = sg::make_scope_guard([&]() { _wputenv_s(L"OPENSCAD_UTF8_TEST_VAR", L""); });
#else
  ::setenv(var_name, expected.c_str(), 1);
  auto cleanup = sg::make_scope_guard([&]() { ::unsetenv(var_name); });
#endif

  const auto val = PlatformUtils::getenv(var_name);
  REQUIRE(val.has_value());
  CHECK(*val == expected);
  CHECK_FALSE(PlatformUtils::getenv(unset_name).has_value());
}

TEST_CASE("find_valid_path resolves library files in UTF-8 OPENSCADPATH directory",
          "[core][parsersettings]")
{
  const std::string utf8_marker = "\xD1\xBD";
  const fs::path dir = fs::temp_directory_path() / fs::u8path("openscad-utf8-" + utf8_marker + "-" +
                                                              std::to_string(std::random_device{}()));
  fs::create_directories(dir);
  std::ofstream(dir / "unicode_mod.scad") << "cube(1);\n";

  const auto saved_paths = get_library_path();
  auto cleanup = sg::make_scope_guard([&]() {
    extern std::vector<std::string> librarypath;
    librarypath = saved_paths;
    std::error_code ec;
    fs::remove_all(dir, ec);
  });

  add_librarydir(fs_generic_string(dir));
  const fs::path found = find_valid_path(fs::temp_directory_path(), "unicode_mod.scad");
  CHECK_FALSE(found.empty());
  CHECK(fs::exists(found));
  CHECK(fs_generic_string(found).find(utf8_marker) != std::string::npos);
}
