#pragma once

#include "../lib/e_wallet_sdk.h"
#include <string>

namespace wallet_nft {

/**
 * @brief Registers an additional LEZ v0.4 NFT program ID to scan across
 * wallet accounts.
 */
std::string register_nft_program(FfiSdkEngine *engine,
                                 const std::string &program_id);

/**
 * @brief Lists all tracked NFT program IDs (including the canonical LEZ v0.4
 * NFT program).
 */
std::string list_nft_programs(FfiSdkEngine *engine);

/**
 * @brief Lists NFT holdings across all accounts or filtered by `account_id`.
 */
std::string list_nfts(FfiSdkEngine *engine, const std::string &account_id,
                      bool include_empty);

/**
 * @brief Lists NFT holdings grouped by collection (`definition_id`).
 */
std::string list_nft_collections(FfiSdkEngine *engine,
                                 const std::string &account_id);

/**
 * @brief Inspects a specific NFT holding account and resolves collection
 * metadata.
 */
std::string get_nft_detail(FfiSdkEngine *engine, const std::string &account_id,
                           const std::string &nft_program_id);

/**
 * @brief Proposes an NFT transfer (`nft_core::Message::Transfer`).
 */
std::string transfer_nft(FfiSdkEngine *engine, const std::string &session_id,
                         const std::string &from_account,
                         const std::string &to_account_or_keys,
                         const std::string &nft_program_id,
                         const std::string &definition_id);

/**
 * @brief Proposes initializing an account's NFT holding slot
 * (`nft_core::Message::InitializeHolding`).
 */
std::string initialize_nft_holding(FfiSdkEngine *engine,
                                   const std::string &session_id,
                                   const std::string &account_id,
                                   const std::string &definition_id,
                                   const std::string &nft_program_id);

/**
 * @brief Lists pending unclaimed private NFT credits in the publication
 * mailbox.
 */
std::string list_pending_nft_credits(FfiSdkEngine *engine);

/**
 * @brief Claims all pending private NFT credits (`receive_pending_message`).
 */
std::string claim_pending_nft_credits(FfiSdkEngine *engine);

/**
 * @brief Derives the wallet's blinded public collection membership key (`P = x * G`)
 * and monotonic proof epoch.
 */
std::string get_nft_membership_public_key(FfiSdkEngine *engine,
                                          const std::string &collection_id,
                                          const std::string &nft_program_id);

/**
 * @brief Generates a zero-knowledge private NFT collection membership proof (`GK-MultiTag`).
 */
std::string generate_nft_membership_proof(FfiSdkEngine *engine,
                                          const std::string &collection_id,
                                          const std::string &context,
                                          uint64_t validity_blocks,
                                          const std::string &options_json);

/**
 * @brief Verifies a collection membership proof deterministically off-chain or against a gate.
 */
std::string verify_nft_membership_proof(FfiSdkEngine *engine,
                                        const std::string &proof_payload,
                                        const std::string &expected_collection_id,
                                        const std::string &expected_context,
                                        const std::string &options_json);

/**
 * @brief Lists NFT holdings owned by `account_id` for a dApp session with `nft_read`.
 */
std::string dapp_list_nfts(FfiSdkEngine *engine, const std::string &session_id,
                           const std::string &account_id, bool include_empty);

/**
 * @brief Lists NFT collections held by `account_id` for a dApp session with `nft_read`.
 */
std::string dapp_list_nft_collections(FfiSdkEngine *engine,
                                      const std::string &session_id,
                                      const std::string &account_id);

/**
 * @brief Requests a private collection membership proof (`ProofOnly`) through a dApp session.
 */
std::string dapp_request_membership_proof(FfiSdkEngine *engine,
                                          const std::string &session_id,
                                          const std::string &collection_id,
                                          const std::string &context,
                                          uint64_t validity_blocks,
                                          const std::string &options_json);

/**
 * @brief Inspects an initialized on-chain NFT gate actor state without
 * requiring account access.
 */
std::string get_nft_gate_state(FfiSdkEngine *engine,
                               const std::string &gate_account_id,
                               const std::string &gate_program_id);

/**
 * @brief Submits a verified private membership proof to an on-chain NFT gate
 * program (`ProofOnly`).
 */
std::string dapp_submit_nft_gate_proof(FfiSdkEngine *engine,
                                       const std::string &session_id,
                                       const std::string &gate_account_id,
                                       const std::string &gate_program_id,
                                       const std::string &expected_context,
                                       const std::string &submission_id,
                                       const std::string &proof_payload);

/**
 * @brief Lists verified built-in LNS Jef NFT SDK mint-program collections (v1-v5).
 */
std::string list_known_mint_collections(FfiSdkEngine *engine);

/**
 * @brief Inspects and cryptographically verifies an LNS Jef NFT SDK mint collection by
 * config or known definition ID.
 */
std::string inspect_mint_collection(FfiSdkEngine *engine,
                                    const std::string &config_or_def_id);

/**
 * @brief Reads and sanitizes the on-chain mint copy record (edition number,
 * prompt, or game note).
 */
std::string get_minted_copy_info(FfiSdkEngine *engine,
                                 const std::string &holding_account_id,
                                 const std::string &definition_id,
                                 const std::string &config_id);

/**
 * @brief Proposes a public mint-claim transaction via the standard approval
 * prompt. Passing an empty `holding_account_id` auto-creates and persists a
 * fresh Public holding slot.
 */
std::string claim_minted_nft(FfiSdkEngine *engine,
                             const std::string &session_id,
                             const std::string &config_id,
                             const std::string &payer_account_id,
                             const std::string &holding_account_id,
                             const std::string &prompt);

} // namespace wallet_nft
