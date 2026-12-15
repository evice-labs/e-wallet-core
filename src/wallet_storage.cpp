#include "wallet_storage.h"
#include "wallet_helpers.h"

namespace wallet_storage {

std::string get_media_privacy_policy(FfiSdkEngine *engine) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }

  char *raw = e_wallet_get_media_privacy_policy(engine);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string set_media_privacy_policy(FfiSdkEngine *engine,
                                     bool centralized_enabled,
                                     bool allow_for_private,
                                     const std::string &logos_storage_url) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }

  const char *url_ptr =
      logos_storage_url.empty() ? nullptr : logos_storage_url.c_str();
  char *raw = e_wallet_set_media_privacy_policy(engine, centralized_enabled,
                                                allow_for_private, url_ptr);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string resolve_nft_metadata(FfiSdkEngine *engine, const std::string &uri,
                                 const std::string &standard,
                                 bool is_private_account) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (uri.empty()) {
    return wallet_helpers::make_error_json("Metadata URI cannot be empty");
  }

  const char *std_ptr = standard.empty() ? nullptr : standard.c_str();
  char *raw = e_wallet_resolve_nft_metadata(engine, uri.c_str(), std_ptr,
                                            is_private_account);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string upload_nft_media(FfiSdkEngine *engine, const std::string &file_path,
                             const std::string &mime_type, bool advertise) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (file_path.empty()) {
    return wallet_helpers::make_error_json("File path cannot be empty");
  }

  const char *mime_ptr = mime_type.empty() ? nullptr : mime_type.c_str();
  char *raw = e_wallet_upload_nft_media(engine, file_path.c_str(), mime_ptr,
                                        advertise);
  return wallet_helpers::consume_ffi_string(raw);
}

std::string prepare_media_staging_path(FfiSdkEngine *engine,
                                       const std::string &uri,
                                       const std::string &media_kind) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (uri.empty() || media_kind.empty()) {
    return wallet_helpers::make_error_json(
        "Media URI and media kind cannot be empty");
  }

  char *raw = e_wallet_prepare_media_staging_path(engine, uri.c_str(),
                                                  media_kind.c_str());
  return wallet_helpers::consume_ffi_string(raw);
}

std::string ingest_nft_media_file(FfiSdkEngine *engine, const std::string &uri,
                                  const std::string &media_kind,
                                  const std::string &staged_file_path,
                                  const std::string &mime_type,
                                  const std::string &standard,
                                  bool is_private_account) {
  if (!engine) {
    return wallet_helpers::make_error_json("Wallet engine is not initialized");
  }
  if (uri.empty() || media_kind.empty() || staged_file_path.empty()) {
    return wallet_helpers::make_error_json(
        "URI, media kind, and staged file path cannot be empty");
  }

  const char *mime_ptr = mime_type.empty() ? nullptr : mime_type.c_str();
  const char *std_ptr = standard.empty() ? nullptr : standard.c_str();
  char *raw = e_wallet_ingest_nft_media_file(
      engine, uri.c_str(), media_kind.c_str(), staged_file_path.c_str(),
      mime_ptr, std_ptr, is_private_account);
  return wallet_helpers::consume_ffi_string(raw);
}

} // namespace wallet_storage
