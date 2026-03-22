#include "json_rpc_connection.h"

#include <cstdlib>
#include <string>

#include <absl/status/status.h>
#include <absl/strings/match.h>
#include <absl/strings/str_cat.h>

namespace cmaked {

JsonRpcConnection::JsonRpcConnection(std::istream &input, std::ostream &output)
    : input_(input), output_(output) { }

absl::StatusOr<std::optional<nlohmann::json>>
JsonRpcConnection::read_message() {
  std::string line;
  int content_length = -1;

  while (std::getline(input_, line)) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    if (line.empty()) {
      break;
    }
    if (absl::StartsWith(line, "Content-Length:")) {
      const std::string number =
          line.substr(std::string("Content-Length:").size());
      content_length = std::atoi(number.c_str());
    }
  }

  if (!input_.good() && content_length < 0) {
    return std::optional<nlohmann::json>();
  }
  if (content_length < 0) {
    return absl::InvalidArgumentError("missing Content-Length header");
  }

  std::string payload(static_cast<std::size_t>(content_length), '\0');
  input_.read(payload.data(), content_length);
  if (input_.gcount() != content_length) {
    return absl::DataLossError("incomplete JSON-RPC payload");
  }

  try {
    return std::optional<nlohmann::json>(nlohmann::json::parse(payload));
  } catch (const nlohmann::json::parse_error &error) {
    return absl::InvalidArgumentError(
        absl::StrCat("invalid JSON payload: ", error.what()));
  }
}

absl::Status JsonRpcConnection::write_message(const nlohmann::json &message) {
  const std::string payload = message.dump();
  output_ << "Content-Length: " << payload.size() << "\r\n\r\n" << payload;
  output_.flush();
  if (!output_.good()) {
    return absl::InternalError("failed to write JSON-RPC response");
  }
  return absl::OkStatus();
}

}  // namespace cmaked
