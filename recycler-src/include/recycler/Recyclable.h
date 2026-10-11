#pragma once

#include "recycler.export.h"

#include <concepts>
#include <memory>
#include <common/FinallyScope.h>

namespace uranus::recycler {

    template<class T>
    using kClearType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;

    class RECYCLER_API Recyclable {

        friend class BaseRecycler;

    public:
        Recyclable();
        virtual ~Recyclable();

        virtual void Recycle() = 0;

        // template<class T, class Fn>
        // void Use(Fn &&fn) {
        //     static_assert(std::derived_from<T, Recyclable>);
        //
        //     auto guard = FinallyScope([&] {
        //         this->Recycle();
        //     });
        //
        //     std::invoke(std::forward<Fn>(fn), dynamic_cast<T *>(this));
        // }

    protected:
        virtual void Initial() = 0;
    };

    namespace detail {
        template<class T>
        struct RecyclableDeleter final {

            using Type = kClearType<T>;

            RecyclableDeleter() {
                static_assert(std::derived_from<T, Recyclable>);
            }

            constexpr void operator()(Type *ptr) const noexcept {
                ptr->Recycle();
            }
        };
    }

    template<class T>
    requires std::derived_from<T, Recyclable>
    using RecyclableUnique = std::unique_ptr<T, detail::RecyclableDeleter<T>>;

    template<class T>
    requires std::derived_from<T, Recyclable>
    using RecyclableShared = std::shared_ptr<T>;
}

#define DECLARE_RECYCLER_GET(type)                                                              \
private:                                                                                        \
    friend class _##type##Pool;                                                                 \
public:                                                                                         \
    using type##Unique = std::unique_ptr<type, uranus::recycler::detail::RecyclableDeleter>;    \
    using type##Shared = std::shared_ptr<type>;                                                 \
    static type *Get();                                                                         \
    static type##Unique GetUnique();                                                            \
    static type##Shared GetShared();                                                            \
    static void ShrinkPool();                                                                   \
private:

#define IMPLEMENT_RECYCLER_GET(type)                                    \
class _##type##Pool final : public uranus::recycler::Recycler<type> {   \
    friend class type;                                                  \
protected:                                                              \
    Recyclable *Create(RecyclerHandle &&handle) const override {        \
        return new type(std::move(handle));                             \
    }                                                                   \
public:                                                                 \
    static _##type##Pool *Instance() {                                  \
        static auto *_inst = new _##type##Pool();                       \
        return _inst;                                                   \
    }                                                                   \
};                                                                      \
type *type::Get() {                                                     \
    auto *raw = _##type##Pool::Instance()->Acquire();                   \
    auto *res = dynamic_cast<type *>(raw);                              \
    assert(res != nullptr);                                             \
    return res;                                                         \
}                                                                       \
type::type##Unique type::GetUnique() {                                  \
    return _##type##Pool::Instance()->AcquireUnique();                  \
}                                                                       \
type::type##Shared type::GetShared() {                                  \
    return _##type##Pool::Instance()->AcquireShared();                  \
}                                                                       \
void type::ShrinkPool() {                                               \
    _##type##Pool::Instance()->Shrink();                                \
}