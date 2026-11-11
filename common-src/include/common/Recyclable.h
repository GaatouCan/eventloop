#pragma once

#include "common.export.h"

#include <concepts>
#include <memory>

#include <absl/cleanup/cleanup.h>


namespace uranus::common {

    template<class T>
    using kClearType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;

    class Recyclable;

    template<class T>
    requires std::derived_from<T, Recyclable>
    class Recycler;

    class COMMON_API Recyclable {

        template<class T>
        requires std::derived_from<T, Recyclable>
        friend class Recycler;

    public:
        Recyclable();
        virtual ~Recyclable();

        virtual void recycle() = 0;

        template<class T, class Fn>
        void use(Fn &&fn) {
            static_assert(std::derived_from<T, Recyclable>);

            absl::Cleanup cleanup = [&] {
                this->recycle();
            };

            std::invoke(std::forward<Fn>(fn), dynamic_cast<T *>(this));
        }

    protected:
        virtual void initial() = 0;
    };

    namespace detail {
        template<class T>
        struct RecyclableDeleter final {

            using Type = kClearType<T>;

            RecyclableDeleter() {
                static_assert(std::derived_from<T, Recyclable>);
            }

            constexpr void operator()(Type *ptr) const noexcept {
                ptr->recycle();
            }
        };

        template<class T>
        requires std::derived_from<T, Recyclable>
        struct ElementDeleter final {
            constexpr void operator()(const T *ptr) const noexcept {
                delete ptr;
            }
        };
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    using RecyclableUnique = std::unique_ptr<T, detail::RecyclableDeleter<T>>;

    template<class T>
    using RecyclableShared = std::shared_ptr<T>;
}

#define DECLARE_RECYCLER_GET(type) \
private: \
    template<class T> \
    friend class uranus::common::RecyclerHandle; \
    template<class T> \
    requires std::derived_from<T, uranus::common::Recyclable> \
    friend struct uranus::common::detail::ElementDeleter; \
    template<class T> \
    requires std::derived_from<T, uranus::common::Recyclable> \
    friend class uranus::common::Recycler; \
    friend class _##type##Pool; \
    using type##RecyclerHandle = uranus::common::RecyclerHandle<type>; \
public: \
    using type##Unique = std::unique_ptr<type, uranus::common::detail::RecyclableDeleter<type>>; \
    using type##Shared = std::shared_ptr<type>; \
    static type *get(); \
    static type##Unique getUnique(); \
    static type##Shared getShared(); \
    static void shrinkPool(); \
private:

#define IMPLEMENT_RECYCLER_GET(type) \
class _##type##Pool final : public uranus::common::Recycler<type> { \
friend class type; \
protected: \
    type *create(type::type##RecyclerHandle &&handle) const override { \
        return new type(std::move(handle)); \
    } \
public: \
    static _##type##Pool *instance() { \
        static auto *_inst = new _##type##Pool(); \
        return _inst; \
    } \
}; \
type *type::get() { \
    return _##type##Pool::instance()->acquire(); \
} \
type::type##Unique type::getUnique() { \
    return _##type##Pool::instance()->acquireUnique(); \
} \
type::type##Shared type::getShared() { \
    return _##type##Pool::instance()->acquireShared(); \
} \
void type::shrinkPool() { \
    _##type##Pool::instance()->shrink(); \
}