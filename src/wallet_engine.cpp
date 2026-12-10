#include "wallet_engine.h"
#include "wallet_approval.h"
#include "wallet_helpers.h"

namespace wallet_engine {

bool has_wallet(const std::string &data_dir) {
  if (data_dir.empty()) {
    return false;
  }
  return e_wallet_exists(data_dir.c_str());
}

FfiSdkEngine *init_engine(const std::string &data_dir,
                          const std::string &password) {
  if (data_dir.empty()) {
    return nullptr;
  }

  FfiSdkEngine *engine = nullptr;
  if (password.empty()) {
    engine = e_wallet_engine_new(data_dir.c_str());
  } else {
    engine =
        e_wallet_engine_new_with_password(data_dir.c_str(), password.c_str());
  }
  if (engine) {
    wallet_approval::register_default_callback(engine);
  }
  return engine;
}

void destroy_engine(FfiSdkEngine *engine) {
  wallet_approval::clear_pending_approvals();
  if (engine) {
    e_wallet_engine_free(engine);
  }
}

std::string create_wallet(FfiSdkEngine *engine, const std::string &password) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (password.empty()) {
    return wallet_helpers::make_error_json("Password cannot be empty");
  }

  char *raw = e_wallet_create_wallet(engine, password.c_str());
  return wallet_helpers::consume_ffi_string(raw);
}

std::string restore_wallet(FfiSdkEngine *engine, const std::string &mnemonic,
                           const std::string &password) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (mnemonic.empty()) {
    return wallet_helpers::make_error_json("Mnemonic cannot be empty");
  }
  if (password.empty()) {
    return wallet_helpers::make_error_json("Password cannot be empty");
  }

  char *raw =
      e_wallet_restore_wallet(engine, mnemonic.c_str(), password.c_str());
  return wallet_helpers::consume_ffi_string(raw);
}

std::string lock_wallet(FfiSdkEngine *engine) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }

  wallet_approval::clear_pending_approvals();
  char *raw = e_wallet_lock(engine);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string unlock_wallet(FfiSdkEngine *engine, const std::string &password) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (password.empty()) {
    return wallet_helpers::make_error_json("Password cannot be empty");
  }

  char *raw = e_wallet_unlock(engine, password.c_str());
  return wallet_helpers::consume_ffi_string(raw);
}

std::string change_password(FfiSdkEngine *engine,
                            const std::string &old_password,
                            const std::string &new_password) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (old_password.empty()) {
    return wallet_helpers::make_error_json("Current password cannot be empty");
  }
  if (new_password.empty() || new_password.length() < 8) {
    return wallet_helpers::make_error_json(
        "New password must be at least 8 characters");
  }
  if (old_password == new_password) {
    return wallet_helpers::make_error_json(
        "New password must be different from current password");
  }

  char *raw = e_wallet_change_password(engine, old_password.c_str(),
                                       new_password.c_str());
  return wallet_helpers::consume_ffi_string(raw);
}

std::string export_mnemonic(FfiSdkEngine *engine, const std::string &password) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (password.empty()) {
    return wallet_helpers::make_error_json("Password cannot be empty");
  }

  char *raw = e_wallet_export_mnemonic(engine, password.c_str());
  return wallet_helpers::consume_ffi_string(raw);
}

std::string set_seed_backed_up(FfiSdkEngine *engine, bool backed_up) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }

  char *raw = e_wallet_set_seed_backed_up(engine, backed_up);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string get_sdk_info(FfiSdkEngine *engine) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }

  char *raw = e_wallet_sdk_info(engine);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string open_storage_folder(const std::string &data_dir) {
  if (data_dir.empty()) {
    return wallet_helpers::make_error_json("Data directory path is empty");
  }
#if defined(__linux__) || defined(__unix__)
  std::string cmd = "xdg-open "
                    " + data_dir + "
                    " >/dev/null 2>&1 &";
  int ret = std::system(cmd.c_str());
  (void)ret;
  return wallet_helpers::make_ok_json();
#else
  return wallet_helpers::make_error_json("Not supported on this platform");
#endif
}

std::string get_gas_limit(FfiSdkEngine *engine) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }

  uint64_t limit = e_wallet_get_gas_limit(engine);
  nlohmann::json res = {{"ok", true}, {"gas_limit", limit}};
  return res.dump();
}

std::string set_gas_limit(FfiSdkEngine *engine, uint64_t limit) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (limit == 0) {
    return wallet_helpers::make_error_json(
        "Gas limit must be greater than zero");
  }

  char *raw = e_wallet_set_gas_limit(engine, limit);
  return wallet_helpers::consume_ffi_string(raw);
}

} // namespace wallet_engine
