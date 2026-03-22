#ifndef CMAKED_BUILTIN_COMMANDS_H_
#define CMAKED_BUILTIN_COMMANDS_H_

#include <optional>
#include <string>
#include <vector>

#include "lsp_types.h"

namespace cmaked {
const std::vector<BuiltinCommand> &builtin_commands();
std::optional<BuiltinCommand> find_builtin_command(const std::string &name);
}  // namespace cmaked

#endif /* CMAKED_BUILTIN_COMMANDS_H_ */
