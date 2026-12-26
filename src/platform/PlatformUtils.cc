#include "platform/PlatformUtils.h"

#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#endif

#include "utils/printutils.h"

#ifdef OPENSCAD_SUFFIX
#define RESOURCE_FOLDER(path) path OPENSCAD_SUFFIX
#else
#define RESOURCE_FOLDER(path) path
#endif

extern std::vector<std::string> librarypath;
extern std::vector<std::string> fontpath;

namespace {
bool path_initialized = false;
std::string applicationpath;
std::string resourcespath;
}  // namespace

const char *PlatformUtils::OPENSCAD_FOLDER_NAME = "OpenSCAD";

static std::string lookupResourcesPath()
{
  fs::path resourcedir(applicationpath);
  PRINTDB("Looking up resource folder with application path '%s'", resourcedir.generic_string().c_str());

#ifdef __APPLE__
  const char *searchpath[] = {"../Resources",                        // Resources can be bundled on Mac.
                              "../../..",                            // Dev location
                              "../../../..",                         // Test location (cmake)
                              "..",                                  // Test location
                              RESOURCE_FOLDER("../share/openscad"),  // Unix mode
                              nullptr};
#else
#ifdef _WIN32
  const char *searchpath[] = {".",                                   // Release location
                              RESOURCE_FOLDER("../share/openscad"),  // MSYS2 location
                              "..",                                  // Dev location
                              nullptr};
#else
  const char *searchpath[] = {RESOURCE_FOLDER("../share/openscad"),
                              RESOURCE_FOLDER("../../share/openscad"),
                              ".",
                              "..",
                              "../..",
                              nullptr};
#endif  // ifdef _WIN32
#endif  // ifdef __APPLE__

  fs::path tmpdir;
  for (int a = 0; searchpath[a] != nullptr; ++a) {
    tmpdir = resourcedir / searchpath[a];

    // The resource folder is the folder which contains "color-schemes" (as well as
    // "examples" and "locale", and optionally "libraries" and "fonts")
    const fs::path checkdir = tmpdir / "color-schemes";
    PRINTDB("Checking '%s'", checkdir.generic_string().c_str());

    if (is_directory(checkdir)) {
      resourcedir = tmpdir;
      PRINTDB("Found resource folder '%s'", tmpdir.generic_string().c_str());
      break;
    }
  }

  // resourcedir defaults to applicationPath
#ifndef __EMSCRIPTEN__
  resourcedir = fs::canonical(resourcedir);
#endif
  std::string result = resourcedir.generic_string();
  PRINTDB("Using resource folder '%s'", result);
  return result;
}

void PlatformUtils::registerApplicationPath(const std::string& apppath)
{
  applicationpath = apppath;
  resourcespath = lookupResourcesPath();
  path_initialized = true;
}

std::string PlatformUtils::applicationPath()
{
  if (!path_initialized) {
    throw std::runtime_error("PlatformUtils::applicationPath(): application path not initialized!");
  }
  return applicationpath;
}

bool PlatformUtils::createUserLibraryPath()
{
  std::string path = PlatformUtils::userLibraryPath();
  bool OK = false;
  try {
    if (!fs::exists(fs::path(path))) {
      LOG("Creating library folder %1$s", path);
      OK = fs::create_directories(path);
    }
    if (!OK) {
      LOG(message_group::Error, "Cannot create %1$s", path);
    }
  } catch (const fs::filesystem_error& ex) {
    LOG(message_group::Error, "%1$s", ex.what());
  }
  return OK;
}

std::string PlatformUtils::userPath(const std::string& name)
{
  fs::path path;
  try {
    std::string pathstr = PlatformUtils::documentsPath();
    if (pathstr == "") return "";
    path = fs::path(pathstr);
    if (!fs::exists(path)) return "";
#ifndef __EMSCRIPTEN__
    path = fs::canonical(path);
#endif
    // LOG(message_group::NONE,,"path size %1$i",fs::stringy(path).size());
    // LOG(message_group::NONE,,"lib path found: [%1$s]",path);
    if (path.empty()) return "";
    path /= OPENSCAD_FOLDER_NAME;
    path /= name;
    // LOG(message_group::NONE,,"Appended path %1$s",path);
    // LOG(message_group::NONE,,"Exists: %1$i",fs::exists(path));
  } catch (const fs::filesystem_error& ex) {
    LOG(message_group::Error, "%1$s", ex.what());
  }
  return path.generic_string();
}

std::string PlatformUtils::userLibraryPath()
{
  return userPath("libraries");
}

std::string PlatformUtils::userExamplesPath()
{
  return userPath("examples");
}

std::string PlatformUtils::backupPath()
{
  fs::path path;
  try {
    std::string pathstr = PlatformUtils::documentsPath();
    if (pathstr == "") return "";
    path = fs::path(pathstr);
    if (!fs::exists(path)) return "";
#ifndef __EMSCRIPTEN__
    path = fs::canonical(path);
#endif
    if (path.empty()) return "";
    path /= OPENSCAD_FOLDER_NAME;
    path /= "backups";
  } catch (const fs::filesystem_error& ex) {
    LOG(message_group::Error, "%1$s", ex.what());
  }
  return path.generic_string();
}

bool PlatformUtils::createBackupPath()
{
  std::string path = PlatformUtils::backupPath();
  bool OK = false;
  try {
    if (!fs::exists(fs::path(path))) {
      OK = fs::create_directories(path);
    }
    if (!OK) {
      LOG(message_group::Error, "Cannot create %1$s", path);
    }
  } catch (const fs::filesystem_error& ex) {
    LOG(message_group::Error, "%1$s", ex.what());
  }
  return OK;
}

// This is the built-in read-only resources path
std::string PlatformUtils::resourceBasePath()
{
  if (!path_initialized) {
    throw std::runtime_error("PlatformUtils::resourcesPath(): application path not initialized!");
  }
  return resourcespath;
}

fs::path PlatformUtils::resourcePath(const std::string& resource)
{
  fs::path base(resourceBasePath());
  if (!fs::is_directory(base)) {
    return {};
  }

  fs::path resource_dir = base / resource;
  if (!fs::is_directory(resource_dir)) {
    return {};
  }

  return resource_dir;
}

std::optional<std::string> PlatformUtils::getenv(const char *name)
{
  if (name == nullptr || *name == '\0') {
    return std::nullopt;
  }
#if defined(_WIN32)
  const int wname_len = MultiByteToWideChar(CP_UTF8, 0, name, -1, nullptr, 0);
  if (wname_len <= 0) {
    return std::nullopt;
  }
  std::wstring wname(static_cast<size_t>(wname_len), L'\0');
  if (MultiByteToWideChar(CP_UTF8, 0, name, -1, wname.data(), wname_len) <= 0) {
    return std::nullopt;
  }

  SetLastError(ERROR_SUCCESS);
  DWORD wval_len = GetEnvironmentVariableW(wname.c_str(), nullptr, 0);
  if (wval_len == 0) {
    if (GetLastError() == ERROR_ENVVAR_NOT_FOUND) {
      return std::nullopt;
    }
    return std::string{};
  }

  std::wstring wval(static_cast<size_t>(wval_len), L'\0');
  DWORD written = GetEnvironmentVariableW(wname.c_str(), wval.data(), wval_len);
  while (written >= wval_len) {
    wval_len = written + 1;
    wval.resize(static_cast<size_t>(wval_len));
    written = GetEnvironmentVariableW(wname.c_str(), wval.data(), wval_len);
  }
  if (written == 0) {
    if (GetLastError() == ERROR_ENVVAR_NOT_FOUND) {
      return std::nullopt;
    }
    return std::string{};
  }
  wval.resize(static_cast<size_t>(written));

  const int utf8_len = WideCharToMultiByte(CP_UTF8, 0, wval.data(), static_cast<int>(wval.size()),
                                           nullptr, 0, nullptr, nullptr);
  if (utf8_len <= 0) {
    return std::string{};
  }
  std::string result(static_cast<size_t>(utf8_len), '\0');
  WideCharToMultiByte(CP_UTF8, 0, wval.data(), static_cast<int>(wval.size()), result.data(), utf8_len,
                      nullptr, nullptr);
  return result;
#else
  const char *ptr = std::getenv(name);
  if (ptr == nullptr) {
    return std::nullopt;
  }
  return std::string(ptr);
#endif
}

int PlatformUtils::setenv(const char *name, const char *value, int overwrite)
{
#if defined(_WIN32)
  if ((overwrite == 0) && PlatformUtils::getenv(name).has_value()) {
    return 0;
  }

  char buf[4096];
  snprintf(buf, sizeof(buf), "%s=%s", name, value);
  return _putenv(buf);
#else
  return ::setenv(name, value, overwrite);
#endif
}

std::string PlatformUtils::toMemorySizeString(uint64_t bytes, int digits)
{
  static const char *units[] = {"B", "kB", "MB", "GB", "TB", nullptr};

  int idx = 0;
  double val = bytes;
  while (true) {
    if (val < 1024.0) {
      break;
    }
    if (units[idx + 1] == nullptr) {
      break;
    }
    idx++;
    val /= 1024.0;
  }

  boost::format fmt("%f %s");
  fmt % boost::io::group(std::setprecision(digits), val) % units[idx];
  return fmt.str();
}
