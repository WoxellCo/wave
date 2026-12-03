#ifndef WAVE_TARGET_RESTRICT
#define WAVE_TARGET_RESTRICT

#ifndef _MSC_VER
#	define wave_restrict restrict
#else
#	define wave_restrict __restrict
#endif

#endif