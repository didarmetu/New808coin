// Copyright (c) 2014-2015 The Dash developers
// Copyright (c) 2015-2017 The PIVX developers
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef MASTERNODEMAN_H
#define MASTERNODEMAN_H

#include "base58.h"
#include "key.h"
#include "main.h"
#include "masternode.h"
#include "net.h"
#include "sync.h"
#include "util.h"

#define MASTERNODES_DUMP_SECONDS (15 * 60)
#define MASTERNODES_DSEG_SECONDS (3 * 60 * 60)

using namespace std;

class CMasternodeMan;

extern CMasternodeMan mnodeman;
void DumpMasternodes();

/** Access to the MN database (mncache.dat)
 */
class CMasternodeDB
{
private:
    boost::filesystem::path pathMN;
    std::string strMagicMessage;

public:
    enum ReadResult {
        Ok,
        FileError,
        HashReadError,
        IncorrectHash,
        IncorrectMagicMessage,
        IncorrectMagicNumber,
        IncorrectFormat
    };

    CMasternodeDB();
    bool Write(const CMasternodeMan& mnodemanToSave);
    ReadResult Read(CMasternodeMan& mnodemanToLoad, bool fDryRun = false);
};

class CMasternodeMan
{
private:
    // critical section to protect the inner data structures
    mutable CCriticalSection cs;

    // critical section to protect the inner data structures specifically on messaging
    mutable CCriticalSection cs_process_message;

    // map to hold all MNs
    std::vector<CMasternode> vMasternodes;
    // who's asked for the Masternode list and the last time
    std::map<CNetAddr, int64_t> mAskedUsForMasternodeList;
    // who we asked for the Masternode list and the last time
    std::map<CNetAddr, int64_t> mWeAskedForMasternodeList;
    // which Masternodes we've asked for
    std::map<COutPoint, int64_t> mWeAskedForMasternodeListEntry;

    // Cached masternode messages protected by cs.
    map<uint256, CMasternodeBroadcast> mapSeenMasternodeBroadcast;
    map<uint256, CMasternodePing> mapSeenMasternodePing;

public:
    ADD_SERIALIZE_METHODS;

    template <typename Stream, typename Operation>
    inline void SerializationOp(Stream& s, Operation ser_action, int nType, int nVersion)
    {
        LOCK(cs);
        READWRITE(vMasternodes);
        READWRITE(mAskedUsForMasternodeList);
        READWRITE(mWeAskedForMasternodeList);
        READWRITE(mWeAskedForMasternodeListEntry);

        READWRITE(mapSeenMasternodeBroadcast);
        READWRITE(mapSeenMasternodePing);
    }

    CMasternodeMan();
    CMasternodeMan(CMasternodeMan& other);

    /// Add an entry
    bool Add(CMasternode& mn);

    /// Ask (source) node for mnb
    void AskForMN(CNode* pnode, CTxIn& vin);

    /// Check all Masternodes
    void Check();

    /// Check all Masternodes and remove inactive
    void CheckAndRemove(bool forceExpiredRemoval = false);

    /// Clear Masternode vector
    void Clear();

    int CountEnabled(int protocolVersion = -1);

    void CountNetworks(int protocolVersion, int& ipv4, int& ipv6, int& onion);

    void DsegUpdate(CNode* pnode);

    /// Find an entry
    CMasternode* Find(const CScript& payee);
    CMasternode* Find(const CTxIn& vin);

    // Copy an entry while holding the manager lock.
    bool GetMasternodeSnapshot(
        const CTxIn& vin,
        CMasternode& snapshot);

    bool GetMasternodeSnapshot(
        const CPubKey& pubKeyMasternode,
        CMasternode& snapshot);

    // Check identity existence without exposing a live pointer.
    bool HasMasternode(const CTxIn& vin) const;

    // Validate and update incoming pings under protection.
    // Network relay is handled by the caller.
    bool ValidateIncomingPing(
        CMasternodePing& ping,
        int& nDos,
        bool fRequireEnabled);

    // Update an existing broadcast under manager protection.
    bool UpdateExistingMasternodeBroadcast(
        CMasternodeBroadcast& broadcast);

    // Check an identity and return its state without
    // exposing a pointer into the manager vector.
    bool GetCheckedMasternodeSnapshot(
        const CPubKey& pubKeyMasternode,
        CMasternode& snapshot);

    enum LocalPingResult {
        PING_UPDATED,
        PING_TOO_EARLY,
        PING_NOT_FOUND,
        PING_KEY_MISMATCH
    };

    LocalPingResult UpdateLocalMasternodePing(
        CMasternodePing& ping,
        const CPubKey& expectedKey,
        int64_t minPingInterval = MASTERNODE_PING_SECONDS);

    // Synchronized access to cached masternode messages.
    bool HasSeenMasternodePing(const uint256& hash) const;
    bool HasSeenMasternodeBroadcast(const uint256& hash) const;

    bool GetSeenMasternodePing(
        const uint256& hash,
        CMasternodePing& ping) const;

    bool GetSeenMasternodeBroadcast(
        const uint256& hash,
        CMasternodeBroadcast& broadcast) const;

    bool RememberMasternodePing(CMasternodePing& ping);
    bool RememberMasternodeBroadcast(CMasternodeBroadcast& broadcast);

    void ForgetMasternodeBroadcast(const uint256& hash);

    void UpdateSeenMasternodeBroadcastPing(
        const uint256& hash,
        const CMasternodePing& ping);


    CMasternode* Find(const CPubKey& pubKeyMasternode);

    /// Find an entry in the masternode list that is next to be paid
    CMasternode* GetNextMasternodeInQueueForPayment(int nBlockHeight, bool fFilterSigTime, int& nCount);

    // Copy the selected payment winner before releasing
    // the manager lock.
    bool GetNextMasternodePaymentSnapshot(
        int nBlockHeight,
        bool fFilterSigTime,
        int& nCount,
        CMasternode& snapshot);

    /// Find a random entry
    CMasternode* FindRandomNotInVec(std::vector<CTxIn>& vecToExclude, int protocolVersion = -1);

    /// Get the current winner for this block
    CMasternode* GetCurrentMasterNode(int mod = 1, int64_t nBlockHeight = 0, int minProtocol = 0);

    // Return a protected copy of the current winner.
    bool GetCurrentMasternodeSnapshot(
        CMasternode& snapshot,
        int mod = 1,
        int64_t nBlockHeight = 0,
        int minProtocol = 0);

    std::vector<CMasternode> GetFullMasternodeVector()
    {
        Check();

        LOCK(cs);
        return vMasternodes;
    }

    std::vector<pair<int, CMasternode> > GetMasternodeRanks(int64_t nBlockHeight, int minProtocol = 0);
    int GetMasternodeRank(const CTxIn& vin, int64_t nBlockHeight, int minProtocol = 0, bool fOnlyActive = true);
    CMasternode* GetMasternodeByRank(int nRank, int64_t nBlockHeight, int minProtocol = 0, bool fOnlyActive = true);

    void ProcessMasternodeConnections();

    void ProcessMessage(CNode* pfrom, std::string& strCommand, CDataStream& vRecv);

    /// Return the number of (unique) Masternodes
    int size()
    {
        LOCK(cs);
        return vMasternodes.size();
    }

    /// Return the number of Masternodes older than (default) 8000 seconds
    int stable_size ();

    std::string ToString() const;

    void Remove(CTxIn vin);

    // Return true for an existing enabled entry.
    // Remove an existing inactive entry atomically.
    bool KeepEnabledOrRemoveInactive(const CTxIn& vin);

    /// Update masternode list and maps using provided CMasternodeBroadcast
    void UpdateMasternodeList(
        CMasternodeBroadcast mnb,
        bool notifySync = true);
};

#endif
