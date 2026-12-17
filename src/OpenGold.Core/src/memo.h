#ifndef OPENGOLD_MEMO_H
#define OPENGOLD_MEMO_H

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <utility>

namespace opengold::por::detail
{
// Keeps a bounded set of recently used results. Archive keys own the records
// used to convert them, and a changed archive produces a new key. Eviction
// releases the cache's references while callers can still use a result they hold.
template <class Key, class Value> class Memo
{
  public:
    explicit Memo(std::size_t capacity = 128) : capacity_(capacity)
    {
    }

    // The value kept for `key`, or else what `make` returns, which is kept.
    // Nothing is kept when `make` throws.
    template <class Make>
    [[nodiscard]] std::shared_ptr<const Value> get(const Key &key, const Make &make)
    {
        {
            const std::scoped_lock lock(mutex_);

            if (const auto found = values_.find(key); found != values_.end())
            {
                found->second.last_use = ++clock_;
                return found->second.value;
            }
        }

        auto value = std::make_shared<const Value>(make());
        const std::scoped_lock lock(mutex_);

        auto found = values_.try_emplace(key, Entry{std::move(value), 0}).first;
        found->second.last_use = ++clock_;
        auto result = found->second.value;
        if (values_.size() > capacity_)
        {
            const auto oldest = std::ranges::min_element(values_, {},
                                                         [](const auto &entry)
                                                         {
                                                             return entry.second.last_use;
                                                         });
            values_.erase(oldest);
        }
        return result;
    }

  private:
    struct Entry
    {
        std::shared_ptr<const Value> value;
        std::uint64_t last_use{};
    };

    std::mutex mutex_;
    std::map<Key, Entry> values_;
    std::size_t capacity_;
    std::uint64_t clock_{};
};

} // namespace opengold::por::detail

#endif
