/*
 * Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
 * Industry through the Communications Research Centre Canada.
 * 
 * Licensed under the MIT License
 * See LICENSE file in the project root for full license text.
 */

#include "API_ITURP_618_14.h"
#include "ITURP_618_14.h"


PROPAKAI_API double P618_14_SlantPathNonZeroRainAttenuationProb(double lat, double lon, double theta_deg, double Ls_km,
                                                                double P0Annual_percent)
{
	return ExecuteSafely([&]() {
		return ITURP_618_14::SlantPathNonZeroRainAttenuationProb(lat, lon, theta_deg, Ls_km, P0Annual_percent);
	});
}
