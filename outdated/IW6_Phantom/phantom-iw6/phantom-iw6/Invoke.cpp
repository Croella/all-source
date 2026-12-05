#include "pch.h"

std::string current_file;
std::unordered_map<std::string, std::unordered_map<std::string, const char*>> script_function_table;

stack::stack()
{
    std::memset(&this->top, 0, sizeof(VariableValue));
}

stack::operator const float* () { return top.u.vectorValue; }
stack::operator const char* () { return SL_ConvertToString(top.u.stringValue); }
stack::operator float() { return top.u.floatValue; }
stack::operator int() { return top.u.intValue; }
stack::operator bool() { return top.u.intValue; }
stack::operator gentity_s* () { return &g_entities[Scr_GetSelf(top.u.entityOffset)]; }

stack stack::operator[](const char* fieldName)
{
    unsigned int parentId = scrVmGlob->top->u.intValue;
    this->top.u = GetVariableValueAddress(parentId, GetVariable(parentId, SL_GetString(fieldName, 0)))->u.u;

    return this->GetValue();
}

void param::init()
{
    switch (this->top.type)
    {
    case VAR_UNDEFINED:
        Scr_AddUndefined();
    case VAR_INTEGER:
        return Scr_AddInt(top.u.intValue);
    case VAR_FLOAT:
        return Scr_AddFloat(top.u.floatValue);
    case VAR_VECTOR:
        return Scr_AddVector(top.u.vectorValue);
    case VAR_STRING:
        return Scr_AddString(top.u.codePosValue);
    case VAR_ENTITY:
        return Scr_AddEntity((struct gentity_s*)top.u.entityPtr);
    }
}

param::param()
{
    this->top.type = scrVarType::VAR_UNDEFINED;
    this->top.u.intValue = 0;
}

param::param(float _value)
{
    this->top.type = scrVarType::VAR_FLOAT;
    this->top.u.floatValue = _value;
}

param::param(int _value)
{
    this->top.type = scrVarType::VAR_INTEGER;
    this->top.u.intValue = _value;
}

param::param(const char* _value)
{
    this->top.type = scrVarType::VAR_STRING;
    this->top.u.codePosValue = _value;
}

param::param(const float* _value)
{
    this->top.type = scrVarType::VAR_VECTOR;
    this->top.u.vectorValue = _value;
}

param::param(vec3_t _value)
{
    this->top.type = scrVarType::VAR_VECTOR;
    this->top.u.vectorValue = (const float*)_value;
}

param::param(gentity_s* _value)
{
    this->top.type = scrVarType::VAR_ENTITY;
    this->top.u.entityPtr = (int64_t)_value;
}

int functionIndex(const std::string& name, bool method)
{
    const auto target = (name);
    const auto functionmap = method ? method_map : function_map;

    auto function_entry = functionmap.find(target);

    if (function_entry != functionmap.end())
        return function_entry->second;

    return -1;
}

int64_t Scr_GetFunctionIndex(int index)
{
    static const auto function_table = 0x1446B77A0;

    if ((int)index < 0x25D)
    {
        return reinterpret_cast<int64_t*>(function_table)[(int)index];
    }
}

int64_t Scr_GetMethodIndex(int index)
{
    static const auto method_table = 0x1446B8A90;

    return reinterpret_cast<int64_t*>(method_table)[(int)index - 0x8000];
}

int64_t GetFunction(const std::string& name)
{
    const auto index = functionIndex(name, false);
    if (index < 0) return 0;

    return Scr_GetFunctionIndex(index);
}

int64_t GetMethod(const std::string& name)
{
    const auto index = functionIndex(name, true);
    if (index < 0) return 0;

    return Scr_GetMethodIndex(index);
}

std::string findFileToken(unsigned int id)
{
    for (const auto& file : file_map)
    {
        if (file.second == id)
        {
            return file.first;
        }
    }

    return Utils::va("_ID%i", id);
}

std::string findTokenToken(unsigned int id)
{
    for (const auto& token : token_map)
    {
        if (token.second == id)
        {
            return token.first;
        }
    }

    return Utils::va("_ID%i", id);
}


const char* Scr_GetFunctionHandle(const std::string& filename, const std::string& function)
{
    if (script_function_table.size() == 0)
    {
        printf("\n\n");
        printf(" -- Script Table Error! --\n");
        printf("Table is empty, Restart Match to fix this!\n");
        printf("\n\n");

        return 0;
    }

    if (script_function_table.find(filename) == script_function_table.end())
    {
        throw std::runtime_error("File '" + filename + "' not found");
    };

    const auto functions = script_function_table[filename];
    if (functions.find(function) == functions.end())
    {
        throw std::runtime_error("Function '" + function + "' in file '" + filename + "' not found");
    }

    return functions.at(function);
}

void Scr_ExecEntThread(gentity_s* ent, const char* pos, int paramCount)
{
    auto v6 = Scr_GetEntityId(ent->s.entityNum, 0);
    AddRefToObject(v6);
    const auto local_id = AllocThread(v6);
    const auto result = VM_Execute(local_id, pos, (unsigned int)paramCount);
    RemoveRefToObject(result);
}