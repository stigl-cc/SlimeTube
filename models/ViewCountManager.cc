#include <models/ViewCountManager.h>

#include <models/RecordManager.h>
#include <models/Videos.h>
#include <models/Attributes.h>

#include <mutex>
#include <json/reader.h>
#include <json/value.h>

#include <drogon/HttpAppFramework.h>
#include <drogon/orm/Mapper.h>
#include <drogon/orm/Criteria.h>
#include <drogon/orm/DbClient.h>

using namespace drogon::orm;
using namespace drogon_model::SlimyTube;

SlimyTube::ViewCountManager::ViewCountManager() {
    mViewQueue.reserve(8192);
}

void SlimyTube::ViewCountManager::addView(const std::string& id, uint32_t amount) {
    size_t id_hash = std::hash<std::string>{}(id);

    Stripe& stripe = videoMutexes[id_hash % mutexCount];
    std::lock_guard<std::mutex> lk(stripe.mutex);
    stripe.videos.insert(id);

    view_queue_t::iterator it = mViewQueue.find(id);
    if(it != mViewQueue.end())
        it->second += amount;
    else {
        std::lock_guard<std::mutex> lk(mViewQueueMutex);
        mViewQueue.emplace(id, amount);
    }
}

void SlimyTube::ViewCountManager::processViews() {
    std::lock_guard<std::mutex> lk(mViewQueueMutex);
    DbClientPtr db = RecordManager::getDbClient();

    for(Stripe& stripe : videoMutexes) {
        std::lock_guard<std::mutex> lk(stripe.mutex);
        for(const std::string& video : stripe.videos) {
            db->execSqlAsyncFuture("UPDATE videos SET views = views + $1 WHERE id = $2;", mViewQueue[video], video);
            mViewQueue.erase(video);
        }
        stripe.videos.clear();
    }
}

SlimyTube::ViewCountManager& SlimyTube::ViewCountManager::getInstance() {
    static ViewCountManager instance;
    return instance;
}
