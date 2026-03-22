#include "config.h"

#include <fstream>
#include <sstream>
#include <utility>

#include <absl/status/status.h>
#include <absl/strings/str_cat.h>
#include <nlohmann/json.hpp>

namespace cmaked {

absl::StatusOr<ServerConfig> load_config(const std::filesystem::path &path) {
  if (!std::filesystem::exists(path)) {
    return ServerConfig {};
  }

  std::ifstream input(path);
  if (!input.good()) {
    return absl::NotFoundError(
        absl::StrCat("unable to open config file: ", path.string()));
  }

  std::ostringstream buffer;
  buffer << input.rdbuf();

  nlohmann::json parsed;
  try {
    parsed = nlohmann::json::parse(buffer.str(), nullptr, true, true);
  } catch (const nlohmann::json::parse_error &error) {
    return absl::InvalidArgumentError(
        absl::StrCat("config parse error: ", error.what()));
  }

  ServerConfig config;
  if (parsed.contains("cmake_path") && parsed["cmake_path"].is_string()) {
    config.cmake_path = parsed["cmake_path"].get<std::string>();
  }
  if (parsed.contains("build_directories")
      && parsed["build_directories"].is_array()) {
    config.build_directories =
        parsed["build_directories"].get<std::vector<std::string>>();
  }
  if (parsed.contains("enable_diagnostics")
      && parsed["enable_diagnostics"].is_boolean()) {
    config.enable_diagnostics = parsed["enable_diagnostics"].get<bool>();
  }
  if (parsed.contains("enable_hover") && parsed["enable_hover"].is_boolean()) {
    config.enable_hover = parsed["enable_hover"].get<bool>();
  }
  if (parsed.contains("enable_completion")
      && parsed["enable_completion"].is_boolean()) {
    config.enable_completion = parsed["enable_completion"].get<bool>();
  }
  return config;
}

}  // namespace cmaked
