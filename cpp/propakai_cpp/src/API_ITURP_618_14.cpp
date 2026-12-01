/*
 * Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
 * Industry through the Communications Research Centre Canada.
 * 
 * Licensed under the MIT License
 * See LICENSE file in the project root for full license text.
 */

#include "API_ITURP_618_14.h"
#include "ITURP_618_14.h"


PROPAKAI_API double P618_14_RainAttenuation(double f_GHz, double theta_deg, double p_percent, double lat, double lon, double tau_deg, double hs_km, double R001_mmh)
{
	return ExecuteSafely([&]() {
		return ITURP_618_14::RainAttenuation(f_GHz, theta_deg, p_percent, lat, lon, tau_deg, hs_km, R001_mmh);
	});
}

PROPAKAI_API double P618_14_SlantPathNonZeroRainAttenuationProb(double lat, double lon, double theta_deg, double Ls_km, double P0Annual_percent)
{
	return ExecuteSafely([&]() {
		return ITURP_618_14::SlantPathNonZeroRainAttenuationProb(lat, lon, theta_deg, Ls_km, P0Annual_percent);
	});
}

PROPAKAI_API double P618_14_SiteDiversityRainAttenuationOutageProb(
	double a1_dB, double f1_GHz, double theta1_deg, double lat1, double lon1, double tau1_deg,
	double a2_dB, double f2_GHz, double theta2_deg, double lat2, double lon2, double tau2_deg,
	double Prain1_percent, double hs1_km, double R001_1_mmh,
	double Prain2_percent, double hs2_km, double R001_2_mmh)
{
	return ExecuteSafely([&]() {
		return ITURP_618_14::SiteDiversityRainAttenuationOutageProb(
			a1_dB, f1_GHz, theta1_deg, lat1, lon1, tau1_deg,
			a2_dB, f2_GHz, theta2_deg, lat2, lon2, tau2_deg,
			Prain1_percent, hs1_km, R001_1_mmh,
			Prain2_percent, hs2_km, R001_2_mmh);
	});
}
