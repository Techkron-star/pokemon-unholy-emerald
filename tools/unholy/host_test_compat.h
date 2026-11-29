// Host builds keep native headers but omit ARM-only calling-code attributes.
#include "global.h"
#undef ARM_FUNC
#define ARM_FUNC
