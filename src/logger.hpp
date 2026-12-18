#ifndef LOGGER_HPP_
#define LOGGER_HPP_

#include <format>

namespace logger
{
template <typename... Args>
inline void trace(const std::format_string<Args...> fmt, Args&&... args)
{
    std::string msg = std::vformat(fmt.get(), std::make_format_args(args...));
    msg += '\n';
    // TODO: Only for Windows yet
    OutputDebugStringA(msg.c_str());
}
}  // namespace logger

#endif
