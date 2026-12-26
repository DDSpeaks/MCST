#pragma once

#include <windows.h>

#include <string>

struct CompatibilityProfile
{
    bool matched = false;
    bool autoAdapted = false;
    bool controlledLearned = false;
    std::wstring name;
    DWORD chartingPeTimestamp = 0;
    unsigned long long chartingImageSize = 0;
    ULONG_PTR strategyVtableRva = 0;
    SIZE_T autoTradingOffset = 0;
    std::wstring source;
    std::wstring diagnostic;
};

/**
 * @brief Returns the path of the external compatibility profile database.
 */
std::wstring GetCompatibilityDatabasePath();

/**
 * @brief Creates the compatibility database with the verified built-in MC16 and MC17 profiles when missing.
 */
bool EnsureCompatibilityDatabase(std::wstring& diagnostic);

/**
 * @brief Selects a verified profile for the detected Charting.dll build.
 *
 * Exact matching uses the PE timestamp and image size. Unknown builds are
 * rejected safely instead of reusing an unverified memory signature.
 */
CompatibilityProfile ResolveCompatibilityProfile(DWORD peTimestamp, unsigned long long imageSize);

/**
 * @brief Retained non-authorizing compatibility stub.
 *
 * Automatic persistence is deliberately disabled. Research reports and
 * structural reads never authorize an exact-build profile.
 */
bool PersistAutoAdaptedCompatibilityProfile(const CompatibilityProfile& profile,
    std::wstring& diagnostic);
