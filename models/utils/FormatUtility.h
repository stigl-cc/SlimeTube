#pragma once
#include <models/utils/TimeUtility.h>

#include <utility>
#include <cstdint>
#include <array>
#include <string>

namespace SlimyTube {
    namespace NumberScaleConstants {
        constexpr uint64_t
            hundred = 1.00e2,
            thousand = 1.00e3,
            million = 1.00e6,
            billion = 1.00e9;
    };

    namespace SizeScaleConstants {
        constexpr uint64_t
            kibi = 1024,
            mibi = kibi * 1024,
            gibi = mibi * 1024,
            tebi = gibi * 1024;
    };

    class FormatUtil {
        static constexpr std::array<std::pair<int64_t, char>, 6> timeUnits {{
                { TimeConstants::year,   'y' },
                { TimeConstants::month,  'M' },
                { TimeConstants::week,   'w' },
                { TimeConstants::day,    'd' },
                { TimeConstants::hour,   'h' },
                { TimeConstants::minute, 'm' },
            }};

        static constexpr std::array<std::pair<uint64_t, char>, 4> sizeUnits = {{
                { SizeScaleConstants::tebi, 'T' },
                { SizeScaleConstants::gibi, 'G' },
                { SizeScaleConstants::mibi, 'M' },
                { SizeScaleConstants::kibi, 'K' },
            }};

        static constexpr std::array<std::pair<int64_t, char>, 3> viewCountUnits = {{
                { NumberScaleConstants::billion,  'B' },
                { NumberScaleConstants::million,  'M' },
                { NumberScaleConstants::thousand, 'k' },
            }};

        public:
        static std::string FormatAge(int64_t uploadTime);
        static std::string FormatSize(uint64_t size);
        static void FormatRSSTime(int64_t unixTime, char* dest);
        static std::string FormatPublishTime(int64_t unixTime);
        static std::string FormatViewCount(int64_t viewCount);
        static std::string FormatVideoLength(int64_t length);
    };
}
