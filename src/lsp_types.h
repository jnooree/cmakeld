#ifndef CMAKED_LSP_TYPES_H_
#define CMAKED_LSP_TYPES_H_

#include <cstddef>
#include <string>
#include <vector>

namespace cmaked {

struct Position {
  int line = 0;
  int character = 0;
};

struct Range {
  Position start;
  Position end;
};

struct Diagnostic {
  Range range;
  std::string message;
  int severity = 1;
};

struct DocumentSymbol {
  std::string name;
  int kind = 12;
  Range range;
  Range selection_range;
};

struct CompletionItem {
  std::string label;
  int kind = 3;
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
