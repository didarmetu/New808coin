// Copyright (c) 2026 The New808coin Developers
// Distributed under the MIT software license, see the accompanying
// file COPYING.

#include "hostedmasternode.h"

#include "main.h"
#include "masternode-helpers.h"
#include "masternodeman.h"
#include "multimasterconfig.h"
#include "util.h"
#include "utilstrencodings.h"

#include <boost/foreach.hpp>

#include <cstdint>
#include <cerrno>
#include <cstdlib>
#include <limits>
#include <set>

CHostedMasternodeManager hostedMasternodes;

CHostedMasternode::CHostedMasternode()
    : lastHostedPing(0)
{
}

void CHostedMasternode::SetLastError(const std::string& error)
{
    LOCK(csState);
    lastError = error;
}

void CHostedMasternode::ClearLastError()
{
    LOCK(csState);
    lastError.clear();
}

void CHostedMasternode::SetLastHostedPing(int64_t sigTime)
{
    LOCK(csState);
    lastHostedPing = sigTime;
}

void CHostedMasternode::GetRuntimeStatus(
    std::string& error,
    int64_t& hostedPing) const
{
    LOCK(csState);
    error = lastError;
    hostedPing = lastHostedPing;
}

bool CHostedMasternode::Configure(
    const std::string& strAlias,
    const std::string& strKey,
    const std::string& strTxHash,
    const std::string& strOutputIndex,
    std::string& errorMessage)
{
    alias = strAlias;

    if (!masternodeSigner.SetKey(
            strKey,
            errorMessage,
            keyMasternode,
            pubKeyMasternode)) {
        errorMessage =
            "Invalid hosted masternode private key";
        return false;
    }

    if (strTxHash.size() != 64 || !IsHex(strTxHash)) {
        errorMessage = strprintf(
            "Invalid collateral transaction hash for hosted masternode %s",
            alias);
        return false;
    }

    uint256 txHash;
    txHash.SetHex(strTxHash);

    if (txHash.IsNull()) {
        errorMessage = strprintf(
            "Collateral transaction hash is zero for hosted masternode %s",
            alias);
        return false;
    }

    if (strOutputIndex.empty() ||
        strOutputIndex.find_first_not_of("0123456789")
            != std::string::npos) {
        errorMessage =
            "Invalid hosted collateral output index";
        return false;
    }

    errno = 0;
    char* end = NULL;
    const unsigned long outputIndex =
        std::strtoul(strOutputIndex.c_str(), &end, 10);

    if (errno != 0 || end == strOutputIndex.c_str() || *end != '\0' ||
        outputIndex > std::numeric_limits<uint32_t>::max()) {
        errorMessage = strprintf(
            "Invalid collateral output index for hosted masternode %s",
            alias);
        return false;
    }

    vin = CTxIn(txHash, static_cast<uint32_t>(outputIndex));
    ClearLastError();

    LogPrintf(
        "CHostedMasternode::Configure() - loaded %s, vin=%s\n",
        alias,
        vin.ToString());

    return true;
}

bool CHostedMasternode::SendPing(std::string& errorMessage)
{
    CMasternodePing mnp(vin);

    if (!mnp.Sign(keyMasternode, pubKeyMasternode)) {
        errorMessage = strprintf(
            "Could not construct or sign masternode ping for %s",
            alias);
        SetLastError(errorMessage);
        return false;
    }

    const CMasternodeMan::LocalPingResult result =
        mnodeman.UpdateLocalMasternodePing(
            mnp, pubKeyMasternode, MASTERNODE_MIN_MNP_SECONDS);

    switch (result) {
    case CMasternodeMan::PING_TOO_EARLY:
        ClearLastError();
        return true;

    case CMasternodeMan::PING_NOT_FOUND:
        errorMessage = strprintf(
            "Hosted masternode %s is not present in the masternode list",
            alias);
        SetLastError(errorMessage);
        return false;

    case CMasternodeMan::PING_KEY_MISMATCH:
        errorMessage = strprintf(
            "Configured hot key does not match the registered masternode %s",
            alias);
        SetLastError(errorMessage);
        return false;

    case CMasternodeMan::PING_UPDATED:
        break;

    default:
        errorMessage = "Unexpected hosted masternode ping result";
        SetLastError(errorMessage);
        return false;
    }

    // Relay only after the manager has released its lock.
    mnp.Relay();

    SetLastHostedPing(mnp.sigTime);
    ClearLastError();

    LogPrintf(
        "CHostedMasternode::SendPing() - relayed ping for %s, vin=%s\n",
        alias,
        vin.ToString());

    return true;
}

bool CHostedMasternodeManager::LoadFromConfig(
    std::string& errorMessage)
{
    LOCK(csOperations);

    return ApplyConfig(
        multiMasternodeConfig, errorMessage);
}

bool CHostedMasternodeManager::ReloadFromDisk(
    std::string& errorMessage)
{
    LOCK(csOperations);

    CMultiMasternodeConfig candidate;

    if (!candidate.read(errorMessage, false))
        return false;

    return ApplyConfig(candidate, errorMessage);
}

bool CHostedMasternodeManager::ApplyConfig(
    const CMultiMasternodeConfig& config,
    std::string& errorMessage)
{
    std::vector<std::shared_ptr<CHostedMasternode> > loadedNodes;
    std::set<std::string> aliases;
    std::set<COutPoint> vins;
    std::set<CPubKey> hotKeys;

    const std::vector<CMultiMasternodeConfig::CEntry>& entries =
        config.getEntries();

    BOOST_FOREACH (
        const CMultiMasternodeConfig::CEntry& entry,
        entries) {
        std::shared_ptr<CHostedMasternode> node(new CHostedMasternode());
        std::string entryError;

        if (!node->Configure(
                entry.getAlias(),
                entry.getPrivKey(),
                entry.getTxHash(),
                entry.getOutputIndex(),
                entryError)) {
            errorMessage = entryError;
            return false;
        }

        if (!aliases.insert(node->alias).second) {
            errorMessage = "Duplicate hosted masternode alias: " + node->alias;
            return false;
        }

        if (!vins.insert(node->vin.prevout).second) {
            errorMessage = strprintf(
                "Duplicate hosted masternode VIN for alias %s: %s",
                node->alias,
                node->vin.prevout.ToString());
            return false;
        }

        if (!hotKeys.insert(node->pubKeyMasternode).second) {
            errorMessage =
                "Duplicate hosted masternode hot key for alias " + node->alias;
            return false;
        }

        loadedNodes.push_back(node);
    }

    {
        LOCK(cs);

        for (auto& candidate : loadedNodes) {
            for (const auto& existing : nodes) {
                if (candidate->alias == existing->alias &&
                    candidate->vin.prevout ==
                        existing->vin.prevout &&
                    candidate->pubKeyMasternode ==
                        existing->pubKeyMasternode) {
                    candidate = existing;
                    break;
                }
            }
        }

        nodes.swap(loadedNodes);
    }

    LogPrintf(
        "CHostedMasternodeManager::LoadFromConfig() - loaded %u hosted masternodes\n",
        static_cast<unsigned int>(Size()));

    return true;
}

void CHostedMasternodeManager::ManageStatus()
{
    LOCK(csOperations);

    std::vector<std::shared_ptr<CHostedMasternode> > activeNodes;

    {
        LOCK(cs);
        activeNodes = nodes;
    }

    BOOST_FOREACH (
        const std::shared_ptr<CHostedMasternode>& node,
        activeNodes) {
        std::string errorMessage;

        if (!node->SendPing(errorMessage)) {
            LogPrintf(
                "CHostedMasternodeManager::ManageStatus() - %s: %s\n",
                node->alias,
                errorMessage);
        }
    }

    const std::vector<CHostedMasternodeStatus> statuses = GetStatus();
    unsigned int registeredCount = 0;
    unsigned int hostPingedCount = 0;
    unsigned int errorCount = 0;

    BOOST_FOREACH (const CHostedMasternodeStatus& status, statuses) {
        if (status.registered)
            registeredCount++;
        if (status.hostLastPing > 0)
            hostPingedCount++;
        if (!status.lastError.empty())
            errorCount++;
    }

    LogPrintf(
        "MULTI-MASTERNODE HOST STATUS: loaded=%u registered=%u host_pinged=%u errors=%u\n",
        static_cast<unsigned int>(statuses.size()),
        registeredCount,
        hostPingedCount,
        errorCount);
}

size_t CHostedMasternodeManager::Size() const
{
    LOCK(cs);
    return nodes.size();
}

std::vector<CHostedMasternodeStatus>
CHostedMasternodeManager::GetStatus() const
{
    std::vector<std::shared_ptr<CHostedMasternode> > activeNodes;

    {
        LOCK(cs);
        activeNodes = nodes;
    }

    std::vector<CHostedMasternodeStatus> result;
    result.reserve(activeNodes.size());

    BOOST_FOREACH (
        const std::shared_ptr<CHostedMasternode>& node,
        activeNodes) {
        CHostedMasternodeStatus status;
        status.alias = node->alias;
        status.service.clear();
        status.vin = node->vin.ToString();
        status.registered = false;
        status.networkLastPing = 0;

        node->GetRuntimeStatus(status.lastError, status.hostLastPing);

        CMasternode snapshot;
        if (mnodeman.GetMasternodeSnapshot(node->vin, snapshot)) {
            status.registered =
                snapshot.pubKeyMasternode ==
                    node->pubKeyMasternode;

            status.service = snapshot.addr.ToString();
            status.networkLastPing = snapshot.lastPing.sigTime;

            if (!status.registered)
                status.lastError =
                    "Configured hot key does not match "
                    "registered masternode";
        }

        result.push_back(status);
    }

    return result;
}

void CHostedMasternodeManager::Clear()
{
    LOCK2(csOperations, cs);
    LogPrintf(
        "CHostedMasternodeManager::Clear() - releasing %u hosted identities\n",
        static_cast<unsigned int>(nodes.size()));
    nodes.clear();
}
