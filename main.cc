#include <drogon/orm/Criteria.h>
#include <controllers/PageController.h>
#include <controllers/ResourceController.h>

#include <json/value.h>
#include <models/Settings.h>
#include <models/Videos.h>
#include <models/utils/TimeUtility.h>
#include <models/video/VideoTranscoder.h>
#include <models/RecordManager.h>
#include <models/video/VideoTypes.h>
#include <models/ViewCountManager.h>
#include <models/utils/ArgumentUtility.h>

#include <drogon/Cookie.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <drogon/HttpViewData.h>
#include <drogon/RateLimiter.h>
#include <drogon/drogon.h>
#include <drogon/utils/coroutine.h>

#include <functional>

using namespace SlimyTube;
using namespace drogon::orm;
using namespace drogon_model::SlimyTube;
using
    drogon::HttpViewData,
    drogon::HttpResponse,
    drogon::Cookie,
    drogon::app;

// Delete all videos that have not finished uploading after a day from creation
void cleanupVideos() {
    const uint64_t min_time = TimeUtil::GetUnixSecond() - TimeConstants::day;

    Mapper<Videos> video_mapper = RecordManager::getVideosMapper();
    std::vector<Videos> videos_to_delete = video_mapper.findBy(
        Criteria(Videos::Cols::_state, CompareOperator::EQ, static_cast<int32_t>(VideoState::Upload)) &&
        Criteria(Videos::Cols::_creation_time, CompareOperator::LT, min_time)
    );

    for(const Videos& video_to_delete : videos_to_delete)
        RecordManager::deleteVideo(video_to_delete);
}

#include "data/queries/create_tables.h"

void createTables() {
    DbClientPtr db = app().getDbClient();
    for(const std::string_view& query : query_create_tables)
        db->execSqlSync(query.data());
}

const std::vector<std::string> downloadable_file_types {
    "html",
    "js",
    "css",
    "ico",
    "png",
};

const std::vector<std::pair<std::string, std::string>> ssl_commands {
    { "Options", "Compression" }
};

const std::vector<std::pair<std::string, std::string>> static_file_headers {
    { "Cache-Control", "max-age=604800" },
};

int main(int argc, char** argv) {
    if(ArgumentUtil::ParseArguments(argc, argv))
        return 0;

    Settings& settings = Settings::getInstance();
    if(settings.parse(app().getCustomConfig()) != 0)
        return 1;

    HttpViewData data = Settings::getInstance().getData();
    data.insert("error-text", "404 Not Found");
    data.insert("back", "/");

    const drogon::HttpResponsePtr
        res404 = HttpResponse::newHttpViewResponse("error", std::move(data));

    app().setCustom404Page(std::move(res404), true);

    app()
        .setSSLConfigCommands(ssl_commands)
        .setFileTypes(downloadable_file_types)
        .setStaticFileHeaders(static_file_headers);

    app()
        .setFloatPrecisionInJson(0, "significant")
        .setUnicodeEscapingInJson(true)
        .setJsonParserStackLimit(1000);

    app()
        .setServerHeaderField(settings.title)
        .enableServerHeader(true)
        .enableDateHeader(true)
        .enableReusePort(true);

    app()
        .setUploadPath("../data/uploads")
        .setDocumentRoot("./static/")
        .setImplicitPageEnable(false)
        .enableSession(TimeConstants::week, Cookie::SameSite::kLax, "SessionId", TimeConstants::month);

    app()
        .setGzipStatic(true)
        .setBrStatic(true)
        .enableGzip(true)
        .enableBrotli(false)
        .setStaticFilesCacheTime(TimeConstants::day)
        .enableSendfile(true);

    app()
        .setClientMaxBodySize(10'485'760)
        .setClientMaxMemoryBodySize(10'485'760);

    // Take care of deleted videos every hour
    app().getLoop()
        ->runEvery(settings.clean_up_videos_period, cleanupVideos);

    // Start TranscodeManager thread
    app()
        .registerBeginningAdvice(TranscodeManager::getInstance)
        .registerBeginningAdvice(createTables);

    ViewCountManager& viewCountManager = ViewCountManager::getInstance();

    // Write new views every 120s, as well as before quitting
    app().getLoop()->runEvery(
        settings.view_count_update_period, std::bind(&ViewCountManager::processViews, &viewCountManager));
    app().registerQuitAdvice(
        std::bind(&ViewCountManager::processViews, &viewCountManager));

    app().run();
    return 0;
}
