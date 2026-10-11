#pragma once

#include "recycler.export.h"

#include <concepts>
#include <memory>
#include <common/FinallyScope.h>

namespace uranus::recycler {

    template<class T>
    using kClearType = std::remove_cvref_t<std::remove_pointer_t<std::remove_all_extents_t<T>>>;

    class Recyclable;

    template<class T>
    requires std::derived_from<T, Recyclable>
    class Recycler;

    class RECYCLER_API Recyclable {

        template<class T>
        requires std::derived_from<T, Recyclable>
        friend class Recycler;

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
    // requires std::derived_from<T, Recyclable>
    using RecyclableShared = std::shared_ptr<T>;
}

#define DECLARE_RECYCLER_GET(type)                                                              \
private:\
    template<class T>\
    friend struct uranus::recycler::RecyclerHandle;\
    template<class T>\
    requires std::derived_from<T, uranus::recycler::Recyclable>\
    friend struct uranus::recycler::detail::ElementDeleter;\
    template<class T>\
    requires std::derived_from<T, uranus::recycler::Recyclable>\
    friend class uranus::recycler::Recycler;\
    friend class _##type##Pool;\
    using type##RecyclerHandle = RecyclerHandle<type>;\
public:\
    using type##Unique = std::unique_ptr<type, uranus::recycler::detail::RecyclableDeleter<type>>;\
    using type##Shared = std::shared_ptr<type>;\
    static type *Get();\
    static type##Unique GetUnique();\
    static type##Unique GetShared();\
    static void ShrinkPool();\
private:

#define IMPLEMENT_RECYCLER_GET(type)                                    \
class _##type##Pool final : public uranus::recycler::Recycler<type> {\
friend class type;\
protected:\
type *Create(type::type##RecyclerHandle &&handle) const override {\
    return new type(std::move(handle));\
}\
public:\
static _##type##Pool *Instance() {\
    static auto *_inst = new _##type##Pool();\
    return _inst;\
}\
    };\
type *type::Get() {\
    return _##type##Pool::Instance()->Acquire();\
}\
type::type##Unique type::GetUnique() {\
    return _##type##Pool::Instance()->AcquireUnique();\
}\
type::type##Shared type::GetShared() {\
    return _##type##Pool::Instance()->AcquireShared();\
}\
void type::ShrinkPool() {\
    _##type##Pool::Instance()->Shrink();\
}