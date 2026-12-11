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

typedef enum {
	P2108_2_WATER_SEA          = 1,
	P2108_2_OPEN_RURAL         = 2,
	P2108_2_SUBURBAN           = 3,
	P2108_2_URBAN_TREES_FOREST = 4,
	P2108_2_DENSE_URBAN        = 5
} P2108_2_ClutterCategory;

PROPAKAI_API double P2108_2_HeightGainTerminalCorrection(double f_GHz, double h_m, int clut, double R_m DEFARG(PROPAKAI_AUTO), double ws_m DEFARG(27.0));
PROPAKAI_API double P2108_2_TerrestrialPathClutterLoss(double f_GHz, double d_km, double p_percent);
PROPAKAI_API double P2108_2_EarthSpaceClutterLoss(double f_GHz, double theta_deg, double p_percent, double h_m, double hm_m, double* outPFcLoS_percent DEFARG(nullptr));

#ifdef __cplusplus
}
#endif

#undef DEFARG
