#ifndef OPENGOLD_MEMO_H
#define OPENGOLD_MEMO_H

#include <map>
#include <memory>
#include <mutex>

namespace opengold::por::detail
{
// Keeps what was made for a key for the life of the process. A key that names
// the records something was made from holds them by shared pointer: they then
// stay alive, and a file read again gets new records and so a new key. Values
// are shared and read-only. Safe to use from several threads.
template <class Key, class Value> class Memo
{
  public:
    // The value kept for `key`, or else what `make` returns, which is kept.
    // Nothing is kept when `make` throws.
    template <class Make>
    [[nodiscard]] std::shared_ptr<const Value> get(const Key &key, const Make &make)
    {
        {
            const std::scoped_lock lock(mutex_);

            if (const auto found = values_.find(key); found != values_.end())
            {
                return found->second;
            }
        }

        auto value = std::make_shared<const Value>(make());
        const std::scoped_lock lock(mutex_);

        return values_.try_emplace(key, std::move(value)).first->second;
    }

  private:
    std::mutex mutex_;
    std::map<Key, std::shared_ptr<const Value>> values_;
};

} // namespace opengold::por::detail

#endif
