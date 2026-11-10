#include "runtime/service/ServiceManager.h"
#include "runtime/GameWorldEngine.h"
#include "runtime/config/ConfigManager.h"
#include "runtime/service/SerivceInboundHandler.h"
#include "runtime/service/ServiceOutboundHandler.h"

#include <actor/async/AsyncInboundHandler.h>
#include <common/utils.h>

#include <absl/strings/str_split.h>
#include <spdlog/spdlog.h>
#include <yaml-cpp/yaml.h>


namespace uranus::runtime {

    using actor::kInvalidServiceID;
    using actor::kServiceIDKey;
    using actor::async::AsyncInboundHandler;

    namespace fs = std::filesystem;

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

    shared_ptr<ServiceShell> ServiceManager::Find(const ServiceID &sid, const bool extend_hit) const {
        if (!GetWorld()->IsRunning())
            return nullptr;

        shared_lock lock{mtx_};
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
        shared_lock lock{cache_mtx_};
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
        SPDLOG_INFO("Created service cell[{}]", path);

        shell->GetPipeline()->PushBack("timer", new AsyncInboundHandler())
            .PushBack("inbound", new ServiceInboundHandler())
            .PushBack("outbound", new ServiceOutboundHandler());

        const auto full_path = std::string("extend.") + path;
        auto handle = CreateInstance(full_path, shell.get());
        if (handle == nullptr) {
            SPDLOG_INFO("Create service instance failed: {}", full_path);
            return;
        }

        const ServiceID sid{ cfg->GetServerID(), id_alloc_.AcquireID() };
        SPDLOG_INFO("Created service instance[{} - {}]", sid, path);

        shell->InitialService(sid, std::move(handle), data);

        {
            unique_lock lock{mtx_};
            extend_services_[sid] = shell;
        }

        shell->Start();
        const auto name = shell->GetService()->GetServiceName();

        {
            unique_lock lock{cache_mtx_};
            extend_to_id_[name] = sid;
        }

        SPDLOG_INFO("Started service [{} - {}]", sid, name);
    }

    void ServiceManager::TerminateService(const ServiceID &sid) {
        if (!GetWorld()->IsRunning())
            return;

        shared_ptr<ServiceShell> ser;

        {
            unique_lock lock{mtx_};
            const auto iter = extend_services_.find(sid);
            if (iter == extend_services_.end())
                return;

            ser = iter->second;
            extend_services_.erase(iter);
        }

        if (ser == nullptr)
            return;

        {
            const auto name = ser->GetService()->GetServiceName();

            unique_lock lock{cache_mtx_};
            const auto it = extend_to_id_.find(name);

            // Can not terminate core service
            if (it != extend_to_id_.end() && it->second == sid) {
                extend_to_id_.erase(it);
            }
        }

        ser->RemoveAttribute(kServiceIDKey);
        ser->Shutdown();

        id_alloc_.RecycleID(sid.unique_id);
    }

    ServiceManager::ServiceHandle ServiceManager::CreateInstance(const string &path, ActorContext *ctx) {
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
            if (const auto iter = core_map_.find(list[1]); iter != core_map_.end()) {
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
            if (const auto iter = extend_map_.find(list[1]); iter != extend_map_.end()) {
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

    void ServiceManager::UpdateCache() {
        unique_lock cache_lock{cache_mtx_};
        core_to_id_.clear();
        extend_to_id_.clear();

        shared_lock lock{mtx_};
        for (const auto &[key, val] : core_services_) {
            core_to_id_[val->GetService()->GetServiceName()] = key;
        }
        for (const auto &[key, val] : extend_services_) {
            extend_to_id_[val->GetService()->GetServiceName()] = key;
        }
    }

    void ServiceManager::OnStart() {
        auto *world = dynamic_cast<GameWorldEngine *>(GetWorld());
        const auto *config = GET_MODULE(world, ConfigManager);

        const auto core_dir = utils::GetExecutableDirectory() / kCoreServiceDirectory;
        const auto extend_dir = utils::GetExecutableDirectory() / kExtendServiceDirectory;

        if (!fs::exists(core_dir)) {
            fs::create_directories(core_dir);
            SPDLOG_INFO("Create core service library directory: {}", kCoreServiceDirectory);
        }

        for (const auto &entry : fs::directory_iterator(core_dir)) {
            if (!entry.is_regular_file())
                continue;

            if (const auto &path = entry.path(); path.extension() == utils::kDynamicLibraryExtension) {
                const auto name = path.stem().string();

                if (core_map_.contains(name)) {
                    continue;
                }

                try {
                    SharedLibrary lib(path);

                    const auto ctor = lib.GetSymbol<CreatorPointer>("CreateInstance");
                    const auto dtor = lib.GetSymbol<DeleterPointer>("DestroyInstance");

                    if (ctor == nullptr || dtor == nullptr) {
                        SPDLOG_CRITICAL("Failed to load service library creator or deleter: {}", name);
                        exit(-1);
                    }

                    auto &node = core_map_[name];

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

        if (!fs::exists(extend_dir)) {
            fs::create_directories(extend_dir);
            SPDLOG_INFO("Create extend service library directory: {}", kExtendServiceDirectory);
        }

        for (const auto &entry : fs::directory_iterator(extend_dir)) {
            if (!entry.is_regular_file())
                continue;

            if (const auto &path = entry.path(); path.extension() == utils::kDynamicLibraryExtension) {
                const auto name = path.stem().string();

                if (extend_map_.contains(name)) {
                    continue;
                }

                try {
                    SharedLibrary lib(path);

                    const auto ctor = lib.GetSymbol<CreatorPointer>("CreateInstance");
                    const auto dtor = lib.GetSymbol<DeleterPointer>("DestroyInstance");

                    if (ctor == nullptr || dtor == nullptr) {
                        SPDLOG_WARN("Failed to load service library creator or deleter: {}", name);
                        continue;
                    }

                    auto &node = extend_map_[name];

                    node.lib = lib;
                    node.ctor = ctor;
                    node.del = dtor;

                    SPDLOG_INFO("Load service library: extend.{}", name);
                } catch (std::exception &e) {
                    SPDLOG_ERROR("Failed to load extend service library: {}", e.what());
                }
            }
        }

        const auto &cfg = config->GetServerConfig();
        const auto server_id = config->GetServerID();

        for (const auto &item : cfg["server"]["service"]["core"]) {
            const auto filename = item.as<std::string>();
            const auto real_name = std::string("core.") + filename;

            const auto shell = world->BuildExecutor<GameWorldEngine, ServiceShell>();
            SPDLOG_INFO("Create service cell[{}]", filename);

            shell->GetPipeline()->PushBack("timer", new AsyncInboundHandler())
                .PushBack("inbound", new ServiceInboundHandler())
                .PushBack("outbound", new ServiceOutboundHandler());

            auto handle = CreateInstance(real_name, shell.get());

            if (handle == nullptr) {
                SPDLOG_ERROR("Failed to create service [{}]", real_name);
                exit(-1);
            }

            const ServiceID sid{ server_id, id_alloc_.AcquireID() };
            shell->InitialService(sid, std::move(handle));

            core_services_.insert_or_assign(sid, shell);
            SPDLOG_INFO("Created service instance[{} - {}]", sid, filename);
        }

        for (const auto &[sid, ser] : core_services_) {
            ser->Start();

            const auto name = ser->GetService()->GetServiceName();
            SPDLOG_INFO("Started service [{} - {}]", sid, name);

            const auto [_, inserted] = core_to_id_.try_emplace(name, sid);
            if (!inserted) {
                SPDLOG_CRITICAL("Core service[{}] name repeated", name);
                exit(-1);
            }
        }
    }

    void ServiceManager::OnTerminate() {
        for (const auto &[sid, ctx] : core_services_) {
            ctx->Shutdown();
            SPDLOG_INFO("Stopped service [{} - {}]", sid, ctx->GetService()->GetServiceName());
        }

        for (const auto &[sid, ctx] : extend_services_) {
            ctx->Shutdown();
            SPDLOG_INFO("Stopped service [{} - {}]", sid, ctx->GetService()->GetServiceName());
        }
    }
}
