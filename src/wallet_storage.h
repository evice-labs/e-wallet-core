#pragma once

#include "../lib/e_wallet_sdk.h"
#include <string>

namespace wallet_storage {

/**
 * @brief Reads persisted NFT media privacy settings, Logos Storage endpoint,
 * and payload size limits.
 */
std::string get_media_privacy_policy(FfiSdkEngine *engine);

/**
 * @brief Updates and persists centralized media fetching policies and
 * optional Logos Storage REST API URL override.
 */
std::string set_media_privacy_policy(FfiSdkEngine *engine,
                                     bool centralized_enabled,
                                     bool allow_for_private,
                                     const std::string &logos_storage_url);

/**
 * @brief Resolves NFT metadata JSON and primary artwork under active privacy
 * rules. Returns `"requires_storage_module"` with CID + staging path when
 * decentralized media should be fetched via Basecamp's `storage_module`.
 */
std::string resolve_nft_metadata(FfiSdkEngine *engine, const std::string &uri,
                                 const std::string &standard,
                                 bool is_private_account);

/**
 * @brief Uploads a local NFT metadata or artwork file to Logos Storage
 * (enforcing documented 16 MiB limit).
 */
std::string upload_nft_media(FfiSdkEngine *engine, const std::string &file_path,
                             const std::string &mime_type, bool advertise);

/**
 * @brief Prepares an isolated staging file path inside the wallet cache
 * directory for `storage_module.downloadToUrl`.
 */
std::string prepare_media_staging_path(FfiSdkEngine *engine,
                                       const std::string &uri,
                                       const std::string &media_kind);

/**
 * @brief Validates, parses (if metadata), and moves a `storage_module`-staged
 * file into the wallet's isolated media cache.
 */
std::string ingest_nft_media_file(FfiSdkEngine *engine, const std::string &uri,
                                  const std::string &media_kind,
                                  const std::string &staged_file_path,
                                  const std::string &mime_type,
                                  const std::string &standard,
                                  bool is_private_account);

} // namespace wallet_storage
