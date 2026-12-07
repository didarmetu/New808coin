============================================================
New808coin Core v5.2.6.11-GA
Ubuntu 26.04 x86_64
============================================================

SYSTEM REQUIREMENTS

Ubuntu 26.04
64-bit Intel or AMD processor
Internet connection for blockchain synchronization

INSTALLATION

1. Extract the downloaded archive.
2. Open a terminal inside the extracted directory.
3. Install the required runtime dependencies:

   bash install-dependencies.sh

4. Launch the graphical wallet:

   ./new808coin-qt

COMMAND-LINE TOOLS

   ./bin/new808coind
   ./bin/new808coin-cli
   ./bin/new808coin-tx

DEPENDENCIES

OpenSSL 4.1.1 is bundled with this package.
Berkeley DB 4.8.30 is statically linked.

The dependency installer installs required Ubuntu runtime
libraries without replacing the system OpenSSL installation.

TROUBLESHOOTING

Check for missing shared libraries:

   ldd ./new808coin-qt | grep "not found"

For virtual machines experiencing graphics problems, try:

   LIBGL_ALWAYS_SOFTWARE=1 QT_OPENGL=software ./new808coin-qt

WALLET SECURITY

Back up your wallet before upgrading.
Never share your wallet private keys or recovery information.
Allow blockchain synchronization to complete before use.

OFFICIAL RESOURCES

Website:
https://new808coin.com

Source code:
https://github.com/didarmetu/New808coin

Releases:
https://github.com/didarmetu/New808coin/releases

LICENSE

New808coin Core is released under the MIT License.

============================================================
