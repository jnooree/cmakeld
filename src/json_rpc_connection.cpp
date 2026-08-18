#include "json_rpc_connection.h"

#include <cstdlib>
#include <string>
#include <string_view>

#include <absl/status/status.h>
#include <absl/strings/match.h>
#include <absl/strings/numbers.h>
#include <absl/strings/str_cat.h>
#include <absl/strings/strip.h>

namespace cmaked {
JsonRpcConnection::JsonRpcConnection(std::istream &input, std::ostream &output)
    : input_(&input), output_(&output) { }

absl::StatusOr<nlohmann::json> JsonRpcConnection::read_message() {
  if (!inp())
    return absl::InternalError("failed to read JSON-RPC message");

  std::string line;
  int content_length = -1;

  while (std::getline(inp(), line)) {
    if (!line.empty() && line.back() == '\r')
      line.pop_back();

    if (line.empty())
      break;

    std::string_view lv(line);
    if (absl::ConsumePrefix(&lv, "Content-Length:")
        && !absl::SimpleAtoi(lv, &content_length)) {
      return absl::InvalidArgumentError(
          absl::StrCat("invalid Content-Length header: ", line));
    }
  }

  if (content_length < 0)
    return absl::InvalidArgumentError("missing Content-Length header");

  std::string payload(static_cast<std::size_t>(content_length) + 1, '\0');
  inp().read(payload.data(), content_length);
  if (inp().gcount() != content_length)
    return absl::DataLossError("incomplete JSON-RPC payload");

  try {
    return nlohmann::json::parse(payload);
  } catch (const nlohmann::json::parse_error &error) {
    return absl::InvalidArgumentError(
        absl::StrCat("invalid JSON payload: ", error.what()));
  }
}

absl::Status JsonRpcConnection::write_message(const nlohmann::json &message) {
  const std::string payload = message.dump();
  out() << "Content-Length: " << payload.size() << "\r\n\r\n" << payload;
  out().flush();
  if (!out())
    return absl::InternalError("failed to write JSON-RPC response");
  return absl::OkStatus();
}
}  // namespace cmaked
