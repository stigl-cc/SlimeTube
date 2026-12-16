#include <models/utils/ArgumentUtility.h>

#include <models/video/VideoTranscoder.h>
#include <models/ViewCountManager.h>
#include <models/RecordManager.h>
#include <models/Settings.h>
#include <models/utils/ResolutionUtility.h>

#include <fstream>
#include <filesystem>

#include <cstdint>
#include <json/value.h>

#include <drogon/orm/Result.h>
#include <drogon/orm/Criteria.h>
#include <drogon/HttpAppFramework.h>

namespace fs = std::filesystem;
using
    drogon::orm::Row,
    drogon::orm::Result,
    drogon::orm::Criteria,
    drogon::orm::CompareOperator;

constexpr const std::string_view
    all_videos_query = "SELECT v.id, v.state, v.title, v.description, v.size, v.views, v.length, v.creation_time, v.resolutions, v.channel, u.name FROM videos AS v INNER JOIN users AS u ON v.channel = u.id;",
    all_comments_query = "SELECT c.id, c.creation_time, c.content, c.channel, u.name FROM comments AS c LEFT OUTER JOIN users AS u ON c.channel = u.id WHERE c.video = $1 ORDER BY creation_time DESC;",
    unsized_videos_query = "SELECT id FROM videos WHERE size IS NULL OR size = 0;";

namespace SlimyTube {
    Json::Value createComment(const Row& comment) {
        Json::Value comment_json;
        comment_json["id"] = comment[0].as<int64_t>();
        comment_json["creation_time"] = comment[1].as<int64_t>();
        comment_json["content"] = comment[2].as<std::string>();

        Json::Value channel_json;
        channel_json["id"] = comment[3].as<int64_t>();
        channel_json["name"] = comment[4].as<std::string>();
        comment_json["channel"] = channel_json;

        return comment_json;
    }

    Json::Value createVideo(const drogon::orm::DbClientPtr& db, const Row& video) {
        Json::Value result;

        Json::Value resolutions_json;
        for(uint16_t res : SlimyTube::ResolutionUtility::GetResolutions(video[8].as<std::vector<char>>()))
            resolutions_json.append(res);

        Json::Value channel_json; {
            channel_json["id"] = video[9].as<int64_t>();
            channel_json["name"] = video[10].as<std::string>();
        }

        result["id"] = video[0].as<std::string>();
        result["state"] = video[1].as<std::string>();
        result["title"] = video[2].as<std::string>();
        result["description"] = video[3].as<std::string>();
        result["size"] = video[4].isNull() ? -1 : video[4].as<int64_t>();
        result["views"] = video[5].as<int64_t>();
        result["length"] = video[6].as<int64_t>();
        result["creation_time"] = video[7].as<int64_t>();
        result["resolutions"] = resolutions_json;
        result["channel"] = channel_json;

        const Result comments = db->execSqlSync(all_comments_query.data(), video[0].as<std::string>());

        Json::Value comments_json = Json::arrayValue;
        for(const Row& comment : comments)
            comments_json.append(createComment(comment));

        result["comments"] = comments_json;
        return result;
    }
}

void SlimyTube::ArgumentUtil::ExportData() {
    const std::filesystem::path& videos_dir = SlimyTube::Settings::getInstance().videos_dir;

    DbClientPtr db = SlimyTube::RecordManager::getDbClient();
    Result videos = db->execSqlSync(all_videos_query.data());

    Json::FastWriter writer;
    for(const Row& video : videos) {
        fs::path video_dir = videos_dir / video[0].as<std::string>();

        std::ofstream ofs(video_dir / "export.json");
        if(ofs.is_open())
            ofs << writer.write(createVideo(db, video));
    }
    drogon::app().quit();
}

void SlimyTube::ArgumentUtil::RunMaintenance() {
    // Relabel sizes for videos
    const std::filesystem::path& videos_dir = SlimyTube::Settings::getInstance().videos_dir;
    DbClientPtr db = SlimyTube::RecordManager::getDbClient();
    Result videos = db->execSqlSync(unsized_videos_query.data());

    size_t size_labeled_videos = 0;
    Mapper<Videos> video_mapper(db);
    for(const Row& video : videos) {
        const std::string& id = video[0].as<std::string>();
        const std::string& current_job = videos_dir / id;
        size_labeled_videos += video_mapper.updateBy(
            { Videos::Cols::_size },
            Criteria(Videos::Cols::_id, CompareOperator::EQ, id),
            TranscodeManager::getVideoSize(current_job)
        );
    }
    LOG_INFO << "Added size to " << size_labeled_videos << " videos.";

    // Write views to database
    ViewCountManager& viewCountManager = ViewCountManager::getInstance();
    viewCountManager.processViews();
    LOG_INFO << "Unwritten views processed.";

    // Delete deleted videos
    std::vector<Videos> deleted_videos = video_mapper.findBy(Criteria(Videos::Cols::_state, CompareOperator::EQ, static_cast<int64_t>(VideoState::Deleted)));
    for(Videos& deleted_video : deleted_videos)
        RecordManager::deleteVideo(deleted_video);
    LOG_INFO << "Deleted " << deleted_videos.size() << " marked deleted videos.";

    drogon::app().quit();
}

std::string SlimyTube::ArgumentUtil::ArgumentValue(string_const *begin, string_const *end, std::string_view arg) {
    string_const *iterator = std::find(begin, end, arg);
    if(++iterator < end)
        return std::string(*iterator);
    return std::string();
}
std::string SlimyTube::ArgumentUtil::ArgumentValue(int argc, string_const *argv, std::string_view arg) {
    string_const* end = argv + argc;
    return ArgumentValue(argv, argv + argc, arg);
}

bool SlimyTube::ArgumentUtil::ArgumentPresent(string_const *begin, string_const *end, std::string_view arg) {
    return std::find(begin, end, arg) != end;
}
bool SlimyTube::ArgumentUtil::ArgumentPresent(int argc, string_const *argv, std::string_view arg) {
    return ArgumentPresent(argv, argv + argc, arg);
}

bool SlimyTube::ArgumentUtil::ParseArguments(int argc, string_const* begin) {
    string_const* end = begin + argc;

    std::string config_path = ArgumentValue(begin, end, ArgumentStrings::config);
    if(config_path.empty())
        config_path = "data/config.json";
    drogon::app().loadConfigFile(config_path);

    if(ArgumentPresent(begin, end, ArgumentStrings::help)) {
        std::cout << ArgumentStrings::help_text;
        return true;
    }

    if(ArgumentPresent(begin, end, ArgumentStrings::export_data)) {
        drogon::app().registerBeginningAdvice(ExportData);
        return false;
    }

    if(ArgumentPresent(begin, end, ArgumentStrings::maintenance)) {
        drogon::app().registerBeginningAdvice(RunMaintenance);
        return false;
    }

    return false;
}
