#include <hatogin/server/process_memory.hpp>

#ifdef _WIN32
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
// clang-format off
#  include <windows.h>
#  include <psapi.h>
// clang-format on
#elif defined(__linux__)
#  include <fstream>
#  include <unistd.h>
#endif

namespace hatogin::server {

std::uint64_t read_process_rss_kb() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS counters{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters)) == 0) {
        return 0;
    }
    return static_cast<std::uint64_t>(counters.WorkingSetSize) / 1024ULL;
#elif defined(__linux__)
    std::ifstream statm("/proc/self/statm");
    std::uint64_t total_pages = 0;
    std::uint64_t resident_pages = 0;
    if (!(statm >> total_pages >> resident_pages)) {
        return 0;
    }
    const long page_size = ::sysconf(_SC_PAGESIZE);
    if (page_size <= 0) {
        return 0;
    }
    return (resident_pages * static_cast<std::uint64_t>(page_size)) / 1024ULL;
#else
    return 0;
#endif
}

} // namespace hatogin::server
