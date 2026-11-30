#pragma once

#include "huedra/math/vec.hpp"

namespace huedra {

template <typename T>
struct Vec3
{
public:
    Vec3() = default;
    explicit Vec3(T val) : x(val), y(val), z(val) {}
    Vec3(T x, T y, T z) : x(x), y(y), z(z) {}

    template <typename T2, u64 L>
        requires(std::is_convertible_v<T, T2>)
    explicit Vec3(const Vec<T2, L>& vec) : data(vec)
    {}

    template <typename T2>
        requires(std::is_convertible_v<T, T2>)
    explicit Vec3(const Vec3<T2>& vec) : x(static_cast<T>(vec.x)), y(static_cast<T>(vec.y)), z(static_cast<T>(vec.z))
    {}

    union
    {
        Vec<T, 3> data{};
        struct
        {
            T x, y, z;
        };
        struct
        {
            T r, g, b;
        };
        struct
        {
            T s, t, p;
        };
        struct
        {
            T width, height, depth;
        };
    };

    T operator[](u64 index) const { return data[index]; }
    T& operator[](u64 index) { return data[index]; }

    operator std::string() const { return std::format("({}, {}, {})", x, y, z); }
    std::string str() const { return std::format("({}, {}, {})", x, y, z); }

    // No better option than using macros for easy operator overloading
    // NOLINTBEGIN(cppcoreguidelines-macro-usage)
#define VEC_OP(OP)                                                                                                  \
    constexpr Vec3<T> operator OP(const Vec3<T>& rhs) const { return Vec3<T>(x OP rhs.x, y OP rhs.y, z OP rhs.z); } \
                                                                                                                    \
    constexpr Vec3<T> operator OP(T scalar) const { return Vec3<T>(x OP scalar, y OP scalar, z OP scalar); }        \
                                                                                                                    \
    constexpr Vec3<T>& operator OP## = (const Vec3<T>& rhs)                                                         \
    {                                                                                                               \
        x OP## = rhs.x;                                                                                             \
        y OP## = rhs.y;                                                                                             \
        z OP## = rhs.z;                                                                                             \
        return *this;                                                                                               \
    }

    VEC_OP(+);
    VEC_OP(-);
    VEC_OP(*);
    VEC_OP(/);
    VEC_OP(&);
    VEC_OP(|);
    VEC_OP(^);
    VEC_OP(>>);
    VEC_OP(<<);
#undef VEC_OP
    // NOLINTEND(cppcoreguidelines-macro-usage)

    constexpr Vec3<T> operator-() const { return Vec3<T>(-x, -y, -z); }
    constexpr std::strong_ordering operator<=>(const Vec3<T>& rhs) const
    {
        if (auto cmp = x <=> rhs.x; cmp != 0)
        {
            return cmp;
        }
        if (auto cmp = y <=> rhs.y; cmp != 0)
        {
            return cmp;
        }
        return z <=> rhs.z;
    }
    constexpr bool operator==(const Vec3<T>& rhs) const { return x == rhs.x && y == rhs.y && z == rhs.z; };
};

// No better option than using macros for easy operator overloading
// NOLINTBEGIN(cppcoreguidelines-macro-usage)
#define VEC_OP(OP)                                                         \
    template <typename T>                                                  \
    constexpr Vec3<T> operator OP(T scalar, const Vec3<T>& vec)            \
    {                                                                      \
        return Vec3<T>(scalar OP vec.x, scalar OP vec.y, scalar OP vec.z); \
    }

VEC_OP(+);
VEC_OP(-);
VEC_OP(*);
VEC_OP(/);
VEC_OP(&);
VEC_OP(|);
VEC_OP(^);
VEC_OP(>>);
VEC_OP(<<);
#undef VEC_OP
// NOLINTEND(cppcoreguidelines-macro-usage)

using vec3 = Vec3<f32>;
using ivec3 = Vec3<i32>;
using uvec3 = Vec3<u32>;
using bvec3 = Vec3<bool>;
using f64vec3 = Vec3<f64>;

using i8vec3 = Vec3<i8>;
using u8vec3 = Vec3<u8>;
using i16vec3 = Vec3<i16>;
using u16vec3 = Vec3<u16>;
using i32vec3 = Vec3<i32>;
using u32vec3 = Vec3<u32>;
using i64vec3 = Vec3<i64>;
using u64vec3 = Vec3<u64>;

} // namespace huedra

template <typename T>
struct std::formatter<huedra::Vec3<T>>
{
    std::string_view fmtSpec;
    constexpr auto parse(std::format_parse_context& ctx)
    {
        auto it = ctx.begin();
        auto end = ctx.end();

        while (it != end && *it != '}')
        {
            ++it;
        }

        if (ctx.begin() != it)
        {
            fmtSpec = std::string_view(ctx.begin(), it);
        }

        return it;
    }

    auto format(const huedra::Vec3<T>& vec, std::format_context& ctx) const
    {
        std::string elemFmt = "{}";
        if (!fmtSpec.empty())
        {
            elemFmt = "{" + std::string(1, ':') + std::string(fmtSpec) + "}";
        }
        auto out = ctx.out();
        out = std::format_to(out, "(");
        out = std::vformat_to(out, elemFmt, std::make_format_args(vec.x));
        out = std::format_to(out, ", ");
        out = std::vformat_to(out, elemFmt, std::make_format_args(vec.y));
        out = std::format_to(out, ", ");
        out = std::vformat_to(out, elemFmt, std::make_format_args(vec.z));
        return std::format_to(out, ")");
    }
};