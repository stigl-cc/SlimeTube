#include "Preview.h"
#include "RecordManager.h"
#include <controllers/RSSController.h>
#include <drogon/HttpTypes.h>
#include <drogon/orm/Result.h>
#include <drogon/orm/Row.h>
#include <models/Settings.h>
#include <drogon/HttpViewData.h>
#include <string_view>

using
    drogon::HttpViewData,
    drogon::HttpResponse,
    drogon::orm::Result,
    drogon::orm::Row;

constexpr const std::string_view videos_feed_query = "SELECT v.id, v.title, v.description, u.name, v.creation_time FROM videos AS v INNER JOIN users AS u ON v.channel = u.id WHERE v.state = $1 ORDER BY creation_time DESC LIMIT $2;";

namespace SlimyTube {
    size_t createRecentVideos(size_t amount, std::vector<RSSPreview>& feedPreviews) {
        DbClientPtr db = RecordManager::getDbClient();
        Result queried_videos = db->execSqlSync(videos_feed_query.data(), static_cast<int32_t>(VideoState::Ready), amount);

        feedPreviews.reserve(queried_videos.size());
        for(const Row& video : queried_videos)
            RSSPreview::emplace(video, feedPreviews);
        return queried_videos.size();
    }
}

void SlimyTube::RSSController::feed(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&respond) const {
    std::vector<RSSPreview> feed_previews;
    createRecentVideos(mSettings.limits.max_rss_results, feed_previews);

    HttpViewData data = mSettings.getData();

    // order matters here, feed_previews moved out of
    data.insert("date", feed_previews.size() ? feed_previews[0].creation_time : "");
    data.insert("feed_previews", std::move(feed_previews));
    data.insert("url", mSettings.url);

    HttpResponsePtr res = HttpResponse::newHttpViewResponse("feed.csp", std::move(data));
    res->setContentTypeCode(drogon::CT_TEXT_XML);
    respond(res);
}

SlimyTube::RSSController::RSSController() : mSettings(Settings::getInstance()) { }
