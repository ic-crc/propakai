/*
 Copyright (C) 2003 Ferdinando Ametrano
 Copyright (C) 2005 Klaus Spanderen
 Copyright (C) 2005 Gary Kennedy

 This file is part of QuantLib, a free-software/open-source library
 for financial quantitative analysts and developers - http://quantlib.org/

 QuantLib is free software: you can redistribute it and/or modify it
 under the terms of the QuantLib license.  You should have received a
 copy of the license along with this program; if not, please email
 <quantlib-dev@lists.sf.net>. The license is also available online at
 <https://www.quantlib.org/license.shtml>.

 This program is distributed in the hope that it will be useful, but WITHOUT
 ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 FOR A PARTICULAR PURPOSE.  See the license for more details.
*/

#ifndef BIVARIATE_NORMAL_HPP
#define BIVARIATE_NORMAL_HPP

#include <cstddef>
#include <cmath>
#include <cassert>
#include <stdexcept>
#include <sstream>

namespace QuantLib {

    // PropaKai Note: Minimal QuantLib type and macro shims
    using Real = double;
    using Size = std::size_t;

    #define QL_ASSERT(condition, message) assert(condition)
    #define QL_FAIL(message) \
        do { \
            std::ostringstream _ql_msg; \
            _ql_msg << message; \
            throw std::runtime_error(_ql_msg.str()); \
        } while (false)
    #define QL_REQUIRE(condition, message) \
        if (!(condition)) QL_FAIL(message)

    // PropaKai Note: Verbatim TabulatedGaussLegendre from QuantLib
    // https://github.com/quantlib/QuantLib/blob/master/ql/math/integrals/gaussianquadratures.hpp
    class TabulatedGaussLegendre {
      public:
        explicit TabulatedGaussLegendre(Size n = 20) { order(n); }
        template <class F>
        Real operator() (const F& f) const {
            QL_ASSERT(w_ != nullptr, "Null weights");
            QL_ASSERT(x_ != nullptr, "Null abscissas");
            Size startIdx;
            Real val;

            const Size isOrderOdd = order_ & 1;

            if (isOrderOdd) {
              QL_ASSERT((n_>0), "assume at least 1 point in quadrature");
              val = w_[0]*f(x_[0]);
              startIdx=1;
            } else {
              val = 0.0;
              startIdx=0;
            }

            for (Size i=startIdx; i<n_; ++i) {
                val += w_[i]*f( x_[i]);
                val += w_[i]*f(-x_[i]);
            }
            return val;
        }

        void order(Size);
        Size order() const { return order_; }

      private:
        Size order_;

        const Real* w_;
        const Real* x_;
        Size  n_;

        static const Real w6[3];
        static const Real x6[3];
        static const Size n6;

        static const Real w7[4];
        static const Real x7[4];
        static const Size n7;

        static const Real w12[6];
        static const Real x12[6];
        static const Size n12;

        static const Real w20[10];
        static const Real x20[10];
        static const Size n20;
    };

    // PropaKai Note: BivariateCumulativeNormalDistributionWe04DP class declaration
    // https://github.com/quantlib/QuantLib/blob/master/ql/math/distributions/bivariatenormaldistribution.hpp
    class BivariateCumulativeNormalDistributionWe04DP {
      public:
        BivariateCumulativeNormalDistributionWe04DP(Real rho);
        Real operator()(Real a, Real b) const;
      private:
        Real correlation_;
        // Simple 1D Cumulative Normal replacement using std::erfc
        static Real cumnorm_(Real x) {
            return 0.5 * std::erfc(-x * 0.70710678118654752440);
        }
    };

} // namespace QuantLib

#endif // BIVARIATE_NORMAL_HPP