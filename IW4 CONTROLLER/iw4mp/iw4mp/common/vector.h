#pragma once

#ifndef _VECTOR_H
#define _VECTOR_H

#define M_PI 3.14159265358979323846264338327950288

typedef float vec_t;

struct Vector2
{
    float x, y;

    Vector2();
    ~Vector2();
    Vector2(float x, float y);
    Vector2(float vec[2]);

    bool operator==(Vector2& coords);
    bool operator!=(Vector2& coords);
    bool operator>=(Vector2& coords);
    bool operator<=(Vector2& coords);

    const Vector2 operator-();
    const Vector2 operator-(Vector2 const& coords);
    const Vector2 operator+(Vector2 const& coords);
    const Vector2 operator*(Vector2 const& coords);
    const Vector2 operator/(Vector2 const& coords);

    const Vector2 operator-(float const* vec);
    const Vector2 operator+(float const* vec);
    const Vector2 operator*(float const* vec);
    const Vector2 operator/(float const* vec);

    const Vector2 operator-=(Vector2 const& coords);
    const Vector2 operator+=(Vector2 const& coords);
    const Vector2 operator*=(Vector2 const& coords);
    const Vector2 operator/=(Vector2 const& coords);

    const Vector2 operator-=(float const* vec);
    const Vector2 operator+=(float const* vec);
    const Vector2 operator*=(float const* vec);
    const Vector2 operator/=(float const* vec);

    operator float* ();

    const float Length(void);
    const Vector2 normalize(void);
    const float GetDistance(Vector2 coords);
    const float DotProduct(Vector2 coords);
};

struct Vector3
{
    float x, y, z;

    Vector3();
    ~Vector3();
    Vector3(float x, float y);
    Vector3(float x, float y, float z);
    Vector3(float vec[3]);

    bool operator==(Vector3& coords);
    bool operator!=(Vector3& coords);
    bool operator>=(Vector3& coords);
    bool operator<=(Vector3& coords);

    bool operator==(float* coords);
    bool operator!=(float* coords);
    bool operator>=(float* coords);
    bool operator<=(float* coords);

    const Vector3 operator-();

    const Vector3 operator-(Vector3 const& coords);
    const Vector3 operator+(Vector3 const& coords);
    const Vector3 operator*(Vector3 const& coords);
    const Vector3 operator/(Vector3 const& coords);

    const Vector3 operator-(float const* coords);
    const Vector3 operator+(float const* coords);
    const Vector3 operator*(float const* coords);
    const Vector3 operator/(float const* coords);

    const Vector3 operator-=(Vector3 const& coords);
    const Vector3 operator+=(Vector3 const& coords);
    const Vector3 operator*=(Vector3 const& coords);
    const Vector3 operator/=(Vector3 const& coords);

    const Vector3 operator-=(float const* coords);
    const Vector3 operator+=(float const* coords);
    const Vector3 operator*=(float const* coords);
    const Vector3 operator/=(float const* coords);

    operator float* ();

    const float Length(void);
    const Vector3 normalize(void);
    const float GetDistance(Vector3 coords);
    const float DotProduct(Vector3 coords);
    const Vector3 Radian();
    void print(const float vec);
};


struct Vector4
{
    float x, y, z, w;

    Vector4();
    ~Vector4();
    Vector4(float x, float y, float z);
    Vector4(float x, float y, float z, float w);
    Vector4(float vec[4]);

    bool operator==(Vector4& coords);
    bool operator!=(Vector4& coords);
    bool operator>=(Vector4& coords);
    bool operator<=(Vector4& coords);

    bool operator==(float* coords);
    bool operator!=(float* coords);
    bool operator>=(float* coords);
    bool operator<=(float* coords);

    const Vector4 operator-();

    const Vector4 operator-(Vector4 const& coords);
    const Vector4 operator+(Vector4 const& coords);
    const Vector4 operator*(Vector4 const& coords);
    const Vector4 operator/(Vector4 const& coords);

    const Vector4 operator-(float const* coords);
    const Vector4 operator+(float const* coords);
    const Vector4 operator*(float const* coords);
    const Vector4 operator/(float const* coords);

    const Vector4 operator-=(Vector4 const& coords);
    const Vector4 operator+=(Vector4 const& coords);
    const Vector4 operator*=(Vector4 const& coords);
    const Vector4 operator/=(Vector4 const& coords);

    const Vector4 operator-=(float const* coords);
    const Vector4 operator+=(float const* coords);
    const Vector4 operator*=(float const* coords);
    const Vector4 operator/=(float const* coords);

    operator float* ();

    const float Length(void);
    const Vector4 normalize(void);
    const float GetDistance(Vector4 coords);
    const float DotProduct(Vector4 coords);
};


Vector3 AnglesToForward(Vector3 origin, Vector3 Angles, float distance);

#endif
