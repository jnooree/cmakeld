#include "config.h"

#include <filesystem>
#include <fstream>

#include <gtest/gtest.h>

namespace cmaked {
namespace {

TEST(ConfigTest, ParsesJsonWithComments) {
  const std::filesystem::path path = std::filesystem::temp_directory_path()
                                     / "cmake-language-server-config.jsonc";
  std::ofstream output(path);
  output << R"json({
    // comment
    "cmake_path": "/usr/bin/cmake",
    "enable_hover": false,
    "build_directories": ["build", "out"]
  })json";
  output.close();

  const auto config = load_config(path);

  ASSERT_TRUE(config.ok());
  ASSERT_TRUE(config->cmake_path.has_value());
  EXPECT_EQ(*config->cmake_path, "/usr/bin/cmake");
  EXPECT_FALSE(config->enable_hover);
  ASSERT_EQ(config->build_directories.size(), 2);
  EXPECT_EQ(config->build_directories[0], "build");
  std::filesystem::remove(path);
}

TEST(ConfigTest, MissingFileUsesDefaults) {
  const auto config = load_config("/nonexistent/path/to/config.jsonc");

  ASSERT_TRUE(config.ok());
  EXPECT_TRUE(config->enable_diagnostics);
  EXPECT_TRUE(config->enable_hover);
  EXPECT_TRUE(config->enable_completion);
}

}  // namespace
}  // namespace cmaked
