/*
 * Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
 * Industry through the Communications Research Centre Canada.
 * 
 * Licensed under the MIT License
 * See LICENSE file in the project root for full license text.
 */

#pragma once
#include <limits>


class ITURP_618_14
{
public:
	static constexpr double AUTO = std::numeric_limits<double>::quiet_NaN();

	/**
	 * @brief Computes P(A > 0) (%), the probability of non-zero rain attenuation on a given slant path.
	 *
	 * ITU-R P.618-14, Annex 1, Section 2.2.1.2.
	 *
	 * @param lat              Latitude of the earth station (degrees), with -90 <= lat <= 90.
	 * @param lon              Longitude of the earth station (degrees), with -180 <= lon <= 180.
	 * @param theta_deg        Elevation angle (degrees).
	 * @param Ls_km            Slant path length from the earth station to the rain height (km).
	 * @param P0Annual_percent (Optional) Annual probability of rain at the earth station
	 *                         location (%). When set to AUTO, the probability is automatically
	 *                         obtained from ITU-R P.837 using the specified earth station coordinates.
	 *                         Default value is AUTO. Parameters lat and lon are unused when
	 *                         P0Annual_percent is specified.
	 *
	 * @return Probability of non-zero rain attenuation on the slant path (%).
	 */
	static double SlantPathNonZeroRainAttenuationProb(double lat, double lon, double theta_deg, double Ls_km, double P0Annual_percent=AUTO);

protected:
	static double CB(double P0Annual_percent, double theta_deg, double Ls_km);

private:
	// Prevent instantiation
	ITURP_618_14() = delete;
	ITURP_618_14(const ITURP_618_14&) = delete;
	ITURP_618_14(ITURP_618_14&&) = delete;
	ITURP_618_14& operator=(const ITURP_618_14&) = delete;
	ITURP_618_14& operator=(ITURP_618_14&&) = delete;
};