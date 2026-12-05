#pragma once
class GameScript
{
public:
	typedef unsigned short ENT;

	int64_t Scr_GetFunction(int index);
	int64_t Scr_GetFunction(func_table index);
	int64_t Scr_GetFunction(meth_table index);
	VariableValue CallScript(uint64_t address, unsigned short entnum, ClassNum classnum, unsigned int paramcount);
	VariableValue CallScript(uint64_t address, unsigned int paramcount);

	const float* getorigin(ENT entnum);
	vec3_t geteye(ENT entnum);

private:
	typedef void(*actionFunc)(scr_entref_t entref);
	typedef void(*actionFuncGscr)();
};

extern GameScript GS;