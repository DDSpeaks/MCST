#include "../MCST.Shared/BoundedDiagnostics.h"
#include "../MCST.Shared/CompatibilityLearningPolicy.h"
#include "../MCST.Shared/ControlledLearning.h"
#include "../MCST.Shared/LearningResourceBudget.h"
#include "../MCST.Shared/LearningSessionPolicy.h"
#include "../MCST.Shared/MultiChartsProcessPolicy.h"
#include <limits>
#include "../MCST.Shared/TrackerValidationPolicy.h"
#include "../MCST.Shared/ActivityHistory.h"
#include <atomic>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>

namespace
{
    void Require(bool passed, const char* description)
    {
        if (!passed) throw std::runtime_error(description);
    }
    struct Object { std::uintptr_t address; std::vector<unsigned char> bytes; };
    struct Candidate { std::uintptr_t rva; std::vector<Object> objects; };
    struct Process
    {
        std::uint32_t processId = 1, peTimestamp = 123;
        std::uintptr_t chartingBase = 0x10000;
        std::size_t chartingSize = 0x1000;
        std::vector<Candidate> candidates;
    };
    struct Snapshot { std::vector<Process> processes; };
    struct Key { std::uintptr_t rva = 0x100; std::size_t offset = 16; };
    struct Score { Key key; int exact = 4, ambiguous = 0, unchanged = 0; };
    std::vector<Snapshot> ValidLearning()
    {
        std::vector<Snapshot> result;
        for (int i = 0; i < 5; ++i)
        {
            Object first{0x20000, std::vector<unsigned char>(32, 0)};
            Object second{0x30000, std::vector<unsigned char>(32, 0)};
            first.bytes[16] = static_cast<unsigned char>(i % 2 == 0 ? 1 : 0);
            Process process;
            process.candidates.push_back({0x100, {first, second}});
            result.push_back({{process}});
        }
        return result;
    }
}

void RunPortablePolicyTests()
{
    Require(mcst::IsApprovedAutoTradingProfileMode(L"verified", false), "Verified exact profile rejected");
    Require(mcst::IsApprovedAutoTradingProfileMode(L"controlled_learned", false), "Historical controlled exact profile rejected");
    Require(!mcst::IsApprovedAutoTradingProfileMode(L"auto_adapted", false), "Unapproved structural profile accepted");
    Require(mcst::IsApprovedAutoTradingProfileMode(L"auto_adapted", true), "Explicitly approved exact profile rejected");
    Require(!mcst::IsApprovedAutoTradingProfileMode(L"unknown", true), "Unknown compatibility mode accepted");
    Require(mcst::IsAutoTradingAggregateReadValid(2, 2, 5, 0, 0), "Known all OFF must be distinguishable from UNKNOWN");
    Require(mcst::IsAutoTradingAggregateReadValid(2, 2, 5, 4, 0), "Complete valid aggregate rejected");
    Require(!mcst::IsAutoTradingAggregateReadValid(2, 1, 5, 4, 0), "Mixed partial aggregate accepted");
    Require(!mcst::IsAutoTradingAggregateReadValid(2, 2, 5, 4, 1), "Read failure accepted");
    Require(!mcst::IsAutoTradingAggregateReadValid(0, 0, 0, 0, 0), "No MC process treated as OFF");
    Require(!mcst::IsAutoTradingAggregateReadValid(2, 2, 0, 0, 0), "No chart objects treated as OFF");
    mcst::TrackerValidationProgress validation;
    Require(!validation.CanRead(0,1) && !validation.CanCommit(), "Inactive Tracker session accepted");
    validation.active=true;
    Require(!validation.CanRead(0,3) && !validation.CanRead(4,1), "Skipped/out-of-range Tracker page accepted");
    for(std::size_t page=0;page<4;++page) {
        Require(validation.ReadPassed(page,1,1,false), "Cell stage rejected");
        Require(validation.ReadPassed(page,2,1,false), "Row stage rejected");
        Require(!validation.ReadPassed(page,3,1,false), "Partial table advanced session");
        Require(validation.ReadPassed(page,3,page==0?2:0,true), "Complete table rejected");
        Require(!validation.Confirm(page,999,true,true), "Wrong observed count accepted");
        Require(!validation.Confirm(page,validation.rows[page],false,true), "Wrong observed sample accepted");
        Require(!validation.Confirm(page,validation.rows[page],true,false), "Unchecked comparison accepted");
        Require(validation.Confirm(page,validation.rows[page],true,true), "Valid comparison rejected");
        if(page<3)Require(!validation.CanCommit(), "History confirmation was bypassed");
    }
    Require(validation.CanCommit(), "Complete non-empty validated session cannot commit");
    validation.Invalidate();Require(!validation.CanCommit(), "Invalidated session can commit");
    validation.active=true;validation.rows={};Require(!validation.CanCommit(), "All-empty validation can commit");
    const std::string escapedInput="tab\tline\nslash\\return\r";
    std::string decoded;
    Require(mcst::ValidationUnescape(mcst::ValidationEscape(escapedInput),decoded)&&decoded==escapedInput,
        "Validation text did not round-trip");
    Require(!mcst::ValidationUnescape("bad\\x",decoded)&&!mcst::ValidationUnescape("bad\\",decoded),
        "Malformed validation escapes accepted");
    std::size_t number=0;
    Require(mcst::ValidationUnsigned("0",number)&&number==0&&mcst::ValidationUnsigned("4096",number)&&number==4096,
        "Valid validation number rejected");
    Require(!mcst::ValidationUnsigned("-1",number)&&!mcst::ValidationUnsigned("1junk",number)&&
        !mcst::ValidationUnsigned("99999999999",number), "Malformed validation number accepted");

    const wchar_t* provisionalOrSupported[] = {
        L"", L"Waiting", L"Checking...", L"UNKNOWN", L"Read unavailable",
        L"Verified", L"Auto-adapted", L"Limited", L"Disabled"
    };
    for (const auto* value : provisionalOrSupported)
        Require(!mcst::ShouldOfferCompatibilityLearning(value),
            "Learning button offered before confirmed compatibility failure");
    Require(mcst::ShouldOfferCompatibilityLearning(L"Update required"),
        "Learning button missing after confirmed compatibility failure");
    using Limit = mcst::LearningResourceLimit;
    const auto objectCapacity = mcst::kLearningSnapshotObjectBytes / mcst::kLearningObjectPrefixBytes;
    Require(mcst::CheckLearningObjectBudget(0, 0) == Limit::None, "Empty budget rejected");
    Require(mcst::CheckLearningObjectBudget(20000, 5000) == Limit::None,
        "Population larger than both former limits rejected");
    Require(mcst::CheckLearningObjectBudget(objectCapacity - 1, 65535) == Limit::None,
        "Last complete object within both limits rejected");
    Require(mcst::CheckLearningObjectBudget(objectCapacity, 0) == Limit::ObjectBytes,
        "Object-data limit not enforced");
    Require(mcst::CheckLearningObjectBudget(0, 65536) == Limit::Candidates,
        "Candidate limit not enforced");
    Require(mcst::CheckLearningObjectBudget((std::numeric_limits<std::size_t>::max)(), 0)
        == Limit::ObjectBytes, "Counter overflow bypassed budget");
    Require(mcst::CheckLearningObjectBudget(0, (std::numeric_limits<std::size_t>::max)())
        == Limit::Candidates, "Oversized candidate count bypassed budget");
    mcst::MultiChartsHealthSnapshot processes;
    const unsigned long examplePids[] = {10176, 10396, 10584, 12244, 17148};
    for (auto pid : examplePids)
    {
        mcst::MultiChartsProcessStatus process;
        process.processId = pid;
        process.mainWindowFound = pid != 10396;
        process.responsive = process.mainWindowFound;
        processes.processes.push_back(process);
    }
    mcst::ClassifyMultiChartsProcesses(processes);
    Require(processes.processCount == 5 && processes.mainWindowProcessCount == 4 &&
        processes.otherProcessCount == 1 && processes.unresponsiveProcessCount == 0,
        "Four MC windows plus one no-window process misclassified");
    Require(processes.value == L"4 instances + 1 other MC process", "Mixed process summary incorrect");
    Require(mcst::DescribeMultiChartsProcessWindows(processes) ==
        L"Main-window PIDs: 10176, 10584, 12244, 17148; no-main-window PIDs: 10396",
        "PID classification incorrect");
    Require(std::wstring(mcst::MainWindowStatusText(processes.processes[1])) ==
        L"No main window; UI response not tested", "Missing window reported as hung");
    processes.processes[2].responsive = false;
    mcst::ClassifyMultiChartsProcesses(processes);
    Require(processes.unresponsiveProcessCount == 1 && processes.processCount == 5,
        "Real unresponsive main window lost or no-window process double counted");
    Require(mcst::DescribeMultiChartsProcessWindows(processes).find(
        L"unresponsive-window PIDs: 10584") != std::wstring::npos, "Unresponsive PID missing");
    Require(std::wstring(mcst::MainWindowStatusText(processes.processes[2])) ==
        L"Main window not responding", "Real hung window mislabeled");
    processes.processes.clear();
    mcst::ClassifyMultiChartsProcesses(processes);
    Require(processes.processCount == 0 && processes.mainWindowProcessCount == 0 &&
        processes.otherProcessCount == 0 && processes.unresponsiveProcessCount == 0 &&
        processes.value == L"0 instances", "Empty process set retained previous counts");
    mcst::MultiChartsProcessStatus one;
    one.processId = 42;
    processes.processes.push_back(one);
    mcst::ClassifyMultiChartsProcesses(processes);
    Require(processes.value == L"0 instances + 1 other MC process" &&
        processes.unresponsiveProcessCount == 0, "No-window-only set incorrectly responsive/hung");
    processes.processes[0].mainWindowFound = true;
    processes.processes[0].responsive = true;
    mcst::ClassifyMultiChartsProcesses(processes);
    Require(processes.value == L"1 instance" && processes.otherProcessCount == 0,
        "Main-window appearance not reflected");
    Require(std::wstring(mcst::MainWindowStatusText(processes.processes[0])) ==
        L"Main window responsive", "Responsive window label incorrect");
    int missing = 0, unresponsive = 0;
    for (int sample = 1; sample <= 3; ++sample)
    {
        mcst::UpdateMainWindowObservation(false, false, missing, unresponsive);
        Require(missing == sample && unresponsive == 0, "Missing window advanced unresponsive history");
        Require(mcst::MainWindowHealth(false, false, unresponsive) ==
            mcst::HealthState::Healthy,
            "No-window process generated a warning");
    }
    mcst::UpdateMainWindowObservation(true, false, missing, unresponsive);
    Require(missing == 0 && unresponsive == 1 && mcst::MainWindowHealth(true, false, unresponsive) == mcst::HealthState::Healthy,
        "New unresponsive window inherited missing-window samples");
    mcst::UpdateMainWindowObservation(true, false, missing, unresponsive);
    mcst::UpdateMainWindowObservation(true, false, missing, unresponsive);
    Require(mcst::MainWindowHealth(true, false, unresponsive) == mcst::HealthState::Critical,
        "Three unresponsive-window observations no longer critical");
    mcst::UpdateMainWindowObservation(false, false, missing, unresponsive);
    Require(missing == 1 && unresponsive == 0, "Disappearing window retained hung history");
    mcst::UpdateMainWindowObservation(true, true, missing, unresponsive);
    Require(missing == 0 && unresponsive == 0, "Responsive recovery did not reset histories");
    for (int sample = 0; sample < 100; ++sample)
        mcst::UpdateMainWindowObservation(false, false, missing, unresponsive);
    Require(missing == 3 && unresponsive == 0, "Missing-window threshold counter not bounded");
    Require(mcst::MainWindowHealth(false, false, unresponsive) == mcst::HealthState::Healthy,
        "Persistent no-window process generated a warning");
    Require(mcst::MainWindowHealth(false, false, 3) == mcst::HealthState::Healthy,
        "Stale responsiveness count warned for a no-window process");
    Require(mcst::MainWindowHealth(true, true, 3) == mcst::HealthState::Healthy,
        "Recovered window inherited old unresponsive state");
    const Score score;
    const auto valid = ValidLearning();
    Require(mcst::IsLearnableControlledField(valid, score, 4), "Valid ON/OFF learning rejected");
    auto altered = valid;
    altered.back().processes[0].peTimestamp++;
    Require(!mcst::IsLearnableControlledField(altered, score, 4), "Changed DLL fingerprint accepted");
    altered = valid;
    altered[2].processes[0].candidates[0].objects[0].address++;
    Require(!mcst::IsLearnableControlledField(altered, score, 4), "Changed object identity accepted");
    altered = valid;
    altered[2].processes[0].candidates[0].objects.pop_back();
    Require(!mcst::IsLearnableControlledField(altered, score, 4), "Changed population accepted");
    altered = valid;
    for (auto& snap : altered)
        snap.processes[0].candidates[0].objects[0].bytes[16] ^= 1;
    Require(!mcst::IsLearnableControlledField(altered, score, 4), "Inverse boolean accepted");
    altered = valid;
    altered[3].processes[0].candidates[0].objects[1].bytes[16] = 2;
    Require(!mcst::IsLearnableControlledField(altered, score, 4), "Non-boolean field accepted");
    altered = valid;
    altered[1].processes[0].candidates[0].objects[1].bytes[16] = 1;
    Require(!mcst::IsLearnableControlledField(altered, score, 4), "Two changed objects accepted");
    Require(!mcst::IsLearnableControlledField(valid, score, 3), "Too few transitions accepted");
    Require(!mcst::UniqueControlledField(valid, std::vector<Score>{score, score}, 4), "Ambiguous fields accepted");
    Require(mcst::ShouldContinueAmbiguousLearning(2, 5, 9), "Ambiguous learning did not allow remaining captures");
    Require(!mcst::ShouldContinueAmbiguousLearning(2, 9, 9), "Ambiguous learning exceeded snapshot limit");
    Require(!mcst::ShouldContinueAmbiguousLearning(1, 5, 9), "Unique candidate incorrectly requested more captures");
    Require(!mcst::ShouldContinueAmbiguousLearning(0, 5, 9), "No-candidate result incorrectly requested more captures");
    const std::vector<Score> scores{score};
    Require(mcst::UniqueControlledField(valid, scores, 4) == &scores[0], "Unique field not selected");

    mcst::BoundedDiagnostics diagnostics;
    for (int i = 0; i < 3000; ++i) diagnostics.Add(std::to_wstring(i));
    auto entries = diagnostics.Snapshot();
    Require(entries.size() == 1000 && entries.front() == L"2000" && entries.back() == L"2999",
        "Diagnostic eviction order/limit failed");
    diagnostics.Add(L"2999");
    Require(diagnostics.Snapshot().size() == 1000, "Consecutive diagnostic duplicate retained");
    for (int i = 0; i < 2000; ++i) diagnostics.Add(std::to_wstring(i) + std::wstring(10000, L'x'));
    entries = diagnostics.Snapshot();
    std::size_t characters = 0;
    for (const auto& entry : entries)
    {
        Require(entry.size() <= mcst::kMaximumDiagnosticEntryCharacters, "Oversized diagnostic entry retained");
        characters += entry.size();
    }
    Require(characters <= mcst::kMaximumDiagnosticCharacters && entries.size() < 1000,
        "Diagnostic character budget exceeded");

    mcst::BoundedDiagnostics concurrent;
    std::vector<std::thread> writers;
    for (int i = 0; i < 4; ++i)
        writers.emplace_back([&concurrent, i]() {
            for (int j = 0; j < 5000; ++j) concurrent.Add(std::to_wstring(i) + L":" + std::to_wstring(j));
        });
    for (auto& writer : writers) writer.join();
    Require(concurrent.Snapshot().size() <= 1000, "Concurrent diagnostic budget exceeded");

    std::vector<mcst::ActivityItem> history;
    const auto now = std::chrono::system_clock::now();
    for (int i = 0; i < 1500; ++i)
        history.push_back({now - std::chrono::seconds(i), mcst::HealthState::Healthy, std::wstring(4096, L'x')});
    mcst::MergeActivityHistory(history, {}, 1000);
    characters = 0;
    for (const auto& entry : history) characters += entry.text.size();
    Require(history.size() <= 1000 && characters <= mcst::kMaximumDiagnosticCharacters,
        "Merged activity history exceeded budget");
}

#ifdef MCST_PORTABLE_TEST_MAIN
int main()
{
    try { RunPortablePolicyTests(); std::cout << "Portable discovery and retention tests passed.\n"; }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
#endif
