/*
 * Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
 * Industry through the Communications Research Centre Canada.
 * 
 * Licensed under the MIT License
 * See LICENSE file in the project root for full license text.
 */

#pragma once

#include <iostream>
#include <limits>
#include <exception>


// ============================================================================
// Internal Helper Templates.
// Use them to avoid letting any exception escape the dll/so/dylib boundaries.
// ============================================================================

inline void SetNaN(double* ptr) noexcept 
{
	if (ptr) *ptr = std::numeric_limits<double>::quiet_NaN();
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
		return std::numeric_limits<double>::quiet_NaN();
	}
	catch (...) {
		std::cerr << "[PropaKai (DSO) Error] Unknown internal exception.\n";
		resetOutputsToNaN();
		return std::numeric_limits<double>::quiet_NaN();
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
