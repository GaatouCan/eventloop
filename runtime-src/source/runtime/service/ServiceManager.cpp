#include "runtime/service/ServiceManager.h"
#include "runtime/GameWorldEngine.h"
#include "runtime/config/ConfigManager.h"

#include <common/utils.h>

#include <absl/strings/str_split.h>
#include <spdlog/spdlog.h>

namespace uranus::runtime {

    using actor::kInvalidServiceID;
    using actor::kServiceIDKey;

    static constexpr auto kCoreServiceDirectory = "core";
    static constexpr auto kExtendServiceDirectory = "extend";

    ServiceManager::ServiceManager(GameWorld *world)
        : ServerModule(world),
          id_alloc_(1) {
    }

    ServiceManager::~ServiceManager() {
    }

    void ServiceManager::RegisterService(const string &path, ServiceCreator &&ctor) {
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
            if (core_map_.contains(list[1])) {
                SPDLOG_ERROR("Service [{}] already registered", path);
                exit(-2);
            }

            auto &node = core_map_[list[1]];
            node.ctor = std::move(ctor);

            SPDLOG_INFO("Register core service: {}", list[1]);
        } else if (list[0] == "extend") {
            if (extend_map_.contains(list[1])) {
                SPDLOG_ERROR("Service [{}] already registered", path);
                exit(-2);
            }

            auto &node = extend_map_[list[1]];
            node.ctor = std::move(ctor);

            SPDLOG_INFO("Register extend service: {}", list[1]);
        }
    }

    shared_ptr<ServiceShell> ServiceManager::Find(const ServiceID &sid, bool extend_hit) const {
        if (!GetWorld()->IsRunning())
            return nullptr;

        shared_lock lock(mtx_);
        if (extend_hit) {
            if (const auto iter = extend_services_.find(sid); iter != extend_services_.end()) {
                return iter->second;
            }
            if (const auto iter = core_services_.find(sid); iter != core_services_.end()) {
                return iter->second;
            }
        } else {
            if (const auto iter = core_services_.find(sid); iter != core_services_.end()) {
                return iter->second;
            }
            if (const auto iter = extend_services_.find(sid); iter != extend_services_.end()) {
                return iter->second;
            }
        }

        return nullptr;
    }

    ServiceID ServiceManager::QueryServiceID(const string &name) const {
        shared_lock lock(cache_mtx_);
        if (const auto iter = core_to_id_.find(name); iter != core_to_id_.end()) {
            return iter->second;
        }
        if (const auto iter = extend_to_id_.find(name); iter != extend_to_id_.end()) {
            return iter->second;
        }
        return kInvalidServiceID;
    }

    void ServiceManager::LaunchService(const string &path, const DataAsset *data) {
        if (!GetWorld()->IsRunning())
            return;

        const auto *cfg = GET_MODULE(GetWorld(), ConfigManager);

        auto *world = dynamic_cast<GameWorldEngine *>(GetWorld());
        const auto shell = world->BuildExecutor<GameWorldEngine, ServiceShell>();

        // TODO: Add handlers

        const auto real_name = std::string("extend.") + path;
        auto handle = CreateInstance(real_name, shell.get());
        if (handle == nullptr) {
            return;
        }

        const ServiceID sid{ cfg->GetServerID(), id_alloc_.AcquireID() };

        shell->InitialService(sid, std::move(handle));

        {
            unique_lock lock(mtx_);
            extend_services_[sid] = shell;
        }

        shell->Start();

        const auto name = shell->GetActor()->GetServiceName();
        {
            unique_lock lock(cache_mtx_);
            extend_to_id_[name] = sid;
        }
    }

    void ServiceManager::TerminateService(const ServiceID &sid) {
    }

    ServiceManager::ServiceHandle ServiceManager::CreateInstance(const string &path, ActorContext *ctx) {
    }

    void ServiceManager::UpdateCache() {
    }

    void ServiceManager::OnStart() {
    }

    void ServiceManager::OnTerminate() {
    }
}
