/*
 * Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
 * Industry through the Communications Research Centre Canada.
 * 
 * Licensed under the MIT License
 * See LICENSE file in the project root for full license text.
 */

#pragma once
#include "ITURP_2108_1.h"
#include <tuple>


class ITURP_2108_2 : protected ITURP_2108_1
{
public:

    // Promote unchanged functions/enums directly to public in _2
    // No wrapper implementation needed in the .cpp file.
    using ITURP_2108_1::ClutterCategory;
	using ITURP_2108_1::AUTO;
    using ITURP_2108_1::HeightGainTerminalCorrection;
    using ITURP_2108_1::TerrestrialPathClutterLoss;

	/**
	 * @brief ITU-R P.2108-2, Annex 1, Section 3.3.
	 * 
	 * Calculates the statistical distribution of clutter loss where one end of the interference
	 * path is within man-made clutter, and the other is a satellite, aeroplane, or other platform
	 * above the surface of the Earth.
	 * 
	 * The model is applicable for urban and suburban clutter loss modelling and assumes terminals
	 * with isotropic antennas.
	 * 
	 * @param f_GHz Frequency (GHz), with 0.5 <= f_GHz <= 100.
	 * @param theta_deg Elevation angle (degrees). The angle of the airborne platform or
	 *        satellite as seen from the terminal, with 0 <= theta_deg <= 90.
	 * @param p_percent Percentage of locations (%), with 0 < p_percent < 100.
	 * @param h_m Ground station height (m), with 1 <= h_m.
	 * @param hm_m Median clutter height (m).
	 * @return std::tuple<double, double> A tuple containing:
	 *         - Lces:   Additional clutter loss (dB), which can be added to the basic transmission
	 *                   loss of a path calculated.
	 *         - pFcLoS: The probability of the link being Fresnel clear (%).
	 */
	static std::tuple<double, double> EarthSpaceClutterLoss(double f_GHz, double theta_deg, double p_percent, double h_m, double hm_m);

private:
	// Prevent instantiation
	ITURP_2108_2() = delete;
	ITURP_2108_2(const ITURP_2108_2&) = delete;
	ITURP_2108_2(ITURP_2108_2&&) = delete;
	ITURP_2108_2& operator=(const ITURP_2108_2&) = delete;
	ITURP_2108_2& operator=(ITURP_2108_2&&) = delete;
};
