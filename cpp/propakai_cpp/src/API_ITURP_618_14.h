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

PROPAKAI_API double P618_14_RainAttenuation(double f_GHz, double theta_deg, double p_percent, double lat, double lon, double tau_deg, double hs_km DEFARG(PROPAKAI_AUTO), double R001_mmh DEFARG(PROPAKAI_AUTO));
PROPAKAI_API double P618_14_SlantPathNonZeroRainAttenuationProb(double lat, double lon, double theta_deg, double Ls_km, double P0Annual_percent DEFARG(PROPAKAI_AUTO));
PROPAKAI_API double P618_14_SiteDiversityRainAttenuationOutageProb(
	double a1_dB, double f1_GHz, double theta1_deg, double lat1, double lon1, double tau1_deg,
	double a2_dB, double f2_GHz, double theta2_deg, double lat2, double lon2, double tau2_deg,
	double Prain1_percent DEFARG(PROPAKAI_AUTO), double hs1_km DEFARG(PROPAKAI_AUTO), double R001_1_mmh DEFARG(PROPAKAI_AUTO),
	double Prain2_percent DEFARG(PROPAKAI_AUTO), double hs2_km DEFARG(PROPAKAI_AUTO), double R001_2_mmh DEFARG(PROPAKAI_AUTO));
PROPAKAI_API double P618_14_ScintillationFading(double f_GHz, double theta_deg, double p_percent, double lat, double lon, double d_m, double eta DEFARG(0.5));
PROPAKAI_API double P618_14_GaseousAttenuation(double f_GHz, double theta_deg, double p_percent, double lat, double lon, double hs_km DEFARG(PROPAKAI_AUTO));
PROPAKAI_API double P618_14_CloudAttenuation(double f_GHz, double theta_deg, double p_percent, double lat, double lon);
PROPAKAI_API double P618_14_TotalAtmosphericAttenuation(
	double f_GHz, double theta_deg, double p_percent, double lat, double lon, double tau_deg, double d_m,
	double eta DEFARG(0.5), double hs_km DEFARG(PROPAKAI_AUTO), bool excludeScintillation DEFARG(false), double R001_mmh DEFARG(PROPAKAI_AUTO),
	double* outAR_dB DEFARG(nullptr), double* outAC_dB DEFARG(nullptr), double* outAG_dB DEFARG(nullptr), double* outAS_dB DEFARG(nullptr));
PROPAKAI_API double P618_14_HydrometeorCrossPolDiscrimination(double f_GHz, double theta_deg, double p_percent, double tau_deg, double Ap_dB);

#ifdef __cplusplus
}
#endif

#undef DEFARG
