#pragma once

#include <algorithm>
#include <cstddef>
#include <deque>
#include <mutex>
#include <string>
#include <vector>
#include <utility>

namespace mcst
{
    constexpr std::size_t kMaximumDiagnosticItems = 1000;
    constexpr std::size_t kMaximumDiagnosticCharacters = 512 * 1024;
    constexpr std::size_t kMaximumDiagnosticEntryCharacters = 4096;

    inline std::wstring BoundedDiagnosticText(const std::wstring& text)
    {
        if (text.size() <= kMaximumDiagnosticEntryCharacters)
            return text;
        const std::wstring suffix = L" ...[truncated]";
        return text.substr(0, kMaximumDiagnosticEntryCharacters - suffix.size()) + suffix;
    }

    // The oldest entry is evicted first. No file I/O occurs in this class.
    class BoundedDiagnostics
    {
    public:
        void Add(const std::wstring& text)
        {
            std::lock_guard<std::mutex> lock(mutex_);
            auto entry = BoundedDiagnosticText(text);
            if (!entries_.empty() && entries_.back() == entry)
                return;
            characters_ += entry.size();
            entries_.push_back(std::move(entry));
            while (entries_.size() > kMaximumDiagnosticItems ||
                   characters_ > kMaximumDiagnosticCharacters)
            {
                characters_ -= entries_.front().size();
                entries_.pop_front();
            }
        }

        std::vector<std::wstring> Snapshot() const
        {
            std::lock_guard<std::mutex> lock(mutex_);
            return { entries_.begin(), entries_.end() };
        }

    private:
        mutable std::mutex mutex_;
        std::deque<std::wstring> entries_;
        std::size_t characters_ = 0;
    };

    inline BoundedDiagnostics& SessionDiagnostics()
    {
        static BoundedDiagnostics diagnostics;
        return diagnostics;
    }

    template<class History, class TextAccessor>
    void BoundHistory(History& history, TextAccessor textOf,
        std::size_t maximumItems = kMaximumDiagnosticItems)
    {
        if (history.size() > maximumItems)
            history.resize(maximumItems);
        std::size_t characters = 0;
        std::size_t retained = 0;
        for (auto& item : history)
        {
            auto& text = textOf(item);
            text = BoundedDiagnosticText(text);
            if (characters + text.size() > kMaximumDiagnosticCharacters)
                break;
            characters += text.size();
            ++retained;
        }
        history.resize(retained);
    }
}
