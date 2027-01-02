## Changelog

All notable changes to the Evice Wallet Core Module are documented in this file.

## [v0.5.2] - 2027-01-02

### Vendored SDK v0.5.2 Sync (Redeployed Wallez Pioneer Edition)
- **Vendored SDK `v0.5.2` Binary & Version Bump (`lib/`, `metadata.json`):**
  - Rebuilt and synced Linux `lib/x86_64-linux/libe_wallet_sdk.so` (`82` `e_wallet_*` symbols) from Evice Wallet SDK `v0.5.2` with the redeployed Testnet 0.4 **Wallez Pioneer Edition** collection (`CONFIG_ID` `BKvXYBmZhrGegEkU5g8nyg6vHVwgNaT4XQQzvrnheUjU`, `DEFINITION_ID` `BJYkfhU5ECH3myGBSP1nR3S3GcXeiC5ZMnmYgBZ8hoNK`, block `38677`).
  - macOS Apple Silicon `lib/aarch64-darwin/libe_wallet_sdk.dylib` pending sync from SDK `v0.5.2` `CI (macOS)` artifact before tagging.
  - Bumped module version in `metadata.json` from `0.5.1` to `0.5.2`.

## [v0.5.1] - 2027-01-02

### Mint Claim IPC, Per-Copy Artwork, Wallez Pioneer Edition & SDK v0.5.1 Sync
- **Domain 10 — Mint Collection & Claim IPC (`src/wallet_nft.{h,cpp}`, `src/e_wallet_core_impl.{h,cpp}` — PR #25):**
  - Added `listKnownMintCollections`, `inspectMintCollection`, `getMintedCopyInfo`, and `claimMintedNft`, bringing exported C-ABI / IPC coverage to **82** symbols (**4** new methods since `v0.5.0`).
- **Obsolete Windows Library Cleanup (`lib/x86_64-windows/` — PR #27):**
  - Removed obsolete `v0.3.0` prebuilt Windows libraries from the repository and updated README layout references.
- **Documentation Sync (`README.md` — PR #24, #25, #26):**
  - Updated SDK NFT doc links to `docs/nft`, documented mint claim IPC methods and RGBA8 media previews, and documented `zombie-art` drawn previews in Domains 10 and 11.
- **Vendored SDK `v0.5.1` Binaries & Version Bump (`lib/`, `metadata.json`):**
  - Synced Linux `lib/x86_64-linux/libe_wallet_sdk.so` (`82` `e_wallet_*` symbols) and macOS Apple Silicon `lib/aarch64-darwin/libe_wallet_sdk.dylib` (`CI (macOS)` run `53172576080`) from Evice Wallet SDK `v0.5.1` (includes private NFT catalog fix, **Wallez Pioneer Edition**, `zombie-art`, `Lanczos3` preview downscaling, `has_per_copy_picture`, and public copy-info caching).
  - Bumped module version in `metadata.json` from `0.5.0` to `0.5.1`.

## [v0.5.0] - 2026-12-25

### Native NFT, Logos Storage Media, ZK Membership Proofs, ProofOnly & On-Chain Gate IPC
- **Domain 10 — Native NFT Wallet, Membership Proofs & Gate IPC (`src/wallet_nft.{h,cpp}`, `src/e_wallet_core_impl.{h,cpp}` — PR #18, PR #20, PR #21, PR #23):**
  - Added Public/Private NFT discovery, holding initialization, transfers, collection grouping, ownership proof generation/verification, `dappListNfts`, `dappListNftCollections`, `dappRequestMembershipProof`, `getNftGateState`, and `dappSubmitNftGateProof` (**78** LIDL methods).
- **Domain 11 — Logos Storage & NFT Media Privacy (`src/wallet_storage.{h,cpp}` — PR #19):**
  - Added `wallet_storage` domain handler wiring Logos Storage upload/download, media privacy policy enforcement, and local staging ingest IPC methods.
- **Granular Session Permissions & ProofOnly Approvals (`src/wallet_sessions.{h,cpp}`, `src/wallet_approval.cpp` — PR #21, PR #23):**
  - Added `grantSessionCapability` and `revokeSessionGrant`, exposed `capabilities` / `proof_only` metadata on `listSessions`, and handled `nft_gate_action` (`grants_account_access = false`) in `simulatePromptEffect`.
- **Vendored SDK Sync, Tests & Version Bump (`lib/`, `tests/test_e_wallet_core.cpp`, `metadata.json` — PR #18–#23):**
  - Synced `lib/e_wallet_sdk.h`, Linux `lib/x86_64-linux/libe_wallet_sdk.so` (`v0.5.0`, **78** `e_wallet_*` symbols, `GATE_HEADER_EMBEDDED=YES`), and macOS Apple Silicon `lib/aarch64-darwin/libe_wallet_sdk.dylib` (`v0.5.0`) from `e-wallet-sdk` `CI (macOS)` run `51807028521`.
  - Added integration coverage for NFT discovery/transfers, media privacy policies, `ProofOnly` isolation, and on-chain gate approval simulation (Sub-tests A–K).
  - Bumped module version in `metadata.json` to `0.5.0`.

## [v0.4.4] - 2026-12-10

### Non-Destructive Engine Initialization & Passphrase Validation
- **Engine Lifecycle Safety (`src/e_wallet_core_impl.cpp`, `src/wallet_engine.cpp`):**
  - Updated `EWalletCoreImpl::initEngine` to initialize the candidate `FfiSdkEngine` before destroying and replacing an existing live `m_engine`, preventing failed `initEngine` calls (e.g., wrong passphrase) from leaving `m_engine == nullptr`.
  - Added `old_password == new_password` validation in `wallet_engine::change_password`.
- **Vendored SDK Sync, Tests & Version Bump (`lib/x86_64-linux/libe_wallet_sdk.so`, `lib/aarch64-darwin/libe_wallet_sdk.dylib`, `tests/test_e_wallet_core.cpp`, `metadata.json`):**
  - Rebuilt Linux `lib/x86_64-linux/libe_wallet_sdk.so` from `lez-wallet-sdk` `v0.4.4` and synced macOS Apple Silicon `lib/aarch64-darwin/libe_wallet_sdk.dylib` (`v0.4.4`) from `e-wallet-sdk` `CI (macOS)` run `48497846402`.
  - Extended `test_engine_lifecycle_and_accounts` to verify unchanged-password rejection and non-destructive `initEngine` failure behavior.
  - Bumped module version in `metadata.json` to `0.4.4`.

## [v0.4.3] - 2026-12-09

### Encrypted Recovery Phrase Export & Backup State IPC (`exportMnemonic`, `setSeedBackedUp`)
- **Engine Lifecycle IPC (`src/e_wallet_core_impl.h`, `src/e_wallet_core_impl.cpp`, `src/wallet_engine.h`, `src/wallet_engine.cpp`):**
  - Added `exportMnemonic(password)` and `setSeedBackedUp(backedUp)` delegating to `e_wallet_export_mnemonic` and `e_wallet_set_seed_backed_up` with null-engine and empty-password guards.
- **Vendored SDK Sync & Module Version Bump (`lib/e_wallet_sdk.h`, `lib/x86_64-linux/libe_wallet_sdk.so`, `lib/aarch64-darwin/libe_wallet_sdk.dylib`, `metadata.json`):**
  - Updated `lib/e_wallet_sdk.h` and rebuilt Linux `lib/x86_64-linux/libe_wallet_sdk.so` from `lez-wallet-sdk` `v0.4.3` (exposing `has_seed_vault` / `seed_backed_up` in `getSdkInfo` plus `e_wallet_export_mnemonic` and `e_wallet_set_seed_backed_up`), and synced macOS Apple Silicon `lib/aarch64-darwin/libe_wallet_sdk.dylib` (`v0.4.3`) from `e-wallet-sdk` `CI (macOS)` run `48256749783`.
  - Bumped module version in `metadata.json` to `0.4.3`.
- **Integration Tests (`tests/test_e_wallet_core.cpp`):**
  - Added coverage for uninitialized `exportMnemonic` / `setSeedBackedUp` guards, `getSdkInfo` backup flags, password-gated `exportMnemonic`, `setSeedBackedUp(true)`, and post-`changePassword` seed vault re-keying.

## [v0.4.2] - 2026-12-07

### Multi-Actor Public Transaction IPC (`proposePubTx`)
- **Contract Invocation IPC (`src/e_wallet_core_impl.h`, `src/e_wallet_core_impl.cpp`, `src/wallet_contracts.h`, `src/wallet_contracts.cpp`):**
  - Added `proposePubTx(sessionId, mentionsJson, rootIndex, payerId, calldataHex, description)` delegating to `e_wallet_propose_pub_tx` for per-actor `program_id` selection, dual signer grants, and `PublicPda` admission seeds.
- **Vendored SDK Sync (`lib/e_wallet_sdk.h`, `lib/x86_64-linux/libe_wallet_sdk.so`, `lib/aarch64-darwin/libe_wallet_sdk.dylib`):**
  - Added `e_wallet_propose_pub_tx` declaration to `lib/e_wallet_sdk.h`, rebuilt Linux `lib/x86_64-linux/libe_wallet_sdk.so` from `lez-wallet-sdk` `v0.4.2`, and synced macOS Apple Silicon `lib/aarch64-darwin/libe_wallet_sdk.dylib` (`v0.4.2`) from `e-wallet-sdk` `CI (macOS)` run `47750095017`.

## [v0.4.1] - 2026-12-06

### Deterministic L1 ➝ LEZ Bridge Deposit Status
- **Bridge Settlement IPC (`src/e_wallet_core_impl.h`, `src/e_wallet_core_impl.cpp`, `src/wallet_transfers.h`, `src/wallet_transfers.cpp`):**
  - Added `getBridgeDepositStatus(txHash, depositOpId)` delegating to `e_wallet_get_bridge_deposit_status`.
- **Vendored SDK Sync (`lib/e_wallet_sdk.h`, `lib/x86_64-linux/libe_wallet_sdk.so`, `lib/aarch64-darwin/libe_wallet_sdk.dylib`):**
  - Added `e_wallet_get_bridge_deposit_status` declaration to `lib/e_wallet_sdk.h`, rebuilt Linux `lib/x86_64-linux/libe_wallet_sdk.so` from `lez-wallet-sdk`, and synced macOS Apple Silicon `lib/aarch64-darwin/libe_wallet_sdk.dylib` (`v0.4.1`) from `e-wallet-sdk` `CI (macOS)` run `47619102085`.

## [v0.4.0] - 2026-12-04

### LEZ v0.4.1 Protocol & Foreign Recipient Sync
- **Vendored Linux SDK Rebuild (`lib/x86_64-linux/libe_wallet_sdk.so`):**
  - Rebuilt from `lez-wallet-sdk` pinned to `logos-execution-zone` tag `v0.4.1` (`rev 347821138182b9daf09b5a8472ef003d959f51b2`), including `get_zone_id()` support for Testnet v0.4 transaction authentication.
  - Includes L1 ➝ LEZ Channel Bridge UTXO fee-reserve protection (`MIN_L1_FEE_RESERVE_UNITS`) and external `PublicForeign` (initial public key) / `PrivateForeign` (`npk:vpk`) recipient resolution & export (`public_key`, `private_receive_keys`, `recipient_kind`).
  - Includes receipt-backed `get_transaction_status` (`"failed"` revert detection plus `fee_paid`, `gas_exec`, `gas_stor` receipt telemetry alongside nonce-based `"dropped"` detection).

## [v0.3.0] - 2026-11-28

### LEZ v0.4.0 & SDK v0.3.0 Synchronization
- **Vendored SDK `v0.3.0` Libraries (`lib/`):**
  - Updated Linux shared library (`lib/x86_64-linux/libe_wallet_sdk.so`) built from `lez-wallet-sdk` `v0.3.0` (`rev 0eca403`), synced with `logos-execution-zone` `v0.4.0` and free of `libpcsclite` linkage.
  - Updated macOS Apple Silicon library (`lib/aarch64-darwin/libe_wallet_sdk.dylib`) from `lez-wallet-sdk` `CI (macOS)` run `46037997043`.
  - Updated Windows x86_64 self-contained C-ABI library (`lib/x86_64-windows/e_wallet_sdk.dll`, `libe_wallet_sdk.dll.a`, `e_wallet_sdk.lib`) built from `e-wallet-sdk` `v0.3.0` (`rev f569f27`) with zero MinGW runtime DLL dependencies.
  - Synchronized generated C-ABI header (`lib/e_wallet_sdk.h`) including `e_wallet_get_gas_limit` and `e_wallet_get_transaction_status`.
- **Module Version Bump:**
  - Promoted module version in `metadata.json` from `0.2.4` to `0.3.0`.

## [v0.2.4] - 2026-11-18

### SDK Synchronization & Documentation
- **Vendored SDK `v0.2.4` Libraries (`lib/`):**
  - Updated Linux shared library (`lib/x86_64-linux/libe_wallet_sdk.so`, `651177d`) and macOS arm64 library (`lib/aarch64-darwin/libe_wallet_sdk.dylib`, `4b160a3`) from upstream SDK CI.
  - Updated `README.md` and bumped module version in `metadata.json` from `0.2.3` to `0.2.4`.

## [v0.2.3] - 2026-11-16

### Deferred Approval Queue & Effect Simulation (PR #12)
- **Thread-Safe Deferred Approval Queue (`wallet_approval`, `wallet_engine`, `e_wallet_core_impl`):**
  - Registered `default_approval_callback` automatically on `init_engine` to queue deferred dApp approval prompts.
  - Exposed `listPendingApprovals()` and cleaned up pending queue entries across decision, cancel, lock, and destroy lifecycles.
  - Enriched `simulatePromptEffect()` with `dapp_name`, `effect`, `gas_fee`, `state_diff`, and `contract_call` support, updated `README.md`, and bumped `metadata.json` to `0.2.3` (`67fc6b0`).

## [v0.2.2] - 2026-11-11

### Cross-Platform Compatibility & Windows Support
- **Windows Architecture Vendor Libraries (`lib/x86_64-windows`):**
  - Vendored Windows 64-bit MinGW precompiled C-ABI library artifacts (`e_wallet_sdk.dll`, `libe_wallet_sdk.dll.a`, `e_wallet_sdk.lib`) built from `lez-wallet-sdk` v0.2.2.
  - Follows standard `logos-module-builder` external library layout specification (`lib/<platform>`).
- **Conditional Smartcard Library Resolution (`CMakeLists.txt`):**
  - Implemented CMake condition `if(WIN32) set(SMARTCARD_LIB winscard) else() set(SMARTCARD_LIB pcsclite) endif()` for native Windows PC/SC smartcard subsystem linking (`winscard`) vs Linux (`pcsclite`).
- **Platform Overlays in `metadata.json`:**
  - Configured platform-specific overlays isolating Linux shared libraries (`libpcsclite.so.1`, `libpcsclite.so`) from Windows targets.
  - Added Windows CMake overlay linking `winscard`.
  - Bumped module version to `0.2.2`.

## [v0.2.1] - 2026-11-10

### Features & Reliability
- **Live Transaction Inclusion Querying (`getTransactionStatus`):**
  - Exposed `getTransactionStatus(txHash)` in `EWalletCoreImpl` delegating to `e_wallet_get_transaction_status` in `lez-wallet-sdk`.
  - Enables UI modules to track live on-chain inclusion status without network access in the UI sandbox.

## [v0.2.0] - 2026-11-09

### Initial Stable Release
- Universal C++20 Core Module wrapping Evice Wallet SDK via C-ABI FFI.
- Modular domain coordinators: accounts, transfers, sessions, approvals, identity, names, contracts, engine.
- RAII memory management for FFI string allocations (`consume_ffi_string`).

