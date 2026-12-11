#pragma once
#include <cassert>
#include <tuple>
#include <utility>

namespace internal {

/// @brief ウェーブレット行列の共通コア（各 level のビットベクトル型を差し替え可能にする）
template <class BitVector, class T, int L>
struct WaveletMatrixCore {
    T access(int k) const {
        T res = 0;
        for (int level = L - 1; level >= 0; --level) {
            bool f = matrix[level][k];
            if (f) res |= T(1) << level;
            k = matrix[level].rank(f, k) + mid[level] * f;
        }
        return res;
    }
    T operator[](int k) const { return access(k); }

    /// count i s.t. `(0 <= i < r) && v[i] == x`
    int rank(int r, T x) const {
        int l = 0;
        for (int level = L - 1; level >= 0; --level) std::tie(l, r) = succ((x >> level) & 1, l, r, level);
        return r - l;
    }

    /// count i s.t. `(l <= i < r) && v[i] == x`
    int rank(int l, int r, T x) const {
        for (int level = L - 1; level >= 0; --level) std::tie(l, r) = succ((x >> level) & 1, l, r, level);
        return r - l;
    }

    /// k-th smallest number in v[l ... r-1]
    T kth_smallest(int l, int r, int k) const {
        assert(0 <= k && k < r - l);
        T res = 0;
        for (int level = L - 1; level >= 0; --level) {
            const int zl = matrix[level].rank(false, l), zr = matrix[level].rank(false, r);
            const int cnt = zr - zl;
            if (cnt <= k) {
                res |= T(1) << level;
                k -= cnt;
                l += mid[level] - zl, r += mid[level] - zr;
            } else {
                l = zl, r = zr;
            }
        }
        return res;
    }

    /// k-th largest number in v[l ... r-1]
    T kth_largest(int l, int r, int k) const { return kth_smallest(l, r, r - l - k - 1); }

    /// count i s.t. `(l <= i < r) && (v[i] < upper)`
    int range_freq(int l, int r, T upper) const {
        int res = 0;
        for (int level = L - 1; level >= 0; --level) {
            const int zl = matrix[level].rank(false, l), zr = matrix[level].rank(false, r);
            if ((upper >> level) & 1) {
                res += zr - zl;
                l += mid[level] - zl, r += mid[level] - zr;
            } else {
                l = zl, r = zr;
            }
        }
        return res;
    }

    /// count i s.t. `(l <= i < r) && (lower <= v[i] < upper)`
    int range_freq(int l, int r, T lower, T upper) const { return range_freq(l, r, upper) - range_freq(l, r, lower); }

    /// max v[i] s.t. `(l <= i < r) && (v[i] < upper)`
    T prev_value(int l, int r, T upper) const {
        int cnt = range_freq(l, r, upper);
        return cnt == 0 ? T(-1) : kth_smallest(l, r, cnt - 1);
    }

    /// min v[i] s.t. `(l <= i < r) && (lower <= v[i])`
    T next_value(int l, int r, T lower) const {
        int cnt = range_freq(l, r, lower);
        return cnt == r - l ? T(-1) : kth_smallest(l, r, cnt);
    }

  protected:
    int length;
    BitVector matrix[L];
    int mid[L];

    std::pair<int, int> succ(bool f, int l, int r, int level) const {
        return {matrix[level].rank(f, l) + mid[level] * f, matrix[level].rank(f, r) + mid[level] * f};
    }
};

}  // namespace internal
