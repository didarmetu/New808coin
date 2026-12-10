// Copyright (c) 2026 The New808coin Developers
// Distributed under the MIT software license, see the accompanying
// file COPYING.

#ifndef NEW808COIN_HOSTEDMASTERNODE_H
#define NEW808COIN_HOSTEDMASTERNODE_H

#include "key.h"
#include "masternode.h"
#include "sync.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

class CHostedMasternode
{
public:
    std::string alias;
    CTxIn vin;
    CKey keyMasternode;
    CPubKey pubKeyMasternode;

private:
    mutable CCriticalSection csState;
    std::string lastError;
    int64_t lastHostedPing;

    void SetLastError(const std::string& error);
    void ClearLastError();
    void SetLastHostedPing(int64_t sigTime);

public:
    CHostedMasternode();

    bool Configure(
        const std::string& strAlias,
        const std::string& strKey,
        const std::string& strTxHash,
        const std::string& strOutputIndex,
        std::string& errorMessage);

    bool SendPing(std::string& errorMessage);
    void GetRuntimeStatus(std::string& error, int64_t& hostedPing) const;
};

struct CHostedMasternodeStatus
{
    std::string alias;
    std::string service;
    std::string vin;
    std::string lastError;
    bool registered;
    int64_t networkLastPing;
    int64_t hostLastPing;
};

class CMultiMasternodeConfig;

class CHostedMasternodeManager
{
private:
    mutable CCriticalSection cs;
    CCriticalSection csOperations;

    std::vector<std::shared_ptr<CHostedMasternode> > nodes;

    bool ApplyConfig(
        const CMultiMasternodeConfig& config,
        std::string& errorMessage);

public:
    bool LoadFromConfig(std::string& errorMessage);
    bool ReloadFromDisk(std::string& errorMessage);
    void ManageStatus();
    void Clear();

    size_t Size() const;
    std::vector<CHostedMasternodeStatus> GetStatus() const;
};

extern CHostedMasternodeManager hostedMasternodes;

#endif // NEW808COIN_HOSTEDMASTERNODE_H
