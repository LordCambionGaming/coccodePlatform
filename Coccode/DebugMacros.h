#pragma once

// Log di debug ripristinati dai suoi strumenti originali, in forma
// semplice: in Debug scrivono in console o su file, in Release le
// macro spariscono e non costano niente.
// Uso: LOG_INFO(false, "spawn ", x, " ", y);

#ifdef DEBUG

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>

namespace debuglog
{
    inline void append(std::ostringstream& out)
    {
        (void)out;
    }

    template <typename T, typename... Args>
    void append(std::ostringstream& out, T&& value, Args&&... rest)
    {
        out << std::forward<T>(value);
        append(out, std::forward<Args>(rest)...);
    }

    template <typename... Args>
    void write(const char* level, bool toFile, Args&&... args)
    {
        std::ostringstream out;
        out << "[" << level << "] ";
        append(out, std::forward<Args>(args)...);

        if (toFile)
        {
            std::ofstream file("logfile.txt", std::ios::app);
            if (file)
                file << out.str() << '\n';
            return;
        }

        const char* color = std::string(level) == "CRITICAL" ? "\033[1;35m"
                          : std::string(level) == "ERROR"    ? "\033[1;31m"
                          : std::string(level) == "WARNING"  ? "\033[38;5;208m"
                                                             : "\033[1;32m";
        std::ostream& stream =
            std::string(level) == "INFO" ? std::cout : std::cerr;
        stream << color << out.str() << "\033[0m\n";
    }
}

#define DEBUG_EXECUTE(code) do { code } while (0)
#define LOG_INFO(toFile, ...) \
    debuglog::write("INFO", toFile, __VA_ARGS__)
#define LOG_WARNING(toFile, ...) \
    debuglog::write("WARNING", toFile, __FILE__, ":", __LINE__, " ", __VA_ARGS__)
#define LOG_ERROR(toFile, ...) \
    debuglog::write("ERROR", toFile, __FILE__, ":", __LINE__, " ", __VA_ARGS__)
#define LOG_CRITICAL(toFile, ...) \
    debuglog::write("CRITICAL", toFile, __FILE__, ":", __LINE__, " ", __VA_ARGS__)

#else

#define DEBUG_EXECUTE(code) do {} while (0)
#define LOG_INFO(toFile, ...) do {} while (0)
#define LOG_WARNING(toFile, ...) do {} while (0)
#define LOG_ERROR(toFile, ...) do {} while (0)
#define LOG_CRITICAL(toFile, ...) do {} while (0)

#endif
