#pragma once
#include <format>
#include <string>


namespace pez
{

/// Formats a duration in seconds as `HH:MM:SS`.
[[nodiscard]]
inline std::string formatTime(float const seconds)
{
    auto const total = static_cast<int>(seconds);
    auto const h     = total / 3600;
    auto const m     = (total % 3600) / 60;
    auto const s     = total % 60;
    return std::format("{:02}:{:02}:{:02}", h, m, s);
}

}  // namespace pez
