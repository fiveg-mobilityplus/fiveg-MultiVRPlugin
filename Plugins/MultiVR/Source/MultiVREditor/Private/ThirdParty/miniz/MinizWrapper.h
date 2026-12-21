// MinizWrapper.h - Safe include for miniz in UE context
#pragma once

#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4456) // declaration hides previous local
#pragma warning(disable : 4457) // declaration hides function parameter
#pragma warning(disable : 4459) // declaration hides global
#pragma warning(disable : 4244) // conversion, possible loss of data
#pragma warning(disable : 4267) // conversion from 'size_t' to smaller type
#pragma warning(disable : 4100) // unreferenced formal parameter
#pragma warning(disable : 4334) // result of 32-bit shift implicitly converted to 64 bits
#endif

#include "miniz.h"

#ifdef _MSC_VER
#pragma warning(pop)
#endif
