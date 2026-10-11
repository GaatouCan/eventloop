#include "recycler/BaseRecycler.h"
#include "recycler/Recyclable.h"
#include "recycler/RecyclerHandle.h"

#include <common/IdentFactory.h>
#include <cmath>

namespace uranus::recycler {
    // namespace {
    //     class RecyclerIdentFactory final : public IdentFactory<int> {
    //         RecyclerIdentFactory() : IdentFactory(1) {
    //         }
    //
    //         ~RecyclerIdentFactory() override = default;
    //
    //     public:
    //         static RecyclerIdentFactory *Instance() {
    //             static auto *inst = new RecyclerIdentFactory();
    //             return inst;
    //         }
    //     };
    BaseRecycler::BaseRecycler() = default;
    BaseRecycler::~BaseRecycler() = default;
    }


        // void ElementDeleter::operator()(Recyclable *ptr) const noexcept {
        //     delete ptr;
        // }
        //
        // ThreadLocalData::ThreadLocalData(BaseRecycler *recycler)
        //     : owner(recycler),
        //       tid(std::this_thread::get_id()),
        //       usage(0) {
        //     for (auto idx = owner->min_capacity_; idx > 0; --idx) {
        //         auto *elem = owner->Create(RecyclerHandle(owner));
        //         stack.push({elem, ElementDeleter{}});
        //     }
        //     owner->InsertWeakQueue(tid);
        // }
        //
        // ThreadLocalData::~ThreadLocalData() {
        //     if (owner != nullptr) {
        //         owner->EraseWeakQueue(tid);
        //     }
        // }
    // }

    // BaseRecycler::BaseRecycler()
    //     : id_(RecyclerIdentFactory::Instance()->AcquireID()),
    //       half_collect_(kRecyclerHalfCollect),
    //       full_collect_(kRecyclerFullCollect),
    //       min_capacity_(kRecyclerMinimumCapacity),
    //       collect_threshold_(kRecyclerCollectThreshold),
    //       collect_rate_(kRecyclerCollectRate) {
    // }
    //
    // BaseRecycler::~BaseRecycler() {
    //     // RecyclerIdentFactory::Instance()->RecycleID(id_);
    // }
    //
    // detail::ThreadLocalData *BaseRecycler::GetThreadLocalData() {
    //     thread_local flat_hash_map<int, unique_ptr<detail::ThreadLocalData>> tlDataMap;
    //
    //     if (const auto it = tlDataMap.find(id_); it != tlDataMap.end()) {
    //         return it->second.get();
    //     }
    //
    //     auto node = make_unique<detail::ThreadLocalData>(this);
    //     auto *raw = node.get();
    //
    //     tlDataMap.insert_or_assign(id_, std::move(node));
    //     return raw;
    // }
    //
    // void BaseRecycler::InsertWeakQueue(const ThreadID tid) {
    //     unique_lock lock(mutex_);
    //     weak_queue_[tid] = make_unique<ConcurrentQueue<detail::RecyclerElement> >();
    // }
    //
    // void BaseRecycler::EraseWeakQueue(const ThreadID tid) {
    //     unique_lock lock(mutex_);
    //     weak_queue_.erase(tid);
    // }
    //
    // bool BaseRecycler::TryEnqueueWeak(const ThreadID tid, detail::RecyclerElement &&elem) {
    //     shared_lock lock(mutex_);
    //     if (const auto it = weak_queue_.find(tid); it != weak_queue_.end()) {
    //         it->second->enqueue(std::move(elem));
    //         return true;
    //     }
    //     return false;
    // }
    //
    // BaseRecycler::QueueType *BaseRecycler::GetWeakQueue(const ThreadID id) const {
    //     shared_lock lock(mutex_);
    //     const auto it = weak_queue_.find(id);
    //     return it != weak_queue_.end() ? it->second.get() : nullptr;
    // }
    //
    // Recyclable *BaseRecycler::Acquire() {
    //     auto *node = GetThreadLocalData();
    //     if (node->stack.empty()) {
    //         if (auto *weak = GetWeakQueue(node->tid); weak != nullptr && weak->size_approx() > 0) {
    //             vector<detail::RecyclerElement> bulk(16);
    //
    //             while (true) {
    //                 size_t num = weak->try_dequeue_bulk(bulk.data(), 16);
    //
    //                 if (num == 0)
    //                     break;
    //
    //                 while (num-- > 0) {
    //                     node->stack.push(std::move(bulk[num]));
    //                 }
    //             }
    //         }
    //     }
    //
    //     if (!node->stack.empty()) {
    //         auto *elem = node->stack.top().release();
    //         node->stack.pop();
    //
    //         ++node->usage;
    //         elem->Initial();
    //
    //         return elem;
    //     }
    //
    //     auto *elem = this->Create(RecyclerHandle(this));
    //
    //     ++node->usage;
    //     elem->Initial();
    //
    //     return elem;
    // }
    //
    // void BaseRecycler::Recycle(const ThreadID tid, Recyclable *ptr) {
    //     if (ptr == nullptr)
    //         return;
    //
    //     detail::RecyclerElement elem{ptr, detail::ElementDeleter{}};
    //
    //     if (tid == std::this_thread::get_id()) {
    //         auto *data = GetThreadLocalData();
    //         data->stack.push(std::move(elem));
    //         --data->usage;
    //         return;
    //     }
    //
    //     if (TryEnqueueWeak(tid, std::move(elem))) {
    //         return;
    //     }
    // }
    //
    // void BaseRecycler::Shrink() {
    //     auto *data = GetThreadLocalData();
    //
    //     const size_t idle = data->stack.size();
    //     const size_t total = data->usage + idle;
    //
    //     if (idle < half_collect_)
    //         return;
    //
    //     if (const double usage_rate = (static_cast<double>(data->usage) / static_cast<double>(total));
    //         idle < full_collect_ && usage_rate > collect_threshold_
    //     ) {
    //         return;
    //     }
    //
    //     auto num = static_cast<size_t>(std::floor(static_cast<float>(total) * collect_rate_));
    //
    //     if (total - num < min_capacity_)
    //         num = total - min_capacity_;
    //
    //     if (num <= 0)
    //         return;
    //
    //     // #ifdef RECYCLER_SPDLOG_ACTIVE
    //     //         SPDLOG_LOGGER_DEBUG(logger_, "Recycler[{}-{}] shrink, num: {}", id_, kThreadID, num);
    //     // #endif
    //
    //     while (num-- > 0 && !data->stack.empty()) {
    //         data->stack.pop();
    //     }
    // }
    //
    // void BaseRecycler::SetHalfCollect(const int num) {
    //     half_collect_ = num;
    // }
    //
    // void BaseRecycler::SetFullCollect(const int num) {
    //     full_collect_ = num;
    // }
    //
    // void BaseRecycler::SetMinimumCapacity(const int num) {
    //     min_capacity_ = num;
    // }
    //
    // void BaseRecycler::SetCollectThreshold(const double threshold) {
    //     collect_threshold_ = threshold;
    // }
    //
    // void BaseRecycler::SetCollectRate(const double rate) {
    //     collect_rate_ = rate;
    // }
//}
