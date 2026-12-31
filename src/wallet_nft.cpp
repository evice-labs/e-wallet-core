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

std::string get_nft_membership_public_key(FfiSdkEngine *engine,
                                          const std::string &collection_id,
                                          const std::string &nft_program_id) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (collection_id.empty()) {
    return wallet_helpers::make_error_json("Collection ID cannot be empty");
  }

  const char *prog_ptr =
      nft_program_id.empty() ? nullptr : nft_program_id.c_str();
  char *raw = e_wallet_get_nft_membership_public_key(
      engine, collection_id.c_str(), prog_ptr);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string generate_nft_membership_proof(FfiSdkEngine *engine,
                                          const std::string &collection_id,
                                          const std::string &context,
                                          uint64_t validity_blocks,
                                          const std::string &options_json) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (collection_id.empty()) {
    return wallet_helpers::make_error_json("Collection ID cannot be empty");
  }
  if (context.empty()) {
    return wallet_helpers::make_error_json("Gating context cannot be empty");
  }

  const char *opts_ptr = options_json.empty() ? nullptr : options_json.c_str();
  char *raw = e_wallet_generate_nft_membership_proof(
      engine, collection_id.c_str(), context.c_str(), validity_blocks,
      opts_ptr);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string verify_nft_membership_proof(FfiSdkEngine *engine,
                                        const std::string &proof_payload,
                                        const std::string &expected_collection_id,
                                        const std::string &expected_context,
                                        const std::string &options_json) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (proof_payload.empty()) {
    return wallet_helpers::make_error_json("Proof payload cannot be empty");
  }
  if (expected_collection_id.empty()) {
    return wallet_helpers::make_error_json(
        "Expected collection ID cannot be empty");
  }
  if (expected_context.empty()) {
    return wallet_helpers::make_error_json("Expected context cannot be empty");
  }

  const char *opts_ptr = options_json.empty() ? nullptr : options_json.c_str();
  char *raw = e_wallet_verify_nft_membership_proof(
      engine, proof_payload.c_str(), expected_collection_id.c_str(),
      expected_context.c_str(), opts_ptr);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string dapp_list_nfts(FfiSdkEngine *engine, const std::string &session_id,
                           const std::string &account_id, bool include_empty) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (session_id.empty()) {
    return wallet_helpers::make_error_json("Session ID cannot be empty");
  }
  if (account_id.empty()) {
    return wallet_helpers::make_error_json("Account ID cannot be empty");
  }

  char *raw = e_wallet_dapp_list_nfts(engine, session_id.c_str(),
                                      account_id.c_str(), include_empty);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string dapp_list_nft_collections(FfiSdkEngine *engine,
                                      const std::string &session_id,
                                      const std::string &account_id) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (session_id.empty()) {
    return wallet_helpers::make_error_json("Session ID cannot be empty");
  }
  if (account_id.empty()) {
    return wallet_helpers::make_error_json("Account ID cannot be empty");
  }

  char *raw = e_wallet_dapp_list_nft_collections(engine, session_id.c_str(),
                                                 account_id.c_str());
  return wallet_helpers::consume_ffi_string(raw);
}

std::string dapp_request_membership_proof(FfiSdkEngine *engine,
                                          const std::string &session_id,
                                          const std::string &collection_id,
                                          const std::string &context,
                                          uint64_t validity_blocks,
                                          const std::string &options_json) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (session_id.empty()) {
    return wallet_helpers::make_error_json("Session ID cannot be empty");
  }
  if (collection_id.empty()) {
    return wallet_helpers::make_error_json("Collection ID cannot be empty");
  }
  if (context.empty()) {
    return wallet_helpers::make_error_json("Gating context cannot be empty");
  }

  const char *opts_ptr = options_json.empty() ? nullptr : options_json.c_str();
  char *raw = e_wallet_dapp_request_membership_proof(
      engine, session_id.c_str(), collection_id.c_str(), context.c_str(),
      validity_blocks, opts_ptr);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string get_nft_gate_state(FfiSdkEngine *engine,
                               const std::string &gate_account_id,
                               const std::string &gate_program_id) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (gate_account_id.empty()) {
    return wallet_helpers::make_error_json("Gate account ID cannot be empty");
  }

  const char *prog_ptr =
      gate_program_id.empty() ? nullptr : gate_program_id.c_str();
  char *raw = e_wallet_get_nft_gate_state(engine, gate_account_id.c_str(),
                                          prog_ptr);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string dapp_submit_nft_gate_proof(FfiSdkEngine *engine,
                                       const std::string &session_id,
                                       const std::string &gate_account_id,
                                       const std::string &gate_program_id,
                                       const std::string &expected_context,
                                       const std::string &submission_id,
                                       const std::string &proof_payload) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (session_id.empty()) {
    return wallet_helpers::make_error_json("Session ID cannot be empty");
  }
  if (gate_account_id.empty()) {
    return wallet_helpers::make_error_json("Gate account ID cannot be empty");
  }
  if (expected_context.empty()) {
    return wallet_helpers::make_error_json("Expected context cannot be empty");
  }
  if (submission_id.empty()) {
    return wallet_helpers::make_error_json("Submission ID cannot be empty");
  }
  if (proof_payload.empty()) {
    return wallet_helpers::make_error_json("Proof payload cannot be empty");
  }

  const char *prog_ptr =
      gate_program_id.empty() ? nullptr : gate_program_id.c_str();
  char *raw = e_wallet_dapp_submit_nft_gate_proof(
      engine, session_id.c_str(), gate_account_id.c_str(), prog_ptr,
      expected_context.c_str(), submission_id.c_str(), proof_payload.c_str());
  return wallet_helpers::consume_ffi_string(raw);
}

std::string list_known_mint_collections(FfiSdkEngine *engine) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  char *raw = e_wallet_list_known_mint_collections(engine);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string inspect_mint_collection(FfiSdkEngine *engine,
                                    const std::string &config_or_def_id) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (config_or_def_id.empty()) {
    return wallet_helpers::make_error_json(
        "Collection config or definition ID cannot be empty");
  }
  char *raw =
      e_wallet_inspect_mint_collection(engine, config_or_def_id.c_str());
  return wallet_helpers::consume_ffi_string(raw);
}

std::string get_minted_copy_info(FfiSdkEngine *engine,
                                 const std::string &holding_account_id,
                                 const std::string &definition_id,
                                 const std::string &config_id) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (holding_account_id.empty() || definition_id.empty()) {
    return wallet_helpers::make_error_json(
        "Holding account ID and definition ID cannot be empty");
  }
  const char *cfg_ptr = config_id.empty() ? nullptr : config_id.c_str();
  char *raw = e_wallet_get_minted_copy_info(engine, holding_account_id.c_str(),
                                            definition_id.c_str(), cfg_ptr);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string claim_minted_nft(FfiSdkEngine *engine,
                             const std::string &session_id,
                             const std::string &config_id,
                             const std::string &payer_account_id,
                             const std::string &holding_account_id,
                             const std::string &prompt) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (session_id.empty()) {
    return wallet_helpers::make_error_json("Session ID cannot be empty");
  }
  if (config_id.empty() || payer_account_id.empty()) {
    return wallet_helpers::make_error_json(
        "Collection config ID and payer account ID cannot be empty");
  }
  const char *holding_ptr =
      holding_account_id.empty() ? nullptr : holding_account_id.c_str();
  const char *prompt_ptr = prompt.empty() ? nullptr : prompt.c_str();
  char *raw = e_wallet_propose_claim_minted_nft(
      engine, session_id.c_str(), config_id.c_str(), payer_account_id.c_str(),
      holding_ptr, prompt_ptr);
  return wallet_helpers::consume_ffi_string(raw);
}

} // namespace wallet_nft
