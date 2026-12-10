# New808coin Core v5.2.6.11-GA

## Unified MultiMaster and Stability Release

New808coin Core v5.2.6.11-GA introduces integrated
MultiMaster hosting, live configuration reload,
controller wallet improvements and core stability fixes.

A separate MultiMaster edition is not required.

## MultiMaster Hosting

Multiple masternode identities can be managed by a
single walletless New808coin daemon.

Each identity requires a unique masternode hot key,
eligible collateral and valid controller registration.

Host configuration:

    multimaster=1
    disablewallet=1
    txindex=1

After updating multimaster.conf:

    new808coin-cli multimasterreload
    new808coin-cli multimasterstatus

Configuration changes do not require a daemon restart.

MultiMaster hosts may start with an empty configuration.
Missing configuration files are created automatically.

Hosted identities respect the existing 600-second network
minimum ping interval. Traditional masternode timing
remains unchanged.

## Controller Wallet Improvements

The Masternodes page includes a Reload button next
to Update status.

Reload rereads masternode.conf without restarting
the controller wallet.

Newly configured masternodes can be activated using
the existing start commands.

Command-line equivalent:

    new808coin-cli masternodereload

Existing collateral locks are preserved.

Removing a configuration entry does not automatically
unlock its collateral.

## Wallet Interface Improvements

- Restored Masternodes and Receive page headings.
- Restored the shared Receive page background.
- Consistent translucent headers with rounded corners.
- Updated Transactions History heading.
- Improved masternode countdown label.
- Updated About dialog release information.

## Security and Stability

- Configuration validation and rollback.
- Duplicate alias, collateral and hot-key rejection.
- Protected configuration snapshots.
- Improved masternode manager synchronization.
- Improved hosted ping handling.
- Removal of stale blockchain hash caching.
- Improved blockchain reorganization handling.
- Private-key redaction in configuration listing.
- Improved configuration file creation security.
- Corrected regtest genesis and checkpoint.

## Network and Monetary Policy

Protocol version remains 70966.

Maximum supply remains 21,000,000 N808.

Masternode collateral remains 25,000 N808.

Reward distribution remains:

- Masternodes: 85 percent.
- Proof of Stake: 15 percent.

The reward schedule introduced in v5.2.6.10 remains
the intended monetary policy.

See release-notes-5.2.6.10.md for the mandatory
consensus activation at block 1,000,001.

## Supported Release Platforms

- Windows 11 x86-64.
- Ubuntu 18.04 x86-64.
- Ubuntu 24.04 x86-64.
- Ubuntu 26.04 x86-64.
- macOS Universal (Intel and Apple Silicon).

## Documentation

See multimaster.md and masternode_conf.md.

## Release Verification

Final platform builds, runtime verification and
release package checksums must be completed before
official publication.
