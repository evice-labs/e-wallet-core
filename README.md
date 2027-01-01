## Evice Wallet Core

> Logos Basecamp Core Module wrapping the Evice Wallet SDK via modern C++20 and C-ABI FFI. Provides robust capabilities for keystore management, multi-account derivation, asset transfers, dApp Provider SDK handshakes, interactive transaction approvals, and plain-language effect simulation.

## 1. System Architecture & Design Pattern

The `e-wallet-core` module is architected using a **domain-modular coordinator pattern** (Facade / Mediator pattern). The master coordinator (`EWalletCoreImpl`) acts as the entry point and lifecycle manager, delegating domain-specific logic to modular sub-systems:

```
e-wallet-core/
├── lib/
│   ├── e_wallet_sdk.h          # C-ABI header definitions from Rust SDK
│   ├── x86_64-linux/
│   │   └── libe_wallet_sdk.so      # Pre-compiled C-ABI shared library (Linux x86-64)
│   ├── aarch64-darwin/
│   │   └── libe_wallet_sdk.dylib   # Pre-compiled C-ABI shared library (macOS Apple Silicon)
│   └── x86_64-windows/
│       ├── e_wallet_sdk.dll        # Pre-compiled C-ABI dynamic library (Windows x86-64)
│       └── libe_wallet_sdk.dll.a   # MinGW import library (Windows x86-64)
├── src/
│   ├── e_wallet_core_impl.h      # Master Coordinator class declaration (LogosModuleContext)
│   ├── e_wallet_core_impl.cpp    # Master Coordinator implementation (API routing & lifecycle)
│   ├── wallet_engine.h           # Domain: Engine lifecycle & encrypted storage
│   ├── wallet_engine.cpp
│   ├── wallet_accounts.h         # Domain: Public & private account derivation & balances
│   ├── wallet_accounts.cpp
│   ├── wallet_transfers.h        # Domain: Native & token program transfers
│   ├── wallet_transfers.cpp
│   ├── wallet_sessions.h         # Domain: dApp Provider SDK handshake & sessions
│   ├── wallet_sessions.cpp
│   ├── wallet_approval.h         # Domain: Interactive approval prompts & effect simulations
│   ├── wallet_approval.cpp
│   ├── wallet_identity.h         # Domain: Identity Accountability (ZK credentials & Shamir registration)
│   ├── wallet_identity.cpp
│   ├── wallet_names.h            # Domain: Human-readable LNS (.lez) domain resolution
│   ├── wallet_names.cpp
│   ├── wallet_contracts.h        # Domain: Generic smart contract transaction invocations
│   ├── wallet_contracts.cpp
│   ├── wallet_nft.h              # Domain: Native LEZ NFT holdings, collections & transfers
│   ├── wallet_nft.cpp
│   ├── wallet_storage.h          # Domain: Logos Storage media pipeline & privacy policy
│   ├── wallet_storage.cpp
│   └── wallet_helpers.h          # RAII memory management, JSON helpers & hex utilities
├── tests/
│   └── test_e_wallet_core.cpp    # End-to-end integration test runner
├── metadata.json                 # Logos Module descriptor & build configuration
├── CMakeLists.txt                # Logos module builder CMake definition
└── flake.nix                     # Nix packaging configuration
```

### Core Design Principles

- **Pure Modern C++20**: Standard library types (`std::string`, `std::vector`, `uint64_t`, `int64_t`, `std::unique_ptr`). No hard dependencies on heavyweight GUI frameworks (Qt plugin bindings and LIDL RPC glue are generated automatically by `logos-module-builder`).
- **Master Coordinator (`EWalletCoreImpl`)**: Inherits from `LogosModuleContext` (`#include <logos_module_context.h>`), allowing seamless lifecycle integration within Logos Basecamp. Coordinates active engine handles and dispatches incoming RPC calls.
- **Separation of Concerns**: Each business domain lives in its own translation unit under dedicated namespaces (`wallet_engine`, `wallet_accounts`, `wallet_transfers`, `wallet_sessions`, `wallet_approval`, `wallet_identity`, `wallet_names`, `wallet_contracts`, `wallet_nft`, `wallet_storage`).
- **RAII Memory Safety**: C-ABI string allocations dynamically allocated by Rust FFI (`*mut c_char`) are immediately captured by `wallet_helpers::consume_ffi_string()`, ensuring zero memory leaks and automatic deallocation via `e_wallet_free_string()`.
- **Defensive Error Handling**: Every public method validates engine handle initialization and argument validity upfront, returning structured JSON error payloads instead of risking null-pointer dereferences or segmentation faults.

## 2. Implemented Capability Domains

### Domain 1: Engine Lifecycle & Encrypted Storage (`wallet_engine`)

Manages the underlying RocksDB/JSON secure storage, master BIP39 seeds, and engine encryption states.

| Method              | Parameters                                 | Description                                                                                                |
| :------------------ | :----------------------------------------- | :--------------------------------------------------------------------------------------------------------- |
| `initEngine`        | `dataDir: string, password: string`        | Initializes engine instance and opens persistent storage.                                                  |
| `createWallet`      | `password: string`                         | Generates a fresh BIP39 mnemonic and derives master root credentials.                                      |
| `restoreWallet`     | `mnemonic: string, password: string`       | Restores wallet keystore from a 12, 15, 18, 21, or 24-word BIP-39 recovery phrase.                         |
| `lockWallet`        | _(none)_                                   | Clears sensitive decryption keys and sessions from volatile memory.                                        |
| `unlockWallet`      | `password: string`                         | Authenticates and decrypts keystore credentials.                                                           |
| `changePassword`    | `oldPassword: string, newPassword: string` | Re-encrypts keystore and seed vault storage and updates the master encryption passphrase via SDK FFI.        |
| `exportMnemonic`    | `password: string`                         | Decrypts and returns the BIP-39 recovery phrase (`{"ok":true,"mnemonic":"..."}`) after passphrase verification. |
| `setSeedBackedUp`   | `backedUp: bool`                           | Persists whether the user has confirmed backing up their recovery phrase (`sdk_state.json`).                 |
| `getSdkInfo`        | _(none)_                                   | Queries SDK runtime version, capability flags (`has_seed_vault`, `seed_backed_up`), and target network.      |
| `getGasLimit`       | _(none)_                                   | Queries the active transaction gas limit seed (default: 10,000,000 units).                                 |
| `setGasLimit`       | `limitStr: string`                         | Updates the transaction gas limit seed forwarded to SDK Engine and persistent state.                       |
| `openStorageFolder` | `dataDir: string`                          | Launches platform-native file manager (`xdg-open` / `open` / `explorer`) to view persistent storage files. |
| `isInitialized`     | _(none)_                                   | Returns `true` if engine is active and unlocked; otherwise `false`.                                        |

### Domain 2: Multi-Account Management & Balances (`wallet_accounts`)

Derives and organizes transparent and shielded accounts, persisting account metadata across sessions.

| Method                 | Parameters                                          | Description                                                                                                                                                                      |
| :--------------------- | :-------------------------------------------------- | :------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `createPublicAccount`  | `label: string`                                     | Derives a standard transparent LEZ account address.                                                                                                                              |
| `createPrivateAccount` | `label: string`                                     | Derives a shielded zero-knowledge account for private transactions.                                                                                                              |
| `listAllAccounts`      | _(none)_                                            | Returns a JSON array of all registered accounts, labels, types, integer-formatted balances, native unit (`LGO`), `public_key` (for public accounts), and `private_receive_keys` (for private accounts); returns `WalletLocked` when the vault is locked. |
| `setAccountLabel`      | `accountId: string, label: string, isPrivate: bool` | Updates human-readable label for an account.                                                                                                                                     |
| `getBalance`           | `sessionId: string, accountId: string`              | Returns factual native balance for an account authorized under the active session (aggregates zero-knowledge circuit shielded pool and public pool for private accounts).        |
| `resolveAccount`       | `input: string`                                     | Resolves an account identifier (Base58, `Public/...`, `Private/...`, `*.lez`, 66-char hex initial public key, or `npk:vpk` private receive keys) returning canonical address, privacy type, `recipient_kind`, label, and local ownership. |

### Domain 3: Asset Transfers & Transaction Lifecycle (`wallet_transfers`)

Orchestrates transfer proposal, input validation, and transaction tracking.

| Method                  | Parameters                                                                                           | Description                                                                                                               |
| :---------------------- | :--------------------------------------------------------------------------------------------------- | :------------------------------------------------------------------------------------------------------------------------ |
| `proposeNativeTransfer` | `sessionId: string, fromAccount: string, toAccountOrName: string, amountStr: string`                 | Proposes native asset transfer (supporting Base58, `.lez`, initial public keys via `PublicForeign`, and `npk:vpk` via `PrivateForeign`). Validates positive amount and delegates privacy-aware self-transfer checks to SDK engine. |
| `proposeTokenTransfer`  | `sessionId: string, fromHolding: string, toHolding: string, definitionId: string, amountStr: string` | Proposes transfer of fungible token program assets.                                                                       |
| `listTokenHoldings`     | `sessionId: string`                                                                                  | Lists tracked token holdings accessible to the session.                                                                   |
| `listAllTokenHoldings`  | _(none)_                                                                                             | Privileged query returning all registered token holdings in the keystore.                                                 |
| `registerTokenHolding`  | `holdingId: string, definitionId: string, symbol: string, name: string, isShielded: bool`            | Registers or updates a tracked token program holding in persistent storage.                                               |
| `getRequestStatus`      | `requestId: string`                                                                                  | Queries current state of an action (`pending_approval`, `approved`, `rejected`, `submitted`, `cancelled`).                |
| `cancelRequest`         | `requestId: string`                                                                                  | Cancels a pending request prior to execution.                                                                             |
| `getTransactionStatus`  | `txHash: string`                                                                                     | Queries on-chain inclusion status and execution receipt of a transaction (`pending`, `confirmed`, `failed` with `block_id` and receipt telemetry `fee_paid`, `gas_exec`, `gas_stor`, or `dropped`) via `e_wallet_get_transaction_status`. |

#### Transfer Invariant & Pool-Aware Validation

In compliance with the LEZ state model, `wallet_transfers::propose_native_transfer` adheres strictly to the single source of truth in `lez-wallet-sdk`:

- **Direct Delegation:** Forwards `sessionId`, `fromAccount`, `toAccountOrName`, and `amountStr` directly to `e_wallet_propose_native_transfer` without fragile redundant client-side string validations or domain-ignorant ID truncation.
- **Protocol-Adaptive Transaction Status Query (`getTransactionStatus`):** Dispatches directly to `e_wallet_get_transaction_status` to query sequencer inclusion, execution receipt (`"confirmed"` vs `"failed"`, `fee_paid`, `gas_exec`, `gas_stor`), and nonce-based `"dropped"` detection by 32-byte hex hash. This allows the host UI (QML) to reconcile transaction lifecycle states natively via module IPC without violating Basecamp's zero-network sandbox boundaries.
- **Pool-Aware Self-Transfer Invariant:** Evaluated natively inside the SDK Engine (`from == to_account && is_from_private == is_to_private`). Transfers within the same account and same privacy domain are rejected, while cross-pool transfers (shielding `Public ➝ Private` and deshielding `Private ➝ Public`) to addresses sharing a raw identifier are cleanly supported.
- **Post-Transaction State Catch-up:** Private transaction inclusion on-chain triggers SDK block confirmation polling (`poller().poll_tx`) and key-chain state decryption (`follow_transaction`), automatically updating private account commitments and nullifiers in `wallet_storage.json`.
- **Zero Mock / Pure FFI Delegation:** All validated proposals dispatch directly to `e_wallet_propose_native_transfer` in the Rust SDK engine without local mock fallbacks or dummy states.

### Domain 4: dApp Provider SDK & Session Security (`wallet_sessions`)

Provides standard handshake protocols and granular, scoped access controls for external dApps and plugins.

| Method                | Parameters                                                | Description                                                                      |
| :-------------------- | :-------------------------------------------------------- | :------------------------------------------------------------------------------- |
| `connectDApp`         | `callerIdentity: string, apiVersion: uint64`              | Negotiates protocol handshake and returns an isolated `session_id`.              |
| `disconnectDApp`      | `sessionId: string`                                       | Gracefully closes an active session.                                             |
| `requestAccounts`     | `sessionId: string`                                       | Triggers account discovery workflow for the connected session.                   |
| `grantAccountAccess`    | `sessionId: string, accountId: string, grantKind: string` | Grants scoped permissions (`"read"`, `"propose"`, `"nft_read"`, `"nft_propose_transfer"`). |
| `grantSessionCapability` | `sessionId: string, grantKind: string`                   | Grants a standalone session-scoped capability without account access (`"nft_membership_proof"`). |
| `revokeSessionGrant`    | `sessionId: string, grantKind: string, accountId: string` | Selectively revokes an individual capability or account grant from an active session. |
| `listSessionAccounts`   | `sessionId: string`                                       | Lists accounts accessible to the requesting session.                             |
| `listSessions`          | _(none)_                                                  | Returns all currently active sessions with legible `capabilities`, `proof_only` flag, and granted accounts. |
| `revokeSession`         | `sessionId: string`                                       | Forcefully revokes session authorizations.                                       |

### Domain 5: Interactive Approvals & Plain-Language Effect Simulation (`wallet_approval`)

Implements human-in-the-loop security, providing thread-safe deferred approval queuing and clear previews of transaction consequences before signing.

| Method                                           | Parameters                                       | Description                                                                                                                                                              |
| :----------------------------------------------- | :----------------------------------------------- | :----------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `listPendingApprovals`                           | _(none)_                                         | Returns `{ "ok": true, "prompts": [...] }` containing all active deferred dApp approval prompts captured by the engine's default approval callback queue.                |
| `submitApprovalDecision`                         | `requestId: string, decision: int64`             | Resolves deferred modal approval (`1` for Approve, `0` for Reject) and removes the resolved request from the in-memory pending approvals queue.                          |
| `simulatePromptEffect`                           | `promptJson: string`                             | Synthesizes plain-language summary of intent, caller identity (`dapp_name` / `dapp_identity`), state diff (`effects`), structured proof/NFT disclosure (`discloses`, `does_not_disclose`, `grants_account_access`), gas fee, registry verification taxonomy (`verification_badge`, `verification_source`), and warnings. |
| `setApprovalCallback` _(protected / in-process)_ | `callback: FfiApprovalCallback, userData: void*` | In-process C-ABI hook for host UI callback registration (`1` = Approve, `0` = Reject, `-1` = Deferred Prompt). Registered automatically on `initEngine` via `default_approval_callback`. |

### Domain 6: Identity Accountability & Accountable Pseudonymity (`wallet_identity`)

Provides native accountable pseudonymity, zero-knowledge identity commitments, scope-specific nullifiers, and Two-Tier Shamir Secret Sharing (SSS) threshold registration.

| Method                        | Parameters                                                                        | Description                                                                                                                         |
| :---------------------------- | :-------------------------------------------------------------------------------- | :---------------------------------------------------------------------------------------------------------------------------------- |
| `requestIdentityAccess`       | `sessionId: string, grantKind: string`                                            | Requests identity permissions (`"IdentityRead"` or `"IdentityPropose"`) for the session.                                            |
| `getIdentityCommitment`       | `sessionId: string`                                                               | Queries 32-byte public identity commitment as a hex string (requires `IdentityRead`).                                               |
| `getIdentityCommitmentBytes`  | `sessionId: string`                                                               | Directly copies 32-byte identity commitment into raw buffer and returns structured JSON (requires `IdentityRead`).                  |
| `deriveScopedNullifier`       | `sessionId: string, scopeId: string`                                              | Derives deterministic scope-specific pseudonymous nullifier providing cross-scope unlinkability (requires `IdentityRead`).          |
| `signIdentityAttestation`     | `sessionId: string, scopeId: string, messageHex: string`                          | Signs arbitrary message payload with scoped zero-knowledge credential (requires `IdentityPropose`).                                 |
| `prepareIdentityRegistration` | `sessionId: string, scopeId: string, nodePubkeysJson: string, thresholdK: uint64` | Prepares on-chain registration payload with Two-Tier Shamir Secret Sharing threshold encrypted shares (requires `IdentityPropose`). |

### Domain 7: Human-Readable LNS Domain Resolution (`wallet_names`)

Resolves human-readable `.lez` names to LEZ accounts, private receiving keys, and text records according to the LNS protocol.

| Method        | Parameters                        | Description                                                                                                                              |
| :------------ | :-------------------------------- | :--------------------------------------------------------------------------------------------------------------------------------------- |
| `resolveName` | `sessionId: string, name: string` | Validates domain format (`[a-z0-9-]`, 1-32 chars, `.lez` suffix) and resolves destination accounts, npk, vpk, expiry, and text metadata. |

### Domain 8: Smart Contract Invocations (`wallet_contracts`)

Orchestrates generic and explicit smart contract calls with calldata dispatch and program actor state binding.

| Method                | Parameters                                                                                                              | Description                                                                                                                                          |
| :-------------------- | :---------------------------------------------------------------------------------------------------------------------- | :--------------------------------------------------------------------------------------------------------------------------------------------------- |
| `proposeTransaction`  | `sessionId: string, mentionsJson: string, calldataHex: string, description: string`                                     | Proposes generic smart contract transaction with validated account mentions array and hex calldata; enqueues request with `pending_approval` status. |
| `proposeContractCall` | `sessionId: string, programId: string, payerId: string, mentionsJson: string, calldataHex: string, description: string` | Proposes explicit smart contract execution targeting `programId` paid by `payerId`, binding signer and mention actor states.                         |
| `proposePubTx`        | `sessionId: string, mentionsJson: string, rootIndex: uint64, payerId: string, calldataHex: string, description: string` | Proposes an arbitrary multi-actor public transaction (`send_pub_tx_paid_by`) with per-actor `program_id`, dual signer grants, and `public_pda` seeds. |

### Domain 9: EmPoWer Proof-of-Work Mining & L1 ➝ LEZ Channel Bridge (`wallet_transfers`)

Provides native host-level EmPoWer PoW mining telemetry, daemon orchestration, and L1-to-LEZ channel deposit bridging so `ui_qml` modules never make direct network calls inside Logos Basecamp's sandbox.

| Method           | Parameters                                    | Description                                                                                                                                                                                                              |
| :--------------- | :-------------------------------------------- | :----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `startPowMining` | _(none)_                                      | Starts EmPoWer PoW mining via `e_wallet_pow_start_mining` (`PUT /pow/mining/start`, `PUT /pow/auto-claim/start`).                                                                     |
| `stopPowMining`  | _(none)_                                      | Stops EmPoWer PoW mining via `e_wallet_pow_stop_mining` (`PUT /pow/mining/stop`).                                                                                                                                        |
| `getPowStatus`   | _(none)_                                      | Queries live L1 mining telemetry and spendable balance (`GET /pow/status`, `GET /pow/rewards/claimable`, `GET /wallet/{pk}/balance`) via `e_wallet_pow_status`.                                                                                              |
| `channelDeposit`         | `recipientAccount: string, amountStr: string` | Bridges L1 rewards into a Transparent/Public LEZ account via `e_wallet_channel_deposit` (`POST /pow/claim`, UTXO fee-reserve check, `POST /channel/deposit`) while enforcing the Asymmetric Deposit Trap guardrail, returning `tx_hash`, `amount_deposited`, `recipient_account_id`, `channel_id`, `deposit_op_id`, and `receipt_account_id`. |
| `getBridgeDepositStatus` | `txHash: string, depositOpId: string`         | Queries deterministic L1 ➝ LEZ settlement status (`l1_submitted`, `l1_included`, `finalized`, or `l1_offline`) against L1 `/cryptarchia/transaction/:id` and the LEZ bridge deposit receipt PDA via `e_wallet_get_bridge_deposit_status`. |

### Domain 10: Native NFT Wallet & Private Credits (`wallet_nft`)

Exposes non-fungible token (`nft_core`) collection discovery, transparent metadata status reporting, holding slot initialization, public and unlinkable private-to-private transfers, and pending private credit claiming without bypassing Basecamp's approval and sandbox boundaries. See the [SDK NFT Wallet docs](https://github.com/evice-labs/e-wallet-sdk/blob/main/docs/nft/README.md).

| Method | Parameters | Description |
| :-- | :-- | :-- |
| `registerNftProgram` | `programId: string` | Registers an additional LEZ NFT program ID alongside the default testnet `nft_core` program (`DCRRy1brERFcJyHeUXHi84MLrwBB2gxM53kuT9Wxmw6w`). |
| `listNftPrograms` | _(none)_ | Lists all tracked NFT program IDs in persistent SDK state. |
| `listNfts` | `sessionId: string` | Enumerates owned NFTs across local accounts with `NftMetadataStatus` without hiding unresolvable metadata. |
| `listNftCollections` | `sessionId: string` | Groups held NFTs by `(nft_program_id, definition_id)` with owned counts and collection metadata. |
| `getNftDetail` | `nftProgramId: string, definitionId: string, accountId: string` | Fetches full decoded state and metadata for a specific NFT holding. |
| `transferNft` | `fromAccount: string, toAccountOrName: string, nftProgramId: string, definitionId: string` | Proposes an NFT transfer via `propose_nft_transfer` (supporting Base58, `Public/`, `Private/`, `npk:vpk`, and `.lez`). |
| `initializeNftHolding` | `accountId: string, nftProgramId: string, definitionId: string` | Initializes the prerequisite `nft_core` holding slot on an account prior to receiving NFTs. |
| `listPendingNftCredits` | _(none)_ | Discovers incoming shielded private NFT transfers (`owned_pending_messages`) ready to be claimed; returns empty without triggering upstream block sync when no private accounts exist. |
| `claimPendingNftCredits` | `recipientAccount: string` | Claims incoming private NFT credits onto `recipientAccount` via `receive_pending_message`. |
| `getNftMembershipPublicKey` | `collectionId: string, nftProgramId: string` | Derives the blinded Ristretto collection membership key (`P = x * G`) and monotonic proof epoch without exposing owner or holding addresses. |
| `generateNftMembershipProof` | `collectionId: string, context: string, validityBlocks: uint64, optionsJson: string` | Generates a zero-trusted-setup `GK-MultiTag` collection membership proof and advances monotonic epoch revocation state. |
| `verifyNftMembershipProof` | `proofPayload: string, expectedCollectionId: string, expectedContext: string, optionsJson: string` | Deterministically verifies a membership proof off-chain or against an anchored on-chain gate snapshot with `verify_offchain` parity. |
| `dappListNfts` | `sessionId: string` | Enumerates held NFTs accessible to a dApp session holding `GrantKind::NftRead`. |
| `dappListNftCollections` | `sessionId: string` | Groups held NFTs by collection accessible to a dApp session holding `GrantKind::NftRead`. |
| `dappRequestMembershipProof` | `sessionId: string, collectionId: string, context: string, validityBlocks: uint64, optionsJson: string` | Queues an unbundled approval-gated collection membership proof request for sessions holding `GrantKind::NftMembershipProof` (`ProofOnly`). |
| `getNftGateState` | `gateAccountId: string, gateProgramId: string` | Inspects an initialized on-chain `nft-gate-verifier` actor state without requiring account access. |
| `dappSubmitNftGateProof` | `sessionId: string, gateAccountId: string, gateProgramId: string, expectedContext: string, submissionId: string, proofPayload: string` | Validates a proof against live `GateState` and queues an approval-gated `ProofOnly` on-chain `VerifyAndGate` submission (`nft_gate_action`). |
| `listKnownMintCollections` | _(none)_ | Lists verified built-in **LNS Jef NFT SDK** mint-program collections (v1–v5) on testnet. |
| `inspectMintCollection` | `configOrDefId: string` | Inspects and cryptographically verifies an **LNS Jef NFT SDK** mint collection by config or known definition ID. |
| `getMintedCopyInfo` | `holdingAccountId: string, definitionId: string, configId: string` | Reads and sanitizes the on-chain **LNS Jef NFT SDK** copy record (edition number, v5 prompt, or game note rows) along with `preferred_picture_uri` and `is_drawn_from_prompt` (including `lez-drawn:zombies/...` for Zombies prompt-drawn artwork). |
| `claimMintedNft` | `sessionId: string, configId: string, payerAccountId: string, holdingAccountId: string, prompt: string` | Queues an approval-gated public mint-claim transaction via `propose_pub_tx` (empty `holdingAccountId` auto-creates and persists a fresh Public holding slot). |

### Domain 11: Logos Storage & NFT Media Privacy (`wallet_storage`)

Exposes privacy-first NFT metadata/media resolution, persistent centralized-fetch policy enforcement, Logos Storage uploads, and isolated `storage_module` staging/ingestion (`1 MiB` JSON metadata cap, `16 MiB` artwork/media cap).

| Method | Parameters | Description |
| :-- | :-- | :-- |
| `getMediaPrivacyPolicy` | _(none)_ | Returns persisted `centralized_media_fetch_enabled`, `allow_centralized_media_for_private_accounts` (default `false`), `logos_storage_api_url`, payload limits, and plain-language privacy disclosure. |
| `setMediaPrivacyPolicy` | `centralizedEnabled: bool, allowForPrivate: bool, logosStorageUrl: string` | Updates and persists centralized media fetching policies and optional Logos Storage REST API endpoint override. |
| `resolveNftMetadata` | `uri: string, standard: string, isPrivateAccount: bool` | Resolves `logos://`, `cid:`, `https://`, or `http://` metadata and nested primary/`back_image` artwork under policy, returning bounded RGBA8 `image_preview` / `back_image_preview` buffers (`<= 512px` max edge); automatically routes `PictureSource::OnChain` ChunkTech URIs via **LNS Jef NFT SDK** (`FileFetch`) and resolves `lez-drawn:zombies/...` deterministically as `480×480` RGBA8 prompt-drawn previews (`source_kind: "drawn"`, zero network/disk cache via `zombie-art`); returns `requires_storage_module` with CID + staging path for Basecamp `storage_module` IPC when decentralized media is not yet cached locally. |
| `uploadNftMedia` | `filePath: string, mimeType: string, advertise: bool` | Uploads local NFT metadata JSON or artwork to Logos Storage enforcing the `16 MiB` limit. |
| `prepareMediaStagingPath` | `uri: string, mediaKind: string` | Prepares an isolated staging path under `<dataDir>/media_cache/staging` for `storage_module.downloadToUrl`. |
| `ingestNftMediaFile` | `uri: string, mediaKind: string, stagedFilePath: string, mimeType: string, standard: string, isPrivateAccount: bool` | Validates file size (`<= 1 MiB` metadata / `<= 16 MiB` asset), parses metadata JSON, atomically stores into `<dataDir>/media_cache`, returns bounded RGBA8 `preview` / `image_preview` / `back_image_preview` buffers (`<= 512px` max edge), and resolves nested image policy. |

## 3. Vendored Libraries & Dependency Resolution

Pre-compiled Rust FFI libraries and system packages under `lib/` are structured and resolved as follows:

- **`lib/e_wallet_sdk.h`**: Vendored C-ABI function declarations and struct layouts for the Evice Wallet Rust SDK.
- **`lib/<nix-system>/libe_wallet_sdk.{so,dylib}`**: Vendored pre-compiled C-ABI shared library implementing cryptography, state machines, and RPC bindings, one per platform (`x86_64-linux`, `aarch64-darwin`). `logos-module-builder` picks the one for the system it builds on. The macOS library is built from `sdk-ffi` (`libsdk_ffi.dylib`), renamed, with its install name set to `@rpath/libe_wallet_sdk.dylib` and re-signed ad hoc.
- **Logos SDK Headers & Packages**: System headers such as `<logos_module_context.h>` and dependencies (`nlohmann_json`, `pcsclite`) are resolved automatically via Nix and `logos-module-builder` (declared in `metadata.json`), keeping the repository clean and avoiding redundant in-tree vendoring.

## 4. Building & Running Integration Tests

### Building the Logos Basecamp Plugin Package via Nix

To build the complete Logos Basecamp plugin package (`e_wallet_core_plugin.so`, LIDL contracts, and QML bindings):

```bash
nix build .# --no-link -L
```

### Running the Integration Test Suite via Nix Environment

To compile and execute the complete integration test suite within the pinned Nix environment:

```bash
nix develop --command bash -c "g++ -std=c++20 \
  tests/test_e_wallet_core.cpp \
  src/*.cpp \
  -Isrc \
  -Ilib \
  -I\$LOGOS_CPP_SDK_ROOT/include \
  -Llib/x86_64-linux \
  -le_wallet_sdk \
  -lpcsclite \
  -Wl,-rpath,lib/x86_64-linux \
  -o tests/test_e_wallet_core_runner && ./tests/test_e_wallet_core_runner && rm tests/test_e_wallet_core_runner"
```

### Test Suite Execution Plan

The integration test runner executes 5 sequential verification suites:

1. **Uninitialized Engine Guards**: Asserts that all public methods fail safely with descriptive JSON errors when called prior to `initEngine()`.
2. **Engine Lifecycle & Multi-Account Derivation**: Tests wallet creation, mnemonic restoration, password-gated recovery phrase export (`exportMnemonic`), backup status tracking (`setSeedBackedUp`, `getSdkInfo`), public/private account derivation, keystore & seed vault passphrase rotation (`changePassword`), storage directory inspection, and lock/unlock cycles.
3. **dApp Provider SDK & Session Security**: Tests connection handshakes, scoped account access grants (`"read"` / `"propose"` / `"nft_read"` / `"nft_propose_transfer"`), standalone `ProofOnly` session capability isolation (`"nft_membership_proof"`), balance/account access blocking, individual grant revocation (`revokeSessionGrant`), and full session revocation.
4. **Asset Transfers, Interactive Approvals & Effect Simulation**: Tests transfer validation (zero amount & self-transfer rejection), approval prompt callback interception, plain-language simulation decoding, and deferred approval submission.
5. **Identity Accountability, LNS Domain Resolution, Smart Contracts & NFT Wallet**: Tests identity permission access gating, 32-byte public commitment extraction, scoped nullifier determinism and cross-scope unlinkability, ZK attestation signing, Two-Tier Shamir Secret Sharing registration, LNS name format validation & resolution dispatch, generic smart contract transaction queuing, status tracking, cancellation, NFT program registration, collection/asset enumeration, unowned transfer rejection, mint-collection/copy/claim IPC argument validation, Logos Storage media privacy policy enforcement, blocking, staging ingest round-trips, `dappRequestMembershipProof` approval/rejection flows, private NFT membership proof IPC validation & deterministic rejection codes, on-chain NFT gate state validation, `ProofOnly` `dappSubmitNftGateProof` capability & `MALFORMED_PROOF` checks, and `nft_gate_action` prompt simulation.

## 5. CI/CD Workflows

Continuous Integration workflows are located in `.github/workflows/`:

- **`ci-linux.yml`**: Validates C-ABI symbol exports on Ubuntu, builds the complete Nix core module package, and executes the native integration test suite inside the pinned Nix environment.
- **`ci-macos.yml`**: Validates building the core module package on macOS.
- **`testnet-smoke.yml`**: Scheduled weekly (and on-demand `workflow_dispatch`) smoke test that queries the live LEZ testnet sequencer (`https://testnet.lez.logos.co`) for health, block heights, and fee states, verifies C-ABI symbols, builds the module package, and executes the integration test suite.

## 6. License

Dual-licensed under either:

- **Apache License, Version 2.0** ([LICENSE-APACHE](LICENSE-APACHE))
- **MIT License** ([LICENSE-MIT](LICENSE-MIT))

at your option.