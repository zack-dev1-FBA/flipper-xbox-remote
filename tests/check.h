#pragma once
#include <stdio.h>
#include <string.h>
static int g_fail = 0, g_run = 0;
#define CHECK(cond) do { g_run++; if(!(cond)) { g_fail++; printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while(0)
#define CHECK_MSG(cond, ...) do { g_run++; if(!(cond)) { g_fail++; printf("  FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while(0)
#define RUN(t) do { int before = g_fail; t(); printf("%s %s\n", g_fail == before ? "ok  " : "FAIL", #t); } while(0)
#define REPORT() (printf("%d checks, %d failed\n", g_run, g_fail), g_fail ? 1 : 0)
