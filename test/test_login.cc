#include <drogon/drogon_test.h>
#include <drogon/drogon.h>
#include <drogon/utils/coroutine.h>

constexpr std::string_view
    URL_DELETE_USER = "/api/user?name=test&pass=testing",
    URL_REGISTER = "/api/user/register?name=test&pass=testing",
    URL_WRONG_LOGIN = "/api/user/login?name=test&pass=wrongpassword",
    URL_CORRECT_LOGIN = "/api/user/login?name=test&pass=testing";

DROGON_TEST(LoginTest) {
    using namespace drogon;

    std::string cookie;
    HttpClientPtr client = HttpClient::newHttpClient("http://localhost:8080");

    // Delete potentially existing test account
    std::function<Task<void>()> req_delete = [&TEST_CTX, &client]() -> Task<void> {
        HttpRequestPtr req = HttpRequest::newHttpRequest();
        req->setMethod(HttpMethod::Delete);
        req->setPath(URL_DELETE_USER.data());

        HttpResponsePtr resp = co_await client->sendRequestCoro(req);
        CO_REQUIRE(resp != nullptr);
        CHECK((resp->getStatusCode() == HttpStatusCode::k200OK || resp->getStatusCode() == HttpStatusCode::k401Unauthorized));
    };

    // Create test account
    std::function<Task<void>()> req_register = [&TEST_CTX, &client]() -> Task<void> {
        HttpRequestPtr req = HttpRequest::newHttpRequest();
        req->setMethod(HttpMethod::Post);
        req->setPath(URL_REGISTER.data());

        HttpResponsePtr resp = co_await client->sendRequestCoro(req);
        CO_REQUIRE(resp != nullptr);
        CHECK(resp->getStatusCode() == k201Created);
        CHECK(resp->contentType() == CT_NONE);
    };

    // Try bad login into the account
    std::function<Task<void>()> req_wrong_login = [&TEST_CTX, &client]() -> Task<void> {
        HttpRequestPtr req = HttpRequest::newHttpRequest();
        req->setMethod(HttpMethod::Post);
        req->setPath(URL_WRONG_LOGIN.data());

        HttpResponsePtr resp = co_await client->sendRequestCoro(req);
        CO_REQUIRE(resp != nullptr);
        CHECK(resp->getStatusCode() == k401Unauthorized);
    };

    // Log into said account
    std::function<Task<void>()> req_login = [&TEST_CTX, &client, &cookie]() -> Task<void> {
        HttpRequestPtr req = HttpRequest::newHttpRequest();
        req->setMethod(HttpMethod::Post);
        req->setPath(URL_CORRECT_LOGIN.data());

        HttpResponsePtr resp = co_await client->sendRequestCoro(req);
        CO_REQUIRE(resp != nullptr);
        CHECK(resp->getStatusCode() == k200OK);
        CHECK(resp->contentType() == CT_NONE);
        CHECK(resp->cookies().contains("SessionId"));

        // Check if not empty and also save cookie
        CHECK(!(cookie = resp->cookies().at("SessionId")).empty());
    };

    sync_wait([&]() -> Task<void> {
            co_await req_delete();
            co_await req_register();
            co_await req_login();
            co_await req_wrong_login();
    }());
}
