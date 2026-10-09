#pragma once

#include "common.export.h"
#include "noncopy.h"

#include <atomic>
#include <thread>

namespace uranus {

    using std::thread;
    using std::atomic_flag;
    using ThreadID = thread::id;

    class Recyclable;

    class COMMON_API BaseRecycler {

        friend class RecyclerHandle;

    protected:
        BaseRecycler();
        virtual ~BaseRecycler();

    public:
        DISABLE_COPY_MOVE(BaseRecycler)

    protected:
        virtual Recyclable *Acquire() = 0;
        virtual void Recycle(ThreadID tid, Recyclable *ptr) = 0;
    };

    class COMMON_API RecyclerHandle final {

    public:
        RecyclerHandle() = delete;

        explicit RecyclerHandle(BaseRecycler *recycler);
        ~RecyclerHandle();

        RecyclerHandle(const RecyclerHandle &rhs);
        RecyclerHandle(RecyclerHandle &&rhs) noexcept;

        RecyclerHandle &operator=(const RecyclerHandle &rhs) = delete;
        RecyclerHandle &operator=(RecyclerHandle &&rhs) noexcept = delete;

        void Initial();
        void Recycle(Recyclable *ptr);

    private:
        BaseRecycler * const recycler_;
        const ThreadID tid_;
        atomic_flag flag_;
    };

    struct COMMON_API RecyclerDeleter final {
        void operator()(Recyclable *ptr) const noexcept;
    };
}

#define DECLARE_RECYCLER_GET(type)                                          \
private:                                                                    \
    template<class T>                                                       \
    requires std::derived_from<T, Recyclable>                               \
    friend class uranus::Recycler;                                          \
    friend class _##type##Pool;                                             \
    using type##RecyclerHandle = uranus::RecyclerHandle;                    \
public:                                                                     \
    using type##Unique = std::unique_ptr<Package, uranus::RecyclerDeleter>; \
    using type##Shared = std::shared_ptr<Package>;                          \
    static type *Get();                                                     \
    static type##Unique GetUnique();                                        \
    static type##Shared GetShared();                                        \
    static void ShrinkPool();                                               \
private:


#define IMPLEMENT_RECYCLER_GET(type)                                \
class _##type##Pool final : public Recycler<type> {                 \
    friend class type;                                              \
protected:                                                          \
    type *Create(RecyclerHandle &&handle) const override {          \
        return new type(std::move(handle));                         \
    }                                                               \
public:                                                             \
    static _##type##Pool *Instance() {                              \
        static auto *_inst = new _##type##Pool();                   \
        if (!IsInitialized()) {                                     \
            _inst->Initial();                                       \
        }                                                           \
        return _inst;                                               \
    }                                                               \
};                                                                  \
type *type::Get() {                                                 \
    auto *raw = _##type##Pool::Instance()->Acquire();               \
    assert(dynamic_cast<type *>(raw) != nullptr);                   \
    assert(static_cast<type *>(raw) == dynamic_cast<type *>(raw));  \
    return static_cast<type *>(raw);                                \
}                                                                   \
type::type##Unique type::GetUnique() {                              \
    return _##type##Pool::Instance()->AcquireUnique();              \
}                                                                   \
type::type##Shared type::GetShared() {                              \
    return _##type##Pool::Instance()->AcquireShared();              \
}                                                                   \
void type::ShrinkPool() {                                           \
    _##type##Pool::Instance()->Shrink();                            \
}
