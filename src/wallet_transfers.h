#pragma once

#include "../lib/e_wallet_sdk.h"
#include <string>

namespace wallet_transfers {

/**
 * @brief Proposes a native LEZ asset transfer (supports transparent/shielded
 * accounts and .lez names).
 *
 * @param engine Pointer to the active SdkEngine instance.
 * @param session_id Authorized dApp session ID holding 'propose' access.
 * @param from_account Source account ID.
 * @param to_account_or_name Recipient account ID or registered .lez name.
 * @param amount_str Amount to transfer as string.
 * @return JSON containing request_id or error details.
 */
std::string propose_native_transfer(FfiSdkEngine *engine,
                                    const std::string &session_id,
                                    const std::string &from_account,
                                    const std::string &to_account_or_name,
                                    const std::string &amount_str);

/**
 * @brief Proposes a fungible token program asset transfer.
 *
 * @param engine Pointer to the active SdkEngine instance.
 * @param session_id Authorized dApp session ID.
 * @param from_holding Source token holding ID.
 * @param to_holding Destination token holding ID.
 * @param definition_id Token definition / mint ID.
 * @param amount_str Amount to transfer as string.
 * @return JSON containing request_id or error details.
 */
std::string propose_token_transfer(FfiSdkEngine *engine,
                                   const std::string &session_id,
                                   const std::string &from_holding,
                                   const std::string &to_holding,
                                   const std::string &definition_id,
                                   const std::string &amount_str);

/**
 * @brief Queries the execution / approval status of a proposed transfer
 * request.
 *
 * @param engine Pointer to the active SdkEngine instance.
 * @param request_id Unique request ID.
 * @return JSON containing request status ('pending', 'approved', 'rejected',
 * etc.).
 */
std::string get_request_status(FfiSdkEngine *engine,
                               const std::string &request_id);

/**
 * @brief Cancels a pending request prior to user approval.
 *
 * @param engine Pointer to the active SdkEngine instance.
 * @param request_id Unique request ID to cancel.
 * @return JSON indicating cancellation success or error.
 */
std::string cancel_request(FfiSdkEngine *engine, const std::string &request_id);

/**
 * @brief Lists tracked token holdings accessible to the session.
 */
std::string list_token_holdings(FfiSdkEngine *engine,
                                const std::string &session_id);

/**
 * @brief Privileged Owner API: Lists all tracked token holdings in the wallet.
 */
std::string list_all_token_holdings(FfiSdkEngine *engine);

/**
 * @brief Privileged Owner API: Registers or updates a tracked token holding.
 */
std::string register_token_holding(FfiSdkEngine *engine,
                                   const std::string &holding_id,
                                   const std::string &definition_id,
                                   const std::string &symbol,
                                   const std::string &name, bool is_shielded);

/**
 * @brief Starts EmPoWer PoW mining on the connected L1 node
 * (`PUT /pow/mining/start`, `PUT /pow/auto-claim/start`).
 */
std::string start_pow_mining(FfiSdkEngine *engine, uint32_t threads);

/**
 * @brief Stops EmPoWer PoW mining on the connected L1 node (`PUT
 * /pow/mining/stop`).
 */
std::string stop_pow_mining(FfiSdkEngine *engine);

/**
 * @brief Queries live L1 EmPoWer PoW mining status and spendable L1 balance
 * (`GET /pow/status`, `GET /pow/rewards/claimable`, `GET /wallet/{pk}/balance`).
 */
std::string get_pow_status(FfiSdkEngine *engine);

/**
 * @brief Executes an authentic L1 ➝ LEZ `channelDeposit` for a transparent
 * `Public` account (`POST /channel/deposit`).
 */
std::string channel_deposit(FfiSdkEngine *engine, const std::string &account_id,
                            const std::string &amount_str);

/**
 * @brief Queries deterministic settlement status of an L1 ➝ LEZ
 * `channelDeposit` transaction.
 */
std::string get_bridge_deposit_status(FfiSdkEngine *engine,
                                      const std::string &tx_hash,
                                      const std::string &deposit_op_id);

/**
 * @brief Queries on-chain status of a transaction by hash.
 */
std::string get_transaction_status(FfiSdkEngine *engine,
                                   const std::string &tx_hash);

} // namespace wallet_transfers
