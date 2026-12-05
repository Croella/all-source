#include "pch.h"

vec2_t::vec2_t()
{
    x = 0.f;
    y = 0.f;
}

vec2_t::~vec2_t()
{
}

vec2_t::vec2_t(float x, float y)
{
    this->x = x;
    this->y = y;
}

vec2_t::vec2_t(float vec[2])
{
    if (vec != 0)
    {
        this->x = vec[0];
        this->y = vec[1];
    }
    else
    {
        this->x = this->y = 0;
    }
}

bool vec2_t::operator==(vec2_t& coords)
{
    return (this->x == coords.x && this->y == coords.y);
}

bool vec2_t::operator!=(vec2_t& coords)
{
    return !(this->x == coords.x && this->y == coords.y);
}

bool vec2_t::operator>=(vec2_t& coords)
{
    return (this->x >= coords.x && this->y >= coords.y);
}

bool vec2_t::operator<=(vec2_t& coords)
{
    return (this->x <= coords.x && this->y <= coords.y);
}

const vec2_t vec2_t::operator-()
{
    return vec2_t(-x, -y);
}

const vec2_t vec2_t::operator-(vec2_t const& coords)
{
    return vec2_t(this->x - coords.x, this->y - coords.y);
}

const vec2_t vec2_t::operator+(vec2_t const& coords)
{
    return vec2_t(this->x + coords.x, this->y + coords.y);
}

const vec2_t vec2_t::operator*(vec2_t const& coords)
{
    return vec2_t(this->x * coords.x, this->y * coords.y);
}

const vec2_t vec2_t::operator/(vec2_t const& coords)
{
    return vec2_t(this->x / coords.x, this->y / coords.y);
}

const vec2_t vec2_t::operator-(float const* vec)
{
    return vec2_t(this->x - vec[0], this->y - vec[1]);
}

const vec2_t vec2_t::operator+(float const* vec)
{
    return vec2_t(this->x + vec[0], this->y + vec[1]);
}

const vec2_t vec2_t::operator*(float const* vec)
{
    return vec2_t(this->x * vec[0], this->y * vec[1]);
}

const vec2_t vec2_t::operator/(float const* vec)
{
    return vec2_t(this->x / vec[0], this->y / vec[1]);
}

const vec2_t vec2_t::operator-=(vec2_t const& coords)
{
    return vec2_t(this->x -= coords.x, this->y -= coords.y);
}

const vec2_t vec2_t::operator+=(vec2_t const& coords)
{
    return vec2_t(this->x += coords.x, this->y += coords.y);
}

const vec2_t vec2_t::operator*=(vec2_t const& coords)
{
    return vec2_t(this->x *= coords.x, this->y *= coords.y);
}

const vec2_t vec2_t::operator/=(vec2_t const& coords)
{
    return vec2_t(this->x /= coords.x, this->y /= coords.y);
}

const vec2_t vec2_t::operator-=(float const* vec)
{
    return vec2_t(this->x -= vec[0], this->y -= vec[1]);
}

const vec2_t vec2_t::operator+=(float const* vec)
{
    return vec2_t(this->x += vec[0], this->y += vec[1]);

}

const vec2_t vec2_t::operator*=(float const* vec)
{
    return vec2_t(this->x *= vec[0], this->y *= vec[1]);

}

const vec2_t vec2_t::operator/=(float const* vec)
{
    return vec2_t(this->x /= vec[0], this->y /= vec[1]);

}

vec2_t::operator float* ()
{
    return (float*)&this[0];
}

const float vec2_t::Length(void)
{
    return sqrt(x * x + y * y);
}

const vec2_t vec2_t::normalize(void)
{
    float Len = Length();

    if (!Len)
        return vec2_t(0, 0);
    Len = 1 / Len;
    return vec2_t(x * Len, y * Len);
}

const float vec2_t::GetDistance(vec2_t coords)
{
    float x = this->x - coords.x;
    float y = this->y - coords.y;
    return sqrt((x * x) + (y * y)) * 0.03048f;
}

const float vec2_t::DotProduct(vec2_t coords)
{
    return (this->x * coords.x) + (this->y * coords.y);
}

vec3_t::vec3_t()
{
    this->x = this->y = this->z = 0;
}

vec3_t::~vec3_t()
{
}

vec3_t::vec3_t(float x, float y)
{
    this->x = x;
    this->y = y;
}

vec3_t::vec3_t(float x, float y, float z)
{
    this->x = x;
    this->y = y;
    this->z = z;
}

vec3_t::vec3_t(float vec[3])
{
    if (vec != 0)
    {
        this->x = vec[0];
        this->y = vec[1];
        this->z = vec[2];
    }
    else
    {
        this->x = this->y = this->z = 0;
    }
}

bool vec3_t::operator==(vec3_t& coords)
{
    return (this->x >= coords.x && this->y >= coords.y && this->z >= coords.z);
}

bool vec3_t::operator!=(vec3_t& coords)
{
    return !(this->x == coords.x && this->y == coords.y && this->z == coords.z);
}

bool vec3_t::operator>=(vec3_t& coords)
{
    return (this->x >= coords.x && this->y >= coords.y && this->z >= coords.z);
}

bool vec3_t::operator<=(vec3_t& coords)
{
    return (this->x <= coords.x && this->y <= coords.y && this->z <= coords.z);
}

bool vec3_t::operator==(float* coords)
{
    return (this->x == coords[0] && this->y == coords[1] && this->z == coords[2]);
}

bool vec3_t::operator!=(float* coords)
{
    return !(this->x == coords[0] && this->y == coords[1] && this->z == coords[2]);
}

bool vec3_t::operator>=(float* coords)
{
    return (this->x >= coords[0] && this->y >= coords[1] && this->z >= coords[2]);
}

bool vec3_t::operator<=(float* coords)
{
    return (this->x <= coords[0] && this->y <= coords[1] && this->z <= coords[2]);
}

const vec3_t vec3_t::operator-()
{
    return vec3_t(-this->x, -this->y, -this->z);
}

const vec3_t vec3_t::operator-(vec3_t const& coords)
{
    return vec3_t(this->x - coords.x, this->y - coords.y, this->z - coords.z);
}

const vec3_t vec3_t::operator+(vec3_t const& coords)
{
    return vec3_t(this->x + coords.x, this->y + coords.y, this->z + coords.z);
}

const vec3_t vec3_t::operator*(vec3_t const& coords)
{
    return vec3_t(this->x * coords.x, this->y * coords.y, this->z * coords.z);
}

const vec3_t vec3_t::operator/(vec3_t const& coords)
{
    return vec3_t(this->x / coords.x, this->y / coords.y, this->z / coords.z);
}

const vec3_t vec3_t::operator-(float const* coords)
{
    return vec3_t(this->x - coords[0], this->y - coords[1], this->z - coords[2]);
}

const vec3_t vec3_t::operator+(float const* coords)
{
    return vec3_t(this->x + coords[0], this->y + coords[1], this->z + coords[2]);
}

const vec3_t vec3_t::operator*(float const* coords)
{
    return vec3_t(this->x * coords[0], this->y * coords[1], this->z * coords[2]);
}

const vec3_t vec3_t::operator/(float const* coords)
{
    return vec3_t(this->x / coords[0], this->y / coords[1], this->z / coords[2]);
}

const vec3_t vec3_t::operator-=(vec3_t const& coords)
{
    return vec3_t(this->x -= coords.x, this->y -= coords.y, this->z -= coords.z);
}

const vec3_t vec3_t::operator+=(vec3_t const& coords)
{
    return vec3_t(this->x += coords.x, this->y += coords.y, this->z += coords.z);
}

const vec3_t vec3_t::operator*=(vec3_t const& coords)
{
    return vec3_t(this->x *= coords.x, this->y *= coords.y, this->z *= coords.z);
}

const vec3_t vec3_t::operator/=(vec3_t const& coords)
{
    return vec3_t(this->x /= coords.x, this->y /= coords.y, this->z /= coords.z);
}

const vec3_t vec3_t::operator-=(float const* coords)
{
    return vec3_t(this->x -= coords[0], this->y -= coords[1], this->z -= coords[2]);
}

const vec3_t vec3_t::operator+=(float const* coords)
{
    return vec3_t(this->x += coords[0], this->y += coords[1], this->z += coords[2]);
}

const vec3_t vec3_t::operator*=(float const* coords)
{
    return vec3_t(this->x *= coords[0], this->y *= coords[1], this->z *= coords[2]);
}

const vec3_t vec3_t::operator/=(float const* coords)
{
    return vec3_t(this->x /= coords[0], this->y /= coords[1], this->z /= coords[2]);
}

vec3_t::operator float* ()
{
    return (float*)&this[0];
}

const float vec3_t::Length(void)
{
    return (float)sqrt(x * x + y * y + z * z);
}

const vec3_t vec3_t::normalize(void)
{
    vec3_t newvec;
    newvec.x = this->x / Length();
    newvec.y = this->y / Length();
    newvec.z = this->z / Length();
    return newvec;
}

const float vec3_t::GetDistance(vec3_t coords)
{
    float x = this->x - coords.x;
    float y = this->y - coords.y;
    float z = this->z - coords.z;
    return sqrt((x * x) + (y * y) + (z * z)) * 0.03048f;
}

const float vec3_t::DotProduct(vec3_t coords)
{
    return (this->x * coords.x) + (this->y * coords.y) + (this->z * coords.z);
}

const vec3_t vec3_t::Radian()
{
    return vec3_t(this->z * (M_PI / 180.f), this->x * (M_PI / 180.f), this->y * (M_PI / 180.f));
}


vec4_t::vec4_t()
{
    this->x = this->y = this->z = this->w = 0;
}

vec4_t::~vec4_t()
{
}

vec4_t::vec4_t(float x, float y, float z)
{
    this->x = x;
    this->y = y;
    this->z = z;
}

vec4_t::vec4_t(float x, float y, float z, float w)
{
    this->x = x;
    this->y = y;
    this->z = z;
    this->w = w;
}

vec4_t::vec4_t(float vec[4])
{
    if (vec != 0)
    {
        this->x = vec[0];
        this->y = vec[1];
        this->z = vec[2];
        this->w = vec[3];
    }
    else
    {
        this->x = this->y = this->z = this->w = 0;
    }
}

bool vec4_t::operator==(vec4_t& coords)
{
    return (this->x >= coords.x && this->y >= coords.y && this->z >= coords.z && this->w >= coords.w);
}

bool vec4_t::operator!=(vec4_t& coords)
{
    return !(this->x == coords.x && this->y == coords.y && this->z == coords.z && this->w == coords.w);
}

bool vec4_t::operator>=(vec4_t& coords)
{
    return (this->x >= coords.x && this->y >= coords.y && this->z >= coords.z && this->w >= coords.w);
}

bool vec4_t::operator<=(vec4_t& coords)
{
    return (this->x <= coords.x && this->y <= coords.y && this->z <= coords.z && this->w <= coords.w);
}

bool vec4_t::operator==(float* coords)
{
    return (this->x == coords[0] && this->y == coords[1] && this->z == coords[2] && this->w == coords[3]);
}

bool vec4_t::operator!=(float* coords)
{
    return !(this->x == coords[0] && this->y == coords[1] && this->z == coords[2] && this->w == coords[3]);
}

bool vec4_t::operator>=(float* coords)
{
    return (this->x >= coords[0] && this->y >= coords[1] && this->z >= coords[2] && this->w >= coords[3]);
}

bool vec4_t::operator<=(float* coords)
{
    return (this->x <= coords[0] && this->y <= coords[1] && this->z <= coords[2] && this->w <= coords[3]);
}

const vec4_t vec4_t::operator-()
{
    return vec4_t(-this->x, -this->y, -this->z, -this->w);
}

const vec4_t vec4_t::operator-(vec4_t const& coords)
{
    return vec4_t(this->x - coords.x, this->y - coords.y, this->z - coords.z, this->w - coords.w);
}

const vec4_t vec4_t::operator+(vec4_t const& coords)
{
    return vec4_t(this->x + coords.x, this->y + coords.y, this->z + coords.z, this->w + coords.w);
}

const vec4_t vec4_t::operator*(vec4_t const& coords)
{
    return vec4_t(this->x * coords.x, this->y * coords.y, this->z * coords.z, this->w * coords.w);
}

const vec4_t vec4_t::operator/(vec4_t const& coords)
{
    return vec4_t(this->x / coords.x, this->y / coords.y, this->z / coords.z, this->w / coords.w);
}

const vec4_t vec4_t::operator-(float const* coords)
{
    return vec4_t(this->x - coords[0], this->y - coords[1], this->z - coords[2], this->w - coords[3]);
}

const vec4_t vec4_t::operator+(float const* coords)
{
    return vec4_t(this->x + coords[0], this->y + coords[1], this->z + coords[2], this->w + coords[3]);
}

const vec4_t vec4_t::operator*(float const* coords)
{
    return vec4_t(this->x * coords[0], this->y * coords[1], this->z * coords[2], this->w * coords[3]);
}

const vec4_t vec4_t::operator/(float const* coords)
{
    return vec4_t(this->x / coords[0], this->y / coords[1], this->z / coords[2], this->w / coords[3]);
}

const vec4_t vec4_t::operator-=(vec4_t const& coords)
{
    return vec4_t(this->x -= coords.x, this->y -= coords.y, this->z -= coords.z, this->w -= coords.w);
}

const vec4_t vec4_t::operator+=(vec4_t const& coords)
{
    return vec4_t(this->x += coords.x, this->y += coords.y, this->z += coords.z, this->w += coords.w);
}

const vec4_t vec4_t::operator*=(vec4_t const& coords)
{
    return vec4_t(this->x *= coords.x, this->y *= coords.y, this->z *= coords.z, this->w *= coords.w);
}

const vec4_t vec4_t::operator/=(vec4_t const& coords)
{
    return vec4_t(this->x /= coords.x, this->y /= coords.y, this->z /= coords.z, this->w /= coords.w);
}

const vec4_t vec4_t::operator-=(float const* coords)
{
    return vec4_t(this->x -= coords[0], this->y -= coords[1], this->z -= coords[2], this->w -= coords[3]);
}

const vec4_t vec4_t::operator+=(float const* coords)
{
    return vec4_t(this->x += coords[0], this->y += coords[1], this->z += coords[2], this->w += coords[3]);
}

const vec4_t vec4_t::operator*=(float const* coords)
{
    return vec4_t(this->x *= coords[0], this->y *= coords[1], this->z *= coords[2], this->w *= coords[3]);
}

const vec4_t vec4_t::operator/=(float const* coords)
{
    return vec4_t(this->x /= coords[0], this->y /= coords[1], this->z /= coords[2], this->w /= coords[3]);
}

vec4_t::operator float* ()
{
    return (float*)&this[0];
}

const float vec4_t::Length(void)
{
    return (float)sqrt(x * x + y * y + z * z + w * w);
}

const vec4_t vec4_t::normalize(void)
{
    vec4_t newvec;
    newvec.x = this->x / Length();
    newvec.y = this->y / Length();
    newvec.z = this->z / Length();
    newvec.w = this->w / Length();
    return newvec;
}

const float vec4_t::GetDistance(vec4_t coords)
{
    float x = this->x - coords.x;
    float y = this->y - coords.y;
    float z = this->z - coords.z;
    float w = this->w - coords.w;
    return sqrt((x * x) + (y * y) + (z * z) + (w * w)) * 0.03048f;
}

const float vec4_t::DotProduct(vec4_t coords)
{
    return (this->x * coords.x) + (this->y * coords.y) + (this->z * coords.z) + (this->w * coords.w);
}

vec3_t AnglesToForward(vec3_t origin, vec3_t Angles, float distance)
{
    float angle, sr, sp, sy, cr, cp, cy, PiDiv;
    PiDiv = ((float)M_PI / 180);
    angle = Angles[1] * PiDiv;
    sy = (float)sinf(angle);
    cy = (float)cosf(angle);
    angle = Angles[0] * PiDiv;
    sp = sinf(angle);
    cp = (float)cosf(angle);
    angle = Angles[1] * PiDiv;
    sr = (float)sinf(angle);
    cr = (float)cosf(angle);
    float Final[3] = { (cp * cy * distance) + origin[0], (cp * sy * distance) + origin[1], (-sp * distance) + origin[2] };
    return Final;
}

void vec3_t::print(const float vec) {
    printf("%.3f\n", vec);
}