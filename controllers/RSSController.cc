#include <controllers/RSSController.h>
#include <drogon/HttpTypes.h>
#include <models/Settings.h>
#include <drogon/HttpViewData.h>

using
    drogon::HttpViewData,
    drogon::HttpResponse;

void SlimyTube::RSSController::feed(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&respond) const {
    std::vector<Preview> previews;
    
    //createPreviews("", mSettings.limits.max_recommended_previews_main, previews);

    HttpViewData data = mSettings.getData();
    data.insert("previews", std::move(previews));
    data.insert("url", mSettings.url);

    HttpResponsePtr res = HttpResponse::newHttpViewResponse("feed.csp", std::move(data));
    res->setContentTypeCode(drogon::CT_TEXT_XML);
    respond(res);
}

SlimyTube::RSSController::RSSController() : mSettings(Settings::getInstance()) { }
