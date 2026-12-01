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
from propakai.p837_8 import _download_rec_data as download_p837_data
from propakai.p839_4 import _download_rec_data as download_p839_data
from propakai.p1511_3 import _download_rec_data as download_p1511_data


__all__ = ['rain_attenuation',
           'slant_path_non_zero_rain_attenuation_prob',
           'site_diversity_rain_attenuation_outage_prob']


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


def _init_dynamic_library() -> ct.CDLL:
    lib = _bu.get_dynamic_library('propakai_cpp')
    _set_args_and_return_ctypes(lib)
    download_p837_data(warn_if_already_installed=False)
    download_p839_data(warn_if_already_installed=False)
    download_p1511_data(warn_if_already_installed=False)
    # TODO download other required data here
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


_p618_14_dso_shared = SimpleNamespace(
    cdll = _init_dynamic_library()
)
