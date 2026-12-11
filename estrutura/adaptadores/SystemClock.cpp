#include "SystemClock.hpp"

#include <ctime>
#include <iomanip>
#include <sstream>

namespace estrutura::adaptadores {
    std::string SystemClock::now() const {
        const std::time_t seconds = std::time(nullptr);

        std::tm local{};
        localtime_r(&seconds, &local);

        std::ostringstream formatted;

        formatted << std::put_time(&local, "%Y-%m-%d %H:%M");

        return formatted.str();
    }
} // namespace estrutura::adaptadores