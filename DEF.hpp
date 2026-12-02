#pragma once

#include "TYPE.hpp"

#include <climits>

constexpr i16 SIZE = 15;            // 棋盘大小

constexpr i64 INF = LLONG_MAX >> 2;

enum Level  // 棋型等级
{
    LV_NONE = 0,
    LV_JJO2, LV_JO2, LV_CO2,        // 跳两格 / 跳一格 / 连
    LV_S3,                          // 眠三 (不分跳连)
    LV_JO3, LV_CO3,                 // 跳活三 / 连活三
    LV_S4,  LV_O4,  LV_5
};

// 组合分
constexpr i64 S_5    = 77'777'777'777;   // 五连       // 直接赢
constexpr i64 S_O4   =  7'777'777'777;   // 活四       // 一强
constexpr i64 S_S4S4 =  7'777'777'777;   // 双眠四     // 一强
constexpr i64 S_S4O3 =     77'777'777;   // 眠四活三   // 先中后强
constexpr i64 S_O3O3 =     17'777'777;   // 双活三     // 先弱后强
constexpr i64 S_S4S3 =      3'777'777;   // 眠四眠三   // 先中后中
constexpr i64 S_S4O2 =      1'777'777;   // 眠四活二   // 先中后弱
constexpr i64 S_S4   =        777'777;   // 冲(眠)四   // 一中
constexpr i64 S_O3S3 =         77'777;   // 活三眠三   // 先弱后中
constexpr i64 S_O3O2 =         37'777;   // 活三活二   // 先弱后弱
constexpr i64 S_CO3  =          7'777;   // 连活三     // 一弱
constexpr i64 S_JO3  =          6'777;   // 跳活三     // 一弱
constexpr i64 S_S3S3 =          3'777;   // 双眠三     // 后置两中
constexpr i64 S_S3O2 =          1'777;   // 眠三活二   // 后置一中一弱
constexpr i64 S_S3   =            377;   // 眠三       // 后置一中攻
constexpr i64 S_O2O2 =            177;   // 双活二     // 后置两弱
constexpr i64 S_CO2  =             37;   // 连活二     // 后置一弱攻
constexpr i64 S_JO2  =             17;   // 跳一格的活二
constexpr i64 S_JJO2 =              7;   // 跳两格的活二
// 强不可打断, 先中可被 中+堵 打断, 弱可被中打断

struct Move                         // 候选点
{
    i16 x = 0;
    i16 y = 0;
    i64 score = 0;
};

constexpr ui64 TT_SIZE = 1 << 18;   // 置换表大小

enum TTFlag : ui8 { TT_NONE = 0, TT_EXACT, TT_LOWER, TT_UPPER };

struct TTEntry                      // 置换表点
{
    ui64 key  = 0;
    i64 score = 0;
    i16 depth = 0;
    i16 mx    = 0;
    i16 my    = 0;
    ui8 flag  = TT_NONE;
};

