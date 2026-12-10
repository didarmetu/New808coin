// Copyright (c) 2013-2014 The Bitcoin Core developers
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

//
// Unit tests for block.CheckBlock()
//



#include "clientversion.h"
#include "chainparams.h"
#include "main.h"
#include "masternode.h"
#include "masternode-payments.h"
#include "masternode-budget.h"
#include "masternode-sync.h"
#include "utiltime.h"

#include <cstdio>
#include <vector>

#include <boost/filesystem/operations.hpp>
#include <boost/filesystem/path.hpp>
#include <boost/test/unit_test.hpp>


BOOST_AUTO_TEST_SUITE(CheckBlock_tests)

bool read_block(const std::string& filename, CBlock& block)
{
    namespace fs = boost::filesystem;
    fs::path testFile = fs::current_path() / "data" / filename;
#ifdef TEST_DATA_DIR
    if (!fs::exists(testFile))
    {
        testFile = fs::path(BOOST_PP_STRINGIZE(TEST_DATA_DIR)) / filename;
    }
#endif
    FILE* fp = fopen(testFile.string().c_str(), "rb");
    if (!fp) return false;

    fseek(fp, 8, SEEK_SET); // skip msgheader/size

    CAutoFile filein(fp, SER_DISK, CLIENT_VERSION);
    if (filein.IsNull()) return false;

    filein >> block;

    return true;
}

BOOST_AUTO_TEST_CASE(May15)
{
    // Putting a 1MB binary file in the git repository is not a great
    // idea, so this test is only run if you manually download
    // test/data/Mar12Fork.dat from
    // http://sourceforge.net/projects/bitcoin/files/Bitcoin/blockchain/Mar12Fork.dat/download
    unsigned int tMay15 = 1368576000;
    SetMockTime(tMay15); // Test as if it was right at May 15

    CBlock forkingBlock;
    if (read_block("Mar12Fork.dat", forkingBlock))
    {
        CValidationState state;

        // After May 15'th, big blocks are OK:
        forkingBlock.nTime = tMay15; // Invalidates PoW
        BOOST_CHECK(CheckBlock(forkingBlock, state, false, false));
    }

    SetMockTime(0);
}


BOOST_AUTO_TEST_CASE(block_prev_index_active_tip)
{
    CBlockIndex parent;
    parent.nHeight = 1000000;
    parent.nMoneySupply = 123456789;

    CBlockHeader header;
    header.nVersion = 1;
    header.nTime = 1;
    header.nBits = 1;
    header.nNonce = 1;

    parent.phashBlock = new uint256(header.GetHash());

    CBlockIndex* originalTip = chainActive.Tip();
    chainActive.SetTip(&parent);

    CBlock block;
    block.hashPrevBlock = parent.GetBlockHash();

    CBlockIndex* result = GetBlockPrevIndex(block);

    BOOST_REQUIRE(result != NULL);
    BOOST_CHECK(result == &parent);
    BOOST_CHECK_EQUAL(result->nHeight, 1000000);
    BOOST_CHECK_EQUAL(result->nMoneySupply, 123456789);

    chainActive.SetTip(originalTip);
    delete parent.phashBlock;
    parent.phashBlock = NULL;
}

BOOST_AUTO_TEST_CASE(block_prev_index_side_chain)
{
    CBlockIndex activeTip;
    activeTip.nHeight = 1000050;
    activeTip.nMoneySupply = 900000000;

    CBlockHeader activeHeader;
    activeHeader.nVersion = 1;
    activeHeader.nTime = 10;
    activeHeader.nBits = 1;
    activeHeader.nNonce = 10;

    activeTip.phashBlock = new uint256(activeHeader.GetHash());

    CBlockIndex sideParent;
    sideParent.nHeight = 1000000;
    sideParent.nMoneySupply = 777777777;

    CBlockHeader sideHeader;
    sideHeader.nVersion = 1;
    sideHeader.nTime = 20;
    sideHeader.nBits = 1;
    sideHeader.nNonce = 20;

    sideParent.phashBlock = new uint256(sideHeader.GetHash());

    CBlockIndex* originalTip = chainActive.Tip();
    chainActive.SetTip(&activeTip);

    mapBlockIndex[sideParent.GetBlockHash()] = &sideParent;

    CBlock block;
    block.hashPrevBlock = sideParent.GetBlockHash();

    CBlockIndex* result = GetBlockPrevIndex(block);

    BOOST_REQUIRE(result != NULL);
    BOOST_CHECK(result == &sideParent);
    BOOST_CHECK(result != chainActive.Tip());
    BOOST_CHECK_EQUAL(result->nHeight, 1000000);
    BOOST_CHECK_EQUAL(result->nMoneySupply, 777777777);

    mapBlockIndex.erase(sideParent.GetBlockHash());
    chainActive.SetTip(originalTip);

    delete activeTip.phashBlock;
    activeTip.phashBlock = NULL;

    delete sideParent.phashBlock;
    sideParent.phashBlock = NULL;
}

BOOST_AUTO_TEST_CASE(block_prev_index_unknown_parent)
{
    CBlock block;
    block.hashPrevBlock =
        uint256S("0000000000000000000000000000000000000000000000000000000012345678");

    BlockMap::iterator existing = mapBlockIndex.find(block.hashPrevBlock);
    CBlockIndex* previous = NULL;

    if (existing != mapBlockIndex.end()) {
        previous = existing->second;
        mapBlockIndex.erase(existing);
    }

    BOOST_CHECK(GetBlockPrevIndex(block) == NULL);

    if (previous != NULL)
        mapBlockIndex[block.hashPrevBlock] = previous;
}



namespace {

class ScopedMasternodeTestChain
{
private:
    CBlockIndex* originalTip;

public:
    ScopedMasternodeTestChain()
        : originalTip(chainActive.Tip())
    {
    }

    ~ScopedMasternodeTestChain()
    {
        chainActive.SetTip(originalTip);
    }
};

} // namespace

BOOST_AUTO_TEST_CASE(masternode_block_hash_boundaries)
{
    LOCK(cs_main);

    std::vector<uint256> hashes(6);
    std::vector<CBlockIndex> blocks(6);

    ScopedMasternodeTestChain restoreChain;

    for (int i = 0; i < 6; ++i) {
        hashes[i] = 1000 + i;
        blocks[i].nHeight = i;
        blocks[i].pprev =
            i ? &blocks[i - 1] : NULL;
        blocks[i].phashBlock = &hashes[i];
        blocks[i].BuildSkip();
    }

    uint256 hash;

    chainActive.SetTip(NULL);
    BOOST_CHECK(!GetBlockHash(hash, 2));

    chainActive.SetTip(&blocks[0]);
    BOOST_CHECK(!GetBlockHash(hash, 0));

    chainActive.SetTip(&blocks[5]);

    BOOST_CHECK(!GetBlockHash(hash, 1));
    BOOST_CHECK(!GetBlockHash(hash, 7));

    BOOST_REQUIRE(GetBlockHash(hash, 2));
    BOOST_CHECK(hash == hashes[1]);

    BOOST_REQUIRE(GetBlockHash(hash, 3));
    BOOST_CHECK(hash == hashes[2]);

    BOOST_REQUIRE(GetBlockHash(hash, 0));
    BOOST_CHECK(hash == hashes[4]);

    BOOST_REQUIRE(GetBlockHash(hash, -1));
    BOOST_CHECK(hash == hashes[5]);

    BOOST_REQUIRE(GetBlockHash(hash, 6));
    BOOST_CHECK(hash == hashes[5]);
}

BOOST_AUTO_TEST_CASE(masternode_block_hash_reorganization)
{
    LOCK(cs_main);

    std::vector<uint256> hashes(12);
    std::vector<CBlockIndex> blocks(12);

    uint256 replacementHash = 9000;
    CBlockIndex replacement;

    ScopedMasternodeTestChain restoreChain;

    for (int i = 0; i < 12; ++i) {
        hashes[i] = 2000 + i;
        blocks[i].nHeight = i;
        blocks[i].pprev =
            i ? &blocks[i - 1] : NULL;
        blocks[i].phashBlock = &hashes[i];
        blocks[i].BuildSkip();
    }

    chainActive.SetTip(&blocks[11]);

    uint256 hash;

    BOOST_REQUIRE(GetBlockHash(hash, 12));
    BOOST_CHECK(hash == hashes[11]);

    replacement.nHeight = 11;
    replacement.pprev = &blocks[10];
    replacement.phashBlock = &replacementHash;
    replacement.BuildSkip();

    // Replace the active tip at the same height.
    chainActive.SetTip(&replacement);

    BOOST_REQUIRE(GetBlockHash(hash, 12));
    BOOST_CHECK(hash == replacementHash);
}


BOOST_AUTO_TEST_CASE(regtest_genesis_validation)
{
    const CChainParams& params =
        Params(CBaseChainParams::REGTEST);

    const CBlock& genesis = params.GenesisBlock();

    const uint256 expectedHash = uint256S(
        "105f4e846983f31e91dcbe77cb114308a"
        "51f37113209b1808c80cf437d180e8a");

    BOOST_CHECK_EQUAL(genesis.nNonce, 20542301U);
    BOOST_CHECK_EQUAL(genesis.nTime, 1516926684U);
    BOOST_CHECK_EQUAL(genesis.nBits, 0x207fffffU);

    BOOST_CHECK(genesis.GetHash() == expectedHash);
    BOOST_CHECK(params.HashGenesisBlock() == expectedHash);

    uint256 target;
    target.SetCompact(genesis.nBits);

    BOOST_CHECK(target > uint256(0));
    BOOST_CHECK(target <= params.ProofOfWorkLimit());
    BOOST_CHECK(genesis.GetHash() <= target);

    CBlock invalidGenesis = genesis;
    invalidGenesis.nNonce = 20542300U;

    BOOST_CHECK(invalidGenesis.GetHash() > target);
}


BOOST_AUTO_TEST_CASE(invalid_pow_not_corruption)
{
    CBlock block = Params().GenesisBlock();

    // A zero difficulty target is invalid.
    block.nBits = 0;

    BOOST_REQUIRE(block.IsProofOfWork());

    CValidationState state;

    BOOST_CHECK(!CheckBlock(
        block, state, true, false, false));

    BOOST_CHECK(state.IsInvalid());
    BOOST_CHECK(!state.CorruptionPossible());
    BOOST_CHECK_EQUAL(
        state.GetRejectReason(), "high-hash");
}


BOOST_AUTO_TEST_CASE(block_reward_value_validation)
{
    LOCK(cs_main);

    const int cycle = GetBudgetPaymentCycleBlocks();

    BOOST_REQUIRE(cycle > 101);

    const int candidateHeight = 101;

    std::vector<uint256> hashes(candidateHeight);
    std::vector<CBlockIndex> blocks(candidateHeight);

    ScopedMasternodeTestChain restoreChain;

    struct ScopedSyncState
    {
        int original;

        ScopedSyncState()
            : original(masternodeSync.RequestedMasternodeAssets)
        {
            masternodeSync.RequestedMasternodeAssets =
                MASTERNODE_SYNC_INITIAL;
        }

        ~ScopedSyncState()
        {
            masternodeSync.RequestedMasternodeAssets =
                original;
        }
    };

    ScopedSyncState restoreSync;

    for (int i = 0; i < candidateHeight; ++i) {
        hashes[i] = 10000 + i;
        blocks[i].nHeight = i;
        blocks[i].pprev =
            i ? &blocks[i - 1] : NULL;
        blocks[i].phashBlock = &hashes[i];
        blocks[i].BuildSkip();
    }

    chainActive.SetTip(&blocks.back());

    BOOST_REQUIRE_EQUAL(
        chainActive.Height(), candidateHeight - 1);

    BOOST_REQUIRE(!masternodeSync.IsSynced());

    BOOST_REQUIRE(candidateHeight % cycle >= 100);

    CBlock block;
    block.hashPrevBlock = hashes.back();

    const CAmount expected = 808 * COIN;

    BOOST_CHECK(IsBlockValueValid(
        block, expected, expected - 1));

    BOOST_CHECK(IsBlockValueValid(
        block, expected, expected));

    BOOST_CHECK(!IsBlockValueValid(
        block, expected, expected + 1));

    BOOST_CHECK(!IsBlockValueValid(
        block, expected, expected + COIN));

    BOOST_CHECK_EQUAL(
        chainActive.Height(), candidateHeight - 1);

    BOOST_CHECK(
        chainActive.Tip() == &blocks.back());
}

BOOST_AUTO_TEST_SUITE_END()
