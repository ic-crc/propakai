/*
 * Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
 * Industry through the Communications Research Centre Canada.
 * 
 * Licensed under the MIT License
 * See LICENSE file in the project root for full license text.
 */

#include "API_ITURP_2108_2.h"
#include "ITURP_2108_2.h"
#include "API_Internal.h"


// Compile-time check
static_assert(static_cast<int>(P2108_2_WATER_SEA) == static_cast<int>(ITURP_2108_2::ClutterCategory::WATER_SEA));
static_assert(static_cast<int>(P2108_2_OPEN_RURAL) == static_cast<int>(ITURP_2108_2::ClutterCategory::OPEN_RURAL));
static_assert(static_cast<int>(P2108_2_SUBURBAN) == static_cast<int>(ITURP_2108_2::ClutterCategory::SUBURBAN));
static_assert(static_cast<int>(P2108_2_URBAN_TREES_FOREST) == static_cast<int>(ITURP_2108_2::ClutterCategory::URBAN_TREES_FOREST));
static_assert(static_cast<int>(P2108_2_DENSE_URBAN) == static_cast<int>(ITURP_2108_2::ClutterCategory::DENSE_URBAN));


PROPAKAI_API double P2108_2_HeightGainTerminalCorrection(double f_GHz, double h_m, int clut, double R_m, double ws_m)
{
	return ExecuteSafely([&]() {
		return ITURP_2108_2::HeightGainTerminalCorrection(f_GHz, h_m, static_cast<ITURP_2108_2::ClutterCategory>(clut), R_m, ws_m);
	});
}

PROPAKAI_API double P2108_2_TerrestrialPathClutterLoss(double f_GHz, double d_km, double p_percent)
{
	return ExecuteSafely([&]() {
		return ITURP_2108_2::TerrestrialPathClutterLoss(f_GHz, d_km, p_percent);
	});
}

PROPAKAI_API double P2108_2_EarthSpaceClutterLoss(double f_GHz, double theta_deg, double p_percent, double h_m, double hm_m, double* outPFcLoS_percent)
{
	return ExecuteSafely([&]() {
		const auto[Lces_dB, pFcLoS_percent] = ITURP_2108_2::EarthSpaceClutterLoss(f_GHz, theta_deg, p_percent, h_m, hm_m);
		if (outPFcLoS_percent) *outPFcLoS_percent = pFcLoS_percent;
		return Lces_dB;
	}, outPFcLoS_percent);
}
