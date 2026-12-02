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


// ============================================================================
// Internal Helper Templates (Only visible when compiling the library itself)
// Use them to avoid letting any exception escape the dll/so/dylib boundaries.
// ============================================================================
#if defined(__cplusplus) && defined(BUILDING_PROPAKAI)

#include <iostream>
#include <limits>
#include <exception>

// Clean, short alias for quiet_NaN
constexpr double NaN = std::numeric_limits<double>::quiet_NaN();

inline void SetNaN(double* ptr) noexcept 
{
	if (ptr) *ptr = NaN;
}

// 1. Default version: defaults to returning NaN (double), 
// Accepts 0 or more double* output pointers and sets them to NaN on failure
template <typename Func, typename... OutPtrs>
double ExecuteSafely(Func&& calculation, OutPtrs*... outPtrs) noexcept 
{
	auto resetOutputsToNaN = [&]() {
		(SetNaN(outPtrs), ...); // C++17 fold expression
	};

	try {
		return calculation();
	}
	catch (const std::exception& e) {
		std::cerr << "[PropaKai (DSO) Error] " << e.what() << '\n';
		resetOutputsToNaN();
		return NaN;
	}
	catch (...) {
		std::cerr << "[PropaKai (DSO) Error] Unknown internal exception.\n";
		resetOutputsToNaN();
		return NaN;
	}
}

// 2. For void functions
// Accepts 0 or more double* output pointers and sets them to NaN on failure
template <typename Func, typename... OutPtrs>
void ExecuteSafelyVoid(Func&& calculation, OutPtrs*... outPtrs) noexcept 
{
	auto resetOutputsToNaN = [&]() {
		(SetNaN(outPtrs), ...); // C++17 fold expression
	};

	try {
		calculation();
	}
	catch (const std::exception& e) {
		std::cerr << "[PropaKai (DSO) Error] " << e.what() << '\n';
		resetOutputsToNaN();
	}
	catch (...) {
		std::cerr << "[PropaKai (DSO) Error] Unknown internal exception.\n";
		resetOutputsToNaN();
	}
}

#endif // defined(__cplusplus) && defined(BUILDING_PROPAKAI)
