#ifndef OPENGOLD_LAZY_H
#define OPENGOLD_LAZY_H

#include <functional>
#include <mutex>
#include <utility>

namespace opengold::por::detail
{
// A value that is ready, or else built when first asked for. Threads may ask at
// once: one builds it and the others wait. A build that throws is tried again.
template <class Value> class Lazy
{
  public:
    explicit Lazy(Value ready) : value_(std::move(ready))
    {
    }

    explicit Lazy(std::function<Value()> build) : build_(std::move(build))
    {
    }

    [[nodiscard]] const Value &get()
    {
        std::call_once(once_,
                       [this]
                       {
                           if (build_)
                           {
                               value_ = build_();
                               build_ = nullptr;
                           }
                       });

        return value_;
    }

  private:
    std::once_flag once_;
    std::function<Value()> build_;
    Value value_{};
};

} // namespace opengold::por::detail

#endif
