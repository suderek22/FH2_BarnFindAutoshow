#include "fh2mod.h"
#include "version.h"

#include <windows.h>
#include <cstddef>
#include <cstdio>
#include <cstring>

namespace {
constexpr std::size_t kStockSql = 0x1F1A9D0;
constexpr std::size_t kStockSqlLength = 0x50C;
constexpr char kStockFilter[] = "AND NOT IsBarnFind AND IsCarVisible(Garage.ModelId)";
constexpr char kAutoshowFilter[] =
    "AND (NOT IsBarnFind OR Garage.Id IN (358,637,1485,1524,1529,1536,1578,2049,2147,2151,2161))"
    " AND IsCarVisible(Garage.ModelId)";
constexpr std::size_t kFilterOffset = kStockSqlLength - (sizeof kStockFilter - 1);
constexpr char kManufacturerOrder[] =
    " ORDER BY ManufacturerMakeName COLLATE LOCALIZED_NOCASE, Year DESC, PerformanceIndex DESC";
constexpr char kModelOrder[] = " ORDER BY Garage.ModelId DESC";
constexpr unsigned char kRdxSite[] = {0x48, 0x8D, 0x8D, 0x00, 0x01, 0x00, 0x00};
constexpr unsigned char kR8Site[] = {0xBA, 0x00, 0x08, 0x00, 0x00};

struct QuerySite {
    std::size_t rva;
    const unsigned char* expected;
    std::size_t expectedSize;
    uint64_t FH2Context::*formatRegister;
    const char* orderBy;
    const char* name;
    char replacement[kFilterOffset + sizeof kAutoshowFilter + sizeof kManufacturerOrder]{};
    volatile LONG logged{};
};

QuerySite sites[] = {
    {0xC1647C, kR8Site, sizeof kR8Site, &FH2Context::r8, kManufacturerOrder,
     "Barn Find Autoshow query at C1647C"},
    {0xC2F053, kRdxSite, sizeof kRdxSite, &FH2Context::rdx, kModelOrder,
     "Barn Find Autoshow query at C2F053"},
    {0xC2F5C8, kRdxSite, sizeof kRdxSite, &FH2Context::rdx, kManufacturerOrder,
     "Barn Find Autoshow query at C2F5C8"},
};

const FH2ModApi* api;
FH2Mod* mod;
const char* stockSql;

void ReplaceAutoshowFilter(FH2Context* ctx, void* user) {
    auto& site = *static_cast<QuerySite*>(user);
    auto& reg = ctx->*(site.formatRegister);
    const auto* format = reinterpret_cast<const char*>(reg);
    if (api->playing_online() || !format ||
        std::strncmp(format, stockSql, kStockSqlLength) != 0 ||
        std::strcmp(format + kStockSqlLength, site.orderBy) != 0)
        return;

    reg = reinterpret_cast<uint64_t>(site.replacement);
    if (InterlockedCompareExchange(&site.logged, 1, 0) == 0) {
        char message[96];
        std::snprintf(message, sizeof message, "%s applied", site.name);
        api->log(mod, message);
    }
}

DWORD WINAPI Install(LPVOID) {
    auto* base = static_cast<unsigned char*>(api->wait_for_code(INFINITE));
    if (!base)
        return 0;

    stockSql = reinterpret_cast<const char*>(base + kStockSql);
    if (std::memchr(stockSql, '\0', kStockSqlLength) ||
        std::memcmp(stockSql + kFilterOffset, kStockFilter, sizeof kStockFilter) != 0) {
        api->log(mod, "Autoshow SQL differs from the supported FH2 build");
        return 0;
    }

    for (auto& site : sites) {
        if (std::memcmp(base + site.rva, site.expected, site.expectedSize) != 0) {
            char message[96];
            std::snprintf(message, sizeof message, "%s differs from the supported FH2 build", site.name);
            api->log(mod, message);
            continue;
        }
        std::memcpy(site.replacement, stockSql, kFilterOffset);
        std::memcpy(site.replacement + kFilterOffset, kAutoshowFilter, sizeof kAutoshowFilter - 1);
        std::memcpy(site.replacement + kFilterOffset + sizeof kAutoshowFilter - 1, site.orderBy,
                    std::strlen(site.orderBy) + 1);
        auto* hook = api->hook_instruction(mod, site.name, base + site.rva, ReplaceAutoshowFilter, &site);
        if (hook)
            api->enable_hooks(mod, hook);
    }
    return 0;
}
}

FH2MOD_EXPORT int fh2mod_init(const FH2ModApi* platform) {
    if (platform->api_version < 9)
        return 1;
    api = platform;
    FH2ModInfo info{};
    info.size = sizeof info;
    info.name = "Barn Finds in Autoshow";
    info.version = BARN_FIND_AUTOSHOW_VERSION;
    info.platform_version = "2.8.0";
    info.github_repo = "suderek22/FH2_BarnFindAutoshow";
    info.check_updates = 1;
    info.offline_only = 1;
    mod = api->register_mod(&info);
    if (!mod)
        return 1;
    HANDLE worker = CreateThread(nullptr, 0, Install, nullptr, 0, nullptr);
    if (!worker)
        return 1;
    CloseHandle(worker);
    return 0;
}
