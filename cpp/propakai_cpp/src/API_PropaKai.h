/*
 * Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
 * Industry through the Communications Research Centre Canada.
 * 
 * Licensed under the MIT License
 * See LICENSE file in the project root for full license text.
 */

#pragma once

#if defined _WIN32 || defined __CYGWIN__
	// This logic is for Windows and Windows-like environments (Cygwin, MinGW)
	#ifdef BUILDING_PROPAKAI // This should be defined by the library's build system
		#ifdef __GNUC__
			// Using GCC on Windows/Cygwin
			#define PROPAKAI_API __attribute__ ((dllexport))
		#else
			// Using MSVC or other Windows compilers
			#define PROPAKAI_API __declspec(dllexport)
		#endif
	#else
		#ifdef __GNUC__
			// Using GCC on Windows/Cygwin
			#define PROPAKAI_API __attribute__ ((dllimport))
		#else
			// Using MSVC or other Windows compilers
			#define PROPAKAI_API __declspec(dllimport)
		#endif
	#endif
#else
	// This logic is for non-Windows platforms (Linux, macOS, etc.)
	#if __GNUC__ >= 4
		#define PROPAKAI_API __attribute__ ((visibility ("default")))
	#else
		#define PROPAKAI_API
	#endif
#endif


#ifdef __cplusplus
	#include <limits>

	// use "PROPAKAI_AUTO" and "PROPAKAI_NONE" instead of simpler AUTO and NONE to avoid any name collision with other libs
	static constexpr double PROPAKAI_AUTO = std::numeric_limits<double>::quiet_NaN();
	static constexpr double PROPAKAI_NONE = std::numeric_limits<double>::quiet_NaN();
#else
	#include <stdbool.h> // for 'bool' in C
	#include <math.h> // Provides the C99 'NAN' macro

	// Pure C gets standard macros that evaluate to a quiet NaN double
	#define PROPAKAI_AUTO ((double)NAN)
	#define PROPAKAI_NONE ((double)NAN)
#endif
