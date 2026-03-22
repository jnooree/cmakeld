#ifndef CMAKED_CONFIG_H_
#define CMAKED_CONFIG_H_

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include <absl/status/statusor.h>

namespace cmaked {

struct ServerConfig {
  std::optional<std::string> cmake_path;
  std::vector<std::string> build_directories;
  bool enable_diagnostics = true;
  bool enable_hover = true;
  bool enable_completion = true;
};

absl::StatusOr<ServerConfig> load_config(const std::filesystem::path &path);

}  // namespace cmaked

#endif /* CMAKED_CONFIG_H_ */
