#include "cmake_document.h"

#include <algorithm>
#include <cctype>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <absl/status/status.h>
#include <absl/strings/str_cat.h>

#include "builtin_commands.h"

namespace cmaked {
namespace {

bool is_word_character(char value) {
  const unsigned char c = static_cast<unsigned char>(value);
  return std::isalnum(c) != 0 || c == '_';
}

std::string ascii_lower(std::string text) {
  std::transform(text.begin(), text.end(), text.begin(),
                 [](unsigned char value) {
                   return static_cast<char>(std::tolower(value));
                 });
  return text;
}

Position offset_to_position(const std::vector<std::size_t> &line_offsets,
                            std::size_t offset) {
  if (line_offsets.empty()) {
    return Position {};
  }
  const auto it =
      std::upper_bound(line_offsets.begin(), line_offsets.end(), offset);
  const std::size_t line_index =
      it == line_offsets.begin()
          ? 0
          : static_cast<std::size_t>((it - line_offsets.begin()) - 1);
  const std::size_t line_start = line_offsets[line_index];
  return Position { static_cast<int>(line_index),
                    static_cast<int>(offset - line_start) };
}

bool is_line_comment_start(const std::string &text, std::size_t offset,
                           bool in_string) {
  return !in_string && text[offset] == '#';
}

}  // namespace

CMakeDocument::CMakeDocument(std::string uri): uri_(std::move(uri)) {
  line_offsets_ = compute_line_offsets();
}

void CMakeDocument::set_text(std::string text) {
  text_ = std::move(text);
  line_offsets_ = compute_line_offsets();
}

absl::StatusOr<std::string>
CMakeDocument::apply_change(const TextChange &change) const {
  if (!change.has_range) {
    return change.text;
  }

  const std::size_t start = offset_for_position(change.range.start);
  const std::size_t end = offset_for_position(change.range.end);
  if (start > text_.size() || end > text_.size() || start > end) {
    return absl::InvalidArgumentError("invalid text change range");
  }

  std::string updated = text_;
  updated.replace(start, end - start, change.text);
  return updated;
}

void CMakeDocument::update_text(std::string text) {
  text_ = std::move(text);
  line_offsets_ = compute_line_offsets();
}

const std::string &CMakeDocument::uri() const {
  return uri_;
}

const std::string &CMakeDocument::text() const {
  return text_;
}

AnalysisResult CMakeDocument::analyze() const {
  AnalysisResult result;
  int paren_depth = 0;
  bool in_string = false;
  char string_delimiter = '\0';

  for (std::size_t offset = 0; offset < text_.size(); ++offset) {
    const char value = text_[offset];

    if (is_line_comment_start(text_, offset, in_string)) {
      while (offset < text_.size() && text_[offset] != '\n') {
        ++offset;
      }
      continue;
    }

    if ((value == '"' || value == '\'')
        && (offset == 0 || text_[offset - 1] != '\\')) {
      if (!in_string) {
        in_string = true;
        string_delimiter = value;
      } else if (string_delimiter == value) {
        in_string = false;
        string_delimiter = '\0';
      }
      continue;
    }

    if (in_string) {
      continue;
    }

    if (value == '(') {
      ++paren_depth;
    } else if (value == ')') {
      --paren_depth;
      if (paren_depth < 0) {
        const Position position = offset_to_position(line_offsets_, offset);
        result.diagnostics.push_back(Diagnostic {
            Range { position,
                   Position { position.line, position.character + 1 } },
            "unmatched closing parenthesis",
            1,
        });
        paren_depth = 0;
      }
    }
  }

  if (paren_depth != 0) {
    const Position position =
        offset_to_position(line_offsets_, text_.empty() ? 0 : text_.size() - 1);
    result.diagnostics.push_back(Diagnostic {
        Range { position, position },
        "unbalanced parentheses",
        1,
    });
  }

  std::size_t line_start = 0;
  for (std::size_t line = 0; line_start <= text_.size(); ++line) {
    const std::size_t line_end = text_.find('\n', line_start);
    const std::string_view line_view =
        line_end == std::string::npos
            ? std::string_view(text_).substr(line_start)
            : std::string_view(text_).substr(line_start, line_end - line_start);

    std::size_t index = 0;
    while (index < line_view.size()
           && std::isspace(static_cast<unsigned char>(line_view[index])) != 0) {
      ++index;
    }
    const std::size_t name_start = index;
    while (index < line_view.size() && is_word_character(line_view[index])) {
      ++index;
    }
    const std::size_t name_end = index;
    while (index < line_view.size()
           && std::isspace(static_cast<unsigned char>(line_view[index])) != 0) {
      ++index;
    }

    if (name_start < name_end && index < line_view.size()
        && line_view[index] == '(') {
      const Position start { static_cast<int>(line),
                             static_cast<int>(name_start) };
      const Position end { static_cast<int>(line), static_cast<int>(name_end) };
      result.symbols.push_back(DocumentSymbol {
          std::string(line_view.substr(name_start, name_end - name_start)),
          12,
          Range { start, end },
          Range { start, end },
      });
    }

    if (line_end == std::string::npos) {
      break;
    }
    line_start = line_end + 1;
  }

  return result;
}

std::vector<CompletionItem> CMakeDocument::completions() const {
  std::vector<CompletionItem> items;
  items.reserve(builtin_commands().size());
  for (const BuiltinCommand &command: builtin_commands()) {
    items.push_back(CompletionItem { command.name, 3, command.signature,
                                     command.documentation });
  }
  return items;
}

std::optional<HoverResult>
CMakeDocument::hover(const Position &position) const {
  const std::string word = ascii_lower(word_at_position(position));
  if (word.empty()) {
    return std::nullopt;
  }

  const std::optional<BuiltinCommand> command = find_builtin_command(word);
  if (!command.has_value()) {
    return std::nullopt;
  }

  const std::size_t start_offset = offset_for_position(position);
  std::size_t left = start_offset;
  while (left > 0 && is_word_character(text_[left - 1])) {
    --left;
  }
  std::size_t right = start_offset;
  while (right < text_.size() && is_word_character(text_[right])) {
    ++right;
  }

  return HoverResult {
    Range { offset_to_position(line_offsets_, left),
           offset_to_position(line_offsets_, right) },
    absl::StrCat("```cmake\n", command->signature, "\n```\n\n",
                 command->documentation),
  };
}

std::size_t CMakeDocument::offset_for_position(const Position &position) const {
  if (line_offsets_.empty()) {
    return 0;
  }
  if (position.line <= 0) {
    return static_cast<std::size_t>(std::max(position.character, 0));
  }

  const std::size_t line_index = std::min<std::size_t>(
      static_cast<std::size_t>(position.line), line_offsets_.size() - 1);
  const std::size_t line_start = line_offsets_[line_index];
  const std::size_t offset =
      line_start + static_cast<std::size_t>(std::max(position.character, 0));
  return std::min(offset, text_.size());
}

std::vector<std::size_t> CMakeDocument::compute_line_offsets() const {
  std::vector<std::size_t> offsets = { 0 };
  for (std::size_t index = 0; index < text_.size(); ++index) {
    if (text_[index] == '\n') {
      offsets.push_back(index + 1);
    }
  }
  return offsets;
}

std::string CMakeDocument::word_at_position(const Position &position) const {
  if (text_.empty()) {
    return std::string();
  }

  std::size_t offset = offset_for_position(position);
  if (offset >= text_.size() && offset > 0) {
    --offset;
  }
  if (!is_word_character(text_[offset])) {
    if (offset > 0 && is_word_character(text_[offset - 1])) {
      --offset;
    } else {
      return std::string();
    }
  }

  std::size_t start = offset;
  while (start > 0 && is_word_character(text_[start - 1])) {
    --start;
  }
  std::size_t end = offset;
  while (end < text_.size() && is_word_character(text_[end])) {
    ++end;
  }
  return text_.substr(start, end - start);
}

}  // namespace cmaked
