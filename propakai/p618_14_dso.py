# Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
# Industry through the Communications Research Centre Canada.
#
# Licensed under the MIT License
# See LICENSE file in the project root for full license text.

"""Implementation of ITU-R P.618-14, dynamic shared object version (i.e. using a compiled binary).

Quote: Standard & Citation
    If you use this module in technical reports or academic research, please cite this software
    package along with the underlying ITU-R standard:

    * **ITU-R Standard:** International Telecommunication Union (2023).
      *Recommendation ITU-R P.618-14: Propagation data and prediction methods required for the
      design of Earth-space telecommunication systems*. Geneva: ITU.
      https://www.itu.int/rec/R-REC-P.618/en
"""

from types import SimpleNamespace
import ctypes as ct
from propakai import _bin_utils as _bu
from propakai.p453_14 import _download_rec_data as download_p453_data
from propakai.p676_13 import _download_rec_data as download_p676_data
from propakai.p837_8 import _download_rec_data as download_p837_data
from propakai.p839_4 import _download_rec_data as download_p839_data
from propakai.p840_9 import _download_annual_rec_data as download_annual_p840_data
from propakai.p1511_3 import _download_rec_data as download_p1511_data


__all__ = ['rain_attenuation',
           'slant_path_non_zero_rain_attenuation_prob',
           'site_diversity_rain_attenuation_outage_prob',
           'scintillation_fading',
           'gaseous_attenuation',
           'cloud_attenuation',
           'total_atmospheric_attenuation',
           'hydrometeor_cross_pol_discrimination']


def rain_attenuation(f_ghz: float, theta_deg: float, p_percent: float,
                     lat: float, lon: float, tau_deg: float,
                     hs_km: float|None=None, r001_mmh: float|None=None) -> float:
    """
    ITU-R P.618-14, Annex 1, Section 2.2.1.1.

    Estimates the attenuation due to rain exceeded for p% of an average year (dB).
    
    Args:
        f_ghz (float): Frequency of interest (GHz), with f_ghz <= 55.
        theta_deg (float): Elevation angle of the slant propagation path (degrees).
        p_percent (float): Time percentage, with 0.001 <= p <= 5.
        lat (float): Latitude of the earth station (degrees), with -90 <= lat <= 90.
        lon (float): Longitude of the earth station (degrees), with -180 <= lon <= 180.
        tau_deg (float): Polarization tilt angle relative to the horizontal (degrees). Use 45° for
            circular polarization.
        hs_km (float, optional): Height above mean sea level of the earth station (km). When set to
            None, the height is automatically obtained from Recommendation ITU-R P.1511-3. Default
            value is None.
        r001_mmh (float, optional): Point rainfall rate for the location for 0.01% of an average
            year (mm/h). When set to None, the value is automatically obtained from Recommendation
            ITU-R P.837-8 (bi-linear interpolation of pre-computed values in the R001.txt digital
            map). Default value is None.

    Returns:
        AR (float): Attenuation due to rain exceeded for p% of an average year (dB).
    """
    if hs_km is None:
        hs_km = float('nan')
    if r001_mmh is None:
        r001_mmh = float('nan')
    return _p618_14_dso_shared.cdll.P618_14_RainAttenuation(f_ghz, theta_deg, p_percent, lat, lon,
                                                            tau_deg, hs_km, r001_mmh)


def slant_path_non_zero_rain_attenuation_prob(lat: float, lon: float, theta_deg: float,
                                              ls_km: float, p0annual_percent: float|None=None
                                              ) -> float:
    """
    ITU-R P.618-14, Annex 1, Section 2.2.1.2.

    Computes P (A > 0) (%), the probability of non-zero rain attenuation on a given slant path.

    Args:
        lat (float): Latitude of the earth station (degrees), with -90 <= lat <= 90.
        lon (float): Longitude of the earth station (degrees), with -180 <= lon <= 180.
        theta_deg (float): Elevation angle (degrees).
        ls_km (float): Slant path length from the earth station to the rain height (km).
        p0annual_percent (float|None, optional): Annual probability of rain at the earth station
            location (%). When set to None, the probability is automatically obtained from
            ITU-R P.837 using the specified earth station coordinates. Default value is None.
            Parameters lat and lon are unused when p0annual_percent is specified.

    Returns:
        P (float): Probability of non-zero rain attenuation on the slant path (%).
    """
    if p0annual_percent is None:
        p0annual_percent = float('nan')
    return _p618_14_dso_shared.cdll.P618_14_SlantPathNonZeroRainAttenuationProb(lat, lon, theta_deg,
                                                                            ls_km, p0annual_percent)


def site_diversity_rain_attenuation_outage_prob(
    a1_db: float, f1_ghz: float, theta1_deg: float, lat1: float, lon1: float, tau1_deg: float,
    a2_db: float, f2_ghz: float, theta2_deg: float, lat2: float, lon2: float, tau2_deg: float,
	prain1_percent: float|None=None, hs1_km: float|None=None, r001_1_mmh: float|None=None,
	prain2_percent: float|None=None, hs2_km: float|None=None, r001_2_mmh: float|None=None
) -> float:
    """
    ITU-R P.618-14, Annex 1, Section 2.2.4.1.

    Computes Pr(A1 >= a1, A2 >= a2), the joint probability (%) that the rain attenuation on the
    path to the first site exceeds `a1_db` and the rain attenuation on the path to the second site
    simultaneously exceeds `a2_db`.

    Args:
        a1_db (float): First site rain attenuation threshold (dB), with a1_db > 0.
        f1_ghz (float): First site frequency (GHz), with f1_ghz <= 55.
        theta1_deg (float): Elevation angle of the slant propagation path from the first site
            (degrees).
        lat1 (float): First site latitude (degrees), with -90 <= lat1 <= 90.
        lon1 (float): First site longitude (degrees), with -180 <= lon1 <= 180.
        tau1_deg (float): Polarization tilt angle relative to the horizontal at the first site
            (degrees). Use 0 for horizontal, 90 for vertical, and 45 for circular polarization.
        a2_db (float): Second site rain attenuation threshold (dB), with a2_db > 0.
        f2_ghz (float): Second site frequency (GHz), with f2_ghz <= 55.
        theta2_deg (float): Elevation angle of the slant propagation path from the second site
            (degrees).
        lat2 (float): Second site latitude (degrees), with -90 <= lat2 <= 90.
        lon2 (float): Second site longitude (degrees), with -180 <= lon2 <= 180.
        tau2_deg (float): Polarization tilt angle relative to the horizontal at the second site
            (degrees). Use 0 for horizontal, 90 for vertical, and 45 for circular polarization.
        prain1_percent (float|None, optional): Annual probability of rain, P0, at the first
            site (%). When set to None, it is automatically obtained from ITU-R P.837-8.
            Defaults to None.
        hs1_km (float|None, optional): Height of the first site (earth station) above mean sea
            level (km). When set to None, the topographic height is automatically obtained from
            ITU-R P.1511-3. Defaults to None.
        r001_1_mmh (float|None, optional): Annual rainfall rate exceeded for 0.01% of an average
            year at the first site (mm/h). When set to None, it is automatically obtained from
            ITU-R P.837-8. Defaults to None.
        prain2_percent (float|None, optional): Annual probability of rain, P0, at the second
            site (%). When set to None, it is automatically obtained from ITU-R P.837-8.
            Defaults to None.
        hs2_km (float|None, optional): Height of the second site (earth station) above mean sea
            level (km). When set to None, the topographic height is automatically obtained from
            ITU-R P.1511-3. Defaults to None.
        r001_2_mmh (float|None, optional): Annual rainfall rate exceeded for 0.01% of an average
            year at the second site (mm/h). When set to None, it is automatically obtained from
            ITU-R P.837-8. Defaults to None.

    Returns:
        float: Pr(A1 >= a1, A2 >= a2), the joint probability (%) that the rain attenuation on the
            path to the first site is greater than or equal to `a1_db` and the rain attenuation on
            the path to the second site is greater than or equal to `a2_db`.
    """
    if prain1_percent is None:
        prain1_percent = float('nan')
    if hs1_km is None:
        hs1_km = float('nan')
    if r001_1_mmh is None:
        r001_1_mmh = float('nan')
    if prain2_percent is None:
        prain2_percent = float('nan')
    if hs2_km is None:
        hs2_km = float('nan')
    if r001_2_mmh is None:
        r001_2_mmh = float('nan')
    prob = _p618_14_dso_shared.cdll.P618_14_SiteDiversityRainAttenuationOutageProb(
        a1_db, f1_ghz, theta1_deg, lat1, lon1, tau1_deg,
        a2_db, f2_ghz, theta2_deg, lat2, lon2, tau2_deg,
        prain1_percent, hs1_km, r001_1_mmh,
        prain2_percent, hs2_km, r001_2_mmh
    )
    return prob


def scintillation_fading(f_ghz: float, theta_deg: float, p_percent: float, lat: float, lon: float,
                         d_m: float, eta: float=0.5) -> float:
    """
    ITU-R P.618-14, Annex 1, Section 2.4.1.

    Calculates the tropospheric scintillation fading, exceeded for p% of the time (dB).

    Args:
        f_ghz (float): Frequency (GHz), with 4 <= f_ghz <= 55.
        theta_deg (float): Free-space elevation angle (degrees), with 5 <= theta_deg <= 90.
        p_percent (float): Time percentage, with 0.01 < p <= 50.
        lat (float): Latitude (degrees), with -90 <= lat <= 90. Latitude and longitude values are
            utilized to obtain Nwet, the median value of the wet term of the surface refractivity
            exceeded for the average year, from the digital maps in Recommendation ITU-R P.453-14.
        lon (float): Longitude (degrees), with -180 <= lon <= 180.
        d_m (float): Physical diameter of the earth-station antenna (meters).
        eta (float, optional): Antenna efficiency; if unknown, 0.5 is a conservative estimate.
            Default value is 0.5.
    
    Returns:
        AS (float): Tropospheric scintillation fading, exceeded for p% of the time (dB).
    """
    return _p618_14_dso_shared.cdll.P618_14_ScintillationFading(f_ghz, theta_deg, p_percent, lat,
                                                                lon, d_m, eta)


def gaseous_attenuation(f_ghz: float, theta_deg: float, p_percent: float, lat: float, lon: float,
                        hs_km: float|None=None) -> float:
    """
    ITU-R P.618-14, Annex 1, Section 2.5.

    Gets the gaseous attenuation due to water vapour and oxygen for a fixed probability (dB), as
    estimated by Recommendation ITU-R P.676-13.

    Args:
        f_ghz (float): Frequency of interest (GHz), with 1 <= f_ghz <= 350.
        theta_deg (float): Elevation angle (degrees), with 5 <= theta_deg <= 90.
        p_percent (float): Exceedance probability (CCDF) of interest, in %, with 0.01 <= p <= 99
            for annual statistics and with 0.1 <= p <= 99 for monthly statistics.
        lat (float): Latitude of the earth station (degrees), with -90 <= lat <= 90.
        lon (float): Longitude of the earth station (degrees), with -180 <= lon <= 180.
        hs_km (float, optional): Height above mean sea level of the earth station (km). When set to
            None, the height is automatically obtained from Recommendation ITU-R P.1511-3. Default
            value is None.

    Returns:
        AG (float): The gaseous attenuation due to water vapour and oxygen for a fixed
            probability (dB).
    """
    if hs_km is None:
        hs_km = float('nan')
    return _p618_14_dso_shared.cdll.P618_14_GaseousAttenuation(f_ghz, theta_deg, p_percent, lat,
                                                               lon, hs_km)


def cloud_attenuation(f_ghz: float, theta_deg: float, p_percent: float, lat: float, lon: float
                      ) -> float:
    """
    ITU-R P.618-14, Annex 1, Section 2.5.

    Gets the attenuation due to clouds for a fixed probability (dB), as estimated by Recommendation
    ITU-R P.840-9.

    Args:
        f_ghz (float): Frequency of interest (GHz), with 1 <= f_ghz <= 200.
        theta_deg (float): Elevation angle (deg).
        p_percent (float): Exceedance probability (CCDF) of interest, in %, with 0.01 <= p <= 99.
        lat (float): Latitude of the earth station (degrees), with -90 <= lat <= 90.
        lon (float): Longitude of the earth station (degrees), with -180 <= lon <= 180.

    Returns:
        AC (float): The attenuation due to clouds for a fixed probability (dB).
    """
    return _p618_14_dso_shared.cdll.P618_14_CloudAttenuation(f_ghz, theta_deg, p_percent, lat, lon)


def total_atmospheric_attenuation(f_ghz: float, theta_deg: float, p_percent: float, lat: float,
                                  lon: float, tau_deg: float, d_m: float, eta: float=0.5,
                                  hs_km: float|None=None, exclude_scintillation: bool=False,
                                  r001_mmh: float|None=None
                                  ) -> tuple[float, float, float, float, float]:
    """
    ITU-R P.618-14, Annex 1, Section 2.5.

    Estimation of total attenuation due to multiple sources of simultaneously occurring atmospheric
    attenuation (dB). Total attenuation represents the combined effect of rain, gas, clouds and
    scintillation.
    
    Args:
        f_ghz (float): Frequency (GHz), with 4 <= f_ghz <= 55.
        theta_deg (float): Free-space elevation angle (degrees), with 5 <= theta_deg <= 90.
        p_percent (float): Time percentage, with 0.01 < p <= 50.
        lat (float): Latitude of the earth station (degrees), with -90 <= lat <= 90.
        lon (float): Longitude of the earth station (degrees), with -180 <= lon <= 180.
        tau_deg (float): Polarization tilt angle relative to the horizontal (degrees). Use 45° for
            circular polarization.
        d_m (float): Physical diameter of the earth-station antenna (meters).
        eta (float, optional): Antenna efficiency; if unknown, 0.5 is a conservative estimate.
            Default value is 0.5.
        hs_km (float, optional): Height above mean sea level of the earth station (km). When set to
            None, the height is automatically obtained from Recommendation ITU-R P.1511-3. Default
            value is None.
        exclude_scintillation (bool, optional): Whether to exclude tropospheric scintillation from
            the total attenuation. Relevant in the context of sky noise temperature calculation.
            When set to True, parameters d_m and eta are unused. Default value is False.
        r001_mmh (float, optional): Point rainfall rate for the location for 0.01% of an average
            year (mm/h). When set to None, the value is automatically obtained from Recommendation
            ITU-R P.837-8 (bi-linear interpolation of pre-computed values in the R001.txt digital
            map). Default value is None.
    
    Returns:
        AT (float): Estimation of total attenuation (dB) due to multiple sources of
            simultaneously occurring atmospheric attenuation (rain, gas, clouds and scintillation).
        AR (float): Attenuation due to rain for a fixed probability (dB).
        AC (float): Attenuation due to clouds for a fixed probability (dB), as estimated by
            Recommendation ITU-R P.840-9.
        AG (float): Gaseous attenuation due to water vapour and oxygen for a fixed probability
            (dB), as estimated by Recommendation ITU-R P.676-13.
        AS (float): Attenuation due to tropospheric scintillation for a fixed probability (dB).
    """
    if hs_km is None:
        hs_km = float('nan')
    if r001_mmh is None:
        r001_mmh = float('nan')
    AR = ct.c_double(0.0)
    AC = ct.c_double(0.0)
    AG = ct.c_double(0.0)
    AS = ct.c_double(0.0)
    AT = _p618_14_dso_shared.cdll.P618_14_TotalAtmosphericAttenuation(f_ghz, theta_deg, p_percent,
                              lat, lon, tau_deg, d_m, eta, hs_km, exclude_scintillation, r001_mmh,
                              ct.byref(AR), ct.byref(AC), ct.byref(AG), ct.byref(AS))
    return (AT, AR.value, AC.value, AG.value, AS.value)


def hydrometeor_cross_pol_discrimination(f_ghz: float, theta_deg: float, p_percent: float,
                                         tau_deg: float, ap_db: float) -> float:
    """
    ITU-R P.618-14, Annex 1, Section 4.1.

    Gets the hydrometeor-induced cross-polarization discrimination (dB) not exceeded for p% of the
    time.

    Args:
        f_ghz (float): Frequency (GHz), with 6 <= f_GHz <= 55.
        theta_deg (float): Path elevation angle (degrees), with theta_deg <= 60.
        p_percent (float): Time percentage for which the cross-polarization discrimination is not
            exceeded, in %. Must be set to one of the four following values: 1, 0.1, 0.01 and 0.001.
        tau_deg (float): Tilt angle of the linearly polarized electric field vector with respect
            to the horizontal (degrees). For circular polarization use 45°.
        ap_db (float): Rain attenuation (dB) exceeded for the required percentage of time, p, for
            the path in question, commonly called co-polar attenuation (CPA). May be estimated
            using rain_attenuation().
    
    Returns:
        XPDp (float): The hydrometeor-induced cross-polarization discrimination (dB) not exceeded
            for p% of the time.
    """
    return _p618_14_dso_shared.cdll.P618_14_HydrometeorCrossPolDiscrimination(f_ghz, theta_deg,
                                                                     p_percent, tau_deg, ap_db)


def _init_dynamic_library() -> ct.CDLL:
    lib = _bu.get_dynamic_library('propakai_cpp')
    _set_args_and_return_ctypes(lib)
    download_p453_data(warn_if_already_installed=False)
    download_p676_data(warn_if_already_installed=False)
    download_p837_data(warn_if_already_installed=False)
    download_p839_data(warn_if_already_installed=False)
    download_annual_p840_data(warn_if_already_installed=False)
    download_p1511_data(warn_if_already_installed=False)
    return lib


def _set_args_and_return_ctypes(lib):
    lib.P618_14_RainAttenuation.argtypes = [ct.c_double, ct.c_double, ct.c_double, ct.c_double,
                                            ct.c_double, ct.c_double, ct.c_double, ct.c_double]
    lib.P618_14_RainAttenuation.restype = ct.c_double

    lib.P618_14_SlantPathNonZeroRainAttenuationProb.argtypes = [ct.c_double, ct.c_double,
                                                   ct.c_double, ct.c_double, ct.c_double]
    lib.P618_14_SlantPathNonZeroRainAttenuationProb.restype = ct.c_double

    lib.P618_14_SiteDiversityRainAttenuationOutageProb.argtypes = [
        ct.c_double, ct.c_double, ct.c_double, ct.c_double, ct.c_double, ct.c_double,
        ct.c_double, ct.c_double, ct.c_double, ct.c_double, ct.c_double, ct.c_double,
        ct.c_double, ct.c_double, ct.c_double, ct.c_double, ct.c_double, ct.c_double]
    lib.P618_14_SiteDiversityRainAttenuationOutageProb.restype = ct.c_double

    lib.P618_14_ScintillationFading.argtypes = [ct.c_double, ct.c_double, ct.c_double, ct.c_double,
                                                ct.c_double, ct.c_double, ct.c_double]
    lib.P618_14_ScintillationFading.restype = ct.c_double

    lib.P618_14_GaseousAttenuation.argtypes = [ct.c_double, ct.c_double, ct.c_double, ct.c_double,
                                               ct.c_double, ct.c_double]
    lib.P618_14_GaseousAttenuation.restype = ct.c_double

    lib.P618_14_CloudAttenuation.argtypes = [ct.c_double, ct.c_double, ct.c_double, ct.c_double,
                                             ct.c_double]
    lib.P618_14_CloudAttenuation.restype = ct.c_double

    lib.P618_14_TotalAtmosphericAttenuation.argtypes = [
        ct.c_double, ct.c_double, ct.c_double, ct.c_double, ct.c_double, ct.c_double, ct.c_double,
        ct.c_double, ct.c_double, ct.c_bool, ct.c_double, ct.POINTER(ct.c_double),
        ct.POINTER(ct.c_double), ct.POINTER(ct.c_double), ct.POINTER(ct.c_double)]
    lib.P618_14_TotalAtmosphericAttenuation.restype = ct.c_double

    lib.P618_14_HydrometeorCrossPolDiscrimination.argtypes = [ct.c_double, ct.c_double, ct.c_double,
                                                              ct.c_double, ct.c_double]
    lib.P618_14_HydrometeorCrossPolDiscrimination.restype = ct.c_double


_p618_14_dso_shared = SimpleNamespace(
    cdll = _init_dynamic_library()
)
