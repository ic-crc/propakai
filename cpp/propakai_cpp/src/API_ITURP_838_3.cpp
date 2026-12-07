/*
 * Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
 * Industry through the Communications Research Centre Canada.
 * 
 * Licensed under the MIT License
 * See LICENSE file in the project root for full license text.
 */

#include "API_ITURP_838_3.h"
#include "ITURP_838_3.h"
#include "API_Internal.h"


PROPAKAI_API double P838_3_RainAttenuation(double f_GHz, double R_mmhr, double theta_degrees, double tau_degrees)
{
	return ExecuteSafely([&]() {
		return ITURP_838_3::RainAttenuation(f_GHz, R_mmhr, theta_degrees, tau_degrees);
	});
}

PROPAKAI_API void P838_3_Coefficients(double f_GHz, double theta_degrees, double tau_degrees, double* outK, double* outAlpha)
{
	return ExecuteSafelyVoid([&]() {
		const ITURP_838_3::Coeffs coeffs = ITURP_838_3::Coefficients(f_GHz, theta_degrees, tau_degrees);
		if (outK) *outK = coeffs.k;
		if (outAlpha) *outAlpha = coeffs.alpha;
	}, outK, outAlpha);
}
