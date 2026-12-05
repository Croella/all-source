#include "pch.h"
#include "GameScript.h"

GameScript GS;

int64_t GameScript::Scr_GetFunction(int index) {

	static const auto function_table = 0x1446B77A0;
	static const auto method_table = 0x1446B8A90;

	if (index < 0x25D)
	{
		return reinterpret_cast<int64_t*>(function_table)[index];
	}

	return reinterpret_cast<int64_t*>(method_table)[index - 0x8000];
}

int64_t GameScript::Scr_GetFunction(func_table index)
{
	static const auto function_table = 0x1446B77A0;
	static const auto method_table = 0x1446B8A90;

	if ((int)index < 0x25D)
	{
		return reinterpret_cast<int64_t*>(function_table)[(int)index];
	}

	return reinterpret_cast<int64_t*>(method_table)[(int)index - 0x8000];
}

int64_t GameScript::Scr_GetFunction(meth_table index)
{
	static const auto function_table = 0x1446B77A0;
	static const auto method_table = 0x1446B8A90;

	if ((int)index < 0x25D)
	{
		return reinterpret_cast<int64_t*>(function_table)[(int)index];
	}

	return reinterpret_cast<int64_t*>(method_table)[(int)index - 0x8000];
}

VariableValue GameScript::CallScript(uint64_t address, unsigned short entnum, ClassNum classnum, unsigned int paramcount)
{
	scr_entref_t entref = scr_entref_t{ entnum, (unsigned __int16)classnum };
	actionFunc action = actionFunc(address);

	scrVmGlob->outparamcount = paramcount;
	action(entref);
	VariableValue top = *scrVmGlob->top;
	Scr_ClearOutParams();
	return top;
}

VariableValue GameScript::CallScript(uint64_t address, unsigned int paramcount)
{
	actionFuncGscr action = actionFuncGscr(address);

	scrVmGlob->outparamcount = paramcount;
	action();
	VariableValue top = *scrVmGlob->top;
	Scr_ClearOutParams();
	return top;
}

const float* GameScript::getorigin(ENT entnum)
{
	return CallScript(0x1403C68D0, entnum, ClassNum::CLASS_NUM_ENTITY, 0).u.vectorValue;
}

vec3_t GameScript::geteye(ENT entnum)
{
	return *(vec3_t*)CallScript(0x1403C2060, entnum, ClassNum::CLASS_NUM_ENTITY, 0).u.vectorValue;
}