#include "SharedLibrary.h"

// #include <spdlog/spdlog.h>

namespace uranus {
    SharedLibrary::SharedLibrary()
        : ctrl_(nullptr),
          handle_(nullptr) {
    }

    SharedLibrary::~SharedLibrary() {
        Release();
    }

    SharedLibrary::SharedLibrary(const std::string_view sv)
        : SharedLibrary(std::filesystem::path(sv)) {

    }

    SharedLibrary::SharedLibrary(const std::filesystem::path &path) {
        ctrl_ = new SharedControl();

#if defined(_WIN32) || defined(_WIN64)
        ctrl_->handle = LoadLibrary(path.string().c_str());
#else
        ctrl_->handle = dlopen(path.string().c_str(), RTLD_LAZY);
#endif

        if (!ctrl_->handle) {
            delete ctrl_;
            ctrl_ = nullptr;
            throw std::runtime_error("dlopen failed");
        }

        ctrl_->count.store(1, std::memory_order_relaxed);
        ctrl_->path = path;

        handle_ = ctrl_->handle;
        // SPDLOG_DEBUG("Load library[{}] success", path.string().c_str());
    }

    SharedLibrary::SharedLibrary(const std::string &str)
        : SharedLibrary(std::filesystem::path(str)) {
    }

    SharedLibrary::SharedLibrary(const SharedLibrary &rhs) {
        ctrl_ = rhs.ctrl_;
        handle_ = rhs.handle_;

        if (ctrl_) {
            ctrl_->count.fetch_add(1, std::memory_order_relaxed);
        }
    }

    SharedLibrary &SharedLibrary::operator=(const SharedLibrary &rhs) {
        if (this != &rhs) {
            Release();

            ctrl_ = rhs.ctrl_;
            handle_ = rhs.handle_;

            if (ctrl_) {
                ctrl_->count.fetch_add(1, std::memory_order_relaxed);
            }
        }

        return *this;
    }

    SharedLibrary::SharedLibrary(SharedLibrary &&rhs) noexcept {
        ctrl_ = rhs.ctrl_;
        handle_ = rhs.handle_;

        rhs.ctrl_ = nullptr;
        rhs.handle_ = nullptr;
    }

    SharedLibrary &SharedLibrary::operator=(SharedLibrary &&rhs) noexcept {
        if (this != &rhs) {
            Release();

            ctrl_ = rhs.ctrl_;
            handle_ = rhs.handle_;

            rhs.ctrl_ = nullptr;
            rhs.handle_ = nullptr;
        }

        return *this;
    }

    size_t SharedLibrary::RefCount() const {
        return ctrl_ ? ctrl_->count.load() : 0;
    }

    std::filesystem::path SharedLibrary::GetPath() const {
        if (ctrl_ != nullptr) {
            return ctrl_->path;
        }
        return {};
    }

    bool SharedLibrary::IsAvailable() const {
        return ctrl_ != nullptr && handle_ != nullptr;
    }

    void SharedLibrary::Swap(SharedLibrary &rhs) noexcept {
        std::swap(ctrl_, rhs.ctrl_);
        std::swap(handle_, rhs.handle_);
    }

    void SharedLibrary::Reset() {
        SharedLibrary().Swap(*this);
    }

    bool SharedLibrary::TryRelease() {
        if (!ctrl_)
            return true;

        if (size_t expected = 1; ctrl_->count.compare_exchange_strong(expected, 0, std::memory_order_acq_rel)) {
#if defined(_WIN32) || defined(_WIN64)
            FreeLibrary(ctrl_->handle);
#else
            dlclose(ctrl_->handle);
#endif

            delete ctrl_;

            ctrl_ = nullptr;
            handle_ = nullptr;

            return true;
        }

        return false;
    }

    SharedLibrary::operator bool() const {
        return IsAvailable();
    }

    bool SharedLibrary::operator==(const SharedLibrary &rhs) const {
        return ctrl_ == rhs.ctrl_;
    }

    void SharedLibrary::Release() {
        if (ctrl_ && ctrl_->count.fetch_sub(1, std::memory_order_acq_rel) == 1) {
#if defined(_WIN32) || defined(_WIN64)
            FreeLibrary(ctrl_->handle);
#else
            dlclose(ctrl_->handle);
#endif
            delete ctrl_;

            // SPDLOG_DEBUG("Release library[{}] success", ctrl_->path_.string().c_str());
        }

        ctrl_ = nullptr;
        handle_ = nullptr;
    }
}
