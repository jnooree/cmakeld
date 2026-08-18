#include "config.h"

#include <fstream>
#include <string>
#include <vector>

#include <absl/log/absl_log.h>
#include <absl/status/status.h>
#include <absl/strings/str_cat.h>
#include <nlohmann/json.hpp>

namespace cmaked {
namespace {
template <class T, class U>
void fill_from_json(absl::Status &status, U &out, const nlohmann::json &json,
                    const char *key, const char *exp_tp) {
  if (!status.ok())
    return;

  auto it = json.find(key);
  if (it == json.end())
    return;

  try {
    out = it->template get<T>();
  } catch (const nlohmann::json::type_error &e) {
    status = absl::InvalidArgumentError(absl::StrCat("config error: for key ",
                                                     key, ": expected ", exp_tp,
                                                     ", but: ", e.what()));
  }
}
}  // namespace

absl::StatusOr<ServerConfig> load_config(const std::filesystem::path &path) {
  if (!std::filesystem::exists(path)) {
    ABSL_LOG(WARNING)
        << "Config file not found: " << path.native() << ", using defaults";
    return ServerConfig {};
  }

  std::ifstream input(path);
  if (!input) {
    return absl::NotFoundError(
        absl::StrCat("unable to open config file: ", path.native()));
  }

  nlohmann::json parsed;
  try {
    parsed = nlohmann::json::parse(input, nullptr, true, true);
  } catch (const nlohmann::json::parse_error &error) {
    return absl::InvalidArgumentError(
        absl::StrCat("config parse error: ", error.what()));
  }

  if (!parsed.is_object())
    return absl::InvalidArgumentError("config error: expected JSON object");

  ServerConfig config;
  absl::Status status = absl::OkStatus();
  fill_from_json<std::string>(status, config.cmake_path, parsed, "cmake_path",
                              "string");
  fill_from_json<std::vector<std::string>>(status, config.build_directories,
                                           parsed, "build_directories",
                                           "array of strings");
  fill_from_json<bool>(status, config.enable_diagnostics, parsed,
                       "enable_diagnostics", "boolean");
  fill_from_json<bool>(status, config.enable_hover, parsed, "enable_hover",
                       "boolean");
  fill_from_json<bool>(status, config.enable_completion, parsed,
                       "enable_completion", "boolean");
  if (!status.ok())
    return status;

  return config;
}
}  // namespace cmaked
