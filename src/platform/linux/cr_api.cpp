#define CR_API_EXPORTS
#include "cr_api.h"
#include "cloud_intercept.h"
#include "cloud_hooks.h"
#include "cloud_storage.h"
#include "http_server.h"
#include "rpc_handlers.h"
#include "protobuf.h"
#include "stats_handlers.h"
#include "stats_store.h"
#include "metadata_sync.h"
#include "pending_ops_journal.h"
#include "log.h"

#include <atomic>
#include <cstring>
#include <mutex>
#include <optional>
#include <string>

namespace {
std::mutex g_mutex;
std::atomic<bool> g_initialized{false};
std::atomic<bool> g_statsApiActive{false};
}

extern "C" bool CR_InitCloudSave(const char* steamPath, CR_NotifyFn notify) {
    (void)notify;
    if (!steamPath) return false;

    std::lock_guard lock(g_mutex);
    if (g_initialized.load(std::memory_order_acquire)) return true;

    CloudIntercept::SetSteamPath(steamPath);
    CloudHooks::InitializeForHost();
    if (!CloudIntercept::GetSteamPath().empty()) {
        HttpServer::SetAccountId(CloudIntercept::GetAccountId());
    }
    g_initialized.store(true, std::memory_order_release);
    LOG("[CR_API] Linux host initialization complete");
    return true;
}

extern "C" bool CR_HandleCloudRpc(const char* method, uint32_t appId,
                                  uint32_t accountId, const uint8_t* reqBody,
                                  uint32_t reqLen, uint8_t* respBuf,
                                  uint32_t respMaxLen, uint32_t* respLen,
                                  int32_t* eresult) {
    if (!respLen || !eresult || !method || !respBuf) return false;
    *respLen = 0;
    *eresult = CloudIntercept::kEResultFail;
    if (!g_initialized.load(std::memory_order_acquire)) return false;
    if (!reqBody && reqLen != 0) return false;
    if (!CloudIntercept::IsNamespaceApp(appId)) return false;

    if (accountId != 0 && CloudIntercept::GetAccountId() == 0) {
        CloudIntercept::SetAccountId(accountId);
        HttpServer::SetAccountId(accountId);
    }

    const auto fields = PB::Parse(reqBody, reqLen);
    using namespace CloudIntercept;
    std::optional<RpcResult> result;
    if (strcmp(method, RPC_GET_CHANGELIST) == 0) result = HandleGetChangelist(appId, fields);
    else if (strcmp(method, RPC_LAUNCH_INTENT) == 0) result = HandleLaunchIntent(appId, fields);
    else if (strcmp(method, RPC_SUSPEND_SESSION) == 0) result = HandleSuspendSession(appId, fields);
    else if (strcmp(method, RPC_RESUME_SESSION) == 0) result = HandleResumeSession(appId, fields);
    else if (strcmp(method, RPC_QUOTA_USAGE) == 0) result = HandleQuotaUsage(appId, fields);
    else if (strcmp(method, RPC_BEGIN_BATCH) == 0) result = HandleBeginBatch(appId, fields);
    else if (strcmp(method, RPC_BEGIN_UPLOAD) == 0) result = HandleBeginFileUpload(appId, fields);
    else if (strcmp(method, RPC_COMMIT_UPLOAD) == 0) result = HandleCommitFileUpload(appId, fields);
    else if (strcmp(method, RPC_COMPLETE_BATCH) == 0) result = HandleCompleteBatch(appId, fields);
    else if (strcmp(method, RPC_FILE_DOWNLOAD) == 0) result = HandleFileDownload(appId, fields);
    else if (strcmp(method, RPC_DELETE_FILE) == 0) result = HandleDeleteFile(appId, fields);
    else if (strcmp(method, StatsHandlers::RPC_GET_USER_STATS) == 0 &&
             MetadataSync::syncAchievements.load(std::memory_order_relaxed))
        result = StatsHandlers::HandleGetUserStats(appId, fields);
    else if (strcmp(method, StatsHandlers::RPC_GET_LAST_PLAYED) == 0 &&
             MetadataSync::syncPlaytime.load(std::memory_order_relaxed))
        result = StatsHandlers::HandleGetLastPlayedTimes(fields);
    else if (strcmp(method, RPC_EXIT_SYNC) == 0 || strcmp(method, RPC_SYNC_STATS) == 0) {
        if (strcmp(method, RPC_EXIT_SYNC) == 0 && accountId != 0) {
            uint64_t clientId = 0;
            bool uploadsCompleted = false;
            bool uploadsRequired = false;
            if (auto* f = PB::FindField(fields, 2)) clientId = f->varintVal;
            if (auto* f = PB::FindField(fields, 3)) uploadsCompleted = f->varintVal != 0;
            if (auto* f = PB::FindField(fields, 4)) uploadsRequired = f->varintVal != 0;
            PendingOpsJournal::RecordExitSyncState(accountId, appId,
                uploadsCompleted, uploadsRequired, clientId);
            if (MetadataSync::syncPlaytime.load(std::memory_order_relaxed))
                StatsStore::EndSession(appId);
        }
        *eresult = CloudIntercept::kEResultOK;
        return true;
    }

    if (!result) return false;
    const auto& body = result->body.Data();
    if (body.size() > respMaxLen) return false;
    if (!body.empty()) std::memcpy(respBuf, body.data(), body.size());
    *respLen = static_cast<uint32_t>(body.size());
    *eresult = result->eresult;
    return true;
}

extern "C" void CR_AddApp(uint32_t appId) { CloudIntercept::AddNamespaceApp(appId); }
extern "C" void CR_RemoveApp(uint32_t appId) { CloudIntercept::RemoveNamespaceApp(appId); }
extern "C" bool CR_IsApp(uint32_t appId) { return CloudIntercept::IsNamespaceApp(appId); }
extern "C" void CR_SetAccountId(uint32_t accountId) {
    if (accountId == 0) return;
    CloudIntercept::SetAccountId(accountId);
    HttpServer::SetAccountId(accountId);
}
extern "C" void CR_SetApps(const uint32_t* appIds, uint32_t count) {
    size_t added = 0, removed = 0;
    CloudIntercept::SetNamespaceApps(appIds, count, &added, &removed);
    LOG("[CR_API] SetApps: %u app(s), added=%zu removed=%zu", count, added, removed);
}
extern "C" void CR_DrainPlaytimeUpdates(void) {}
extern "C" bool CR_InstallVtableHooks(void) { return false; }
extern "C" void CR_EnableStatsSync(bool, bool) { g_statsApiActive.store(true); }
extern "C" void CR_NotifyAppRunning(uint32_t appId, bool running) {
    if (!g_initialized.load() || !MetadataSync::syncPlaytime.load() ||
        !CloudIntercept::IsNamespaceApp(appId)) return;
    if (running) StatsStore::StartSession(appId);
    else StatsStore::EndSession(appId);
}
extern "C" void CR_NotifyStatsStored(uint32_t appId) {
    if (!g_initialized.load() || !MetadataSync::syncAchievements.load() ||
        !CloudIntercept::IsNamespaceApp(appId)) return;
    StatsStore::CaptureNativeUnlocksFrom(appId, appId);
}
extern "C" void CR_NotifyStatsStoredFrom(uint32_t appId, uint32_t nativeAppId) {
    if (!g_initialized.load() || !MetadataSync::syncAchievements.load() ||
        !CloudIntercept::IsNamespaceApp(appId) || nativeAppId == 0) return;
    StatsStore::CaptureNativeUnlocksFrom(appId, nativeAppId);
}
extern "C" bool CR_GetPlaytime(uint32_t appId, CR_PlaytimeInfo* out) {
    if (!out || !g_initialized.load()) return false;
    const auto pt = StatsStore::GetPlaytime(appId);
    if (pt.minutesForever == 0 && pt.lastPlayedTime == 0) return false;
    out->minutesForever = pt.minutesForever;
    out->minutesLastTwoWeeks = pt.minutesLastTwoWeeks;
    out->lastPlayedTime = pt.lastPlayedTime;
    out->playtimeWindows = pt.playtimeWindows;
    out->playtimeMac = pt.playtimeMac;
    out->playtimeLinux = pt.playtimeLinux;
    return true;
}
extern "C" uint32_t CR_GetAchievements(uint32_t appId, CR_AchievementBlock* out,
                                        uint32_t maxBlocks) {
    if (!out || maxBlocks == 0 || !g_initialized.load()) return 0;
    const auto stats = StatsStore::Snapshot(appId);
    uint32_t count = 0;
    for (const auto& src : stats.achievements) {
        if (count >= maxBlocks) break;
        out[count].statId = src.statId;
        out[count].bits = src.bits;
        for (int i = 0; i < 32; ++i) out[count].unlockTimes[i] = src.unlockTimes[i];
        ++count;
    }
    return count;
}
extern "C" void CR_Shutdown(void) {
    std::lock_guard lock(g_mutex);
    if (!g_initialized.exchange(false)) return;
    CloudHooks::BeginShutdown();
    StatsHandlers::Shutdown();
    CloudStorage::Shutdown();
    HttpServer::Stop();
    CloudIntercept::Shutdown();
}
