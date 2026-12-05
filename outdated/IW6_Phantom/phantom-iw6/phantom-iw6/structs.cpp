#include "pch.h"

gamepad_s* gamepad = (gamepad_s*)0x1419DEAC4;

struct stack gentity_s::invoke(const std::string& script, std::vector<struct param> param)
{
	std::reverse(param.begin(), param.end());

	for (auto p : param)
		p.init();

	struct stack stack;
	scrVmGlob->outparamcount = param.size();

	//call script
	((void(*)())GetFunction(script))();

	stack.top = *scrVmGlob->top;
	Scr_ClearOutParams();
	return stack;
}

stack gentity_s::invoke(const std::string& script, ClassNum classnum, std::vector<struct param> param)
{
	scr_entref_t entref = { this->s.clientNum, classnum };

	std::reverse(param.begin(), param.end());

	for (auto p : param)
		p.init();

	struct stack stack;
	scrVmGlob->outparamcount = param.size();

	//call script
	((void(*)(scr_entref_t entref))GetMethod(script))(entref);

	stack.top = *scrVmGlob->top;
	Scr_ClearOutParams();
	return stack;
}



void gentity_s::invoke(const std::string& filename, const std::string& function, std::vector<struct param> param)
{
	std::reverse(param.begin(), param.end());

	const auto pos = Scr_GetFunctionHandle(filename, function);

	if (!pos)
		return;

	for (auto p : param)
		p.init();
	/*Scr_AddEntity(&g_entities[0]);
	Scr_AddInt(1);
	Scr_AddInt(0);
	Scr_AddString("guard_dog");*/

	Scr_ExecEntThread(this, pos, param.size());
	Scr_ClearOutParams();
}

bool Key_IsDown(__int8 key)
{
	return key;
}
