#include "search.hpp"
#include <iostream>

int main()
{
    int failures = 0;
    const auto check = [&](const std::vector<Application>& apps, std::string_view query,
                           std::vector<size_t> expected) {
        const auto results = filterApps(apps, query);
        bool passed = results.size() == expected.size();
        for (size_t i = 0; passed && i < expected.size(); ++i)
            passed = results[i] == &apps[expected[i]];
        if (!passed)
        {
            std::cerr << "Unexpected ranking for '" << query << "'\n";
            ++failures;
        }
    };

    check({{"xVSC"}, {"Visual Studio Code"}, {"VSC tools"}, {"Vesca"}, {"VSC"}},
          "vSc", {4, 2, 1, 0, 3});
    check({{"Google Chrome"}}, "gchr", {0});
    check({{"Discord"}}, "dsc", {0});
    check({{"Spotify"}}, "spt", {0});
    check({{"Task Manager"}, {"Task Scheduler"}}, "tsk", {0, 1});
    check({{"Git CMD"}, {"Command Prompt"}, {"CMD"}}, "cmd", {2, 1, 0});
    check({{"AxxxB"}, {"A.B"}, {"AxB"}, {"AxxxxAxB"}}, "ab", {1, 2, 3, 0});
    check({{"A---B"}, {"A.B"}}, "ab", {0, 1});
    check({{"Firefox"}, {"Firefox"}, {"Git"}}, "", {0, 1, 2});
    check({{"Firefox"}}, "zz", {});
    check({{"abc"}}, "acb", {});
    check({{"abc"}}, "aa", {});
    check({}, "vsc", {});
    return failures ? 1 : 0;
}
