# Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
# Industry through the Communications Research Centre Canada.
#
# Licensed under the MIT License
# See LICENSE file in the project root for full license text.

"""Implementation of ITU-R P.453-14, dynamic shared object version (i.e. using a compiled binary).

Quote: Standard & Citation
    If you use this module in technical reports or academic research, please cite this software
    package along with the underlying ITU-R standard:

    * **ITU-R Standard:** International Telecommunication Union (2019).
      *Recommendation ITU-R P.453-14: The radio refractive index: its formula and refractivity
      data*. Geneva: ITU.
      https://www.itu.int/rec/R-REC-P.453/en
"""

from types import SimpleNamespace
import ctypes as ct
from propakai import _bin_utils as _bu
from propakai.p453_14 import _download_rec_data


__all__ = ['median_annual_nwet']


def median_annual_nwet(lat: float, lon: float) -> float:
    """
    ITU-R P.453-14, Annex 1, Section 2.2.

    Gets the median value of the wet term of the surface refractivity exceeded for the average
    year (ppm).

    Args:
        lat (float): Latitude (degrees), with -90 <= lat <= 90.
        lon (float): Longitude (degrees), with -180 <= lon <= 180.
    
    Returns:
        float: The median value of the wet term of the surface refractivity exceeded for the
            average year (ppm).
    """
    return _p453_14_dso_shared.cdll.P453_14_MedianAnnualNWet(lat, lon)


def _init_dynamic_library() -> ct.CDLL:
    lib = _bu.get_dynamic_library('propakai_cpp')
    _set_args_and_return_ctypes(lib)
    _download_rec_data(warn_if_already_installed=False)
    return lib


def _set_args_and_return_ctypes(lib):
    lib.P453_14_MedianAnnualNWet.argtypes = [ct.c_double, ct.c_double]
    lib.P453_14_MedianAnnualNWet.restype = ct.c_double


_p453_14_dso_shared = SimpleNamespace(
    cdll = _init_dynamic_library()
)
