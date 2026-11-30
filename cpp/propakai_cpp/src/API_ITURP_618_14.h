/*
 * Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
 * Industry through the Communications Research Centre Canada.
 * 
 * Licensed under the MIT License
 * See LICENSE file in the project root for full license text.
 */

#pragma once

#include "API_PropaKai.h"

#ifdef __cplusplus
	#define DEFARG(val) = val
#else
	#define DEFARG(val)
#endif

#ifdef __cplusplus
extern "C" {
#endif

PROPAKAI_API double P618_14_SlantPathNonZeroRainAttenuationProb(double lat, double lon, double theta_deg, double Ls_km, double P0Annual_percent DEFARG(PROPAKAI_AUTO));

#ifdef __cplusplus
}
#endif

#undef DEFARG
