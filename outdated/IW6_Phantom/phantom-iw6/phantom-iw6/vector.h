#ifndef _VECTOR_H
#define _VECTOR_H

typedef float vec_t;

struct vec2_t
{
	float x, y;

	vec2_t();
	~vec2_t();
	vec2_t(float x, float y);
	vec2_t(float vec[2]);

	bool operator==(vec2_t& coords);
	bool operator!=(vec2_t& coords);
	bool operator>=(vec2_t& coords);
	bool operator<=(vec2_t& coords);

	const vec2_t operator-();
	const vec2_t operator-(vec2_t const& coords);
	const vec2_t operator+(vec2_t const& coords);
	const vec2_t operator*(vec2_t const& coords);
	const vec2_t operator/(vec2_t const& coords);

	const vec2_t operator-(float const* vec);
	const vec2_t operator+(float const* vec);
	const vec2_t operator*(float const* vec);
	const vec2_t operator/(float const* vec);

	const vec2_t operator-=(vec2_t const& coords);
	const vec2_t operator+=(vec2_t const& coords);
	const vec2_t operator*=(vec2_t const& coords);
	const vec2_t operator/=(vec2_t const& coords);

	const vec2_t operator-=(float const* vec);
	const vec2_t operator+=(float const* vec);
	const vec2_t operator*=(float const* vec);
	const vec2_t operator/=(float const* vec);

	operator float* ();

	const float Length(void);
	const vec2_t normalize(void);
	const float GetDistance(vec2_t coords);
	const float DotProduct(vec2_t coords);
};

struct vec3_t
{
	float x, y, z;

	vec3_t();
	~vec3_t();
	vec3_t(float x, float y);
	vec3_t(float x, float y, float z);
	vec3_t(float vec[3]);

	bool operator==(vec3_t& coords);
	bool operator!=(vec3_t& coords);
	bool operator>=(vec3_t& coords);
	bool operator<=(vec3_t& coords);

	bool operator==(float* coords);
	bool operator!=(float* coords);
	bool operator>=(float* coords);
	bool operator<=(float* coords);

	const vec3_t operator-();

	const vec3_t operator-(vec3_t const& coords);
	const vec3_t operator+(vec3_t const& coords);
	const vec3_t operator*(vec3_t const& coords);
	const vec3_t operator/(vec3_t const& coords);

	const vec3_t operator-(float const* coords);
	const vec3_t operator+(float const* coords);
	const vec3_t operator*(float const* coords);
	const vec3_t operator/(float const* coords);

	const vec3_t operator-=(vec3_t const& coords);
	const vec3_t operator+=(vec3_t const& coords);
	const vec3_t operator*=(vec3_t const& coords);
	const vec3_t operator/=(vec3_t const& coords);

	const vec3_t operator-=(float const* coords);
	const vec3_t operator+=(float const* coords);
	const vec3_t operator*=(float const* coords);
	const vec3_t operator/=(float const* coords);

	operator float* ();

	const float Length(void);
	const vec3_t normalize(void);
	const float GetDistance(vec3_t coords);
	const float DotProduct(vec3_t coords);
	const vec3_t Radian();
	void print(const float vec);
};


vec3_t AnglesToForward(vec3_t origin, vec3_t Angles, float distance);

#endif
