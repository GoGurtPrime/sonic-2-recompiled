#include <stdio.h>
#include <string.h>

#include "platform.h"

struct Fixes fix;

bool fixes_enable(const char *name)
{
	bool all = strcmp(name, "all") == 0;
	bool found = all;
#define X(flag, description) \
	if (all || strcmp(name, #flag) == 0) { fix.flag = true; found = true; }
	FIX_LIST(X)
#undef X
	return found;
}

void fixes_print(void)
{
#define X(flag, description) printf("  %-22s %s\n", #flag, description);
	FIX_LIST(X)
#undef X
}
