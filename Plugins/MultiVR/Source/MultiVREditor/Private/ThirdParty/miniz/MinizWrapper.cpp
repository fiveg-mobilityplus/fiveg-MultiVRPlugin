// MinizWrapper.cpp - Compiles miniz with warnings suppressed
// This file exists solely to isolate miniz's C code from UE's strict warning policy.

#include "MinizWrapper.h"  // IWYU: matching header must be first

#ifdef _MSC_VER
#pragma warning(push, 0)  // Suppress all warnings for third-party code
#endif

#include "miniz.c.inl"

#ifdef _MSC_VER
#pragma warning(pop)
#endif
