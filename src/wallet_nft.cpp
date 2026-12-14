#include "wallet_nft.h"
#include "wallet_helpers.h"

namespace wallet_nft {

std::string register_nft_program(FfiSdkEngine *engine,
                                 const std::string &program_id) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (program_id.empty()) {
    return wallet_helpers::make_error_json("NFT program ID cannot be empty");
  }

  char *raw = e_wallet_register_nft_program(engine, program_id.c_str());
  return wallet_helpers::consume_ffi_string(raw);
}

std::string list_nft_programs(FfiSdkEngine *engine) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }

  char *raw = e_wallet_list_nft_programs(engine);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string list_nfts(FfiSdkEngine *engine, const std::string &account_id,
                      bool include_empty) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }

  const char *acc_ptr = account_id.empty() ? nullptr : account_id.c_str();
  char *raw = e_wallet_list_all_nfts(engine, acc_ptr, include_empty);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string list_nft_collections(FfiSdkEngine *engine,
                                 const std::string &account_id) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }

  const char *acc_ptr = account_id.empty() ? nullptr : account_id.c_str();
  char *raw = e_wallet_list_all_nft_collections(engine, acc_ptr);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string get_nft_detail(FfiSdkEngine *engine, const std::string &account_id,
                           const std::string &nft_program_id) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (account_id.empty()) {
    return wallet_helpers::make_error_json("Account ID cannot be empty");
  }

  const char *prog_ptr =
      nft_program_id.empty() ? nullptr : nft_program_id.c_str();
  char *raw = e_wallet_get_nft_detail(engine, account_id.c_str(), prog_ptr);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string transfer_nft(FfiSdkEngine *engine, const std::string &session_id,
                         const std::string &from_account,
                         const std::string &to_account_or_keys,
                         const std::string &nft_program_id,
                         const std::string &definition_id) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (session_id.empty()) {
    return wallet_helpers::make_error_json("Session ID cannot be empty");
  }
  if (from_account.empty() || to_account_or_keys.empty()) {
    return wallet_helpers::make_error_json(
        "Source account and destination cannot be empty");
  }

  const char *prog_ptr =
      nft_program_id.empty() ? nullptr : nft_program_id.c_str();
  const char *def_ptr = definition_id.empty() ? nullptr : definition_id.c_str();
  char *raw = e_wallet_propose_nft_transfer(
      engine, session_id.c_str(), from_account.c_str(),
      to_account_or_keys.c_str(), prog_ptr, def_ptr);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string initialize_nft_holding(FfiSdkEngine *engine,
                                   const std::string &session_id,
                                   const std::string &account_id,
                                   const std::string &definition_id,
                                   const std::string &nft_program_id) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (session_id.empty()) {
    return wallet_helpers::make_error_json("Session ID cannot be empty");
  }
  if (account_id.empty() || definition_id.empty()) {
    return wallet_helpers::make_error_json(
        "Account ID and collection Definition ID cannot be empty");
  }

  const char *prog_ptr =
      nft_program_id.empty() ? nullptr : nft_program_id.c_str();
  char *raw = e_wallet_propose_nft_initialize_holding(
      engine, session_id.c_str(), account_id.c_str(), definition_id.c_str(),
      prog_ptr);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string list_pending_nft_credits(FfiSdkEngine *engine) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }

  char *raw = e_wallet_list_pending_nft_credits(engine);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string claim_pending_nft_credits(FfiSdkEngine *engine) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }

  char *raw = e_wallet_claim_pending_nft_credits(engine);
  return wallet_helpers::consume_ffi_string(raw);
}

} // namespace wallet_nft
