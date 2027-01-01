#pragma once

#include <cstdint>
#include <logos_module_context.h>
#include <string>

// Forward declaration of FFI engine and callback types
struct FfiSdkEngine;
typedef int32_t (*FfiApprovalCallback)(const char *prompt_json,
                                       void *user_data);

/**
 * @brief Universal Logos Module implementing E-Wallet Core capabilities.
 *
 * Wraps the Evice Wallet SDK via C-ABI FFI.
 * The Qt plugin glue and QML bindings are generated automatically by
 * logos-module-builder. This class serves as the master coordinator, delegating
 * domain operations to specialised sub-modules (wallet_engine, wallet_accounts,
 * wallet_transfers, wallet_sessions, and wallet_approval).
 */
class EWalletCoreImpl : public LogosModuleContext {
public:
  EWalletCoreImpl();
  ~EWalletCoreImpl() override;

  // LogosModuleContext Lifecycle Hook
  void onContextReady() override;

  // Domain 1: Engine Lifecycle (wallet_engine)
  std::string hasWallet(const std::string &dataDir);
  std::string initEngine(const std::string &dataDir,
                         const std::string &password);
  std::string createWallet(const std::string &password);
  std::string restoreWallet(const std::string &mnemonic,
                            const std::string &password);
  std::string lockWallet();
  std::string unlockWallet(const std::string &password);
  std::string changePassword(const std::string &oldPassword,
                             const std::string &newPassword);
  std::string exportMnemonic(const std::string &password);
  std::string setSeedBackedUp(bool backedUp);
  std::string getSdkInfo();
  std::string openStorageFolder(const std::string &dataDir);
  std::string getGasLimit();
  std::string setGasLimit(const std::string &limitStr);
  bool isInitialized() const;

  // Domain 2: Multi-Account Management (wallet_accounts)
  std::string createPublicAccount(const std::string &label);
  std::string createPrivateAccount(const std::string &label);
  std::string listAllAccounts();
  std::string setAccountLabel(const std::string &accountId,
                              const std::string &label, bool isPrivate);
  std::string getBalance(const std::string &sessionId,
                         const std::string &accountId);
  std::string resolveAccount(const std::string &input);

  // Domain 3: Asset Transfers (wallet_transfers)
  std::string proposeNativeTransfer(const std::string &sessionId,
                                    const std::string &fromAccount,
                                    const std::string &toAccountOrName,
                                    const std::string &amountStr);
  std::string proposeTokenTransfer(const std::string &sessionId,
                                   const std::string &fromHolding,
                                   const std::string &toHolding,
                                   const std::string &definitionId,
                                   const std::string &amountStr);
  std::string getRequestStatus(const std::string &requestId);
  std::string getTransactionStatus(const std::string &txHash);
  std::string cancelRequest(const std::string &requestId);
  std::string listTokenHoldings(const std::string &sessionId);
  std::string listAllTokenHoldings();
  std::string registerTokenHolding(const std::string &holdingId,
                                   const std::string &definitionId,
                                   const std::string &symbol,
                                   const std::string &name, bool isShielded);

  // Domain 4: dApp Provider SDK & Sessions (wallet_sessions)
  std::string connectDApp(const std::string &callerIdentity,
                          uint64_t apiVersion);
  std::string disconnectDApp(const std::string &sessionId);
  std::string requestAccounts(const std::string &sessionId);
  std::string listSessionAccounts(const std::string &sessionId);
  std::string grantAccountAccess(const std::string &sessionId,
                                 const std::string &accountId,
                                 const std::string &grantKind);
  std::string grantSessionCapability(const std::string &sessionId,
                                     const std::string &accountId,
                                     const std::string &grantKind);
  std::string revokeSessionGrant(const std::string &sessionId,
                                 const std::string &accountId,
                                 const std::string &grantKind);
  std::string listSessions();
  std::string revokeSession(const std::string &sessionId);

  // Domain 5: Interactive Approvals & Effect Simulation (wallet_approval)
  std::string listPendingApprovals();
  std::string submitApprovalDecision(const std::string &requestId,
                                     int64_t decision);
  std::string simulatePromptEffect(const std::string &promptJson);

  // Domain 6: Identity Accountability (wallet_identity)
  std::string requestIdentityAccess(const std::string &sessionId,
                                    const std::string &grantKind);
  std::string getIdentityCommitment(const std::string &sessionId);
  std::string getIdentityCommitmentBytes(const std::string &sessionId);
  std::string deriveScopedNullifier(const std::string &sessionId,
                                    const std::string &scopeId);
  std::string signIdentityAttestation(const std::string &sessionId,
                                      const std::string &scopeId,
                                      const std::string &messageHex);
  std::string prepareIdentityRegistration(const std::string &sessionId,
                                          const std::string &scopeId,
                                          const std::string &nodePubkeysJson,
                                          uint64_t thresholdK);

  // Domain 7: Human-Readable LNS Names (wallet_names)
  std::string resolveName(const std::string &sessionId,
                          const std::string &name);

  // Domain 8: Smart Contract Invocations (wallet_contracts)
  std::string proposeTransaction(const std::string &sessionId,
                                 const std::string &mentionsJson,
                                 const std::string &calldataHex,
                                 const std::string &description);
  std::string proposeContractCall(const std::string &sessionId,
                                  const std::string &programId,
                                  const std::string &payerId,
                                  const std::string &mentionsJson,
                                  const std::string &calldataHex,
                                  const std::string &description);
  std::string proposePubTx(const std::string &sessionId,
                           const std::string &mentionsJson,
                           uint64_t rootIndex,
                           const std::string &payerId,
                           const std::string &calldataHex,
                           const std::string &description);

  // Domain 9: EmPoWer PoW Mining & L1 -> LEZ Channel Bridge
  std::string startPowMining(uint64_t threads);
  std::string stopPowMining();
  std::string getPowStatus();
  std::string channelDeposit(const std::string &accountId,
                             const std::string &amountStr);
  std::string getBridgeDepositStatus(const std::string &txHash,
                                     const std::string &depositOpId);

  // Domain 10: Native LEZ v0.4 NFTs (wallet_nft)
  std::string registerNftProgram(const std::string &programId);
  std::string listNftPrograms();
  std::string listNfts(const std::string &accountId, bool includeEmpty);
  std::string listNftCollections(const std::string &accountId);
  std::string getNftDetail(const std::string &accountId,
                           const std::string &nftProgramId);
  std::string transferNft(const std::string &sessionId,
                          const std::string &fromAccount,
                          const std::string &toAccountOrKeys,
                          const std::string &nftProgramId,
                          const std::string &definitionId);
  std::string initializeNftHolding(const std::string &sessionId,
                                   const std::string &accountId,
                                   const std::string &definitionId,
                                   const std::string &nftProgramId);
  std::string listPendingNftCredits();
  std::string claimPendingNftCredits();
  std::string getNftMembershipPublicKey(const std::string &collectionId,
                                        const std::string &nftProgramId);
  std::string generateNftMembershipProof(const std::string &collectionId,
                                         const std::string &context,
                                         uint64_t validityBlocks,
                                         const std::string &optionsJson);
  std::string verifyNftMembershipProof(const std::string &proofPayload,
                                       const std::string &expectedCollectionId,
                                       const std::string &expectedContext,
                                       const std::string &optionsJson);
  std::string dappListNfts(const std::string &sessionId,
                           const std::string &accountId, bool includeEmpty);
  std::string dappListNftCollections(const std::string &sessionId,
                                     const std::string &accountId);
  std::string dappRequestMembershipProof(const std::string &sessionId,
                                         const std::string &collectionId,
                                         const std::string &context,
                                         uint64_t validityBlocks,
                                         const std::string &optionsJson);
  std::string getNftGateState(const std::string &gateAccountId,
                              const std::string &gateProgramId);
  std::string dappSubmitNftGateProof(const std::string &sessionId,
                                     const std::string &gateAccountId,
                                     const std::string &gateProgramId,
                                     const std::string &expectedContext,
                                     const std::string &submissionId,
                                     const std::string &proofPayload);
  std::string listKnownMintCollections();
  std::string inspectMintCollection(const std::string &configOrDefId);
  std::string getMintedCopyInfo(const std::string &holdingAccountId,
                                const std::string &definitionId,
                                const std::string &configId);
  std::string claimMintedNft(const std::string &sessionId,
                             const std::string &configId,
                             const std::string &payerAccountId,
                             const std::string &holdingAccountId,
                             const std::string &prompt);

  // Domain 11: Logos Storage & NFT Media Privacy (wallet_storage)
  std::string getMediaPrivacyPolicy();
  std::string setMediaPrivacyPolicy(bool centralizedEnabled,
                                    bool allowForPrivate,
                                    const std::string &logosStorageUrl);
  std::string resolveNftMetadata(const std::string &uri,
                                 const std::string &standard,
                                 bool isPrivateAccount);
  std::string uploadNftMedia(const std::string &filePath,
                             const std::string &mimeType, bool advertise);
  std::string prepareMediaStagingPath(const std::string &uri,
                                      const std::string &mediaKind);
  std::string ingestNftMediaFile(const std::string &uri,
                                 const std::string &mediaKind,
                                 const std::string &stagedFilePath,
                                 const std::string &mimeType,
                                 const std::string &standard,
                                 bool isPrivateAccount);

protected:
  // In-process host & test hook for C-ABI callback registration (not an RPC
  // wire method)
  std::string setApprovalCallback(FfiApprovalCallback callback, void *userData);

private:
  FfiSdkEngine *m_engine = nullptr;
  std::string m_dataDir;
  bool m_initialized = false;
};
