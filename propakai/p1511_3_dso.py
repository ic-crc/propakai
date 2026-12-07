# Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
# Industry through the Communications Research Centre Canada.
#
# Licensed under the MIT License
# See LICENSE file in the project root for full license text.

"""Implementation of ITU-R P.1511-3, dynamic shared object version (i.e. using a compiled binary).

Quote: Standard & Citation
    If you use this module in technical reports or academic research, please cite this software
    package along with the underlying ITU-R standard:

    * **ITU-R Standard:** International Telecommunication Union (2024).
      *Recommendation ITU-R P.1511-3: Topography for Earth-space propagation modelling*.
      Geneva: ITU.
      https://www.itu.int/rec/R-REC-P.1511/en
"""

from types import SimpleNamespace
import ctypes as ct
from propakai import _bin_utils as _bu
from propakai.p1511_3 import _download_rec_data


__all__ = ['topographic_height',
           'WGS84_ELLIPSOID_SEMI_MAJOR_AXIS_KM',
           'WGS84_ELLIPSOID_FLATTENING_FACTOR',
           'AVG_EARTH_RADIUS_KM',
           'geocentric_earth_radius',
           'geodetic_to_geocentric_latitude',
           'geocentric_to_geodetic_latitude',
           'geoid_undulation',
           'geodetic_to_aer']


def topographic_height(lat: float, lon: float) -> float:
    """
    ITU-R P.1511-3, Annex 1, Section 1.1.

    Gets the topographic height of the surface of the Earth above mean sea level (m).

    Args:
        lat (float): Latitude (degrees), with -90 <= lat <= 90.
        lon (float): Longitude (degrees), with -180 <= lon <= 180.
    
    Returns:
        float: The topographic height of the surface of the Earth above mean sea level (m).
    """
    return _p1511_3_dso_shared.cdll.P1511_3_TopographicHeight(lat, lon)


# ITU-R P.1511-3, Annex 1, Section 2.1.
WGS84_ELLIPSOID_SEMI_MAJOR_AXIS_KM: float = 6378.137
"""Semi-majar axis of WGS84 reference ellipsoid (km)."""

WGS84_ELLIPSOID_FLATTENING_FACTOR: float = 1/298.257223563
"""Flattening factor of WGS84 reference ellipsoid."""

AVG_EARTH_RADIUS_KM: float = 6371.0
"""Average Earth radius (km)."""


def geocentric_earth_radius(geodetic_lat: float) -> float:
    """
    ITU-R P.1511-3, Annex 1, Section 2.1.

    Computes the geocentric Earth radius (km) at the specified geodetic latitude.

    Args:
        geodetic_lat (float): Geodetic latitude (degrees).

    Returns:
        R (float): Geocentric Earth radius (km) at the specified geodetic latitude.
    """
    return _p1511_3_dso_shared.cdll.P1511_3_GeocentricEarthRadius(geodetic_lat)


def geodetic_to_geocentric_latitude(geodetic_lat: float) -> float:
    """
    ITU-R P.1511-3, Annex 1, Section 2.1.

    For a location on the surface of the WGS 84 reference ellipsoid, converts a geodetic latitude
    to a geocentric latitude.

    Args:
        geodetic_lat (float): Geodetic latitude (degrees).

    Returns:
        float: Geocentric latitude (degrees).
    """
    return _p1511_3_dso_shared.cdll.P1511_3_GeodeticToGeocentricLatitude(geodetic_lat)


def geocentric_to_geodetic_latitude(geocentric_lat: float) -> float:
    """
    ITU-R P.1511-3, Annex 1, Section 2.1.

    For a location on the surface of the WGS 84 reference ellipsoid, converts a geocentric latitude
    to a geodetic latitude.

    Args:
        geocentric_lat (float): Geocentric latitude (degrees).

    Returns:
        float: Geodetic latitude (degrees).
    """
    return _p1511_3_dso_shared.cdll.P1511_3_GeocentricToGeodeticLatitude(geocentric_lat)


def geoid_undulation(lat: float, lon: float) -> float:
    """
    ITU-R P.1511-3, Annex 1, Section 2.2.

    The height difference between the WGS 84 geoid and the WGS 84 ellipsoid is the geoid
    undulation, defined by the 2008 version of the U.S. National Geospatial-Intelligence Agency
    (NGA) Earth Gravitational Model, EGM2008.

    Args:
        lat (float): Latitude (degrees), with -90 <= lat <= 90.
        lon (float): Longitude (degrees), with -180 <= lon <= 180.
    
    Returns:
        h_EGM2008 (float): The geoid undulation (m).
    """
    return _p1511_3_dso_shared.cdll.P1511_3_GeoidUndulation(lat, lon)


def geodetic_to_aer(latg: float, long: float, hg_km: float,
                    lats: float, lons: float, hs_km: float
                    ) -> tuple[float, float, float]:
    """
    ITU-R P.1511-3, Annex 1, Section 3.

    Free-space look angles and free-space slant range between two stations in geodetic coordinates
    (AER: azimuth-elevation-range).

    Args:
        latg (float): Origin geodetic latitude (degrees), with -90 <= latg <= 90.
        long (float): Origin longitude (degrees), with -180 <= long <= 180.
        hg_km (float): Origin height above mean sea level (e.g. above the WGS 84 reference
            ellipsoid) (km).
        lats (float): Target geodetic latitude (degrees), with -90 <= lats <= 90.
        lons (float): Target longitude (degrees), with -180 <= lons <= 180.
        hs_km (float): Target height above mean sea level (e.g. above the WGS 84 reference
            ellipsoid) (km).
    
    Returns:
        a (float): Free-space geodetic azimuth angle from the origin location to the target
            location, measured clockwise from geodetic north (degrees).
        v (float): Free-space geodetic elevation (i.e. the vertical) angle from the origin
            location to the target location (degrees).
        R (float): Free-space slant range between the origin location and target location (km).
    """
    a = ct.c_double()
    v = ct.c_double()
    R = ct.c_double()
    _p1511_3_dso_shared.cdll.P1511_3_GeodeticToAer(latg, long, hg_km, lats, lons, hs_km,
                                                   ct.byref(a), ct.byref(v), ct.byref(R))
    return (a.value, v.value, R.value)


def _init_dynamic_library() -> ct.CDLL:
    lib = _bu.get_dynamic_library('propakai_cpp')
    _set_args_and_return_ctypes(lib)
    _download_rec_data(warn_if_already_installed=False)
    return lib


def _set_args_and_return_ctypes(lib):
    lib.P1511_3_TopographicHeight.argtypes = [ct.c_double, ct.c_double]
    lib.P1511_3_TopographicHeight.restype = ct.c_double

    lib.P1511_3_GeocentricEarthRadius.argtypes = [ct.c_double]
    lib.P1511_3_GeocentricEarthRadius.restype = ct.c_double

    lib.P1511_3_GeodeticToGeocentricLatitude.argtypes = [ct.c_double]
    lib.P1511_3_GeodeticToGeocentricLatitude.restype = ct.c_double

    lib.P1511_3_GeocentricToGeodeticLatitude.argtypes = [ct.c_double]
    lib.P1511_3_GeocentricToGeodeticLatitude.restype = ct.c_double

    lib.P1511_3_GeoidUndulation.argtypes = [ct.c_double, ct.c_double]
    lib.P1511_3_GeoidUndulation.restype = ct.c_double

    lib.P1511_3_GeodeticToAer.argtypes = [ct.c_double, ct.c_double, ct.c_double, ct.c_double,
                                          ct.c_double, ct.c_double, ct.POINTER(ct.c_double),
                                          ct.POINTER(ct.c_double), ct.POINTER(ct.c_double)]
    lib.P1511_3_GeodeticToAer.restype = None


_p1511_3_dso_shared = SimpleNamespace(
    cdll = _init_dynamic_library()
)
