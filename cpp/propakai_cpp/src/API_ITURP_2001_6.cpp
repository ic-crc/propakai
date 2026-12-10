/*
 * Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
 * Industry through the Communications Research Centre Canada.
 * 
 * Licensed under the MIT License
 * See LICENSE file in the project root for full license text.
 */

#include "API_ITURP_2001_6.h"
#include "ITURP_2001_6.h"
#include "API_Internal.h"


static_assert(static_cast<int>(P2001_6_COASTAL_LAND) == static_cast<int>(ITURP_2001_6::RadioClimaticZone::COASTAL_LAND));
static_assert(static_cast<int>(P2001_6_INLAND) == static_cast<int>(ITURP_2001_6::RadioClimaticZone::INLAND));
static_assert(static_cast<int>(P2001_6_SEA) == static_cast<int>(ITURP_2001_6::RadioClimaticZone::SEA));

PROPAKAI_API double P2001_6_BasicTransmissionLoss(
    double f_GHz, double Tpc_percent, double latt, double lont, double latr, double lonr,
    double htg_m, double hrg_m, double Gt_dBi, double Gr_dBi, bool vpol, unsigned int n,
    const double* d_km, const double* h_mamsl, const int* z,
    double* outLbm1_dB, double* outLbm2_dB, double* outLbm3_dB, double* outLbm4_dB)
{
	return ExecuteSafely([&]() {
		const auto [Lb, Lbm1, Lbm2, Lbm3, Lbm4] = ITURP_2001_6::BasicTransmissionLoss(
			f_GHz, Tpc_percent, latt, lont, latr, lonr, htg_m, hrg_m, Gt_dBi, Gr_dBi, vpol, n, d_km, h_mamsl, z
		);
		if (outLbm1_dB) *outLbm1_dB = Lbm1;
		if (outLbm2_dB) *outLbm2_dB = Lbm2;
		if (outLbm3_dB) *outLbm3_dB = Lbm3;
		if (outLbm4_dB) *outLbm4_dB = Lbm4;
		return Lb;
	}, outLbm1_dB, outLbm2_dB, outLbm3_dB, outLbm4_dB);
}

PROPAKAI_API double P2001_6_PathLength(double lat0, double lon0, double lat1, double lon1)
{
	return ExecuteSafely([&]() {
		return ITURP_2001_6::PathLengthKm(lat0, lon0, lat1, lon1);
	});
}

PROPAKAI_API double P2001_6_Bearing(double lat0, double lon0, double lat1, double lon1)
{
	return ExecuteSafely([&]() {
		return ITURP_2001_6::Bearing(lat0, lon0, lat1, lon1);
	});	
}

PROPAKAI_API void   P2001_6_IntermediatePathPoint(double lat0, double lon0, double lat1, double lon1, double dist_km, double* outLat, double* outLon)
{
	return ExecuteSafelyVoid([&]() {
		const auto [lat, lon] = ITURP_2001_6::IntermediatePathPoint(lat0, lon0, lat1, lon1, dist_km);
		if (outLat) *outLat = lat;
		if (outLon) *outLon = lon;
	}, outLat, outLon);
}
