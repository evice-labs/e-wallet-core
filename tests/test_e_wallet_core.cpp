#include <iostream>
#include <cassert>
#include <filesystem>
#include <chrono>
#include <thread>
#include <atomic>
#include <cctype>
#include <cstring>
#include <fstream>
#include <string>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <nlohmann/json.hpp>
#include "e_wallet_core_impl.h"

using json = nlohmann::json;

static std::string g_mockRpcUrl;

class MockRpcServer {
public:
    MockRpcServer() {
        listenFd_ = ::socket(AF_INET, SOCK_STREAM, 0);
        assert(listenFd_ >= 0);

        int opt = 1;
        ::setsockopt(listenFd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
        timeval tv{};
        tv.tv_usec = 200000; // 200ms timeout so accept() checks running_ cleanly
        ::setsockopt(listenFd_, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(0);
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        assert(::bind(listenFd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0);
        assert(::listen(listenFd_, 16) == 0);

        socklen_t len = sizeof(addr);
        assert(::getsockname(listenFd_, reinterpret_cast<sockaddr*>(&addr), &len) == 0);
        url_ = "http://127.0.0.1:" + std::to_string(ntohs(addr.sin_port));

        running_ = true;
        serverThread_ = std::thread(&MockRpcServer::serveLoop, this);
    }

    ~MockRpcServer() {
        running_ = false;
        if (listenFd_ >= 0) {
            ::shutdown(listenFd_, SHUT_RDWR);
            ::close(listenFd_);
            listenFd_ = -1;
        }
        if (serverThread_.joinable()) {
            serverThread_.join();
        }
    }

    const std::string& url() const { return url_; }

private:
    static std::string toLowerAscii(std::string s) {
        for (char& c : s) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        return s;
    }

    static size_t parseContentLength(const std::string& headers) {
        size_t pos = 0;
        while (pos < headers.size()) {
            size_t end = headers.find("\r\n", pos);
            if (end == std::string::npos) {
                end = headers.size();
            }
            std::string line = headers.substr(pos, end - pos);
            size_t colon = line.find(':');
            if (colon != std::string::npos && toLowerAscii(line.substr(0, colon)) == "content-length") {
                try {
                    return static_cast<size_t>(std::stoul(line.substr(colon + 1)));
                } catch (...) {
                    return 0;
                }
            }
            pos = end + 2;
        }
        return 0;
    }

    static void handleClient(int clientFd) {
        std::string req;
        char buf[1024];
        size_t headerEnd = std::string::npos;

        while (true) {
            ssize_t n = ::recv(clientFd, buf, sizeof(buf), 0);
            if (n <= 0) {
                ::close(clientFd);
                return;
            }
            req.append(buf, static_cast<size_t>(n));
            headerEnd = req.find("\r\n\r\n");
            if (headerEnd != std::string::npos) {
                headerEnd += 4;
                break;
            }
        }

        size_t contentLen = parseContentLength(req.substr(0, headerEnd));
        while (req.size() < headerEnd + contentLen) {
            ssize_t n = ::recv(clientFd, buf, sizeof(buf), 0);
            if (n <= 0) {
                break;
            }
            req.append(buf, static_cast<size_t>(n));
        }

        size_t bodyLen = std::min(contentLen, req.size() - headerEnd);
        json parsed = json::parse(req.substr(headerEnd, bodyLen), nullptr, false);
        json id = (parsed.is_object() && parsed.contains("id")) ? parsed["id"] : json(1);
        std::string method = (parsed.is_object() && parsed.contains("method") && parsed["method"].is_string())
            ? parsed["method"].get<std::string>()
            : "";

        json respBody;
        if (method == "getAccountBalance" || method == "getLastBlockId") {
            respBody = {{"jsonrpc", "2.0"}, {"id", id}, {"result", 0}};
        } else {
            respBody = {{"jsonrpc", "2.0"}, {"id", id}, {"error", {{"code", -32601}, {"message", "Method not mocked"}}}};
        }

        std::string bodyStr = respBody.dump();
        std::string resp =
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: application/json\r\n"
            "Content-Length: " + std::to_string(bodyStr.size()) + "\r\n"
            "Connection: close\r\n\r\n" + bodyStr;

        size_t sentTotal = 0;
        while (sentTotal < resp.size()) {
            ssize_t sent = ::send(clientFd, resp.data() + sentTotal, resp.size() - sentTotal, 0);
            if (sent <= 0) {
                break;
            }
            sentTotal += static_cast<size_t>(sent);
        }
        ::close(clientFd);
    }

    void serveLoop() {
        while (running_) {
            int clientFd = ::accept(listenFd_, nullptr, nullptr);
            if (clientFd < 0) {
                continue;
            }
            handleClient(clientFd);
        }
    }

    int listenFd_{-1};
    std::atomic<bool> running_{false};
    std::string url_;
    std::thread serverThread_;
};

void write_mock_wallet_config(const std::string& testDir) {
    json cfg = {
        {"sequencer", {{"sequencer_addr", g_mockRpcUrl}}},
        {"seq_poll_timeout", "5s"},
        {"seq_tx_poll_max_blocks", 5},
        {"seq_poll_max_retries", 2},
        {"seq_block_poll_max_amount", 10}
    };
    std::ofstream out(testDir + "/wallet_config.json");
    assert(out.is_open());
    out << cfg.dump(2);
}

// Global prompt capture for testing callbacks
static std::string g_capturedPrompt;

extern "C" int32_t mock_sync_reject_cb(const char* prompt_json, void* user_data) {
    (void)user_data;
    if (prompt_json) {
        g_capturedPrompt = prompt_json;
    }
    return 0; // Reject immediately
}

extern "C" int32_t mock_deferred_cb(const char* prompt_json, void* user_data) {
    (void)user_data;
    if (prompt_json) {
        g_capturedPrompt = prompt_json;
    }
    return -1; // Deferred modal (async user prompt)
}

class TestableWalletCore : public EWalletCoreImpl {
public:
    using EWalletCoreImpl::setApprovalCallback;
};

void test_uninitialized_guard() {
    std::cout << "[Test 1] Testing uninitialized engine guards...\n";
    TestableWalletCore wallet;
    assert(!wallet.isInitialized());

    // 1. Wallet creation guard
    std::string res1 = wallet.createWallet("password123");
    auto j1 = json::parse(res1);
    assert(j1["ok"] == false);
    assert(j1.contains("error"));

    // 2. Transfer guard
    std::string res2 = wallet.proposeNativeTransfer("sess_1", "acc_1", "acc_2", "100");
    auto j2 = json::parse(res2);
    assert(j2["ok"] == false);

    // 3. dApp Connect guard
    std::string res3 = wallet.connectDApp("caller_app", 1);
    auto j3 = json::parse(res3);
    assert(j3["ok"] == false);

    // 4. Approval callback guard
    std::string res4 = wallet.setApprovalCallback(mock_sync_reject_cb, nullptr);
    auto j4 = json::parse(res4);
    assert(j4["ok"] == false);

    // 5. Identity guard
    assert(json::parse(wallet.getIdentityCommitment("sess_1"))["ok"] == false);
    assert(json::parse(wallet.deriveScopedNullifier("sess_1", "scope_1"))["ok"] == false);

    // 6. Name resolution guard
    assert(json::parse(wallet.resolveName("sess_1", "alice.lez"))["ok"] == false);

    // 7. Contract propose guard
    assert(json::parse(wallet.proposeTransaction("sess_1", "[\"acc_1\"]", "0102", "desc"))["ok"] == false);

    // 8. Seed backup & export guards
    assert(json::parse(wallet.exportMnemonic("testpass123"))["ok"] == false);
    assert(json::parse(wallet.setSeedBackedUp(true))["ok"] == false);

    std::cout << "  ✓ All uninitialized guards passed\n";
}

void test_engine_lifecycle_and_accounts() {
    std::cout << "[Test 2] Testing engine lifecycle and account management...\n";

    std::string testDir = "/tmp/test_wallet_core_" + std::to_string(time(nullptr)) + "_1";
    std::filesystem::create_directories(testDir);
    write_mock_wallet_config(testDir);

    EWalletCoreImpl wallet;
    std::string initRes = wallet.initEngine(testDir, "testpass123");
    auto initJson = json::parse(initRes);
    assert(initJson["ok"] == true);
    assert(wallet.isInitialized());

    // Query SDK info
    std::string infoRes = wallet.getSdkInfo();
    auto infoJson = json::parse(infoRes);
    assert(infoJson["ok"] == true);

    // Verify Gas Limit Seed default and wrapper configuration
    std::string gasRes = wallet.getGasLimit();
    auto gasJson = json::parse(gasRes);
    assert(gasJson["ok"] == true);
    assert(gasJson["gas_limit"] == 10000000);

    std::string setGasRes = wallet.setGasLimit("50000");
    auto setGasJson = json::parse(setGasRes);
    assert(setGasJson["ok"] == true);
    assert(json::parse(wallet.getGasLimit())["gas_limit"] == 50000);
    assert(json::parse(wallet.setGasLimit("10000000"))["ok"] == true);

    // Create fresh wallet
    std::string createRes = wallet.createWallet("testpass123");
    auto createJson = json::parse(createRes);
    assert(createJson["ok"] == true);
    assert(createJson.contains("mnemonic"));
    std::string createdMnemonic = createJson["mnemonic"].get<std::string>();

    // Seed vault backup status & password-gated export
    auto createdInfo = json::parse(wallet.getSdkInfo());
    assert(createdInfo["ok"] == true);
    assert(createdInfo["has_seed_vault"] == true);
    assert(createdInfo["seed_backed_up"] == false);

    assert(json::parse(wallet.exportMnemonic("wrongpass"))["ok"] == false);
    auto exportJson = json::parse(wallet.exportMnemonic("testpass123"));
    assert(exportJson["ok"] == true);
    assert(exportJson["mnemonic"] == createdMnemonic);

    assert(json::parse(wallet.setSeedBackedUp(true))["ok"] == true);
    auto backedUpInfo = json::parse(wallet.getSdkInfo());
    assert(backedUpInfo["seed_backed_up"] == true);

    // Create public account
    std::string pubAccRes = wallet.createPublicAccount("Main Spending");
    auto pubAccJson = json::parse(pubAccRes);
    assert(pubAccJson["ok"] == true);
    std::string pubAccountId = pubAccJson["account_id"].get<std::string>();

    // Create private account
    std::string privAccRes = wallet.createPrivateAccount("Shielded Vault");
    auto privAccJson = json::parse(privAccRes);
    assert(privAccJson["ok"] == true);

    // List all accounts
    std::string listRes = wallet.listAllAccounts();
    auto listJson = json::parse(listRes);
    assert(listJson["ok"] == true);
    assert(listJson["accounts"].size() >= 2);

    // Update label
    std::string labelRes = wallet.setAccountLabel(pubAccountId, "Primary Public Account", false);
    auto labelJson = json::parse(labelRes);
    assert(labelJson["ok"] == true);

    // Lock and unlock
    assert(json::parse(wallet.lockWallet())["ok"] == true);
    assert(json::parse(wallet.unlockWallet("testpass123"))["ok"] == true);

    // Passphrase rotation (change password)
    std::string sameChange = wallet.changePassword("testpass123", "testpass123");
    assert(json::parse(sameChange)["ok"] == false);
    std::string badChange = wallet.changePassword("wrongpass", "newpass456");
    assert(json::parse(badChange)["ok"] == false);
    std::string goodChange = wallet.changePassword("testpass123", "newpass456");
    assert(json::parse(goodChange)["ok"] == true);
    assert(json::parse(wallet.lockWallet())["ok"] == true);
    assert(json::parse(wallet.unlockWallet("wrongpass"))["ok"] == false);

    // Failed initEngine must NOT destroy the existing initialized engine handle
    assert(json::parse(wallet.initEngine(testDir, "wrongpass"))["ok"] == false);
    assert(wallet.isInitialized());
    assert(json::parse(wallet.getSdkInfo())["ok"] == true);

    assert(json::parse(wallet.unlockWallet("newpass456"))["ok"] == true);
    assert(json::parse(wallet.exportMnemonic("testpass123"))["ok"] == false);
    auto rekeyedExport = json::parse(wallet.exportMnemonic("newpass456"));
    assert(rekeyedExport["ok"] == true);
    assert(rekeyedExport["mnemonic"] == createdMnemonic);

    // Open storage folder
    assert(json::parse(wallet.openStorageFolder(""))["ok"] == true);
    assert(json::parse(wallet.openStorageFolder(testDir))["ok"] == true);

    std::filesystem::remove_all(testDir);
    std::cout << "  ✓ Engine lifecycle and accounts passed\n";
}

void test_dapp_provider_sessions() {
    std::cout << "[Test 3] Testing dApp Provider SDK handshake and session security...\n";

    std::string testDir = "/tmp/test_wallet_core_" + std::to_string(time(nullptr)) + "_2";
    std::filesystem::create_directories(testDir);
    write_mock_wallet_config(testDir);

    TestableWalletCore wallet;
    assert(json::parse(wallet.initEngine(testDir, "testpass123"))["ok"] == true);
    assert(json::parse(wallet.createWallet("testpass123"))["ok"] == true);

    std::string accRes = wallet.createPublicAccount("DApp Account");
    std::string accountId = json::parse(accRes)["account_id"].get<std::string>();

    // 1. Validation: Connect with empty caller identity should fail
    auto emptyConn = json::parse(wallet.connectDApp("", 1));
    assert(emptyConn["ok"] == false);

    // 2. Connect dApp session
    std::string connRes = wallet.connectDApp("basecamp_dex_v1", 1);
    auto connJson = json::parse(connRes);
    assert(connJson["ok"] == true);
    assert(connJson.contains("session_id"));
    std::string sessionId = connJson["session_id"].get<std::string>();
    std::cout << "  ✓ dApp connected with session ID: " << sessionId << "\n";

    // 3. List active sessions
    std::string sessionsRes = wallet.listSessions();
    auto sessionsJson = json::parse(sessionsRes);
    assert(sessionsJson["ok"] == true);
    assert(sessionsJson["sessions"].is_array());
    assert(!sessionsJson["sessions"].empty());
    std::cout << "  ✓ Verified active sessions count: " << sessionsJson["sessions"].size() << "\n";

    // 4. Request accounts
    std::string reqAccRes = wallet.requestAccounts(sessionId);
    assert(json::parse(reqAccRes)["ok"] == true);

    // 5. Grant invalid permission type should be rejected
    auto invalidGrant = json::parse(wallet.grantAccountAccess(sessionId, accountId, "invalid_role"));
    assert(invalidGrant["ok"] == false);

    // 6. Grant 'propose' permission to account
    std::string grantRes = wallet.grantAccountAccess(sessionId, accountId, "propose");
    assert(json::parse(grantRes)["ok"] == true);
    std::cout << "  ✓ Granted 'propose' permission for account\n";

    // 7. List session permitted accounts
    std::string listPermRes = wallet.listSessionAccounts(sessionId);
    auto listPermJson = json::parse(listPermRes);
    assert(listPermJson["ok"] == true);
    assert(listPermJson.contains("accounts"));

    // 8. Query balance for permitted account
    std::string balRes = wallet.getBalance(sessionId, accountId);
    auto balJson = json::parse(balRes);
    assert(balJson["ok"] == true);
    assert(balJson.contains("balance"));
    std::cout << "  ✓ Balance retrieved for granted account: " << balJson["balance"] << "\n";

    // 9. Revoke session
    std::string revokeRes = wallet.revokeSession(sessionId);
    assert(json::parse(revokeRes)["ok"] == true);
    std::cout << "  ✓ Session revoked successfully\n";

    // 10. Disconnect session
    std::string disconnRes = wallet.disconnectDApp(sessionId);
    auto disconnJson = json::parse(disconnRes);
    assert(disconnJson.contains("ok"));

    std::filesystem::remove_all(testDir);
    std::cout << "  ✓ dApp Provider SDK sessions passed\n";
}

void test_transfers_and_approvals() {
    std::cout << "[Test 4] Testing asset transfers, interactive approvals, and effect simulation...\n";

    std::string testDir = "/tmp/test_wallet_core_" + std::to_string(time(nullptr)) + "_3";
    std::filesystem::create_directories(testDir);
    write_mock_wallet_config(testDir);

    TestableWalletCore wallet;
    assert(json::parse(wallet.initEngine(testDir, "testpass123"))["ok"] == true);
    assert(json::parse(wallet.createWallet("testpass123"))["ok"] == true);

    std::string aliceId = json::parse(wallet.createPublicAccount("Alice"))["account_id"];
    std::string bobId = json::parse(wallet.createPublicAccount("Bob"))["account_id"];

    // Connect dApp and grant propose permissions
    std::string sessId = json::parse(wallet.connectDApp("swap_service", 1))["session_id"];
    assert(json::parse(wallet.grantAccountAccess(sessId, aliceId, "propose"))["ok"] == true);

    // --- Sub-test A: Transfer Input Validations ---
    // Zero amount transfer rejection
    auto zeroTransfer = json::parse(wallet.proposeNativeTransfer(sessId, aliceId, bobId, "0"));
    assert(zeroTransfer["ok"] == false);
    std::cout << "  ✓ Zero transfer rejected: " << zeroTransfer["error"] << "\n";

    // Self transfer rejection
    auto selfTransfer = json::parse(wallet.proposeNativeTransfer(sessId, aliceId, aliceId, "100"));
    assert(selfTransfer["ok"] == false);
    std::cout << "  ✓ Self transfer rejected: " << selfTransfer["error"] << "\n";

    // --- Sub-test B: Synchronous Rejection via Approval Callback ---
    assert(json::parse(wallet.setApprovalCallback(mock_sync_reject_cb, nullptr))["ok"] == true);

    std::string propRes1 = wallet.proposeNativeTransfer(sessId, aliceId, bobId, "500");
    auto propJson1 = json::parse(propRes1);
    assert(propJson1["ok"] == true);
    assert(propJson1.contains("request_id"));
    std::string reqId1 = propJson1["request_id"].get<std::string>();

    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    std::string statusRes1 = wallet.getRequestStatus(reqId1);
    auto statusJson1 = json::parse(statusRes1);
    assert(statusJson1["ok"] == true);
    assert(statusJson1["status"] == "rejected");
    std::cout << "  ✓ Interactive rejection prompt handled: status is " << statusJson1["status"] << "\n";

    // --- Sub-test C: Deferred Approval & Effect Simulation ---
    assert(json::parse(wallet.setApprovalCallback(mock_deferred_cb, nullptr))["ok"] == true);
    g_capturedPrompt.clear();

    std::string propRes2 = wallet.proposeNativeTransfer(sessId, aliceId, bobId, "250");
    auto propJson2 = json::parse(propRes2);
    assert(propJson2["ok"] == true);
    std::string reqId2 = propJson2["request_id"].get<std::string>();

    // Wait for async tokio worker to deliver prompt to callback
    for (int i = 0; i < 50 && g_capturedPrompt.empty(); ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    assert(!g_capturedPrompt.empty());
    std::cout << "  ✓ Captured approval prompt: " << g_capturedPrompt << "\n";

    // Simulate and decode the prompt effects (Human-readable effect simulation requirement)
    std::string simRes = wallet.simulatePromptEffect(g_capturedPrompt);
    auto simJson = json::parse(simRes);
    assert(simJson["ok"] == true);
    assert(simJson["request_kind"] == "native_transfer");
    assert(simJson.contains("human_description"));
    std::cout << "  ✓ Human-readable effect simulation: " << simJson["human_description"] << "\n";

    // Submit deferred approval decision: Approve (1)
    std::string decisionRes = wallet.submitApprovalDecision(reqId2, 1);
    assert(json::parse(decisionRes)["ok"] == true);

    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    std::string statusRes2 = wallet.getRequestStatus(reqId2);
    auto statusJson2 = json::parse(statusRes2);
    assert(statusJson2["ok"] == true);
    std::cout << "  ✓ Deferred approval decision resolved request status: " << statusJson2["status"] << "\n";

    // --- Sub-test D: Request Cancellation ---
    std::string propRes3 = wallet.proposeNativeTransfer(sessId, aliceId, bobId, "75");
    std::string reqId3 = json::parse(propRes3)["request_id"];

    std::string cancelRes = wallet.cancelRequest(reqId3);
    auto cancelJson = json::parse(cancelRes);
    assert(cancelJson["ok"] == true);
    std::cout << "  ✓ Pending request cancelled successfully\n";

    std::filesystem::remove_all(testDir);
    std::cout << "  ✓ Transfers, interactive approvals, and effect simulation passed\n";
}

void test_identity_contracts_and_names() {
    std::cout << "[Test 5] Testing identity accountability, LNS domain resolution, and smart contracts...\n";

    std::string testDir = "/tmp/test_wallet_core_" + std::to_string(time(nullptr)) + "_4";
    std::filesystem::create_directories(testDir);
    write_mock_wallet_config(testDir);

    TestableWalletCore wallet;
    assert(json::parse(wallet.initEngine(testDir, "testpass123"))["ok"] == true);
    assert(json::parse(wallet.createWallet("testpass123"))["ok"] == true);

    // Create an account to use in mentions
    std::string accRes = wallet.createPublicAccount("alice");
    auto accJson = json::parse(accRes);
    assert(accJson["ok"] == true);
    std::string aliceId = accJson["account_id"].get<std::string>();

    // Establish dApp session
    std::string connRes = wallet.connectDApp("test_identity_dapp", 1);
    auto connJson = json::parse(connRes);
    assert(connJson["ok"] == true);
    std::string sessId = connJson["session_id"].get<std::string>();

    // --- Sub-test A: Identity Accountability Grants & Commitment ---
    // Unauthorized access before IdentityRead grant
    std::string unauthComm = wallet.getIdentityCommitment(sessId);
    assert(json::parse(unauthComm)["ok"] == false);

    // Grant IdentityRead permission
    std::string grantReadRes = wallet.requestIdentityAccess(sessId, "IdentityRead");
    assert(json::parse(grantReadRes)["ok"] == true);

    // Get identity commitment as hex
    std::string commRes = wallet.getIdentityCommitment(sessId);
    auto commJson = json::parse(commRes);
    assert(commJson["ok"] == true);
    assert(commJson.contains("commitment"));
    std::string commHex = commJson["commitment"].get<std::string>();
    assert(commHex.length() == 64);
    std::cout << "  ✓ Identity commitment (hex): " << commHex.substr(0, 16) << "...\n";

    // Get identity commitment as raw bytes
    std::string commBytesRes = wallet.getIdentityCommitmentBytes(sessId);
    auto commBytesJson = json::parse(commBytesRes);
    assert(commBytesJson["ok"] == true);
    assert(commBytesJson["commitment"] == commHex);
    assert(commBytesJson["length"] == 32);
    std::cout << "  ✓ Identity commitment raw bytes match hex representation\n";

    // --- Sub-test B: Scoped Nullifier Derivation ---
    std::string nullifier1 = wallet.deriveScopedNullifier(sessId, "dao_governance");
    auto nullJson1 = json::parse(nullifier1);
    assert(nullJson1["ok"] == true);
    std::string n1 = nullJson1["nullifier"].get<std::string>();
    assert(n1.length() == 64);

    // Cross-scope unlinkability
    std::string nullifier2 = wallet.deriveScopedNullifier(sessId, "dao_voting_room");
    auto nullJson2 = json::parse(nullifier2);
    assert(nullJson2["ok"] == true);
    std::string n2 = nullJson2["nullifier"].get<std::string>();
    assert(n1 != n2);

    // Within-scope determinism
    std::string nullifier1_dup = wallet.deriveScopedNullifier(sessId, "dao_governance");
    assert(json::parse(nullifier1_dup)["nullifier"] == n1);
    std::cout << "  ✓ Scoped nullifiers are deterministic within-scope and unlinkable cross-scope\n";

    // --- Sub-test C: Identity Attestation & Shamir Registration ---
    // Attestation requires IdentityPropose grant
    std::string unauthAttest = wallet.signIdentityAttestation(sessId, "dao_governance", "48656c6c6f");
    assert(json::parse(unauthAttest)["ok"] == false);

    // Grant IdentityPropose
    std::string grantPropRes = wallet.requestIdentityAccess(sessId, "IdentityPropose");
    assert(json::parse(grantPropRes)["ok"] == true);

    // Sign attestation
    std::string messageHex = "48656c6c6f20576f726c64"; // "Hello World"
    std::string attestRes = wallet.signIdentityAttestation(sessId, "dao_governance", messageHex);
    auto attestJson = json::parse(attestRes);
    assert(attestJson["ok"] == true);
    assert(attestJson.contains("signature"));
    assert(attestJson["nullifier"] == n1);
    std::cout << "  ✓ Identity attestation signed with scoped ZK credential\n";

    // Prepare Shamir registration with 3 trustee nodes and threshold k=2
    json trusteeNodes = json::array({
        "79be667ef9dcbbac55a06295ce870b07029bfcdb2dce28d959f2815b16f81798",
        "c6047f9441ed7d6d3045406e95c07cd85c778e4b8cef3ca7abac09b95c709ee5",
        "e493dbf1c10d80f3581e4904930b1404cc6c13900ee0758474fa94abe8c4cd13"
    });
    std::string regRes = wallet.prepareIdentityRegistration(sessId, "governance_registry", trusteeNodes.dump(), 2);
    auto regJson = json::parse(regRes);
    assert(regJson["ok"] == true);
    assert(regJson["threshold_k"] == 2);
    assert(regJson["total_m"] == 3);
    assert(regJson["encrypted_shares"].size() == 3);
    std::cout << "  ✓ Two-Tier Shamir Secret Sharing identity registration prepared\n";

    // --- Sub-test D: LNS Domain Resolution ---
    // Invalid format rejection
    assert(json::parse(wallet.resolveName(sessId, "not-a-domain"))["ok"] == false);
    assert(json::parse(wallet.resolveName(sessId, "-invalid.lez"))["ok"] == false);
    assert(json::parse(wallet.resolveName(sessId, "invalid-.lez"))["ok"] == false);

    // Valid format delegation
    std::string resolveRes = wallet.resolveName(sessId, "alice.lez");
    auto resolveJson = json::parse(resolveRes);
    assert(resolveJson.contains("ok"));
    std::cout << "  ✓ LNS name resolution validated and dispatched\n";

    // --- Sub-test E: Smart Contract Invocations ---
    // Invalid calldata hex validation
    assert(json::parse(wallet.proposeTransaction(sessId, "[\"" + aliceId + "\"]", "not_hex", "desc"))["ok"] == false);
    // Invalid mentions JSON validation
    assert(json::parse(wallet.proposeTransaction(sessId, "not_json", "01020304", "desc"))["ok"] == false);

    // Grant propose permission for alice
    assert(json::parse(wallet.grantAccountAccess(sessId, aliceId, "propose"))["ok"] == true);

    // Propose generic contract transaction
    json mentions = json::array({aliceId});
    std::string calldataHex = "63616c6c646174615f74657374"; // "calldata_test"
    std::string propRes = wallet.proposeTransaction(sessId, mentions.dump(), calldataHex, "Execute test smart contract");
    auto propJson = json::parse(propRes);
    assert(propJson["ok"] == true);
    assert(propJson.contains("request_id"));
    assert(propJson["status"] == "pending_approval");
    std::string contractReqId = propJson["request_id"].get<std::string>();
    std::cout << "  ✓ Smart contract transaction proposed with ID: " << contractReqId << "\n";

    // Query status and cancel
    assert(json::parse(wallet.getRequestStatus(contractReqId))["ok"] == true);
    assert(json::parse(wallet.cancelRequest(contractReqId))["ok"] == true);
    std::cout << "  ✓ Smart contract transaction status checked and cancelled\n";

    // --- Sub-test F: Explicit Smart Contract Call & Token Holdings ---
    std::string regHoldRes = wallet.registerTokenHolding(aliceId, aliceId, "LOGOS", "Logos Token", false);
    assert(json::parse(regHoldRes)["ok"] == true);
    std::cout << "  ✓ Token holding registered successfully\n";

    std::string allHoldRes = wallet.listAllTokenHoldings();
    auto allHoldJson = json::parse(allHoldRes);
    assert(allHoldJson["ok"] == true);
    assert(allHoldJson["data"].size() >= 1);
    std::cout << "  ✓ Token holdings listed (owner): " << allHoldJson["data"].size() << " holding(s)\n";

    std::string dappHoldRes = wallet.listTokenHoldings(sessId);
    auto dappHoldJson = json::parse(dappHoldRes);
    assert(dappHoldJson["ok"] == true);
    assert(dappHoldJson["data"].size() >= 1);
    std::cout << "  ✓ Token holdings listed (dApp session): " << dappHoldJson["data"][0]["symbol"] << "\n";

    std::string callRes = wallet.proposeContractCall(sessId, aliceId, aliceId, mentions.dump(), calldataHex, "Explicit contract call test");
    auto callJson = json::parse(callRes);
    assert(callJson["ok"] == true);
    assert(callJson.contains("request_id"));
    std::string callReqId = callJson["request_id"].get<std::string>();
    assert(json::parse(wallet.cancelRequest(callReqId))["ok"] == true);
    std::cout << "  ✓ Explicit smart contract call proposed and cancelled: " << callReqId << "\n";

    // --- Sub-test G: Native LEZ v0.4 NFT Domain ---
    std::string nftProgsRes = wallet.listNftPrograms();
    auto nftProgsJson = json::parse(nftProgsRes);
    assert(nftProgsJson["ok"] == true);
    assert(nftProgsJson["programs"].size() >= 1);
    std::cout << "  ✓ NFT programs listed: " << nftProgsJson["programs"][0] << "\n";

    std::string nftsRes = wallet.listNfts("", false);
    auto nftsJson = json::parse(nftsRes);
    assert(nftsJson["ok"] == true);
    assert(nftsJson["nfts"].is_array());

    std::string nftColsRes = wallet.listNftCollections("");
    auto nftColsJson = json::parse(nftColsRes);
    assert(nftColsJson["ok"] == true);
    assert(nftColsJson["collections"].is_array());

    std::string privAccRes = wallet.createPrivateAccount("NFT Private");
    auto privAccJson = json::parse(privAccRes);
    assert(privAccJson["ok"] == true);
    std::string privNftId = privAccJson["account_id"].get<std::string>();

    // Transferring an NFT requires explicit 'nft_propose_transfer' (fungible 'propose' is insufficient),
    // and an unowned NFT must still fail cleanly before approval.
    assert(json::parse(wallet.grantAccountAccess(sessId, privNftId, "propose"))["ok"] == true);
    std::string deniedFungibleNft = wallet.transferNft(sessId, privNftId, aliceId, "", "");
    auto deniedJson = json::parse(deniedFungibleNft);
    assert(deniedJson["ok"] == false);
    assert(deniedJson["error"].get<std::string>().find("InsufficientGrant") != std::string::npos);

    assert(json::parse(wallet.grantAccountAccess(sessId, privNftId, "nft_propose_transfer"))["ok"] == true);
    std::string badNftTx = wallet.transferNft(sessId, privNftId, aliceId, "", "");
    auto badNftJson = json::parse(badNftTx);
    assert(badNftJson["ok"] == false);
    assert(badNftJson["error"].get<std::string>().find("InsufficientGrant") == std::string::npos);

    // Mint-collection inspection, copy info & claim IPC argument validation
    assert(json::parse(wallet.inspectMintCollection(""))["ok"] == false);
    assert(json::parse(wallet.getMintedCopyInfo("", aliceId, ""))["ok"] == false);
    assert(json::parse(wallet.getMintedCopyInfo(aliceId, "", ""))["ok"] == false);
    assert(json::parse(wallet.claimMintedNft("", aliceId, aliceId, "", ""))["ok"] == false);
    assert(json::parse(wallet.claimMintedNft(sessId, "", aliceId, "", ""))["ok"] == false);
    assert(json::parse(wallet.claimMintedNft(sessId, aliceId, "", "", ""))["ok"] == false);
    std::cout << "  ✓ NFT enumeration & ownership validation verified\n";

    // --- Sub-test H: Logos Storage & NFT Media Privacy ---
    auto polJson = json::parse(wallet.getMediaPrivacyPolicy());
    assert(polJson["ok"] == true);
    assert(polJson["centralized_media_fetch_enabled"] == true);
    assert(polJson["allow_centralized_media_for_private_accounts"] == false);
    assert(polJson["max_metadata_bytes"] == 1048576);
    assert(polJson["max_media_bytes"] == 16777216);

    // Private accounts hard-block centralized HTTP/HTTPS URLs by default
    auto blockedPriv = json::parse(
        wallet.resolveNftMetadata("https://cdn.example.invalid/meta.json", "simple", true));
    assert(blockedPriv["ok"] == true);
    assert(blockedPriv["status"] == "centralized_blocked_private");

    // Disabling centralized fetching blocks public accounts as well
    auto disabledPol = json::parse(wallet.setMediaPrivacyPolicy(false, false, ""));
    assert(disabledPol["ok"] == true);
    assert(disabledPol["centralized_media_fetch_enabled"] == false);
    auto blockedPub = json::parse(
        wallet.resolveNftMetadata("https://cdn.example.invalid/meta.json", "simple", false));
    assert(blockedPub["ok"] == true);
    assert(blockedPub["status"] == "centralized_disabled");

    // Re-enable centralized public media (private remains blocked) and verify staging ingest
    assert(json::parse(wallet.setMediaPrivacyPolicy(true, false, ""))["ok"] == true);
    auto stPathRes = json::parse(
        wallet.prepareMediaStagingPath("logos://zDzCoreStage12345678", "metadata"));
    assert(stPathRes["ok"] == true);
    std::string stagingPath = stPathRes["staging_path"].get<std::string>();
    {
        std::ofstream ofs(stagingPath);
        ofs << R"({"name":"Core Staged NFT","description":"Verified media cache roundtrip"})";
    }
    auto ingRes = json::parse(wallet.ingestNftMediaFile(
        "logos://zDzCoreStage12345678", "metadata", stagingPath, "application/json", "simple", true));
    assert(ingRes["ok"] == true);
    assert(ingRes["parsed_metadata"]["name"] == "Core Staged NFT");

    assert(json::parse(wallet.resolveNftMetadata("", "simple", false))["ok"] == false);
    assert(json::parse(wallet.uploadNftMedia("", "", true))["ok"] == false);
    std::cout << "  ✓ Logos Storage media privacy policy, blocking & staging ingest verified\n";

    // --- Sub-test I: Private NFT Membership Proof IPC & Validation ---
    assert(json::parse(wallet.getNftMembershipPublicKey("", ""))["ok"] == false);
    assert(json::parse(wallet.generateNftMembershipProof("", "ctx", 1200, ""))["ok"] == false);
    assert(json::parse(wallet.generateNftMembershipProof(aliceId, "", 1200, ""))["ok"] == false);
    assert(json::parse(wallet.verifyNftMembershipProof("", aliceId, "ctx", ""))["ok"] == false);
    assert(json::parse(wallet.verifyNftMembershipProof("payload", "", "ctx", ""))["ok"] == false);
    assert(json::parse(wallet.verifyNftMembershipProof("payload", aliceId, "", ""))["ok"] == false);

    // Non-member collection must deterministically fail with NOT_A_MEMBER
    auto mkNonMember = json::parse(wallet.getNftMembershipPublicKey(aliceId, ""));
    assert(mkNonMember["ok"] == false);
    assert(mkNonMember["code"] == "NOT_A_MEMBER");

    auto genNonMember = json::parse(wallet.generateNftMembershipProof(aliceId, "core-gate", 1200, ""));
    assert(genNonMember["ok"] == false);
    assert(genNonMember["code"] == "NOT_A_MEMBER");

    // Malformed proof verification returns deterministic MALFORMED_PROOF verdict
    auto malVerify = json::parse(wallet.verifyNftMembershipProof(
        "corrupt-proof-payload", aliceId, "core-gate", R"({"current_block": 100})"));
    assert(malVerify["ok"] == true);
    assert(malVerify["valid"] == false);
    assert(malVerify["code"] == "MALFORMED_PROOF");
    std::cout << "  ✓ Private NFT membership proof IPC validation & error semantics verified\n";

    // --- Sub-test J: ProofOnly Isolation, Unbundled Approvals & Per-Capability Revocation ---
    auto proofConn = json::parse(wallet.connectDApp("token_gate_miniapp", 1));
    assert(proofConn["ok"] == true);
    std::string proofSid = proofConn["session_id"].get<std::string>();

    // Grant ONLY nft_membership_proof (no account access)
    auto proofGrant = json::parse(wallet.grantSessionCapability(proofSid, "", "nft_membership_proof"));
    assert(proofGrant["ok"] == true);
    assert(proofGrant["grant_kind"] == "nft_membership_proof");

    // Verify listSessions returns legible capability metadata and proof_only = true
    auto allSess = json::parse(wallet.listSessions());
    assert(allSess["ok"] == true);
    bool foundProofSess = false;
    for (const auto &s : allSess["sessions"]) {
        if (s.value("session_id", "") == proofSid) {
            foundProofSess = true;
            assert(s["proof_only"] == true);
            assert(s["grants"].empty());
            assert(s["capabilities"].size() == 1);
            assert(s["capabilities"][0]["kind"] == "nft_membership_proof");
            assert(!s["capabilities"][0]["label"].get<std::string>().empty());
            assert(!s["capabilities"][0]["disclosure"].get<std::string>().empty());
        }
    }
    assert(foundProofSess);

    // ProofOnly session MUST fail account, balance, NFT enumeration, and transfer calls
    assert(json::parse(wallet.listSessionAccounts(proofSid))["ok"] == false);
    assert(json::parse(wallet.getBalance(proofSid, aliceId))["ok"] == false);
    assert(json::parse(wallet.dappListNfts(proofSid, aliceId, false))["ok"] == false);
    assert(json::parse(wallet.dappListNftCollections(proofSid, privNftId))["ok"] == false);
    assert(json::parse(wallet.proposeNativeTransfer(proofSid, aliceId, privNftId, "10"))["ok"] == false);
    assert(json::parse(wallet.transferNft(proofSid, privNftId, aliceId, "", ""))["ok"] == false);

    // ProofOnly CAN submit a proof approval request; capture structured proof prompt & simulate
    assert(json::parse(wallet.setApprovalCallback(mock_deferred_cb, nullptr))["ok"] == true);
    g_capturedPrompt.clear();
    auto dappProofRes = json::parse(wallet.dappRequestMembershipProof(
        proofSid, aliceId, "core-proof-only-gate", 600, ""));
    assert(dappProofRes["ok"] == true);
    std::string proofReqId = dappProofRes["request_id"].get<std::string>();

    for (int i = 0; i < 50 && g_capturedPrompt.empty(); ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    assert(!g_capturedPrompt.empty());
    auto capPromptJson = json::parse(g_capturedPrompt);
    assert(capPromptJson["prompt_category"] == "proof_request");
    assert(capPromptJson["grants_account_access"] == false);
    assert(capPromptJson["collection_id"] == aliceId);
    assert(capPromptJson["context"] == "core-proof-only-gate");

    auto simProofJson = json::parse(wallet.simulatePromptEffect(g_capturedPrompt));
    assert(simProofJson["ok"] == true);
    assert(simProofJson["prompt_category"] == "proof_request");
    assert(simProofJson["grants_account_access"] == false);

    // Reject proof request -> status becomes rejected
    assert(json::parse(wallet.submitApprovalDecision(proofReqId, 0))["ok"] == true);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    assert(json::parse(wallet.getRequestStatus(proofReqId))["status"] == "rejected");

    // Grant NftRead on private account, verify dappListNfts works, then revoke ONLY NftRead
    assert(json::parse(wallet.grantAccountAccess(proofSid, privNftId, "nft_read"))["ok"] == true);
    auto dappNftsOk = json::parse(wallet.dappListNfts(proofSid, privNftId, false));
    assert(dappNftsOk["ok"] == true);
    assert(dappNftsOk["nfts"].is_array());
    // Note: listSessionAccounts remains denied because NftRead does NOT grant account/balance Read!
    assert(json::parse(wallet.listSessionAccounts(proofSid))["ok"] == false);

    auto revNftRead = json::parse(wallet.revokeSessionGrant(proofSid, privNftId, "nft_read"));
    assert(revNftRead["ok"] == true);
    assert(revNftRead["revoked"] == true);
    assert(json::parse(wallet.dappListNfts(proofSid, privNftId, false))["ok"] == false);

    // ProofOnly still active until individually revoked
    auto revProof = json::parse(wallet.revokeSessionGrant(proofSid, "", "nft_membership_proof"));
    assert(revProof["ok"] == true);
    assert(revProof["revoked"] == true);
    assert(json::parse(wallet.dappRequestMembershipProof(
        proofSid, aliceId, "core-proof-only-gate", 600, ""))["ok"] == false);
    std::cout << "  ✓ ProofOnly isolation, unbundled proof prompts & per-capability revocation verified\n";

    // --- Sub-test K: On-Chain NFT Gate State & ProofOnly Gate Submission ---
    assert(json::parse(wallet.getNftGateState("", ""))["ok"] == false);
    assert(json::parse(wallet.getNftGateState("invalid-account-id", ""))["ok"] == false);
    assert(json::parse(wallet.dappSubmitNftGateProof(
        "", aliceId, aliceId, "gate-ctx", "sub-id", "payload"))["ok"] == false);
    assert(json::parse(wallet.dappSubmitNftGateProof(
        proofSid, "", aliceId, "gate-ctx", "sub-id", "payload"))["ok"] == false);
    assert(json::parse(wallet.dappSubmitNftGateProof(
        proofSid, aliceId, aliceId, "", "sub-id", "payload"))["ok"] == false);
    assert(json::parse(wallet.dappSubmitNftGateProof(
        proofSid, aliceId, aliceId, "gate-ctx", "", "payload"))["ok"] == false);
    assert(json::parse(wallet.dappSubmitNftGateProof(
        proofSid, aliceId, aliceId, "gate-ctx", "sub-id", ""))["ok"] == false);

    // Without nft_membership_proof grant, gate submission must fail with InsufficientGrant
    auto gateDenied = json::parse(wallet.dappSubmitNftGateProof(
        proofSid, aliceId, aliceId, "gate-ctx", "c8e4d91a-7b32-4f68-9e14-2a5d8c3f7b01", "malformed"));
    assert(gateDenied["ok"] == false);
    assert(gateDenied["error"].get<std::string>().find("required grant") != std::string::npos);

    // Re-grant ProofOnly -> passes capability check and fails deterministically with MALFORMED_PROOF
    assert(json::parse(wallet.grantSessionCapability(proofSid, "", "nft_membership_proof"))["ok"] == true);
    auto gateMalformed = json::parse(wallet.dappSubmitNftGateProof(
        proofSid, aliceId, aliceId, "gate-ctx", "c8e4d91a-7b32-4f68-9e14-2a5d8c3f7b01", "malformed"));
    assert(gateMalformed["ok"] == false);
    assert(gateMalformed["code"] == "MALFORMED_PROOF");

    // simulatePromptEffect treats nft_gate_action as ProofOnly (no account access granted)
    json gatePrompt = {
        {"request_id", "gate_req_1"},
        {"session_id", proofSid},
        {"dapp_identity", "e-nft-gate"},
        {"request_kind", "nft_gate_action"},
        {"collection_id", aliceId},
        {"context", "evice-nft-gate:members-lounge:v1"},
        {"summary", "Verify private proof on-chain"}
    };
    auto simGate = json::parse(wallet.simulatePromptEffect(gatePrompt.dump()));
    assert(simGate["ok"] == true);
    assert(simGate["prompt_category"] == "nft_gate_action");
    assert(simGate["grants_account_access"] == false);
    std::cout << "  ✓ On-chain NFT gate state validation, ProofOnly gate check & prompt simulation verified\n";

    std::filesystem::remove_all(testDir);
    std::cout << "  ✓ All Identity, LNS, and Smart Contract tests passed successfully\n";
}

int main() {
    MockRpcServer mockRpc;
    g_mockRpcUrl = mockRpc.url();
    std::cout << "RUNNING CORE MODULE INTEGRATION TESTS (mock RPC: " << g_mockRpcUrl << ")\n";
    test_uninitialized_guard();
    test_engine_lifecycle_and_accounts();
    test_dapp_provider_sessions();
    test_transfers_and_approvals();
    test_identity_contracts_and_names();
    std::cout << "ALL TESTS PASSED!\n";
    return 0;
}
