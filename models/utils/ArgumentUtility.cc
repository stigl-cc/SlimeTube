#include <models/utils/ArgumentUtility.h>
#include <models/RecordManager.h>
#include <models/Settings.h>

#include <fstream>
#include <filesystem>
#include <models/utils/ResolutionUtility.h>
#include <drogon/HttpAppFramework.h>

constexpr const std::string_view
    all_videos_query = "SELECT v.id, v.state, v.title, v.description, v.size, v.views, v.length, v.creation_time, v.resolutions, v.channel, u.name FROM videos AS v INNER JOIN users AS u ON v.channel = u.id;";

namespace fs = std::filesystem;

void SlimyTube::ArgumentUtil::ExportData() {
    const std::filesystem::path& videos_dir = SlimyTube::Settings::getInstance().videos_dir;

    DbClientPtr db = SlimyTube::RecordManager::getDbClient();
    drogon::orm::Result videos = db->execSqlSync(all_videos_query.data());

    Json::FastWriter writer;
    for(const drogon::orm::Row& video : videos) {
        fs::path video_dir = videos_dir / video[0].as<std::string>();
        Json::Value json_of_video;
        json_of_video["id"] = video[0].as<std::string>();
        json_of_video["state"] = video[1].as<std::string>();
        json_of_video["title"] = video[2].as<std::string>();
        json_of_video["description"] = video[3].as<std::string>();

        json_of_video["size"] = video[4].isNull() ? -1 : video[3].as<int64_t>();
        json_of_video["views"] = video[5].as<int64_t>();
        json_of_video["length"] = video[6].as<int64_t>();
        json_of_video["creation_time"] = video[7].as<int64_t>();

        Json::Value resolutions_json;
        for(uint16_t res : ResolutionUtility::GetResolutions(video[8].as<std::vector<char>>()))
            resolutions_json.append(res);
        json_of_video["resolutions"] = resolutions_json;

        Json::Value channel_json;
        channel_json["id"] = video[9].as<int64_t>();
        channel_json["name"] = video[10].as<std::string>();
        json_of_video["channel"] = channel_json;

        std::ofstream ofs(video_dir / "export.json");
        if(ofs.is_open())
            ofs << writer.write(json_of_video);
    }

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

    return false;
}
