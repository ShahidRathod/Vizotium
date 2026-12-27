#pragma once
#include <iostream>
#include <string>
#include <type_traits>
#include <cstdint>
#include <cstddef>


#define YELLOW_CLR "\033[0;33m"
#define RESET_CLR "\033[0m"
#define __FILENAME__ (strrchr(__FILE__, '/') ? strrchr(__FILE__, '/') + 1 : \
                     (strrchr(__FILE__, '\\') ? strrchr(__FILE__, '\\') + 1 : __FILE__))


template <typename... Args>
constexpr auto count_args(Args... args)
-> std::integral_constant<int, sizeof...(Args)> {
    return {};
}

constexpr int strlen_comp(const char* str) {
    int i = 0;
    while (str[i++]);
    return i;
}


using DebugId = std::uint64_t;

constexpr DebugId hash(std::size_t) {
    return 1;
}

template <std::size_t N, std::size_t... Ns>
constexpr DebugId hash(std::size_t n,
    const char(&str)[N],
    const char(&...rest)[Ns]) {

    DebugId val = 0;
    for (std::size_t k = 0; k < N - 1; ++k) {
        std::size_t i = n + k;

        val += static_cast<DebugId>(static_cast<unsigned char>(str[k]))
            * (DebugId{ 2 } << (i % 17));
    }

    return val + hash(n + N - 1, rest...);
}



struct IdMaker {
    inline static DebugId latest_id_invoked = -1;
    DebugId val;

    IdMaker() {}

    IdMaker(DebugId v) {
        val = v;
    }

    bool latest_envoked() {
        return val == latest_id_invoked;
    }

    void enwoke() {
        latest_id_invoked = val;
    }
};



template <int args_n, int str_len, int file_len>
struct Debugger {
    const char* file;
    int line;
    IdMaker id;
    char* names[args_n];
    char buff[str_len];


    Debugger(const char(&file)[file_len], int line, const char(&args)[str_len])
        : file(file), line(line) {

        int w = 0;
        for (int i = 0; i < str_len; i++) {
            if (args[i] != ' ') {
                buff[w] = args[i];
                w++;
            }
        }

        id = IdMaker(hash(line, file, buff));
        int n = 0;
        char* start = buff;
        for (int i = 0; i < w; i++) {
            //if (buff[i] == '.') {
                //start = buff + i + 1;
            //}
            if (buff[i] == ',' || buff[i] == '\0') {
                buff[i] = '\0';
                names[n++] = start;
                start = buff + i + 1;
            }
        }
    }

    void debug(int) {
        std::cout << "\n";
        id.enwoke();
    }

    template <typename T, typename... Args>
    void debug(int n, T arg, Args... args) {
        if (n == 0 && !id.latest_envoked()) {
            //std::cout << YELLOW_CLR << "DEBUG (" << line << ") " << file << "\n" << RESET_CLR;
        }

        std::cout << names[n] << "=" << arg << "  ";
        debug(n + 1, args...);
    }
};

#define dbg(...) Debugger<decltype(count_args(__VA_ARGS__))::value,strlen_comp(#__VA_ARGS__),strlen_comp(__FILE__)>{__FILE__, __LINE__, #__VA_ARGS__}.debug(0, __VA_ARGS__)


#define dbg_iter_hlpr(x, len, op, member, n)                   \
    do {                                                        \
        /*std::cout << YELLOW_CLR << "DEBUG (" << __LINE__        \
                  << ") " << __FILENAME__ << "\n" << RESET_CLR;*/ \
        std::cout << #x #op #member << " = ";                  \
        bool first = true;                                      \
        if ((n) == -1) {                                        \
            std::cout << "{";                                   \
            for (std::size_t idx = 0; idx < (len); ++idx) {     \
                if (!first) std::cout << ", ";                  \
                std::cout << ((x)[idx] op member);              \
                first = false;                                  \
            }                                                   \
            std::cout << "}\n";                                 \
        } else if ((n) <= 0) {                                  \
            std::cout << "<invalid column count>\n";           \
        } else {                                                \
            std::cout << "{\n";                                 \
            for (std::size_t idx = 0; idx < (len); ++idx) {     \
                if (idx % (n) == 0) {                           \
                    if (idx != 0) std::cout << ",\n";           \
                    std::cout << "  {";                         \
                    first = true;                               \
                }                                               \
                if (!first) std::cout << ", ";                  \
                std::cout << ((x)[idx] op member);              \
                first = false;                                  \
                if ((idx + 1) % (n) == 0 ||                     \
                    idx + 1 == (len))                           \
                    std::cout << "}";                           \
            }                                                   \
            std::cout << "\n}\n";                               \
        }                                                       \
    } while (false)

#define dbg_iter(x, len) dbg_iter_hlpr(x, len, , , -1)

#define dbg_iter_multi(x, len, n) dbg_iter_hlpr(x, len, , , n)

#define dbg_iter_membr(x, len, member) \
    dbg_iter_hlpr(x, len, ., member, -1)

#define dbg_iter_membr_multi(x, len, member, n) \
    dbg_iter_hlpr(x, len, ., member, n)

# 
#define say(x) std::cout<<#x<<"\n";

#define dbg_iter_sz(x) dbg_iter(x,x.size());