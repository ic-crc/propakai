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


__all__ = ['slant_path_non_zero_rain_attenuation_prob']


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

def _init_dynamic_library() -> ct.CDLL:
    lib = _bu.get_dynamic_library('propakai_cpp')
    _set_args_and_return_ctypes(lib)
    download_p837_data(warn_if_already_installed=False)
    # TODO download other required data here
    return lib


def _set_args_and_return_ctypes(lib):
    lib.P618_14_SlantPathNonZeroRainAttenuationProb.argtypes = [ct.c_double, ct.c_double,
                                                   ct.c_double, ct.c_double, ct.c_double]
    lib.P618_14_SlantPathNonZeroRainAttenuationProb.restype = ct.c_double


_p618_14_dso_shared = SimpleNamespace(
    cdll = _init_dynamic_library()
)
