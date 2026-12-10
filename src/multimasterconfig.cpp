// Copyright (c) 2026 The New808coin Developers
// Distributed under the MIT software license, see the accompanying
// file COPYING.

#include "multimasterconfig.h"

#include "util.h"

#include <boost/filesystem.hpp>
#include <boost/filesystem/fstream.hpp>

#include <cstdio>
#include <cstring>
#include <sstream>

#ifndef WIN32
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#else
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#include <windows.h>
#include <sddl.h>
#endif



namespace {

FILE* CreatePrivateConfigFile(const std::string& path)
{
#ifndef WIN32
    const int fd = open(
        path.c_str(),
        O_WRONLY | O_CREAT | O_EXCL,
        S_IRUSR | S_IWUSR);

    if (fd < 0)
        return NULL;

    FILE* file = fdopen(fd, "w");

    if (file == NULL)
        close(fd);

    return file;
#else
    // Protect new configuration files from inherited
    // permissions granting access to unrelated users.
    PSECURITY_DESCRIPTOR descriptor = NULL;

    if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(
            L"D:P(A;;FA;;;OW)(A;;FA;;;SY)(A;;FA;;;BA)",
            SDDL_REVISION_1,
            &descriptor,
            NULL))
        return NULL;

    SECURITY_ATTRIBUTES attributes;
    attributes.nLength = sizeof(attributes);
    attributes.lpSecurityDescriptor = descriptor;
    attributes.bInheritHandle = FALSE;

    HANDLE handle = CreateFileA(
        path.c_str(),
        GENERIC_WRITE,
        0,
        &attributes,
        CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL,
        NULL);

    LocalFree(descriptor);

    if (handle == INVALID_HANDLE_VALUE)
        return NULL;

    const int fd = _open_osfhandle(
        reinterpret_cast<intptr_t>(handle),
        _O_WRONLY | _O_BINARY);

    if (fd < 0) {
        CloseHandle(handle);
        return NULL;
    }

    FILE* file = _fdopen(fd, "wb");

    if (file == NULL)
        _close(fd);

    return file;
#endif
}

} // namespace

CMultiMasternodeConfig multiMasternodeConfig;

void CMultiMasternodeConfig::clear()
{
    entries.clear();
}

void CMultiMasternodeConfig::add(
    const std::string& alias,
    const std::string& privKey,
    const std::string& txHash,
    const std::string& outputIndex)
{
    entries.push_back(CEntry(alias, privKey, txHash, outputIndex));
}

bool CMultiMasternodeConfig::read(
    std::string& errorMessage,
    bool createIfMissing)
{
    clear();

    const boost::filesystem::path pathConfig =
        GetMultiMasternodeConfigFile();

    boost::filesystem::ifstream streamConfig(pathConfig);

    if (!streamConfig.good()) {
        if (!createIfMissing ||
            boost::filesystem::exists(pathConfig)) {
            errorMessage =
                "Unable to open multimaster.conf";
            return false;
        }

        FILE* configFile = CreatePrivateConfigFile(pathConfig.string());

        if (configFile != NULL) {
            const std::string header =
                "# New808coin MultiMaster host configuration\n"
                "# Format: alias masternodeprivkey collateral_output_txid collateral_output_index\n"
                "# Example: mn01 MASTERNODE_PRIVATE_KEY COLLATERAL_TXID 0\n";

            const bool written =
                fwrite(header.c_str(), header.size(), 1, configFile) == 1;

            const bool closed =
                fclose(configFile) == 0;

            if (!written || !closed) {
                errorMessage =
                    "Unable to write multimaster.conf";
                return false;
            }
        } else {
            errorMessage =
                "Unable to create multimaster.conf";
            return false;
        }

        return true;
    }

    int lineNumber = 1;

    for (std::string line; std::getline(streamConfig, line); lineNumber++) {
        if (line.empty())
            continue;

        std::istringstream iss(line);
        std::string first;

        if (!(iss >> first))
            continue;

        if (!first.empty() && first[0] == '#')
            continue;

        iss.clear();
        iss.str(line);

        std::string alias;
        std::string privKey;
        std::string txHash;
        std::string outputIndex;
        std::string extra;

        if (!(iss >> alias >> privKey >> txHash >> outputIndex) ||
            ((iss >> extra) && extra[0] != '#')) {
            errorMessage =
                "Could not parse multimaster.conf\n" +
                strprintf("Line: %d", lineNumber);
            return false;
        }

        add(alias, privKey, txHash, outputIndex);
    }

    if (streamConfig.bad() || !streamConfig.eof()) {
        errorMessage =
            "Unable to read complete multimaster.conf";
        return false;
    }

    return true;
}
