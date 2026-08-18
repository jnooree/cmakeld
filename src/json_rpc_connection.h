#ifndef CMAKED_JSON_RPC_CONNECTION_H_
#define CMAKED_JSON_RPC_CONNECTION_H_

#include <istream>
#include <ostream>
#include <string_view>

#include <absl/base/nullability.h>
#include <absl/status/statusor.h>
#include <nlohmann/json.hpp>

namespace cmaked {
namespace internal {
constexpr std::string_view kJsonRpcVersion = "2.0";
}
class JsonRpcConnection {
public:
  JsonRpcConnection(std::istream &input, std::ostream &output);

  absl::StatusOr<nlohmann::json> read_message();
  absl::Status write_message(const nlohmann::json &message);

private:
  std::istream &inp() { return *input_; }
  std::ostream &out() { return *output_; }

  std::istream *absl_nonnull input_;
  std::ostream *absl_nonnull output_;
};
}  // namespace cmaked

#endif /* CMAKED_JSON_RPC_CONNECTION_H_ */
