#include <pch.h>

Vector2::Vector2()
{
    x = 0.f;
    y = 0.f;
}

Vector2::~Vector2()
{
}

Vector2::Vector2(float x, float y)
{
    this->x = x;
    this->y = y;
}

Vector2::Vector2(float vec[2])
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

bool Vector2::operator==(Vector2& coords)
{
    return (this->x == coords.x && this->y == coords.y);
}

bool Vector2::operator!=(Vector2& coords)
{
    return !(this->x == coords.x && this->y == coords.y);
}

bool Vector2::operator>=(Vector2& coords)
{
    return (this->x >= coords.x && this->y >= coords.y);
}

bool Vector2::operator<=(Vector2& coords)
{
    return (this->x <= coords.x && this->y <= coords.y);
}

const Vector2 Vector2::operator-()
{
    return Vector2(-x, -y);
}

const Vector2 Vector2::operator-(Vector2 const& coords)
{
    return Vector2(this->x - coords.x, this->y - coords.y);
}

const Vector2 Vector2::operator+(Vector2 const& coords)
{
    return Vector2(this->x + coords.x, this->y + coords.y);
}

const Vector2 Vector2::operator*(Vector2 const& coords)
{
    return Vector2(this->x * coords.x, this->y * coords.y);
}

const Vector2 Vector2::operator/(Vector2 const& coords)
{
    return Vector2(this->x / coords.x, this->y / coords.y);
}

const Vector2 Vector2::operator-(float const* vec)
{
    return Vector2(this->x - vec[0], this->y - vec[1]);
}

const Vector2 Vector2::operator+(float const* vec)
{
    return Vector2(this->x + vec[0], this->y + vec[1]);
}

const Vector2 Vector2::operator*(float const* vec)
{
    return Vector2(this->x * vec[0], this->y * vec[1]);
}

const Vector2 Vector2::operator/(float const* vec)
{
    return Vector2(this->x / vec[0], this->y / vec[1]);
}

const Vector2 Vector2::operator-=(Vector2 const& coords)
{
    return Vector2(this->x -= coords.x, this->y -= coords.y);
}

const Vector2 Vector2::operator+=(Vector2 const& coords)
{
    return Vector2(this->x += coords.x, this->y += coords.y);
}

const Vector2 Vector2::operator*=(Vector2 const& coords)
{
    return Vector2(this->x *= coords.x, this->y *= coords.y);
}

const Vector2 Vector2::operator/=(Vector2 const& coords)
{
    return Vector2(this->x /= coords.x, this->y /= coords.y);
}

const Vector2 Vector2::operator-=(float const* vec)
{
    return Vector2(this->x -= vec[0], this->y -= vec[1]);
}

const Vector2 Vector2::operator+=(float const* vec)
{
    return Vector2(this->x += vec[0], this->y += vec[1]);

}

const Vector2 Vector2::operator*=(float const* vec)
{
    return Vector2(this->x *= vec[0], this->y *= vec[1]);

}

const Vector2 Vector2::operator/=(float const* vec)
{
    return Vector2(this->x /= vec[0], this->y /= vec[1]);

}

Vector2::operator float* ()
{
    return (float*)&this[0];
}

const float Vector2::Length(void)
{
    return sqrt(x * x + y * y);
}

const Vector2 Vector2::normalize(void)
{
    float Len = Length();

    if (!Len)
        return Vector2(0, 0);
    Len = 1 / Len;
    return Vector2(x * Len, y * Len);
}

const float Vector2::GetDistance(Vector2 coords)
{
    float x = this->x - coords.x;
    float y = this->y - coords.y;
    return sqrt((x * x) + (y * y)) * 0.03048f;
}

const float Vector2::DotProduct(Vector2 coords)
{
    return (this->x * coords.x) + (this->y * coords.y);
}

Vector3::Vector3()
{
    this->x = this->y = this->z = 0;
}

Vector3::~Vector3()
{
}

Vector3::Vector3(float x, float y)
{
    this->x = x;
    this->y = y;
}

Vector3::Vector3(float x, float y, float z)
{
    this->x = x;
    this->y = y;
    this->z = z;
}

Vector3::Vector3(float vec[3])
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

bool Vector3::operator==(Vector3& coords)
{
    return (this->x >= coords.x && this->y >= coords.y && this->z >= coords.z);
}

bool Vector3::operator!=(Vector3& coords)
{
    return !(this->x == coords.x && this->y == coords.y && this->z == coords.z);
}

bool Vector3::operator>=(Vector3& coords)
{
    return (this->x >= coords.x && this->y >= coords.y && this->z >= coords.z);
}

bool Vector3::operator<=(Vector3& coords)
{
    return (this->x <= coords.x && this->y <= coords.y && this->z <= coords.z);
}

bool Vector3::operator==(float* coords)
{
    return (this->x == coords[0] && this->y == coords[1] && this->z == coords[2]);
}

bool Vector3::operator!=(float* coords)
{
    return !(this->x == coords[0] && this->y == coords[1] && this->z == coords[2]);
}

bool Vector3::operator>=(float* coords)
{
    return (this->x >= coords[0] && this->y >= coords[1] && this->z >= coords[2]);
}

bool Vector3::operator<=(float* coords)
{
    return (this->x <= coords[0] && this->y <= coords[1] && this->z <= coords[2]);
}

const Vector3 Vector3::operator-()
{
    return Vector3(-this->x, -this->y, -this->z);
}

const Vector3 Vector3::operator-(Vector3 const& coords)
{
    return Vector3(this->x - coords.x, this->y - coords.y, this->z - coords.z);
}

const Vector3 Vector3::operator+(Vector3 const& coords)
{
    return Vector3(this->x + coords.x, this->y + coords.y, this->z + coords.z);
}

const Vector3 Vector3::operator*(Vector3 const& coords)
{
    return Vector3(this->x * coords.x, this->y * coords.y, this->z * coords.z);
}

const Vector3 Vector3::operator/(Vector3 const& coords)
{
    return Vector3(this->x / coords.x, this->y / coords.y, this->z / coords.z);
}

const Vector3 Vector3::operator-(float const* coords)
{
    return Vector3(this->x - coords[0], this->y - coords[1], this->z - coords[2]);
}

const Vector3 Vector3::operator+(float const* coords)
{
    return Vector3(this->x + coords[0], this->y + coords[1], this->z + coords[2]);
}

const Vector3 Vector3::operator*(float const* coords)
{
    return Vector3(this->x * coords[0], this->y * coords[1], this->z * coords[2]);
}

const Vector3 Vector3::operator/(float const* coords)
{
    return Vector3(this->x / coords[0], this->y / coords[1], this->z / coords[2]);
}

const Vector3 Vector3::operator-=(Vector3 const& coords)
{
    return Vector3(this->x -= coords.x, this->y -= coords.y, this->z -= coords.z);
}

const Vector3 Vector3::operator+=(Vector3 const& coords)
{
    return Vector3(this->x += coords.x, this->y += coords.y, this->z += coords.z);
}

const Vector3 Vector3::operator*=(Vector3 const& coords)
{
    return Vector3(this->x *= coords.x, this->y *= coords.y, this->z *= coords.z);
}

const Vector3 Vector3::operator/=(Vector3 const& coords)
{
    return Vector3(this->x /= coords.x, this->y /= coords.y, this->z /= coords.z);
}

const Vector3 Vector3::operator-=(float const* coords)
{
    return Vector3(this->x -= coords[0], this->y -= coords[1], this->z -= coords[2]);
}

const Vector3 Vector3::operator+=(float const* coords)
{
    return Vector3(this->x += coords[0], this->y += coords[1], this->z += coords[2]);
}

const Vector3 Vector3::operator*=(float const* coords)
{
    return Vector3(this->x *= coords[0], this->y *= coords[1], this->z *= coords[2]);
}

const Vector3 Vector3::operator/=(float const* coords)
{
    return Vector3(this->x /= coords[0], this->y /= coords[1], this->z /= coords[2]);
}

Vector3::operator float* ()
{
    return (float*)&this[0];
}

const float Vector3::Length(void)
{
    return (float)sqrt(x * x + y * y + z * z);
}

const Vector3 Vector3::normalize(void)
{
    Vector3 newvec;
    newvec.x = this->x / Length();
    newvec.y = this->y / Length();
    newvec.z = this->z / Length();
    return newvec;
}

const float Vector3::GetDistance(Vector3 coords)
{
    float x = this->x - coords.x;
    float y = this->y - coords.y;
    float z = this->z - coords.z;
    return sqrt((x * x) + (y * y) + (z * z)) * 0.03048f;
}

const float Vector3::DotProduct(Vector3 coords)
{
    return (this->x * coords.x) + (this->y * coords.y) + (this->z * coords.z);
}

const Vector3 Vector3::Radian()
{
    return Vector3(this->z * (M_PI / 180.f), this->x * (M_PI / 180.f), this->y * (M_PI / 180.f));
}


Vector4::Vector4()
{
    this->x = this->y = this->z = this->w = 0;
}

Vector4::~Vector4()
{
}

Vector4::Vector4(float x, float y, float z)
{
    this->x = x;
    this->y = y;
    this->z = z;
}

Vector4::Vector4(float x, float y, float z, float w)
{
    this->x = x;
    this->y = y;
    this->z = z;
    this->w = w;
}

Vector4::Vector4(float vec[4])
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

bool Vector4::operator==(Vector4& coords)
{
    return (this->x >= coords.x && this->y >= coords.y && this->z >= coords.z && this->w >= coords.w);
}

bool Vector4::operator!=(Vector4& coords)
{
    return !(this->x == coords.x && this->y == coords.y && this->z == coords.z && this->w == coords.w);
}

bool Vector4::operator>=(Vector4& coords)
{
    return (this->x >= coords.x && this->y >= coords.y && this->z >= coords.z && this->w >= coords.w);
}

bool Vector4::operator<=(Vector4& coords)
{
    return (this->x <= coords.x && this->y <= coords.y && this->z <= coords.z && this->w <= coords.w);
}

bool Vector4::operator==(float* coords)
{
    return (this->x == coords[0] && this->y == coords[1] && this->z == coords[2] && this->w == coords[3]);
}

bool Vector4::operator!=(float* coords)
{
    return !(this->x == coords[0] && this->y == coords[1] && this->z == coords[2] && this->w == coords[3]);
}

bool Vector4::operator>=(float* coords)
{
    return (this->x >= coords[0] && this->y >= coords[1] && this->z >= coords[2] && this->w >= coords[3]);
}

bool Vector4::operator<=(float* coords)
{
    return (this->x <= coords[0] && this->y <= coords[1] && this->z <= coords[2] && this->w <= coords[3]);
}

const Vector4 Vector4::operator-()
{
    return Vector4(-this->x, -this->y, -this->z, -this->w);
}

const Vector4 Vector4::operator-(Vector4 const& coords)
{
    return Vector4(this->x - coords.x, this->y - coords.y, this->z - coords.z, this->w - coords.w);
}

const Vector4 Vector4::operator+(Vector4 const& coords)
{
    return Vector4(this->x + coords.x, this->y + coords.y, this->z + coords.z, this->w + coords.w);
}

const Vector4 Vector4::operator*(Vector4 const& coords)
{
    return Vector4(this->x * coords.x, this->y * coords.y, this->z * coords.z, this->w * coords.w);
}

const Vector4 Vector4::operator/(Vector4 const& coords)
{
    return Vector4(this->x / coords.x, this->y / coords.y, this->z / coords.z, this->w / coords.w);
}

const Vector4 Vector4::operator-(float const* coords)
{
    return Vector4(this->x - coords[0], this->y - coords[1], this->z - coords[2], this->w - coords[3]);
}

const Vector4 Vector4::operator+(float const* coords)
{
    return Vector4(this->x + coords[0], this->y + coords[1], this->z + coords[2], this->w + coords[3]);
}

const Vector4 Vector4::operator*(float const* coords)
{
    return Vector4(this->x * coords[0], this->y * coords[1], this->z * coords[2], this->w * coords[3]);
}

const Vector4 Vector4::operator/(float const* coords)
{
    return Vector4(this->x / coords[0], this->y / coords[1], this->z / coords[2], this->w / coords[3]);
}

const Vector4 Vector4::operator-=(Vector4 const& coords)
{
    return Vector4(this->x -= coords.x, this->y -= coords.y, this->z -= coords.z, this->w -= coords.w);
}

const Vector4 Vector4::operator+=(Vector4 const& coords)
{
    return Vector4(this->x += coords.x, this->y += coords.y, this->z += coords.z, this->w += coords.w);
}

const Vector4 Vector4::operator*=(Vector4 const& coords)
{
    return Vector4(this->x *= coords.x, this->y *= coords.y, this->z *= coords.z, this->w *= coords.w);
}

const Vector4 Vector4::operator/=(Vector4 const& coords)
{
    return Vector4(this->x /= coords.x, this->y /= coords.y, this->z /= coords.z, this->w /= coords.w);
}

const Vector4 Vector4::operator-=(float const* coords)
{
    return Vector4(this->x -= coords[0], this->y -= coords[1], this->z -= coords[2], this->w -= coords[3]);
}

const Vector4 Vector4::operator+=(float const* coords)
{
    return Vector4(this->x += coords[0], this->y += coords[1], this->z += coords[2], this->w += coords[3]);
}

const Vector4 Vector4::operator*=(float const* coords)
{
    return Vector4(this->x *= coords[0], this->y *= coords[1], this->z *= coords[2], this->w *= coords[3]);
}

const Vector4 Vector4::operator/=(float const* coords)
{
    return Vector4(this->x /= coords[0], this->y /= coords[1], this->z /= coords[2], this->w /= coords[3]);
}

Vector4::operator float* ()
{
    return (float*)&this[0];
}

const float Vector4::Length(void)
{
    return (float)sqrt(x * x + y * y + z * z + w * w);
}

const Vector4 Vector4::normalize(void)
{
    Vector4 newvec;
    newvec.x = this->x / Length();
    newvec.y = this->y / Length();
    newvec.z = this->z / Length();
    newvec.w = this->w / Length();
    return newvec;
}

const float Vector4::GetDistance(Vector4 coords)
{
    float x = this->x - coords.x;
    float y = this->y - coords.y;
    float z = this->z - coords.z;
    float w = this->w - coords.w;
    return sqrt((x * x) + (y * y) + (z * z) + (w * w)) * 0.03048f;
}

const float Vector4::DotProduct(Vector4 coords)
{
    return (this->x * coords.x) + (this->y * coords.y) + (this->z * coords.z) + (this->w * coords.w);
}

Vector3 AnglesToForward(Vector3 origin, Vector3 Angles, float distance)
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

void Vector3::print(const float vec) {
    printf("%.3f\n", vec);
}