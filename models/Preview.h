#pragma once
#include <cstdint>
#include <drogon/orm/Field.h>
#include <string>
#include <vector>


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

    struct RSSPreview {
        std::string id;
        std::string title;
        std::string description;
        std::string channel;
        std::string creation_time;

        static inline void emplace(const drogon::orm::Row& row, std::vector<RSSPreview>& previews) {
            previews.emplace_back(
                row[0].as<std::string>(),
                drogon::HttpViewData::htmlTranslate(row[1].as<std::string>()),
                drogon::HttpViewData::htmlTranslate(row[2].as<std::string>()),
                drogon::HttpViewData::htmlTranslate(row[3].as<std::string>()),
                FormatUtil::FormatTime(row[4].as<int64_t>())
            );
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
