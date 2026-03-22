#ifndef CMAKED_JSON_RPC_CONNECTION_H_
#define CMAKED_JSON_RPC_CONNECTION_H_

#include <istream>
#include <optional>
#include <ostream>
#include <string>

#include <absl/status/statusor.h>
#include <nlohmann/json.hpp>

namespace cmaked {

class JsonRpcConnection {
public:
  JsonRpcConnection(std::istream &input, std::ostream &output);

  absl::StatusOr<std::optional<nlohmann::json>> read_message();
  absl::Status write_message(const nlohmann::json &message);

private:
  std::istream &input_;
  std::ostream &output_;
};

}  // namespace cmaked

#endif /* CMAKED_JSON_RPC_CONNECTION_H_ */
