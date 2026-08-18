#ifndef CMAKED_CMAKE_DOCUMENT_H_
#define CMAKED_CMAKE_DOCUMENT_H_

#include <string>
#include <string_view>
#include <vector>

#include <absl/status/statusor.h>

#include "lsp_types.h"

namespace cmaked {
struct TextChange {
  bool has_range = false;
  Range range;
  std::string text;
};

class CMakeDocument {
public:
  CMakeDocument() = default;
  explicit CMakeDocument(std::string_view uri);

  void set_text(std::string_view text);
  absl::StatusOr<std::string> apply_change(const TextChange &change) const;
  void update_text(std::string_view text);

  const std::string &uri() const;
  const std::string &text() const;

  AnalysisResult analyze() const;
  std::vector<CompletionItem> completions() const;
  std::optional<HoverResult> hover(const Position &position) const;

private:
  std::size_t offset_for_position(const Position &position) const;
  std::vector<std::size_t> compute_line_offsets() const;
  std::string word_at_position(const Position &position) const;

  std::string uri_;
  std::string text_;
  std::vector<std::size_t> line_offsets_;
};
}  // namespace cmaked

#endif /* CMAKED_CMAKE_DOCUMENT_H_ */
