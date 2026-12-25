#pragma once

#include <string>
#include <vector>

#define UNI_HAT   U"\u0302"
#define UNI_THETA U"\u03B8"
#define UNI_SQRT  U"\u221A"
#define UNI_PI    U"\u03C0"
#define UNI_SUM   U"\u2211"
#define UNI_INF   U"\u221E"
#define UNI_NABLA U"\u2207"
#define UNI_PART  U"\u2202"
#define UNI_BETA  U"\u03B2"
#define UNI_ETA   U"\u03B7"
#define UNI_EPSILON U"\u03B5"
#define UNI_SUB_PLUS  U"\u208A"
#define UNI_SUB_MINUS U"\u208B"
#define UNI_SUPER_2   U"\u00B2"
#define UNI_SUB_0 U"\u2080"
#define UNI_SUB_1 U"\u2081"
#define UNI_SUB_2 U"\u2082"
#define UNI_SUB_3 U"\u2083"
#define UNI_SUB_4 U"\u2084"
#define UNI_SUB_5 U"\u2085"
#define UNI_SUB_6 U"\u2086"
#define UNI_SUB_7 U"\u2087"
#define UNI_SUB_8 U"\u2088"
#define UNI_SUB_9 U"\u2089"

#define UNI_SUB_A U"\u2090"
#define UNI_SUB_E U"\u2091"
#define UNI_SUB_H U"\u2095"
#define UNI_SUB_K U"\u2096"
#define UNI_SUB_L U"\u2097"
#define UNI_SUB_M U"\u2098"
#define UNI_SUB_N U"\u2099"
#define UNI_SUB_P U"\u209A"
#define UNI_SUB_S U"\u209B"
#define UNI_SUB_T U"\u209C"
#define UNI_SUB_X U"\u2093"
#define UNI_HLINE U"\u2500"

//#define UNI_HLINE U"-"

//#define UNI_HLINE U"\u2501"

#define UNI_ALL { \
    UNI_HAT, UNI_THETA, UNI_SQRT, UNI_PI, UNI_SUM, UNI_INF, \
    UNI_NABLA, UNI_PART, UNI_BETA, UNI_ETA, UNI_EPSILON, \
    UNI_SUB_0, UNI_SUB_1, UNI_SUB_2, UNI_SUB_3, UNI_SUB_4, \
    UNI_SUB_5, UNI_SUB_6, UNI_SUB_7, UNI_SUB_8, UNI_SUB_9, \
    UNI_SUB_A, UNI_SUB_E, UNI_SUB_H, UNI_SUB_K, UNI_SUB_L, \
    UNI_SUB_M, UNI_SUB_N, UNI_SUB_P, UNI_SUB_S, UNI_SUB_T, UNI_SUB_X ,UNI_HLINE, \
    UNI_SUB_PLUS, UNI_SUB_MINUS, UNI_SUPER_2 \
}

std::vector<std::u32string> unicode_chars = UNI_ALL;
