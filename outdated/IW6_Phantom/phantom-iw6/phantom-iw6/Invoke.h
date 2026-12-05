#ifndef INVOKE_H
#define INVOKE_H

extern std::string current_file;
extern std::unordered_map<std::string, std::unordered_map<std::string, const char*>> script_function_table;

struct Object {};

class stack
{
public:
	struct VariableValue top;

	stack();
	~stack() {}

	operator const float* ();
	operator const char* ();
	operator float();
	operator int();
	operator bool();
	operator gentity_s* ();

	stack operator[](const char* fieldName);

	stack GetValue()
	{
		return *(stack*)&top.u;
	}
};

struct param
{
	struct VariableValue top;

	param();                            // undefined 
	param(float value);                    // float
	param(int value);                    // integer
	param(const char* value);    // string
	param(const float* value);            // vector
	param(vec3_t value);            // vector
	param(gentity_s* value);            // entity

	void init();                        // execute param
};


int functionIndex(const std::string& name, bool method);

int64_t GetFunction(const std::string& name);
int64_t GetMethod(const std::string& name);
std::string findFileToken(unsigned int id);
std::string findTokenToken(unsigned int id);
const char* Scr_GetFunctionHandle(const std::string& filename, const std::string& function);
void Scr_ExecEntThread(gentity_s* ent, const char* pos, int paramCount);

#endif