# Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
# Industry through the Communications Research Centre Canada.
#
# Licensed under the MIT License
# See LICENSE file in the project root for full license text.

"""Implementation of ITU-R P.839-4, dynamic shared object version (i.e. using a compiled binary).

Quote: Standard & Citation
    If you use this module in technical reports or academic research, please cite this software
    package along with the underlying ITU-R standard:

    * **ITU-R Standard:** International Telecommunication Union (2013).
      *Recommendation ITU-R P.839-4: Rain height model for prediction methods*. Geneva: ITU.
      https://www.itu.int/rec/R-REC-P.839/en
"""

from types import SimpleNamespace
import ctypes as ct
from propakai import _bin_utils as _bu
from propakai.p839_4 import _download_rec_data


__all__ = ['mean_annual_0c_isotherm_height',
           'mean_annual_rain_height']


def mean_annual_0c_isotherm_height(lat: float, lon: float) -> float:
    """
    ITU-R P.839-4.

    Gets the mean annual 0°C isotherm height (km above mean sea level).

    Args:
        lat (float): Latitude (degrees), with -90 <= lat <= 90.
        lon (float): Longitude (degrees), with -180 <= lon <= 180.

    Returns:
        h0 (float): The mean annual 0°C isotherm height (km above mean sea level).
    """
    return _p839_4_dso_shared.cdll.P839_4_MeanAnnual0CIsothermHeight(lat, lon)


def mean_annual_rain_height(lat: float, lon: float) -> float:
    """
    ITU-R P.839-4.

    Gets the mean annual rain height (km above mean sea level).

    Args:
        lat (float): Latitude (degrees), with -90 <= lat <= 90.
        lon (float): Longitude (degrees), with -180 <= lon <= 180.
    
    Returns:
        hR (float): The mean annual rain height (km above mean sea level).
    """
    return _p839_4_dso_shared.cdll.P839_4_MeanAnnualRainHeight(lat, lon)


def _init_dynamic_library() -> ct.CDLL:
    lib = _bu.get_dynamic_library('propakai_cpp')
    _set_args_and_return_ctypes(lib)
    _download_rec_data(warn_if_already_installed=False)
    return lib


def _set_args_and_return_ctypes(lib):
    lib.P839_4_MeanAnnual0CIsothermHeight.argtypes = [ct.c_double, ct.c_double]
    lib.P839_4_MeanAnnual0CIsothermHeight.restype = ct.c_double

    lib.P839_4_MeanAnnualRainHeight.argtypes = [ct.c_double, ct.c_double]
    lib.P839_4_MeanAnnualRainHeight.restype = ct.c_double


_p839_4_dso_shared = SimpleNamespace(
    cdll = _init_dynamic_library()
)
