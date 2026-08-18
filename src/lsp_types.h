#ifndef CMAKED_LSP_TYPES_H_
#define CMAKED_LSP_TYPES_H_

#include <cstdint>
#include <string>
#include <vector>

namespace cmaked {
struct Position {
  int32_t line = 0;
  int32_t character = 0;
};

struct Range {
  Position start;
  Position end;
};

struct Diagnostic {
  Range range;
  std::string message;
  int32_t severity = 1;
};

struct DocumentSymbol {
  std::string name;
  int32_t kind = 12;
  Range range;
  Range selection_range;
};

struct CompletionItem {
  std::string label;
  int32_t kind = 3;
  std::string detail;
  std::string documentation;
};

struct HoverResult {
  Range range;
  std::string markdown;
};

struct AnalysisResult {
  std::vector<Diagnostic> diagnostics;
  std::vector<DocumentSymbol> symbols;
};

struct BuiltinCommand {
  std::string name;
  std::string signature;
  std::string documentation;
};
}  // namespace cmaked

#endif /* CMAKED_LSP_TYPES_H_ */
