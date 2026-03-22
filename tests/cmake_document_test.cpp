#include "cmake_document.h"

#include <gtest/gtest.h>

namespace cmaked {
namespace {

TEST(CMakeDocumentTest, ReportsUnbalancedParentheses) {
  CMakeDocument document("file:///CMakeLists.txt");
  document.set_text("project(example\n");

  const AnalysisResult result = document.analyze();

  ASSERT_EQ(result.diagnostics.size(), 1);
  EXPECT_EQ(result.diagnostics[0].message, "unbalanced parentheses");
}

TEST(CMakeDocumentTest, ExtractsCommandSymbols) {
  CMakeDocument document("file:///CMakeLists.txt");
  document.set_text("project(example)\nadd_library(foo foo.cpp)\n");

  const AnalysisResult result = document.analyze();

  ASSERT_EQ(result.symbols.size(), 2);
  EXPECT_EQ(result.symbols[0].name, "project");
  EXPECT_EQ(result.symbols[1].name, "add_library");
}

TEST(CMakeDocumentTest, ReturnsHoverForBuiltinCommand) {
  CMakeDocument document("file:///CMakeLists.txt");
  document.set_text("project(example)\n");

  const auto hover = document.hover(Position { 0, 2 });

  ASSERT_TRUE(hover.has_value());
  EXPECT_NE(hover->markdown.find("project(<name>"), std::string::npos);
}

TEST(CMakeDocumentTest, AppliesRangeEdits) {
  CMakeDocument document("file:///CMakeLists.txt");
  document.set_text("project(foo)\n");

  TextChange change;
  change.has_range = true;
  change.range = Range {
    Position { 0,  8 },
     Position { 0, 11 }
  };
  change.text = "bar";

  const auto updated = document.apply_change(change);

  ASSERT_TRUE(updated.ok());
  EXPECT_EQ(*updated, "project(bar)\n");
}

}  // namespace
}  // namespace cmaked
