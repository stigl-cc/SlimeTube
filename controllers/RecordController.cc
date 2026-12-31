#include <controllers/RecordController.h>
#include <controllers/PageController.h>

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <drogon/HttpTypes.h>
#include <drogon/HttpViewData.h>
#include <drogon/orm/Criteria.h>
#include <drogon/orm/DbClient.h>
#include <drogon/orm/Mapper.h>

#include <models/RecordManager.h>
#include <models/Attributes.h>
#include <models/Users.h>
#include <models/Videos.h>
#include <models/Comments.h>
#include <models/utils/TimeUtility.h>
#include <models/Settings.h>

#include <openssl/crypto.h>
#include <openssl/rand.h>
#include <openssl/evp.h>
#include <openssl/err.h>
#include <utility>

using namespace drogon;
using namespace drogon::orm;
using SlimyTube::Attributes::userId_t;
using namespace drogon_model::SlimyTube;

#define api_ui_error(code, back)                                        \
    return (void)respond(api                                            \
        ? HttpResponse::newHttpResponse(code, ContentType::CT_NONE)     \
        : PageController::errorResponse(code, back))

#define api_redirect_error(code, loc_) {                                \
        if(api) {                                                       \
            return (void)respond(HttpResponse::newHttpResponse(code, ContentType::CT_NONE)); \
        } else {                                                        \
            HttpResponsePtr res = HttpResponse::newHttpResponse(HttpStatusCode::k303SeeOther, ContentType::CT_NONE); \
            res->addHeader(Headers::location.data(), loc_);             \
            return (void)respond(res);                                  \
        }                                                               \
    }

#define user_id() req->attributes()->get<userId_t>(Attributes::userId.data())
#define define_user_id() userId_t userId = user_id()

#define api_used() req->attributes()->get<bool>(Attributes::apiUsed.data())
#define define_api_used() const bool& api = api_used()

#define login_method() req->attributes()->get<Attributes::LoginMethod>(Attributes::keyLoginMethod.data())
#define define_login_method() const Attributes::LoginMethod& loginMethod = login_method()

void SlimyTube::RecordController::userRegisterApi(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&respond) const {
    req->attributes()->insert(Attributes::apiUsed.data(), true);
    userRegister(req, std::forward<std::function<void (const HttpResponsePtr &)>>(respond));
}

void SlimyTube::RecordController::userRegister(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&respond) const {
    define_api_used();
    Mapper<Users> user_mapper = RecordManager::getUserMapper();

    const std::string&
        name = req->getParameter(Query::username.data()),
        pass = req->getParameter(Query::password.data());

    if(!mSettings.allow_user_creation)
        api_ui_error(HttpStatusCode::k403Forbidden, "/account?m=User%20creation%20not%20allowed");

    // details not provided
    if(name.empty() || pass.empty())
        api_ui_error(HttpStatusCode::k400BadRequest, "/register");

    // username already taken
    if(RecordManager::nameExists(name, user_mapper))
        api_ui_error(HttpStatusCode::k409Conflict, "/register");

    RecordManager::registerUser(name, pass);
    api_redirect_error(HttpStatusCode::k201Created, "/account?m=Account%20created%20successfully");
}

void SlimyTube::RecordController::userLogin(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&respond) const {
    define_api_used();
    define_login_method();

    if(loginMethod == Attributes::LoginMethod::LaxNone)
        api_redirect_error(HttpStatusCode::k401Unauthorized, "/account?m=Wrong%20name%20or%20password");

    if(loginMethod != Attributes::LoginMethod::Session)
        req->session()->insert(Session::userId.data(), req->attributes()->get<userId_t>(Attributes::userId.data()));
    api_redirect_error(HttpStatusCode::k200OK, "/account");
}

void SlimyTube::RecordController::userLogout(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&respond) const {
    define_api_used();
    if(req->attributes()->get<Attributes::LoginMethod>(Attributes::keyLoginMethod.data()) != Attributes::LoginMethod::Session)
        api_ui_error(HttpStatusCode::k400BadRequest, "/account");

    req->session()->clear();
    api_redirect_error(HttpStatusCode::k200OK, "/account?m=Logged%20out%20successfully");
}

void SlimyTube::RecordController::userDelete(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&respond) const {
    define_api_used();

    req->session()->clear();
    RecordManager::deleteUser(user_id());
    api_redirect_error(HttpStatusCode::k200OK, "/account?m=Account%20deleted%20successfully");
}

void SlimyTube::RecordController::userChangeName(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&respond) const {
    define_api_used();
    Mapper<Users> user_mapper = RecordManager::getUserMapper();

    const std::string& new_name = req->getParameter(Query::newUsername.data());
    if(new_name.empty())
        api_ui_error(HttpStatusCode::k400BadRequest, "/account");

    if(RecordManager::nameExists(new_name, user_mapper))
        api_ui_error(HttpStatusCode::k409Conflict, "/account");

    RecordManager::changeUserName(user_id(), new_name);
    api_redirect_error(HttpStatusCode::k200OK, "/account");
}

void SlimyTube::RecordController::userChangePass(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&respond) const {
    define_api_used();

    const std::string& new_pass = req->getParameter(Query::newPassword.data());
    if(new_pass.empty())
        api_ui_error(HttpStatusCode::k400BadRequest, "/account");

    req->session()->clear();
    RecordManager::changeUserPassword(user_id(), new_pass);
    api_redirect_error(HttpStatusCode::k200OK, "/account?m=Changed%20password%20successfully")
}

void SlimyTube::RecordController::videoCreate(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&respond) const {
    define_api_used();

    const std::string&
        title = req->getParameter(Query::videoTitle.data()),
        desc = req->getParameter(Query::videoDescription.data());
    if(title.empty())
        api_ui_error(HttpStatusCode::k400BadRequest, "/account");

    if(title.length() > mSettings.limits.max_title_length)
        api_ui_error(HttpStatusCode::k400BadRequest, "/create");

    if(desc.length() > mSettings.limits.max_description_length)
        api_ui_error(HttpStatusCode::k400BadRequest, "/create");

    const std::string video_id = RecordManager::createVideo(user_id(), title, desc);
    api_redirect_error(HttpStatusCode::k200OK, "/video/upload/" + video_id)
}

void SlimyTube::RecordController::videoDelete(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&respond, const std::string& video_id) const {
    define_api_used();

    std::optional<Videos> video = RecordManager::getVideoIfExists(video_id);
    if(!video.has_value())
        api_ui_error(HttpStatusCode::k404NotFound, "/account");

    Videos& video_ref = video.value();

    if(video_ref.getValueOfChannel() != user_id())
        api_ui_error(HttpStatusCode::k403Forbidden, "/account");

    if(video_ref.getValueOfState() == static_cast<int32_t>(VideoState::Deleted))
        api_ui_error(HttpStatusCode::k403Forbidden, "/account");

    RecordManager::deleteVideo(video_ref);
    api_redirect_error(HttpStatusCode::k200OK, "/account");
}

void SlimyTube::RecordController::videoChangeTitle(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&respond, const std::string& video_id) const {
    define_api_used();

    const std::optional<Videos> video = RecordManager::getVideoIfExists(video_id);
    if(!video.has_value())
        api_ui_error(HttpStatusCode::k404NotFound, "/account");

    if(video.value().getValueOfChannel() != user_id())
        api_ui_error(HttpStatusCode::k403Forbidden, "/account");

    const std::string& new_title = req->getParameter(Query::videoTitle.data());
    if(new_title.empty())
        api_ui_error(HttpStatusCode::k400BadRequest, "/video/edit/" + video_id);

    RecordManager::changeVideoTitle(video_id, new_title);
    api_redirect_error(HttpStatusCode::k200OK, "/video/edit/" + video_id);
}

void SlimyTube::RecordController::videoChangeDescription(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&respond, const std::string& video_id) const {
    define_api_used();

    const std::optional<Videos> video = RecordManager::getVideoIfExists(video_id);
    if(!video.has_value())
        api_ui_error(HttpStatusCode::k404NotFound, "/account");

    if(video.value().getValueOfChannel() != user_id())
        api_ui_error(HttpStatusCode::k403Forbidden, "/account");

    const std::string& new_description = req->getParameter(Query::videoDescription.data());
    RecordManager::changeVideoDescription(video_id, new_description);
    api_redirect_error(HttpStatusCode::k200OK, "/video/edit/" + video_id);
}

void SlimyTube::RecordController::commentCreateAnonymous(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&respond) const {
    define_api_used();

    const std::string& video = req->getParameter(Query::videoId.data());
    if(video.empty())
        api_ui_error(HttpStatusCode::k400BadRequest, "/");

    const std::string& content = req->getParameter(Query::commentContent.data());
    if(content.empty())
        api_ui_error(HttpStatusCode::k400BadRequest, "/watch/" + video);

    RecordManager::createComment(0, video, content);
    api_redirect_error(HttpStatusCode::k201Created, "/watch/" + video);
}

void SlimyTube::RecordController::commentCreate(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&respond) const {
    define_api_used();

    const std::string& video = req->getParameter(Query::videoId.data());
    if(video.empty())
        api_ui_error(HttpStatusCode::k400BadRequest, "/");

    const std::string& content = req->getParameter(Query::commentContent.data());
    if(content.empty())
        api_ui_error(HttpStatusCode::k400BadRequest, "/watch/" + video);

    define_login_method();
    if(loginMethod == Attributes::LoginMethod::LaxNone) {
        if(api)
            return (void)HttpResponse::newHttpResponse(HttpStatusCode::k400BadRequest, ContentType::CT_NONE);

        if(!mSettings.allow_anonymous_comments)
            return (void)respond(PageController::errorResponse(HttpStatusCode::k401Unauthorized, "/watch/" + video));

        HttpViewData data = mSettings.getData();
        data.insert("comment_video_id", video);
        data.insert("comment_text", HttpViewData::htmlTranslate(content));

        return (void)respond(HttpResponse::newHttpViewResponse("anonymous.csp", std::move(data)));
    }

    RecordManager::createComment(user_id(), video, content);
    api_redirect_error(HttpStatusCode::k201Created, "/watch/" + video);
}

SlimyTube::RecordController::RecordController() : mSettings(Settings::getInstance()) {}
