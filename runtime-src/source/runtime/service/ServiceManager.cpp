#include "runtime/service/ServiceManager.h"
#include "runtime/GameWorldEngine.h"
#include "runtime/PipelineHandlerFactory.h"
#include "runtime/config/ConfigManager.h"
#include "runtime/service/SerivceCommonInboundHandler.h"
#include "runtime/service/ServiceCommonOutboundHandler.h"

#include <actor/ActorCommonInboundHandler.h>
#include <actor/async/AsyncInboundHandler.h>
#include <common/utils.h>

#include <absl/strings/str_split.h>
#include <spdlog/spdlog.h>
#include <yaml-cpp/yaml.h>


namespace uranus::runtime {

    using actor::service::kInvalidServiceID;
    using actor::service::kServiceIDKey;
    using actor::ActorShellHandler;
    using actor::ActorCommonInboundHandler;
    using actor::async::AsyncInboundHandler;

    namespace fs = std::filesystem;

    static constexpr auto kCoreServiceDirectory = "core";
    static constexpr auto kExtendServiceDirectory = "extend";

    ServiceManager::ServiceManager(GameWorld *world)
        : ServerModule(world),
          idAlloc_(1) {
    }

    ServiceManager::~ServiceManager() {
    }

    void ServiceManager::registerService(const string &path, ServiceCreator &&ctor) {
        const std::vector<std::string_view> list = absl::StrSplit(path, '.');
        if (list.size() < 2) {
            SPDLOG_CRITICAL("Register service path error format: {}", path);
            exit(-1);
        }

        if (list[0] != "core" && list[0] != "extend") {
            SPDLOG_CRITICAL("Register service path error format: {}", path);
            exit(-1);
        }

        if (list[1].empty()) {
            SPDLOG_CRITICAL("Register service path error format: {}", path);
            exit(-1);
        }

        if (list[0] == "core") {
            if (coreCreatorMap_.contains(list[1])) {
                SPDLOG_ERROR("Service [{}] already registered", path);
                exit(-2);
            }

            auto &node = coreCreatorMap_[list[1]];
            node.ctor = std::move(ctor);

            SPDLOG_INFO("Register core service: {}", list[1]);
        } else if (list[0] == "extend") {
            if (extendCreatorMap_.contains(list[1])) {
                SPDLOG_ERROR("Service [{}] already registered", path);
                exit(-2);
            }

            auto &node = extendCreatorMap_[list[1]];
            node.ctor = std::move(ctor);

            SPDLOG_INFO("Register extend service: {}", list[1]);
        }
    }

    shared_ptr<ServiceShell> ServiceManager::findService(const ServiceID &sid, const bool extendHit) const {
        if (!getWorld()->isRunning())
            return nullptr;

        shared_lock lock{serviceMutex_};
        if (extendHit) {
            if (const auto iter = extendServiceMap_.find(sid); iter != extendServiceMap_.end()) {
                return iter->second;
            }
            if (const auto iter = coreServiceMap_.find(sid); iter != coreServiceMap_.end()) {
                return iter->second;
            }
        } else {
            if (const auto iter = coreServiceMap_.find(sid); iter != coreServiceMap_.end()) {
                return iter->second;
            }
            if (const auto iter = extendServiceMap_.find(sid); iter != extendServiceMap_.end()) {
                return iter->second;
            }
        }

        return nullptr;
    }

    shared_ptr<ServiceShell> ServiceManager::findService(const string &name, bool extendHit) const {
        if (!getWorld()->isRunning())
            return nullptr;

        ServiceID sid = kInvalidServiceID;

        do {
            shared_lock lock{cacheMutex_};
            if (extendHit) {
                if (const auto iter = extendToID_.find(name); iter != extendToID_.end()) {
                    sid = iter->second;
                    break;
                }
                if (const auto iter = coreToID_.find(name); iter != coreToID_.end()) {
                    sid = iter->second;
                    extendHit = false;
                    break;
                }
            }
            else {
                if (const auto iter = coreToID_.find(name); iter != coreToID_.end()) {
                    sid = iter->second;
                    break;
                }
                if (const auto iter = extendToID_.find(name); iter != extendToID_.end()) {
                    sid = iter->second;
                    extendHit = true;
                    break;
                }
            }
        } while (false);

        if (sid != kInvalidServiceID) {
            return this->findService(sid, extendHit);
        }

        shared_lock lock{serviceMutex_};
        for (const auto &val: coreServiceMap_ | std::views::values) {
            if (val->isRunning() && val->getService()->name() == name)
                return val;
        }
        for (const auto &val: extendServiceMap_ | std::views::values) {
            if (val->isRunning() && val->getService()->name() == name)
                return val;
        }

        return nullptr;
    }

    ServiceID ServiceManager::queryServiceID(const string &name) const {
        {
            shared_lock lock{cacheMutex_};
            if (const auto iter = coreToID_.find(name); iter != coreToID_.end()) {
                return iter->second;
            }
            if (const auto iter = extendToID_.find(name); iter != extendToID_.end()) {
                return iter->second;
            }
        }

        shared_lock lock{serviceMutex_};
        for (const auto &[key, val] : coreServiceMap_) {
            if (val->isRunning() && val->getService()->name() == name)
                return key;
        }
        for (const auto &[key, val] : extendServiceMap_) {
            if (val->isRunning() && val->getService()->name() == name)
                return key;
        }

        return kInvalidServiceID;
    }

    void ServiceManager::launchService(const string &path, DataAsset *data) {
        if (!getWorld()->isRunning())
            return;

        const auto *config = GET_MODULE(getWorld(), ConfigManager);
        const auto &cfg = config->getServerConfig();

        const auto &serviceCfg = cfg["service"]["extend"][path];
        if (serviceCfg.IsNull()) {
            SPDLOG_WARN("Could not find extend service[{}] config", path);
            return;
        }

        auto *world = dynamic_cast<GameWorldEngine *>(getWorld());
        const auto shell = world->buildExecutor<GameWorldEngine, ServiceShell>();

        const auto serviceName = std::string("extend.") + path;
        SPDLOG_INFO("Created service cell for [{}]", path);

        auto *pipeline = shell->pipeline();
        for (const auto &handler : serviceCfg["handler"]) {
            const auto handlerName = handler.as<string>();
            const auto [ptr, del] = PipelineHandlerFactory::instance().create<ActorShellHandler>(handlerName);
            if (ptr != nullptr) {
                pipeline->pushBack(handlerName, ptr, [del](ActorShellHandler *h) {
                    std::invoke(del, h);
                });
                SPDLOG_INFO("[{}] - Installed serice handler[{}]", serviceName, handlerName);
            }
        }

        auto handle = createService(serviceName, shell.get());
        if (handle == nullptr) {
            SPDLOG_INFO("Create service instance failed: {}", serviceName);
            return;
        }

        const ServiceID sid{ config->getServerID(), idAlloc_.acquireID() };
        SPDLOG_INFO("Created service instance[{} - {}]", sid, path);

        shell->initialService(sid, std::move(handle), data);

        {
            unique_lock lock{serviceMutex_};
            extendServiceMap_[sid] = shell;
        }

        shell->start();
        const auto name = shell->getService()->name();

        {
            unique_lock lock{cacheMutex_};
            extendToID_[name] = sid;
        }

        SPDLOG_INFO("Started service [{} - {}]", sid, name);
    }

    void ServiceManager::shutdownService(const ServiceID &sid) {
        if (!getWorld()->isRunning())
            return;

        shared_ptr<ServiceShell> ser;

        {
            unique_lock lock{serviceMutex_};
            const auto iter = extendServiceMap_.find(sid);
            if (iter == extendServiceMap_.end())
                return;

            ser = iter->second;
            extendServiceMap_.erase(iter);
        }

        if (ser == nullptr)
            return;

        {
            const auto name = ser->getService()->name();

            unique_lock lock{cacheMutex_};
            const auto it = extendToID_.find(name);

            // Can not terminate core service
            if (it != extendToID_.end() && it->second == sid) {
                extendToID_.erase(it);
            }
        }

        ser->removeAttr(kServiceIDKey);
        ser->shutdown();

        idAlloc_.releaseID(sid.unique_id);
    }

    ServiceManager::ServiceHandle ServiceManager::createService(const string &path, ActorContext *ctx) {
        if (path.empty())
            return nullptr;

        const std::vector<std::string_view> list = absl::StrSplit(path, '.');
        if (path.size() < 2)
            return nullptr;

        if (list[0] != "core" && list[0] != "extend")
            return nullptr;

        if (list[1].empty())
            return nullptr;

        if (list[0] == "core") {
            if (const auto iter = coreCreatorMap_.find(list[1]); iter != coreCreatorMap_.end()) {
                auto *ser = std::invoke(iter->second.ctor, ctx);
                return {ser, [node = &iter->second](actor::BaseActor *ptr) {
                    if (auto *temp = dynamic_cast<BaseService *>(ptr)) {
                        if (node->del != nullptr) {
                            std::invoke(node->del, temp);
                            return;
                        }
                    }
                    delete ptr;
                }};
            }
        } else if (list[0] == "extend") {
            if (const auto iter = extendCreatorMap_.find(list[1]); iter != extendCreatorMap_.end()) {
                auto *ser = std::invoke(iter->second.ctor, ctx);
                return {ser, [node = &iter->second](actor::BaseActor *ptr) {
                    if (auto *temp = dynamic_cast<BaseService *>(ptr)) {
                        if (node->del != nullptr) {
                            std::invoke(node->del, temp);
                            return;
                        }
                    }
                    delete ptr;
                }};
            }
        }

        return nullptr;
    }

    void ServiceManager::updateCache() {
        unique_lock cache_lock{cacheMutex_};
        coreToID_.clear();
        extendToID_.clear();

        shared_lock lock{serviceMutex_};
        for (const auto &[key, val] : coreServiceMap_) {
            coreToID_[val->getService()->name()] = key;
        }
        for (const auto &[key, val] : extendServiceMap_) {
            extendToID_[val->getService()->name()] = key;
        }
    }

    void ServiceManager::onStart() {
        auto *world = dynamic_cast<GameWorldEngine *>(getWorld());
        const auto *config = GET_MODULE(world, ConfigManager);

        const auto coreDir = common::utils::getExecutableDirectory() / kCoreServiceDirectory;
        const auto extendDir = common::utils::getExecutableDirectory() / kExtendServiceDirectory;

        if (!fs::exists(coreDir)) {
            fs::create_directories(coreDir);
            SPDLOG_INFO("Create core service library directory: {}", kCoreServiceDirectory);
        }

        for (const auto &entry : fs::directory_iterator(coreDir)) {
            if (!entry.is_regular_file())
                continue;

            if (const auto &path = entry.path(); path.extension() == common::utils::kDynamicLibraryExtension) {
                auto name = path.stem().string();
#if defined(__linux__) || defined(__APPLE__)
                if (name.starts_with("lib"))
                    name.erase(0, 3);
#endif

                if (coreCreatorMap_.contains(name)) {
                    continue;
                }

                try {
                    SharedLibrary lib(path);

                    const auto ctor = lib.getSymbol<CreatorPointer>("CreateInstance");
                    const auto dtor = lib.getSymbol<DeleterPointer>("DestroyInstance");

                    if (ctor == nullptr || dtor == nullptr) {
                        SPDLOG_CRITICAL("Failed to load service library creator or deleter: {}", name);
                        exit(-1);
                    }

                    auto &node = coreCreatorMap_[name];

                    node.lib = lib;
                    node.ctor = ctor;
                    node.del = dtor;

                    SPDLOG_INFO("Load service library: core.{}", name);
                } catch (const std::exception &e) {
                    SPDLOG_CRITICAL("Failed to load core service library: {}", e.what());
                    exit(-1);
                }
            }
        }

        if (!fs::exists(extendDir)) {
            fs::create_directories(extendDir);
            SPDLOG_INFO("Create extend service library directory: {}", kExtendServiceDirectory);
        }

        for (const auto &entry : fs::directory_iterator(extendDir)) {
            if (!entry.is_regular_file())
                continue;

            if (const auto &path = entry.path(); path.extension() == common::utils::kDynamicLibraryExtension) {
                auto name = path.stem().string();
#if defined(__linux__) || defined(__APPLE__)
                if (name.starts_with("lib"))
                    name.erase(0, 3);
#endif

                if (extendCreatorMap_.contains(name)) {
                    continue;
                }

                try {
                    SharedLibrary lib(path);

                    const auto ctor = lib.getSymbol<CreatorPointer>("CreateInstance");
                    const auto dtor = lib.getSymbol<DeleterPointer>("DestroyInstance");

                    if (ctor == nullptr || dtor == nullptr) {
                        SPDLOG_WARN("Failed to load service library creator or deleter: {}", name);
                        continue;
                    }

                    auto &node = extendCreatorMap_[name];

                    node.lib = lib;
                    node.ctor = ctor;
                    node.del = dtor;

                    SPDLOG_INFO("Load service library: extend.{}", name);
                } catch (std::exception &e) {
                    SPDLOG_ERROR("Failed to load extend service library: {}", e.what());
                }
            }
        }

        const auto &cfg = config->getServerConfig();
        const auto server_id = config->getServerID();

        for (const auto &item : cfg["service"]["core"]) {
            const auto serviceName = std::string("core.") + item["name"].as<std::string>();

            const auto shell = world->buildExecutor<GameWorldEngine, ServiceShell>();
            SPDLOG_INFO("Create service cell for [{}]", serviceName);

            auto *pipeline = shell->pipeline();
            for (const auto &handler : item["handler"]) {
                const auto handlerName = handler.as<string>();
                const auto [ptr, del] = PipelineHandlerFactory::instance().create<ActorShellHandler>(handlerName);
                if (ptr != nullptr) {
                    pipeline->pushBack(handlerName, ptr, [del](ActorShellHandler *h) {
                        std::invoke(del, h);
                    });
                    SPDLOG_INFO("[{}] - Installed serice handler[{}]", serviceName, handlerName);
                }
            }

            auto handle = createService(serviceName, shell.get());

            if (handle == nullptr) {
                SPDLOG_ERROR("Failed to create service [{}]", serviceName);
                exit(-1);
            }

            const ServiceID sid{ server_id, idAlloc_.acquireID() };
            shell->initialService(sid, std::move(handle));

            coreServiceMap_.insert_or_assign(sid, shell);
            SPDLOG_INFO("Created service instance[{} - {}]", sid, serviceName);
        }

        for (const auto &[sid, ser] : coreServiceMap_) {
            ser->start();

            const auto name = ser->getService()->name();
            SPDLOG_INFO("Started service [{} - {}]", sid, name);

            const auto [_, inserted] = coreToID_.try_emplace(name, sid);
            if (!inserted) {
                SPDLOG_CRITICAL("Core service[{}] name repeated", name);
                exit(-1);
            }
        }
    }

    void ServiceManager::onTerminate() {
        for (const auto &[sid, ctx] : coreServiceMap_) {
            ctx->shutdown();
            SPDLOG_INFO("Stopped service [{} - {}]", sid, ctx->getService()->name());
        }

        for (const auto &[sid, ctx] : extendServiceMap_) {
            ctx->shutdown();
            SPDLOG_INFO("Stopped service [{} - {}]", sid, ctx->getService()->name());
        }
    }
}
