#include "recycler/Recycler.h"
#include "recycler/Recyclable.h"
#include "recycler/RecyclerHandle.h"

namespace uranus::recycler {

    namespace {
        class RecyclerIdentFactory final : public IdentFactory<int> {
            RecyclerIdentFactory() : IdentFactory(1) {

            }
            ~RecyclerIdentFactory() override = default;
        public:
            static RecyclerIdentFactory *Instance() {
                static auto *inst = new RecyclerIdentFactory();
                return inst;
            }
        };
    }

    void Recycler::ElementDeleter::operator()(Recyclable *ptr) const noexcept {
        delete ptr;
    }

    Recycler::Recycler()
        : id_(RecyclerIdentFactory::Instance()->AcquireID()) {
    }

    Recycler::~Recycler() {
        for (const auto &val: weak_queue_ | std::views::values) {
            delete val;
        }

        RecyclerIdentFactory::Instance()->RecycleID(id_);
    }

    Recycler::ThreadLocalNode *Recycler::GetThreadLocalNode() const noexcept {
        if (const auto it = kNodes.find(id_); it != kNodes.end()) {
            return it->second.get();
        }

        auto node = std::make_unique<ThreadLocalNode>();
        auto *raw = node.get();

        kNodes.insert_or_assign(id_, std::move(node));
        return raw;
    }

    ConcurrentQueue<Recycler::Element> *Recycler::GetWeakQueue(ThreadID id) const noexcept {
        shared_lock lock(mutex_);
        const auto it = weak_queue_.find(tid);
        return it != weak_queue_.end() ? it->second : nullptr;
    }

    Recyclable *Recycler::Acquire() {
        if (!IsInitialized())
            throw std::runtime_error("Recycler is not initialized");

        auto *node = GetThreadLocalNode();
        if (node->stack.empty()) {
            if (auto *weak = GetWeakQueue(node->tid); weak != nullptr && weak->size_approx() > 0) {
                vector<Element> bulk(16);

                while (true) {
                    size_t num = weak->try_dequeue_bulk(bulk.data(), 16);

                    if (num == 0)
                        break;

                    while (num-- > 0) {
                        node->stack.push(std::move(bulk[num]));
                    }
                }
            }
        }

        if (!node->stack.empty()) {
            auto *elem = node->stack.top().release();
            node->stack.pop();

            ++node->usage;
            elem->Initial();

            return elem;
        }

        auto *elem = this->Create(RecyclerHandle(this));

        ++node->usage;
        elem->Initial();

        return elem;
    }

    void Recycler::Recycle(std::thread::id tid, Recyclable *ptr) {
        if (!IsInitialized())
            throw std::runtime_error("Recycler is not initialized");

        if (ptr == nullptr)
            return;

        auto *node = GetThreadLocalNode();
        if (tid == node->tid) {
            node->stack.push({ptr, ElementDeleter{}});
            --node->usage;
            return;
        }

        if (auto *weak = GetWeakQueue(tid)) {
            weak->enqueue({ptr, ElementDeleter{}});
            return;
        }

        delete ptr;
    }

    bool Recycler::IsInitialized() const noexcept {
        const auto *node = GetThreadLocalNode();
        return node->tid != std::thread::id() && node->usage >= 0;
    }

    void Recycler::Initial(const size_t capacity) {
        auto *node = GetThreadLocalNode();
        node->tid = std::this_thread::get_id();

        if (node->usage >= 0) {
            return;
        }

        for (auto idx = capacity; idx > 0; --idx) {
            auto *elem = this->Create(RecyclerHandle(this));
            node->stack.push({ elem, ElementDeleter{} });
        }

        node->usage = 0;

        unique_lock lock(mutex_);
        weak_queue_[node->tid] = new ConcurrentQueue<Element>();
    }
}
