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
	P2001_6_COASTAL_LAND = 3,
	P2001_6_INLAND       = 4,
	P2001_6_SEA          = 1
} P2001_6_RadioClimaticZone;

PROPAKAI_API double P2001_6_BasicTransmissionLoss(
    double f_GHz, double Tpc_percent, double latt, double lont, double latr, double lonr,
    double htg_m, double hrg_m, double Gt_dBi, double Gr_dBi, bool vpol, unsigned int n,
    const double* d_km, const double* h_mamsl, const int* z DEFARG(nullptr),
    double* outLbm1_dB DEFARG(nullptr), double* outLbm2_dB DEFARG(nullptr),
    double* outLbm3_dB DEFARG(nullptr), double* outLbm4_dB DEFARG(nullptr));
PROPAKAI_API double P2001_6_PathLength(double lat0, double lon0, double lat1, double lon1);
PROPAKAI_API double P2001_6_Bearing(double lat0, double lon0, double lat1, double lon1);
PROPAKAI_API void   P2001_6_IntermediatePathPoint(double lat0, double lon0, double lat1, double lon1, double dist_km, double* outLat, double* outLon);

#ifdef __cplusplus
}
#endif

#undef DEFARG
