//
//  ZEPTO-8 — Fantasy console emulator
//
//  Copyright © 2016—2020 Sam Hocevar <sam@hocevar.net>
//
//  This program is free software. It comes without any warranty, to
//  the extent permitted by applicable law. You can redistribute it
//  and/or modify it under the terms of the Do What the Fuck You Want
//  to Public License, Version 2, as published by the WTFPL Task Force.
//  See http://www.wtfpl.net/ for more details.
//

#pragma once

#include <stdint.h>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <type_traits>

// 在强制 C++ 模式下，直接使用 std 命名空间
using std::abs;
using std::min;
using std::max;

namespace z8
{

struct fix32
{
    // 数据成员必须对所有人可见
    int32_t m_bits;

    inline fix32() = default;

    // --- 构造函数 ---

    // Double 转换 (隐式，用于 Lua 数字字面量)
    inline fix32(double d)
      : m_bits(int32_t(int64_t(d * 65536.0)))
    {}

    // 基础 8/16 位整数转换
    inline fix32(int8_t x)  : m_bits(int32_t(x << 16)) {}
    inline fix32(uint8_t x) : m_bits(int32_t(x << 16)) {}
    inline fix32(int16_t x) : m_bits(int32_t(x << 16)) {}
    inline fix32(uint16_t x) : m_bits(int32_t(x << 16)) {}

    /* * [关键修复] 32位整数全覆盖策略
     * 在 ESP32/Xtensa 上：
     * int      != int32_t (long)
     * unsigned != uint32_t (unsigned long)
     * 因此必须把这四种情况都显式列出，才能消除歧义。
     */
    
    // 1. 处理标准 int (解决 "ambiguous" 错误)
    inline fix32(int x) : m_bits(int32_t((int32_t)x << 16)) {}
    inline fix32(unsigned int x) : m_bits(int32_t((uint32_t)x << 16)) {}

    // 2. 处理 int32_t/long (解决 "lua_Number" 宏转换)
    inline fix32(int32_t x)  : m_bits(int32_t(x << 16)) {}
    inline fix32(uint32_t x) : m_bits(int32_t(x << 16)) {}

    // 64 位整数转换 (explicit 以防意外溢出，但 Lua 显式强转时仍可用)
    inline explicit fix32(int64_t x)  : m_bits(int32_t(x << 16)) {}
    inline explicit fix32(uint64_t x) : m_bits(int32_t(x << 16)) {}
    
    // --- 类型转换运算符 ---

    inline operator double() const
    {
        return double(m_bits) * (1.0 / 65536.0);
    }

    inline explicit operator int8_t()   const { return m_bits >> 16; }
    inline explicit operator uint8_t()  const { return m_bits >> 16; }
    inline explicit operator int16_t()  const { return m_bits >> 16; }
    inline explicit operator uint16_t() const { return m_bits >> 16; }
    inline explicit operator int32_t()  const { return m_bits >> 16; }
    inline explicit operator uint32_t() const { return m_bits >> 16; }
    inline explicit operator int64_t()  const { return m_bits >> 16; }
    inline explicit operator uint64_t() const { return m_bits >> 16; }
    
    // 模板转换支持
    template<typename T,
             typename std::enable_if<(std::is_same<T, long>::value ||
                                      std::is_same<T, unsigned long>::value) &&
                                     !std::is_same<T, int32_t>::value &&
                                     !std::is_same<T, uint32_t>::value &&
                                     !std::is_same<T, int64_t>::value &&
                                     !std::is_same<T, uint64_t>::value &&
                                     !std::is_same<T, int>::value &&        // 排除已处理的 int
                                     !std::is_same<T, unsigned int>::value  // 排除已处理的 uint
                                     >::type *...>
    inline explicit operator T() const { return T(m_bits >> 16); }

    // --- 核心功能 ---

    static inline fix32 frombits(int32_t x)
    {
        fix32 ret; ret.m_bits = x; return ret;
    }

    inline int32_t bits() const { return m_bits; }

    // --- 运算符重载 ---

    inline explicit operator bool() const { return bool(m_bits); }
    inline bool operator ==(fix32 x) const { return m_bits == x.m_bits; }
    inline bool operator !=(fix32 x) const { return m_bits != x.m_bits; }
    inline bool operator  <(fix32 x) const { return m_bits  < x.m_bits; }
    inline bool operator  >(fix32 x) const { return m_bits  > x.m_bits; }
    inline bool operator <=(fix32 x) const { return m_bits <= x.m_bits; }
    inline bool operator >=(fix32 x) const { return m_bits >= x.m_bits; }

    inline fix32& operator ++() { m_bits += 0x10000; return *this; }
    inline fix32& operator --() { m_bits -= 0x10000; return *this; }
    inline fix32 operator ++(int) { fix32 ret = *this; ++*this; return ret; }
    inline fix32 operator --(int) { fix32 ret = *this; --*this; return ret; }

    inline fix32 const &operator +() const { return *this; }
    inline fix32 operator -() const { return frombits(-m_bits); }
    inline fix32 operator ~() const { return frombits(~m_bits); }

    inline fix32 operator +(fix32 x) const { return frombits(m_bits + x.m_bits); }
    inline fix32 operator -(fix32 x) const { return frombits(m_bits - x.m_bits); }
    inline fix32 operator &(fix32 x) const { return frombits(m_bits & x.m_bits); }
    inline fix32 operator |(fix32 x) const { return frombits(m_bits | x.m_bits); }
    inline fix32 operator ^(fix32 x) const { return frombits(m_bits ^ x.m_bits); }

    inline fix32 operator *(fix32 x) const
    {
        return frombits(int64_t(m_bits) * x.m_bits >> 16);
    }

    inline fix32 operator /(fix32 x) const
    {
        if (x.m_bits == 0x10000)
            return *this;

        if (x.m_bits)
        {
            int64_t result = int64_t(m_bits) * 0x10000 / x.m_bits;
            if (std::abs(result) <= 0x7fffffffu)
                return frombits(int32_t(result));
        }
        return frombits((m_bits ^ x.m_bits) >= 0 ? 0x7fffffffu : 0x80000001u);
    }

    inline fix32 operator %(fix32 x) const
    {
        fix32 ax = abs(x);
        int32_t result = ax.m_bits ? m_bits % ax.m_bits : m_bits;
        return frombits(result >= 0 ? result : result + ax.m_bits);
    }

    inline fix32 operator <<(int y) const
    {
        return y < 0 ? lshr(*this, -y) : frombits(y >= 32 ? 0 : bits() << y);
    }

    inline fix32 operator >>(int y) const
    {
        return y < 0 ? *this << -y : frombits(bits() >> std::min(y, 31));
    }

    inline fix32& operator +=(fix32 x) { return *this = *this + x; }
    inline fix32& operator -=(fix32 x) { return *this = *this - x; }
    inline fix32& operator &=(fix32 x) { return *this = *this & x; }
    inline fix32& operator |=(fix32 x) { return *this = *this | x; }
    inline fix32& operator ^=(fix32 x) { return *this = *this ^ x; }
    inline fix32& operator *=(fix32 x) { return *this = *this * x; }
    inline fix32& operator /=(fix32 x) { return *this = *this / x; }
    inline fix32& operator %=(fix32 x) { return *this = *this % x; }

    // --- 静态辅助函数 ---

    static inline fix32 abs(fix32 a) { return a.m_bits > 0 ? a : -a; }
    static inline fix32 min(fix32 a, fix32 b) { return a < b ? a : b; }
    static inline fix32 max(fix32 a, fix32 b) { return a > b ? a : b; }

    static inline fix32 ceil(fix32 x) { return -floor(-x); }
    static inline fix32 floor(fix32 x) { return frombits(x.m_bits & 0xffff0000); }
    static inline fix32 modf(fix32 x) { return frombits(x.m_bits & 0x0000ffff); }

    static fix32 pow(fix32 x, fix32 y) 
    {
        if ((y.m_bits & 0xffff0000) == (uint32_t)y.m_bits) {
            return pow(x, (int)y);
        }
        return fix32(std::pow(double(x), double(y))); 
    }

    static fix32 pow(fix32 x, int y) 
    {
        fix32 res = fix32((int32_t)1);
        if (y > 0) {
            for(int i = 0; i < y; i++) res *= x;
        } else {
            for(int i = 0; i > y; i--) res /= x;
        }
        return res;
    }

    static inline fix32 lshr(fix32 x, int y)
    {
        return y < 0 ? x << -y : frombits(y >= 32 ? 0 : uint32_t(x.bits()) >> y);
    }

    static inline fix32 rotl(fix32 x, int y)
    {
        y &= 0x1f;
        return frombits((x.bits() << y) | (uint32_t(x.bits()) >> (32 - y)));
    }

    static inline fix32 rotr(fix32 x, int y)
    {
        y &= 0x1f;
        return frombits((uint32_t(x.bits()) >> y) | (x.bits() << (32 - y)));
    }

    static inline fix32 ldexp(fix32 x, int y)
    {
        return fix32(std::ldexp((double)x, y));
    }
};

} // namespace z8