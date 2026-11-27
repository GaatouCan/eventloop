#include "actor/ActorShellObject.h"
#include "actor/AbstractActorShell.h"

// namespace uranus::actor {
//     ActorShellObject::ActorShellObject() = default;
//     ActorShellObject::~ActorShellObject() = default;
//
//     void *ActorShellObject::operator new(const std::size_t size) {
//         auto *shell = dynamic_cast<AbstractActorShell *>(AbstractActorShell::currentInThreadExecutor());
//         if (shell == nullptr)
//             throw std::bad_alloc();
//
//         return mi_heap_alloc_new(shell->heap(), size);
//     }
//
//     void ActorShellObject::operator delete(void *ptr) {
//         mi_free(ptr);
//     }
// }
