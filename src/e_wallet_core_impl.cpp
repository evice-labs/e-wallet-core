#include "e_wallet_core_impl.h"
#include "wallet_accounts.h"
#include "wallet_approval.h"
#include "wallet_contracts.h"
#include "wallet_engine.h"
#include "wallet_helpers.h"
#include "wallet_identity.h"
#include "wallet_names.h"
#include "wallet_nft.h"
#include "wallet_sessions.h"
#include "wallet_storage.h"
#include "wallet_transfers.h"
#include <iostream>

EWalletCoreImpl::EWalletCoreImpl() : m_engine(nullptr), m_initialized(false) {}

EWalletCoreImpl::~EWalletCoreImpl() {
  if (m_engine) {
    wallet_engine::destroy_engine(m_engine);
    m_engine = nullptr;
  }
}

void EWalletCoreImpl::onContextReady() {
  // Context lifecycle hook called when host is ready.
  std::cout << "[e-wallet-core] Module context ready." << std::endl;
}

// DOMAIN 1: ENGINE LIFECYCLE (DELEGATED TO WALLET_ENGINE)

std::string EWalletCoreImpl::hasWallet(const std::string &dataDir) {
  bool exists =
      wallet_engine::has_wallet(dataDir.empty() ? m_dataDir : dataDir);
  nlohmann::json res = {{"ok", true}, {"exists", exists}};
  return res.dump();
}

std::string EWalletCoreImpl::initEngine(const std::string &dataDir,
                                        const std::string &password) {
  FfiSdkEngine *new_engine = wallet_engine::init_engine(dataDir, password);
  if (!new_engine) {
    return wallet_helpers::make_error_json(
        "Failed to initialize wallet engine at path: " + dataDir);
  }

  if (m_engine) {
    wallet_engine::destroy_engine(m_engine);
  }

  m_engine = new_engine;
  m_dataDir = dataDir;
  m_initialized = true;
  nlohmann::json res = {{"ok", true},
                        {"dataDir", dataDir},
                        {"message", "Wallet engine initialized successfully"}};
  return res.dump();
}

std::string EWalletCoreImpl::createWallet(const std::string &password) {
  return wallet_engine::create_wallet(m_engine, password);
}

std::string EWalletCoreImpl::restoreWallet(const std::string &mnemonic,
                                           const std::string &password) {
  return wallet_engine::restore_wallet(m_engine, mnemonic, password);
}

std::string EWalletCoreImpl::lockWallet() {
  return wallet_engine::lock_wallet(m_engine);
}

std::string EWalletCoreImpl::unlockWallet(const std::string &password) {
  return wallet_engine::unlock_wallet(m_engine, password);
}

std::string EWalletCoreImpl::changePassword(const std::string &oldPassword,
                                            const std::string &newPassword) {
  return wallet_engine::change_password(m_engine, oldPassword, newPassword);
}

std::string EWalletCoreImpl::exportMnemonic(const std::string &password) {
  return wallet_engine::export_mnemonic(m_engine, password);
}

std::string EWalletCoreImpl::setSeedBackedUp(bool backedUp) {
  return wallet_engine::set_seed_backed_up(m_engine, backedUp);
}

std::string EWalletCoreImpl::getSdkInfo() {
  return wallet_engine::get_sdk_info(m_engine);
}

std::string EWalletCoreImpl::openStorageFolder(const std::string &dataDir) {
  return wallet_engine::open_storage_folder(dataDir.empty() ? m_dataDir
                                                            : dataDir);
}

std::string EWalletCoreImpl::getGasLimit() {
  return wallet_engine::get_gas_limit(m_engine);
}

std::string EWalletCoreImpl::setGasLimit(const std::string &limitStr) {
  if (limitStr.empty()) {
    return wallet_helpers::make_error_json("Gas limit cannot be empty");
  }
  try {
    uint64_t limit = std::stoull(limitStr);
    return wallet_engine::set_gas_limit(m_engine, limit);
  } catch (const std::exception &e) {
    return wallet_helpers::make_error_json("Invalid gas limit numeric format");
  }
}

bool EWalletCoreImpl::isInitialized() const {
  return m_initialized && (m_engine != nullptr);
}

// DOMAIN 2: MULTI-ACCOUNT MANAGEMENT (DELEGATED TO WALLET_ACCOUNTS)

std::string EWalletCoreImpl::createPublicAccount(const std::string &label) {
  return wallet_accounts::create_public_account(m_engine, label);
}

std::string EWalletCoreImpl::createPrivateAccount(const std::string &label) {
  return wallet_accounts::create_private_account(m_engine, label);
}

std::string EWalletCoreImpl::listAllAccounts() {
  return wallet_accounts::list_all_accounts(m_engine);
}

std::string EWalletCoreImpl::setAccountLabel(const std::string &accountId,
                                             const std::string &label,
                                             bool isPrivate) {
  return wallet_accounts::set_account_label(m_engine, accountId, label,
                                            isPrivate);
}

std::string EWalletCoreImpl::getBalance(const std::string &sessionId,
                                        const std::string &accountId) {
  return wallet_accounts::get_balance(m_engine, sessionId, accountId);
}

std::string EWalletCoreImpl::resolveAccount(const std::string &input) {
  return wallet_accounts::resolve_account(m_engine, input);
}

// DOMAIN 3: ASSET TRANSFERS (DELEGATED TO WALLET_TRANSFERS)

std::string EWalletCoreImpl::proposeNativeTransfer(
    const std::string &sessionId, const std::string &fromAccount,
    const std::string &toAccountOrName, const std::string &amountStr) {
  return wallet_transfers::propose_native_transfer(
      m_engine, sessionId, fromAccount, toAccountOrName, amountStr);
}

std::string EWalletCoreImpl::proposeTokenTransfer(
    const std::string &sessionId, const std::string &fromHolding,
    const std::string &toHolding, const std::string &definitionId,
    const std::string &amountStr) {
  return wallet_transfers::propose_token_transfer(
      m_engine, sessionId, fromHolding, toHolding, definitionId, amountStr);
}

std::string EWalletCoreImpl::getRequestStatus(const std::string &requestId) {
  return wallet_transfers::get_request_status(m_engine, requestId);
}

std::string EWalletCoreImpl::getTransactionStatus(const std::string &txHash) {
  return wallet_transfers::get_transaction_status(m_engine, txHash);
}

std::string EWalletCoreImpl::cancelRequest(const std::string &requestId) {
  wallet_approval::remove_pending_approval(requestId);
  std::string res = wallet_transfers::cancel_request(m_engine, requestId);
  if (m_engine && !requestId.empty()) {
    wallet_approval::submit_approval_decision(m_engine, requestId, 0);
  }
  return res;
}

std::string EWalletCoreImpl::listTokenHoldings(const std::string &sessionId) {
  return wallet_transfers::list_token_holdings(m_engine, sessionId);
}

std::string EWalletCoreImpl::listAllTokenHoldings() {
  return wallet_transfers::list_all_token_holdings(m_engine);
}

std::string EWalletCoreImpl::registerTokenHolding(
    const std::string &holdingId, const std::string &definitionId,
    const std::string &symbol, const std::string &name, bool isShielded) {
  return wallet_transfers::register_token_holding(
      m_engine, holdingId, definitionId, symbol, name, isShielded);
}

// DOMAIN 4: DAPP PROVIDER SDK & SESSIONS (DELEGATED TO WALLET_SESSIONS)

std::string EWalletCoreImpl::connectDApp(const std::string &callerIdentity,
                                         uint64_t apiVersion) {
  return wallet_sessions::connect(m_engine, callerIdentity, apiVersion);
}

std::string EWalletCoreImpl::disconnectDApp(const std::string &sessionId) {
  return wallet_sessions::disconnect(m_engine, sessionId);
}

std::string EWalletCoreImpl::requestAccounts(const std::string &sessionId) {
  return wallet_sessions::request_accounts(m_engine, sessionId);
}

std::string EWalletCoreImpl::listSessionAccounts(const std::string &sessionId) {
  return wallet_sessions::list_accounts(m_engine, sessionId);
}

std::string EWalletCoreImpl::grantAccountAccess(const std::string &sessionId,
                                                const std::string &accountId,
                                                const std::string &grantKind) {
  return wallet_sessions::grant_account(m_engine, sessionId, accountId,
                                        grantKind);
}

std::string
EWalletCoreImpl::grantSessionCapability(const std::string &sessionId,
                                        const std::string &accountId,
                                        const std::string &grantKind) {
  return wallet_sessions::grant_session_capability(m_engine, sessionId,
                                                   accountId, grantKind);
}

std::string
EWalletCoreImpl::revokeSessionGrant(const std::string &sessionId,
                                    const std::string &accountId,
                                    const std::string &grantKind) {
  return wallet_sessions::revoke_session_grant(m_engine, sessionId, accountId,
                                               grantKind);
}

std::string EWalletCoreImpl::listSessions() {
  return wallet_sessions::list_sessions(m_engine);
}

std::string EWalletCoreImpl::revokeSession(const std::string &sessionId) {
  return wallet_sessions::revoke_session(m_engine, sessionId);
}

// DOMAIN 5: INTERACTIVE APPROVALS & EFFECT SIMULATION (DELEGATED TO
// WALLET_APPROVAL)

std::string EWalletCoreImpl::listPendingApprovals() {
  return wallet_approval::list_pending_approvals();
}

std::string EWalletCoreImpl::setApprovalCallback(FfiApprovalCallback callback,
                                                 void *userData) {
  return wallet_approval::set_approval_callback(m_engine, callback, userData);
}

std::string
EWalletCoreImpl::submitApprovalDecision(const std::string &requestId,
                                        int64_t decision) {
  return wallet_approval::submit_approval_decision(m_engine, requestId,
                                                   decision);
}

std::string
EWalletCoreImpl::simulatePromptEffect(const std::string &promptJson) {
  return wallet_approval::simulate_prompt_effect(promptJson);
}

// DOMAIN 6: IDENTITY ACCOUNTABILITY (DELEGATED TO WALLET_IDENTITY)

std::string
EWalletCoreImpl::requestIdentityAccess(const std::string &sessionId,
                                       const std::string &grantKind) {
  return wallet_identity::request_identity_access(m_engine, sessionId,
                                                  grantKind);
}

std::string
EWalletCoreImpl::getIdentityCommitment(const std::string &sessionId) {
  return wallet_identity::get_identity_commitment(m_engine, sessionId);
}

std::string
EWalletCoreImpl::getIdentityCommitmentBytes(const std::string &sessionId) {
  return wallet_identity::get_identity_commitment_bytes(m_engine, sessionId);
}

std::string EWalletCoreImpl::deriveScopedNullifier(const std::string &sessionId,
                                                   const std::string &scopeId) {
  return wallet_identity::derive_scoped_nullifier(m_engine, sessionId, scopeId);
}

std::string
EWalletCoreImpl::signIdentityAttestation(const std::string &sessionId,
                                         const std::string &scopeId,
                                         const std::string &messageHex) {
  return wallet_identity::sign_identity_attestation(m_engine, sessionId,
                                                    scopeId, messageHex);
}

std::string EWalletCoreImpl::prepareIdentityRegistration(
    const std::string &sessionId, const std::string &scopeId,
    const std::string &nodePubkeysJson, uint64_t thresholdK) {
  return wallet_identity::prepare_identity_registration(
      m_engine, sessionId, scopeId, nodePubkeysJson, thresholdK);
}

// DOMAIN 7: HUMAN-READABLE LNS NAMES (DELEGATED TO WALLET_NAMES)

std::string EWalletCoreImpl::resolveName(const std::string &sessionId,
                                         const std::string &name) {
  return wallet_names::resolve_name(m_engine, sessionId, name);
}

// DOMAIN 8: SMART CONTRACT INVOCATIONS (DELEGATED TO WALLET_CONTRACTS)

std::string EWalletCoreImpl::proposeTransaction(
    const std::string &sessionId, const std::string &mentionsJson,
    const std::string &calldataHex, const std::string &description) {
  return wallet_contracts::propose_transaction(
      m_engine, sessionId, mentionsJson, calldataHex, description);
}

std::string EWalletCoreImpl::proposeContractCall(
    const std::string &sessionId, const std::string &programId,
    const std::string &payerId, const std::string &mentionsJson,
    const std::string &calldataHex, const std::string &description) {
  return wallet_contracts::propose_contract_call(m_engine, sessionId, programId,
                                                 payerId, mentionsJson,
                                                 calldataHex, description);
}

std::string EWalletCoreImpl::proposePubTx(
    const std::string &sessionId, const std::string &mentionsJson,
    uint64_t rootIndex, const std::string &payerId,
    const std::string &calldataHex, const std::string &description) {
  return wallet_contracts::propose_pub_tx(
      m_engine, sessionId, mentionsJson, static_cast<uint32_t>(rootIndex),
      payerId, calldataHex, description);
}

// DOMAIN 9: EMPOWER POW MINING & L1 -> LEZ CHANNEL BRIDGE

std::string EWalletCoreImpl::startPowMining(uint64_t threads) {
  uint32_t clamped =
      threads == 0 ? 4 : static_cast<uint32_t>(threads > 16 ? 16 : threads);
  return wallet_transfers::start_pow_mining(m_engine, clamped);
}

std::string EWalletCoreImpl::stopPowMining() {
  return wallet_transfers::stop_pow_mining(m_engine);
}

std::string EWalletCoreImpl::getPowStatus() {
  return wallet_transfers::get_pow_status(m_engine);
}

std::string EWalletCoreImpl::channelDeposit(const std::string &accountId,
                                            const std::string &amountStr) {
  return wallet_transfers::channel_deposit(m_engine, accountId, amountStr);
}

std::string
EWalletCoreImpl::getBridgeDepositStatus(const std::string &txHash,
                                        const std::string &depositOpId) {
  return wallet_transfers::get_bridge_deposit_status(m_engine, txHash,
                                                     depositOpId);
}

// DOMAIN 10: NATIVE LEZ v0.4 NFTS (DELEGATED TO WALLET_NFT)

std::string EWalletCoreImpl::registerNftProgram(const std::string &programId) {
  return wallet_nft::register_nft_program(m_engine, programId);
}

std::string EWalletCoreImpl::listNftPrograms() {
  return wallet_nft::list_nft_programs(m_engine);
}

std::string EWalletCoreImpl::listNfts(const std::string &accountId,
                                      bool includeEmpty) {
  return wallet_nft::list_nfts(m_engine, accountId, includeEmpty);
}

std::string EWalletCoreImpl::listNftCollections(const std::string &accountId) {
  return wallet_nft::list_nft_collections(m_engine, accountId);
}

std::string EWalletCoreImpl::getNftDetail(const std::string &accountId,
                                          const std::string &nftProgramId) {
  return wallet_nft::get_nft_detail(m_engine, accountId, nftProgramId);
}

std::string EWalletCoreImpl::transferNft(const std::string &sessionId,
                                         const std::string &fromAccount,
                                         const std::string &toAccountOrKeys,
                                         const std::string &nftProgramId,
                                         const std::string &definitionId) {
  return wallet_nft::transfer_nft(m_engine, sessionId, fromAccount,
                                  toAccountOrKeys, nftProgramId, definitionId);
}

std::string
EWalletCoreImpl::initializeNftHolding(const std::string &sessionId,
                                      const std::string &accountId,
                                      const std::string &definitionId,
                                      const std::string &nftProgramId) {
  return wallet_nft::initialize_nft_holding(m_engine, sessionId, accountId,
                                            definitionId, nftProgramId);
}

std::string EWalletCoreImpl::listPendingNftCredits() {
  return wallet_nft::list_pending_nft_credits(m_engine);
}

std::string EWalletCoreImpl::claimPendingNftCredits() {
  return wallet_nft::claim_pending_nft_credits(m_engine);
}

std::string
EWalletCoreImpl::getNftMembershipPublicKey(const std::string &collectionId,
                                           const std::string &nftProgramId) {
  return wallet_nft::get_nft_membership_public_key(m_engine, collectionId,
                                                   nftProgramId);
}

std::string EWalletCoreImpl::generateNftMembershipProof(
    const std::string &collectionId, const std::string &context,
    uint64_t validityBlocks, const std::string &optionsJson) {
  return wallet_nft::generate_nft_membership_proof(
      m_engine, collectionId, context, validityBlocks, optionsJson);
}

std::string EWalletCoreImpl::verifyNftMembershipProof(
    const std::string &proofPayload, const std::string &expectedCollectionId,
    const std::string &expectedContext, const std::string &optionsJson) {
  return wallet_nft::verify_nft_membership_proof(
      m_engine, proofPayload, expectedCollectionId, expectedContext,
      optionsJson);
}

std::string EWalletCoreImpl::dappListNfts(const std::string &sessionId,
                                          const std::string &accountId,
                                          bool includeEmpty) {
  return wallet_nft::dapp_list_nfts(m_engine, sessionId, accountId,
                                    includeEmpty);
}

std::string
EWalletCoreImpl::dappListNftCollections(const std::string &sessionId,
                                        const std::string &accountId) {
  return wallet_nft::dapp_list_nft_collections(m_engine, sessionId, accountId);
}

std::string EWalletCoreImpl::dappRequestMembershipProof(
    const std::string &sessionId, const std::string &collectionId,
    const std::string &context, uint64_t validityBlocks,
    const std::string &optionsJson) {
  return wallet_nft::dapp_request_membership_proof(
      m_engine, sessionId, collectionId, context, validityBlocks, optionsJson);
}

std::string EWalletCoreImpl::getNftGateState(const std::string &gateAccountId,
                                             const std::string &gateProgramId) {
  return wallet_nft::get_nft_gate_state(m_engine, gateAccountId, gateProgramId);
}

std::string EWalletCoreImpl::dappSubmitNftGateProof(
    const std::string &sessionId, const std::string &gateAccountId,
    const std::string &gateProgramId, const std::string &expectedContext,
    const std::string &submissionId, const std::string &proofPayload) {
  return wallet_nft::dapp_submit_nft_gate_proof(
      m_engine, sessionId, gateAccountId, gateProgramId, expectedContext,
      submissionId, proofPayload);
}

std::string EWalletCoreImpl::listKnownMintCollections() {
  return wallet_nft::list_known_mint_collections(m_engine);
}

std::string
EWalletCoreImpl::inspectMintCollection(const std::string &configOrDefId) {
  return wallet_nft::inspect_mint_collection(m_engine, configOrDefId);
}

std::string
EWalletCoreImpl::getMintedCopyInfo(const std::string &holdingAccountId,
                                   const std::string &definitionId,
                                   const std::string &configId) {
  return wallet_nft::get_minted_copy_info(m_engine, holdingAccountId,
                                          definitionId, configId);
}

std::string EWalletCoreImpl::claimMintedNft(
    const std::string &sessionId, const std::string &configId,
    const std::string &payerAccountId, const std::string &holdingAccountId,
    const std::string &prompt) {
  return wallet_nft::claim_minted_nft(m_engine, sessionId, configId,
                                      payerAccountId, holdingAccountId, prompt);
}

// DOMAIN 11: LOGOS STORAGE & NFT MEDIA PRIVACY (DELEGATED TO WALLET_STORAGE)

std::string EWalletCoreImpl::getMediaPrivacyPolicy() {
  return wallet_storage::get_media_privacy_policy(m_engine);
}

std::string
EWalletCoreImpl::setMediaPrivacyPolicy(bool centralizedEnabled,
                                       bool allowForPrivate,
                                       const std::string &logosStorageUrl) {
  return wallet_storage::set_media_privacy_policy(
      m_engine, centralizedEnabled, allowForPrivate, logosStorageUrl);
}

std::string EWalletCoreImpl::resolveNftMetadata(const std::string &uri,
                                                const std::string &standard,
                                                bool isPrivateAccount) {
  return wallet_storage::resolve_nft_metadata(m_engine, uri, standard,
                                              isPrivateAccount);
}

std::string EWalletCoreImpl::uploadNftMedia(const std::string &filePath,
                                            const std::string &mimeType,
                                            bool advertise) {
  return wallet_storage::upload_nft_media(m_engine, filePath, mimeType,
                                          advertise);
}

std::string
EWalletCoreImpl::prepareMediaStagingPath(const std::string &uri,
                                         const std::string &mediaKind) {
  return wallet_storage::prepare_media_staging_path(m_engine, uri, mediaKind);
}

std::string EWalletCoreImpl::ingestNftMediaFile(
    const std::string &uri, const std::string &mediaKind,
    const std::string &stagedFilePath, const std::string &mimeType,
    const std::string &standard, bool isPrivateAccount) {
  return wallet_storage::ingest_nft_media_file(
      m_engine, uri, mediaKind, stagedFilePath, mimeType, standard,
      isPrivateAccount);
}
