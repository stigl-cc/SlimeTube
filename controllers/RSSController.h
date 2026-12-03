#pragma once
#include <drogon/HttpController.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <drogon/HttpSimpleController.h>
#include <drogon/HttpTypes.h>

#include <models/Settings.h>
#include <models/Preview.h>

namespace SlimyTube {
    using drogon::HttpRequestPtr,
        drogon::HttpResponsePtr,
        drogon::HttpMethod::Get;

    class RSSController : public drogon::HttpController<RSSController> {
        private:
        const Settings& mSettings;

        public:
    METHOD_LIST_BEGIN
        ADD_METHOD_TO(RSSController::feed, "/videos.xml");
    METHOD_LIST_END

        void feed(const HttpRequestPtr&, std::function<void (const HttpResponsePtr &)>&&) const;
        RSSController();
    };
}
