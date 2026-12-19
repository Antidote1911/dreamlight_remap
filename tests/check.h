#pragma once
#include <cstdio>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "%s:%d %s\n", __FILE__, __LINE__, #test); return 1; } } while (0)
