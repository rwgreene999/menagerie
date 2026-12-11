#pragma once

#include <cmath>

namespace menagerie {

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    Vec2() = default;
    Vec2(float xValue, float yValue)
        : x(xValue)
        , y(yValue)
    {
    }

    Vec2 operator+(const Vec2& other) const { return Vec2(x + other.x, y + other.y); }
    Vec2 operator-(const Vec2& other) const { return Vec2(x - other.x, y - other.y); }
    Vec2 operator-() const { return Vec2(-x, -y); }
    Vec2 operator*(float factor) const { return Vec2(x * factor, y * factor); }
    Vec2 operator/(float divisor) const { return Vec2(x / divisor, y / divisor); }

    Vec2& operator+=(const Vec2& other)
    {
        x += other.x;
        y += other.y;
        return *this;
    }
    Vec2& operator-=(const Vec2& other)
    {
        x -= other.x;
        y -= other.y;
        return *this;
    }
    Vec2& operator*=(float factor)
    {
        x *= factor;
        y *= factor;
        return *this;
    }

    float lengthSquared() const { return x * x + y * y; }
    float length() const { return std::sqrt(lengthSquared()); }

    Vec2 normalized() const
    {
        const float len = length();
        return len > 1.0e-6f ? Vec2(x / len, y / len) : Vec2();
    }

    Vec2 limited(float maxLength) const
    {
        const float lenSquared = lengthSquared();
        if (lenSquared <= maxLength * maxLength || lenSquared <= 1.0e-9f) {
            return *this;
        }
        return normalized() * maxLength;
    }

    float distanceSquared(const Vec2& other) const { return (*this - other).lengthSquared(); }
    float distance(const Vec2& other) const { return (*this - other).length(); }

    float dot(const Vec2& other) const { return x * other.x + y * other.y; }
    float heading() const { return std::atan2(y, x); }

    Vec2 rotated(float radians) const
    {
        const float c = std::cos(radians);
        const float s = std::sin(radians);
        return Vec2(x * c - y * s, x * s + y * c);
    }
};

inline Vec2 operator*(float factor, const Vec2& value)
{
    return value * factor;
}

inline Vec2 lerp(const Vec2& a, const Vec2& b, float t)
{
    return a + (b - a) * t;
}

} // namespace menagerie
