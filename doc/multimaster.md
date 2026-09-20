# New808coin MultiMaster host

MultiMaster mode allows one `new808coind` process to maintain the pings for
multiple masternode identities. The hosted identities share the blockchain,
transaction index, network connections and other full-node resources.

The controller wallet remains separate. It owns the collateral and performs
the initial masternode registration or broadcast. Never copy collateral wallet
private keys or `wallet.dat` to the MultiMaster host.

## Host configuration

Add the following to the host's `new808coin.conf`:

```ini
server=1
daemon=1
listen=1
txindex=1

disablewallet=1
staking=0
multimaster=1
```

`multimaster=1` cannot be combined with `masternode=1` and requires
`disablewallet=1`. If transaction indexing was not already enabled, restart
once with `-reindex` after setting `txindex=1`.

The normal `masternode.conf` belongs on the controller wallet. The host uses a
separate file named `multimaster.conf` in its data directory. A different path
can be selected with:

```text
-multimasterconf=/path/to/multimaster.conf
```

## multimaster.conf

Each non-comment line contains four space-separated fields:

```text
alias masternodeprivkey collateral_output_txid collateral_output_index
```

Example:

```text
mn01 MASTERNODE_PRIVATE_KEY COLLATERAL_TXID 0
mn02 MASTERNODE_PRIVATE_KEY COLLATERAL_TXID 1
```

The alias, hot masternode private key, collateral transaction ID and output
index must match the corresponding controller entry. The public service
address is learned from the broadcast already created by the controller.

MultiMaster rejects duplicate aliases, collateral outputs and hot private
keys. It also verifies that each configured hot key matches the registered
masternode entry before relaying a ping.

Protect the file because it contains masternode hot private keys:

```bash
chmod 600 multimaster.conf
```

## Activation

Start the MultiMaster host and allow it to synchronize. Then start each alias
from the controller wallet using the normal controller command:

```bash
new808coin-cli startmasternode alias false ALIAS
```

Once the broadcasts appear in the host's masternode list, the host begins
maintaining their pings. After a host restart, registered identities resume
without another controller start once synchronization completes.

## Status

Check the identities hosted by the local daemon:

```bash
new808coin-cli multimasterstatus
```

The response reports each identity and these summary fields:

- `enabled`
- `loaded`
- `registered`
- `host_pinged`
- `unregistered`
- `waiting_for_host_ping`
- `errors`

Network-wide information remains available through:

```bash
new808coin-cli getmasternodecount
new808coin-cli listmasternodes
new808coin-cli mnsync status
```

`getmasternodestatus` and `masternodedebug` describe the legacy
single-masternode mode and should not be used as the MultiMaster health check.
