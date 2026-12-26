#include "search.hpp"
#include "usage_history.hpp"

#include <algorithm>
#include <cctype>
#include <compare>
#include <optional>

namespace
{
    enum class Match { exact, prefix, initials, substring, subsequence };

    struct Rank
    {
        Match match;
        size_t gaps = 0;
        size_t start = 0;
        auto operator<=>(const Rank&) const = default;
    };

    std::string lowercase(std::string_view text)
    {
        std::string result(text);
        for (char& c : result)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return result;
    }

    std::optional<Rank> rankName(const std::string& name, const std::string& query)
    {
        if (name == query)
            return Rank{Match::exact};
        if (name.starts_with(query))
            return Rank{Match::prefix};
        if (query == "cmd" && name == "command prompt")
            return Rank{Match::initials};

        std::string initials;
        bool wordStart = true;
        for (unsigned char c : name)
        {
            const bool inWord = std::isalnum(c) || c >= 128;
            if (inWord && wordStart)
                initials.push_back(static_cast<char>(c));
            wordStart = !inWord;
        }
        if (initials.starts_with(query))
            return Rank{Match::initials, initials.size() - query.size()};

        const auto position = name.find(query);
        if (position != std::string::npos)
            return Rank{Match::substring, 0, position};

        // Try every possible start so an early, scattered match doesn't mask a tighter one.
        std::optional<Rank> best;
        for (auto start = name.find(query.front()); start != std::string::npos;
             start = name.find(query.front(), start + 1))
        {
            auto end = start;
            for (size_t i = 1; i < query.size(); ++i)
            {
                end = name.find(query[i], end + 1);
                if (end == std::string::npos)
                    return best;
            }
            const Rank candidate{Match::subsequence, end - start + 1 - query.size(), start};
            if (!best || candidate < *best)
                best = candidate;
        }
        return best;
    }
}

std::vector<const Application*> filterApps(
    const std::vector<Application>& applications, std::string_view query,
    const UsageHistory* history)
{
    std::vector<const Application*> matches;
    matches.reserve(applications.size());
    if (query.empty() && !history)
    {
        for (const auto& app : applications)
            matches.push_back(&app);
        return matches;
    }

    struct Result { Rank rank; Usage usage; const Application* app; };
    std::vector<Result> ranked;
    ranked.reserve(applications.size());
    const auto needle = lowercase(query);
    for (const auto& app : applications)
    {
        const auto rank = needle.empty() ? std::optional{Rank{Match::exact}}
                                         : rankName(lowercase(app.name), needle);
        if (!rank)
            continue;
        Usage usage{};
        if (history)
        {
            usage = history->lookup(app.path);
            for (const auto& path : app.duplicatePaths)
            {
                const auto other = history->lookup(path);
                usage.count += other.count;
                usage.lastLaunchMs = std::max(usage.lastLaunchMs, other.lastLaunchMs);
            }
        }
        ranked.push_back({*rank, usage, &app});
    }
    // Preserve the index's alphabetical order for ties.
    std::ranges::stable_sort(ranked, [](const Result& a, const Result& b) {
        if (a.rank != b.rank)
            return a.rank < b.rank;
        return a.usage > b.usage;
    });
    for (const auto& result : ranked)
        matches.push_back(result.app);
    return matches;
}
