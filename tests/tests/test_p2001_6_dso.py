# pylint: disable=protected-access

# Copyright (c) 2026 His Majesty the King in Right of Canada as represented by the Minister of
# Industry through the Communications Research Centre Canada.
#
# Licensed under the MIT License
# See LICENSE file in the project root for full license text.
"""
Test module for p2001_6_dso.py.

Compares local digital map values from from those from the ITU Geodata Catalog:
https://br-geoportal.itu.int/ITU-R/BR-GeoCatalogue/BR-GeoApi/collections/rec-itu-r-p.1510-1-201706
"""
import sys
from os.path import dirname, abspath, basename
from math import isclose
import unittest
import csv
from propakai import p2001_6_dso
sys.path.insert(0, dirname(abspath(__file__)))
import _test_utils as _tu


class Test_P2001_6_dso(unittest.TestCase):


    class _P2001Profiles:
        def __init__(self):
            self.tx_lat: float = 0
            self.tx_lon: float = 0
            self.rx_lat: float = 0
            self.rx_lon: float = 0
            self.d_km: list[float] = [] # dist from tx
            self.h_mamsl: list[float] = [] # terrain height
            self.z: list[int] = [] # radio climatic zone


    def _read_profile_file(self, pathname: str) -> _P2001Profiles:
        profile_data = Test_P2001_6_dso._P2001Profiles()
        with open(pathname, newline='', encoding='utf-8') as f:
            reader = csv.reader(f)
            for row in reader:
                if row[0] == 'TxCoordN':
                    profile_data.tx_lat = float(row[1])
                if row[0] == 'TxCoordE':
                    profile_data.tx_lon = float(row[1])
                if row[0] == 'RxCoordN':
                    profile_data.rx_lat = float(row[1])
                if row[0] == 'RxCoordE':
                    profile_data.rx_lon = float(row[1])
                if row[0] == 'Points':
                    for row in reader:
                        profile_data.d_km.append(float(row[0]))
                        profile_data.h_mamsl.append(float(row[1]))
                        profile_data.z.append(int(row[2]))
        return profile_data


    def test_basic_transmission_loss(self):

        csv_files = _tu.get_pathnames(_tu.ValidationFileGroup.P2001_6_VALIDATION_PROFILES)

        # read profile files
        profiles = {}
        for csv_file in csv_files:
            filename = basename(csv_file)
            if '_profile' in filename:
                profile = self._read_profile_file(csv_file)
                if 'b2iseac' in filename:
                    profiles['b2iseac'] = profile
                elif 'prof4' in filename:
                    profiles['prof4'] = profile

        # read result files
        for csv_file in csv_files:
            filename = basename(csv_file)
            if '_results' in filename:
                profile = None
                if 'b2iseac' in filename:
                    profile = profiles['b2iseac']
                elif 'prof4' in filename:
                    profile = profiles['prof4']

                assert profile is not None

                with open(csv_file, 'r', encoding='utf-8') as file:
                    reader = csv.DictReader(file)
                    for row in reader:
                        f_ghz = float(row['GHz'])
                        tpc_percent = float(row['Tpc'])
                        htg_m = float(row['Htg'])
                        hrg_m = float(row['Hrg'])
                        gt_dbi = float(row['Grt'])
                        gr_dbi = float(row['Grx'])
                        vpol = bool(row['FlagVp'])
                        expected_Lb = float(row['Lb'])

                        Lb, _Lbm1, _Lbm2, _Lbm3, _Lbm4 = \
                            p2001_6_dso.basic_transmission_loss(f_ghz, tpc_percent, profile.tx_lat,
                                profile.tx_lon, profile.rx_lat, profile.rx_lon, htg_m, hrg_m,
                                gt_dbi, gr_dbi, vpol, profile.d_km, profile.h_mamsl, profile.z)

                        expected_Lb = float(row['Lb'])

                        self.assertTrue(isclose(Lb, expected_Lb))


if __name__ == '__main__':
    unittest.main()
