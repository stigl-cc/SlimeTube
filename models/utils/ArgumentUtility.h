#pragma once

#include <string_view>

namespace SlimyTube {
    namespace ArgumentStrings {
        constexpr const std::string_view
            help = "-h",
            config = "-c",
            export_data = "-e",
            maintenance = "-m";
        constexpr const std::string_view
            help_text =
            "usage: ./slimytube -[eh] [-c <path>]\n\n"
            "-c : Specify configuration file path (json) to use instead of ./data/config.json\n"
            "-e : Export all video data into json in video directory\n"
            "-m : Run maintenance on the server\n"
            "-h : Display this message\n";
    };

    class ArgumentUtil {
        typedef const char* const string_const;
        static bool ArgumentPresent(int argc, string_const* argv, std::string_view arg);
        static std::string ArgumentValue(int argc, string_const* argv, std::string_view arg);

        static bool ArgumentPresent(string_const* begin, string_const* end, std::string_view arg);
        static std::string ArgumentValue(string_const* begin, string_const* end, std::string_view arg);

        static void ExportData();
        static void RunMaintenance();
        public:
        static bool ParseArguments(int argc, string_const* argv);
    };
};
