#pragma once
// Linux cloud_intercept.h - matches Windows API surface for common/ code

#include "cloud_metadata_paths.h"
#include "common.h"

namespace CloudIntercept {

// Initialize the Linux intercept layer. When loadLegacySlssteam is false, app
// registration is supplied by the host through CR_SetApps instead of SLSsteam.
void InitLinux(bool loadLegacySlssteam = true);

// Check if an appId is a managed namespace app (from SLSsteam AdditionalApps)
bool IsNamespaceApp(uint32_t appId);
bool HasNamespaceApps();

// Snapshot of all managed namespace app IDs.
std::vector<uint32_t> GetNamespaceApps();

// Register a namespace app directly, bypassing legacy config discovery.
void AddNamespaceApp(uint32_t appId);
void RemoveNamespaceApp(uint32_t appId);
void SetNamespaceApps(const uint32_t* appIds, uint32_t count,
                      size_t* outAdded, size_t* outRemoved);

// Get the Steam installation path (with trailing slash)
std::string GetSteamPath();

// Get the 32-bit account ID from the captured SteamID
uint32_t GetAccountId();

// Set the account ID (called by Linux hook layer when first RPC is intercepted)
void SetAccountId(uint32_t id);

// Set the Steam path (called by Linux hook layer during init)
void SetSteamPath(const std::string& path);

// Signal shutdown
void Shutdown();

} // namespace CloudIntercept
