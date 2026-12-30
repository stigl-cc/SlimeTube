#pragma once
#include <cstdint>
#include <drogon/orm/Field.h>
#include <format>
#include <regex>
#include <string>
#include <vector>

#include <models/utils/ResolutionUtility.h>
#include <models/utils/FormatUtility.h>
#include <drogon/orm/Row.h>
#include <drogon/HttpViewData.h>

namespace SlimyTube {
    struct Preview {
        std::string id;
        std::string length;
        std::string title;
        std::string channel;
        std::string views;
        std::string age;

        static inline void emplace(const drogon::orm::Row& row, std::vector<Preview>& previews) {
            previews.emplace_back(
                row[0].as<std::string>(),
                FormatUtil::FormatVideoLength(row[1].as<int64_t>()),
                drogon::HttpViewData::htmlTranslate(row[2].as<std::string>()),
                drogon::HttpViewData::htmlTranslate(row[3].as<std::string>()),
                FormatUtil::FormatViewCount(row[4].as<int64_t>()),
                FormatUtil::FormatAge(row[5].as<int64_t>())
            );
        }
    };

    struct Video {
        std::string title;
        std::string description;
        std::string description_nolinks;

        int64_t user_id;
        std::string user_name;

        int64_t views;
        std::string views_str;

        std::string age_str;
        std::string date_str;

        static constexpr std::string_view link_regex = "(?:https|http|ftp|mailto):(?:\\/\\/)?(?:[\\w.,@?^=%&:\\/~+#-]+@)?(?:[\\w_-]+(?:(?:\\.[\\w_-]+)+))(?:[\\w.,@?^=%&:\\/~+#-]*[\\w@?^=%&\\/~+#-])";
        static inline std::string parseLinks(std::string description) {
            std::string result;
            result.reserve(description.size());

            // match all links
            std::regex regex(link_regex.data(), std::regex_constants::ECMAScript);
            std::sregex_iterator it(description.begin(), description.end(), regex), it_end{};

            std::string::iterator src_pos = description.begin();
            for(; it != it_end; ++it) {
                result.append(src_pos, description.begin() + it->position());
                src_pos = description.begin() + it->position() + it->length();

                result.append(std::format("<a href=\"{}\">{}</a>", it->str(), it->str()));
            }
            result.append(src_pos, description.end());

            return result;
        }

        static inline Video emplace(const drogon::orm::Row& row, std::vector<uint16_t>& resolutions) {
            resolutions = ResolutionUtility::GetResolutions(row[6].as<std::vector<char>>());
            std::string desc_safe = drogon::HttpViewData::htmlTranslate(row[1].as<std::string>());
            return Video {
                drogon::HttpViewData::htmlTranslate(row[0].as<std::string>()),
                parseLinks(desc_safe),
                desc_safe,

                row[2].as<int64_t>(),
                drogon::HttpViewData::htmlTranslate(row[3].as<std::string>()),
                row[4].as<int64_t>(),
                FormatUtil::FormatViewCount(row[4].as<int64_t>()),
                FormatUtil::FormatAge(row[5].as<int64_t>()),
                FormatUtil::FormatPublishTime(row[5].as<int64_t>()),
            };
        }
    };

    struct RSSPreview {
        static constexpr size_t creation_time_len = 30;
        std::string id;
        std::string title;
        std::string description;
        std::string channel;
        char creation_time[creation_time_len];

        static inline void emplace(const drogon::orm::Row& row, std::vector<RSSPreview>& previews) {
            RSSPreview& preview = previews.emplace_back(
                row[0].as<std::string>(),
                drogon::HttpViewData::htmlTranslate(row[1].as<std::string>()),
                drogon::HttpViewData::htmlTranslate(row[2].as<std::string>()),
                drogon::HttpViewData::htmlTranslate(row[3].as<std::string>())
            );
            FormatUtil::FormatRSSTime(row[4].as<int64_t>(), preview.creation_time);
        }
    };

    struct Channel {
        int64_t id;
        std::string name;
        std::string total_views;
        int64_t total_videos;

        static inline void emplace(const drogon::orm::Row& row, std::vector<Channel>& channels) {
            channels.emplace_back(
                row[0].as<int64_t>(),
                drogon::HttpViewData::htmlTranslate(row[1].as<std::string>()),
                FormatUtil::FormatViewCount(row[2].isNull() ? 0 : row[2].as<int64_t>()),
                row[3].as<int64_t>()
            );
        }
    };

    struct Comment {
        uint64_t channel_id;
        std::string channel_name;
        std::string age;
        std::string text;

        static inline void emplace(const drogon::orm::Row& row, std::vector<Comment>& comments) {
            const drogon::orm::Field& ch_name = row[3];

            comments.emplace_back(
                row[0].as<int64_t>(),
                ch_name.isNull() ? "Anonymous" : drogon::HttpViewData::htmlTranslate(ch_name.as<std::string>()),
                FormatUtil::FormatAge(row[1].as<int64_t>()),
                drogon::HttpViewData::htmlTranslate(row[2].as<std::string>())
            );
        }
    };
};
