#include "common/SharedLibrary.h"

#include <format>

namespace uranus::common {
    SharedLibrary::SharedLibrary()
        : ctrl_(nullptr),
          handle_(nullptr) {
    }

    SharedLibrary::~SharedLibrary() {
        release();
    }

    SharedLibrary::SharedLibrary(const std::string_view sv)
        : SharedLibrary(std::filesystem::path(sv)) {

    }

    SharedLibrary::SharedLibrary(const std::filesystem::path &path)
        : handle_(nullptr) {
        ctrl_ = new SharedControl();

#if defined(_WIN32) || defined(_WIN64)
        ctrl_->handle = LoadLibrary(path.string().c_str());
#else
        ctrl_->handle = dlopen(path.string().c_str(), RTLD_LAZY);
#endif

        if (!ctrl_->handle) {
            delete ctrl_;
            ctrl_ = nullptr;

            throw std::runtime_error(std::format("failed to open library: {}", path.string()));
        }

        ctrl_->count.store(1, std::memory_order_relaxed);
        ctrl_->path = path;

        handle_ = ctrl_->handle;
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
            release();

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
            release();

            ctrl_ = rhs.ctrl_;
            handle_ = rhs.handle_;

            rhs.ctrl_ = nullptr;
            rhs.handle_ = nullptr;
        }

        return *this;
    }

    size_t SharedLibrary::refCount() const {
        return ctrl_ ? ctrl_->count.load() : 0;
    }

    std::filesystem::path SharedLibrary::path() const {
        if (ctrl_ != nullptr) {
            return ctrl_->path;
        }
        return {};
    }

    bool SharedLibrary::available() const {
        return ctrl_ != nullptr && handle_ != nullptr;
    }

    void SharedLibrary::swap(SharedLibrary &rhs) noexcept {
        std::swap(ctrl_, rhs.ctrl_);
        std::swap(handle_, rhs.handle_);
    }

    void SharedLibrary::reset() {
        SharedLibrary().swap(*this);
    }

    bool SharedLibrary::tryRelease() {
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
        return available();
    }

    bool SharedLibrary::operator==(const SharedLibrary &rhs) const {
        return ctrl_ == rhs.ctrl_;
    }

    void SharedLibrary::release() {
        if (ctrl_ && ctrl_->count.fetch_sub(1, std::memory_order_acq_rel) == 1) {
#if defined(_WIN32) || defined(_WIN64)
            FreeLibrary(ctrl_->handle);
#else
            dlclose(ctrl_->handle);
#endif
            delete ctrl_;
        }

        ctrl_ = nullptr;
        handle_ = nullptr;
    }
}
