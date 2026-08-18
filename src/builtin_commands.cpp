#include "builtin_commands.h"

#include <algorithm>
#include <cctype>

#include <absl/strings/ascii.h>

namespace cmaked {
const std::vector<BuiltinCommand> &builtin_commands() {
  static const std::vector<BuiltinCommand> commands = {
    { "add_executable",
     "add_executable(<name> [WIN32] [MACOSX_BUNDLE] <sources>...)","Adds an executable target to the current project."              },
    {    "add_library",   "add_library(<name> [STATIC|SHARED|MODULE] <sources>...)",
     "Adds a library target to the current project."              },
    {   "find_package",          "find_package(<PackageName> [version] [REQUIRED])",
     "Finds and loads settings for an external package."          },
    {        "include", "include(<file|module> [OPTIONAL] [RESULT_VARIABLE <var>])",
     "Loads and runs CMake code from the given file or module."   },
    {        "project",                     "project(<name> [LANGUAGES <lang>...])",
     "Sets the project name and optionally the enabled languages." },
    {            "set",                 "set(<variable> <value>... [PARENT_SCOPE])",
     "Sets a normal, cache, or environment variable."             },
  };
  return commands;
}

std::optional<BuiltinCommand> find_builtin_command(const std::string &name) {
  const std::string lowered = absl::AsciiStrToLower(name);
  const auto &commands = builtin_commands();
  const auto it = std::find_if(commands.begin(), commands.end(),
                               [&](const BuiltinCommand &command) {
                                 return command.name == lowered;
                               });
  if (it == commands.end())
    return std::nullopt;
  return *it;
}
}  // namespace cmaked
