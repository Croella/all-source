#pragma once

union DvarValue
{
    int integer;
    float value;
    bool enabled;
    const char* string;
};

struct dvar_t
{
    char padding_0000[24];
    DvarValue current;
};
