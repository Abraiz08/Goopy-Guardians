#pragma once
#include <iostream>
#include <type_traits>

#ifndef DEBUG_BUILD
    #ifndef NDEBUG
        #define NDEBUG
    #endif
#elif defined NDEBUG
    #undef NDEBUG
#endif

#ifdef DEBUG_BUILD
    #define DEBUG_CERR(str) std::cerr << str << std::endl
#else
    #define DEBUG_CERR(str) \
        do                  \
        {                   \
        } while (0)
#endif

#ifdef DEBUG_BUILD
    #define DEBUG_PRINTLN(str) std::cout << str << std::endl
#else
    #define DEBUG_PRINTLN(str) \
        do                     \
        {                      \
        } while (0)
#endif

// constexpr for (WARNING -- USE AT YOUR OWN RISK AND IFF ALL VALUES ARE CONSTEXPR)
// from: https://artificial-mind.net/blog/2020/10/31/constexpr-for
template<auto Begin, auto End, auto Inc, typename F>
constexpr void constexpr_for(F&& f)
{
    if constexpr (Begin < End)
    {
        f(std::integral_constant<decltype(Begin), Begin>());
        constexpr_for<Begin + Inc, End, Inc>(f);
    }
}
