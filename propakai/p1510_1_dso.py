# Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
# Industry through the Communications Research Centre Canada.
#
# Licensed under the MIT License
# See LICENSE file in the project root for full license text.

"""Implementation of ITU-R P.1510-1, dynamic shared object version (i.e. using a compiled binary).

Quote: Standard & Citation
    If you use this module in technical reports or academic research, please cite this software
    package along with the underlying ITU-R standard:

    * **ITU-R Standard:** International Telecommunication Union (2017).
      *Recommendation ITU-R P.1510-1: Mean surface temperature*. Geneva: ITU.
      https://www.itu.int/rec/R-REC-P.1510/en
"""

from types import SimpleNamespace
import ctypes as ct
from propakai import _bin_utils as _bu
from propakai.p1510_1 import _download_rec_data


__all__ = ['mean_surface_temperature']


def mean_surface_temperature(lat: float, lon: float, month: int|None=None) -> float:
    """
    ITU-R P.1510-1, Annex 1.

    Gets the annual or monthly mean surface temperature (K).

    Args:
        lat (float): Latitude (degrees), with -90 <= lat <= 90.
        lon (float): Longitude (degrees), with -180 <= lon <= 180.
        month (int or None, optional): Month to get the monthly mean surface temperature for
            (1=Jan, ..., 12=Dec). Use None for annual mean surface temperature. Default value is
            None.
    
    Returns:
        float: Annual or monthly mean surface temperature (K).
    """
    if month is None:
        return _p1510_1_dso_shared.cdll.P1510_1_AnnualMeanSurfaceTemperature(lat, lon)
    else:
        return _p1510_1_dso_shared.cdll.P1510_1_MonthlyMeanSurfaceTemperature(lat, lon, month)


def _init_dynamic_library() -> ct.CDLL:
    lib = _bu.get_dynamic_library('propakai_cpp')
    _set_args_and_return_ctypes(lib)
    _download_rec_data(warn_if_already_installed=False)
    return lib


def _set_args_and_return_ctypes(lib):
    lib.P1510_1_AnnualMeanSurfaceTemperature.argtypes = [ct.c_double, ct.c_double]
    lib.P1510_1_AnnualMeanSurfaceTemperature.restype = ct.c_double
    #_bu.keep_gil(lib, lib.P1510_1_AnnualMeanSurfaceTemperature)

    lib.P1510_1_MonthlyMeanSurfaceTemperature.argtypes = [ct.c_double, ct.c_double, ct.c_int]
    lib.P1510_1_MonthlyMeanSurfaceTemperature.restype = ct.c_double
    #_bu.keep_gil(lib, lib.P1510_1_MonthlyMeanSurfaceTemperature)


_p1510_1_dso_shared = SimpleNamespace(
    cdll = _init_dynamic_library()
)
