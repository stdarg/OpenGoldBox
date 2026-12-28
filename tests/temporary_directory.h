#ifndef OPENGOLD_TEMPORARY_DIRECTORY_H
#define OPENGOLD_TEMPORARY_DIRECTORY_H
#include <chrono>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>

namespace opengold::test
{
// Creates an empty folder of the caller's own in the system's temporary folder,
// named for name_prefix. The caller removes it.
[[nodiscard]] inline std::filesystem::path create_temporary_directory(std::string_view name_prefix)
{
    const auto unnumbered =
        std::filesystem::temp_directory_path() /
        (std::string(name_prefix) + "-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));

    // Parallel processes can read the same clock tick. Claim a directory
    // atomically and retry with another name if it already exists.
    for (unsigned suffix = 0;; ++suffix)
    {
        auto candidate = unnumbered;
        candidate += "-" + std::to_string(suffix);

        if (std::filesystem::create_directory(candidate))
        {
            return candidate;
        }
    }
}

// A folder of its owner's own, removed with all it holds when the owner is done.
class TemporaryDirectory
{
  public:
    explicit TemporaryDirectory(std::string_view name_prefix)
        : path_(create_temporary_directory(name_prefix))
    {
    }

    ~TemporaryDirectory()
    {
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
    }

    TemporaryDirectory(const TemporaryDirectory &) = delete;
    TemporaryDirectory &operator=(const TemporaryDirectory &) = delete;
    TemporaryDirectory(TemporaryDirectory &&) = delete;
    TemporaryDirectory &operator=(TemporaryDirectory &&) = delete;

    [[nodiscard]] const std::filesystem::path &path() const noexcept
    {
        return path_;
    }

  private:
    std::filesystem::path path_;
};
} // namespace opengold::test
#endif
