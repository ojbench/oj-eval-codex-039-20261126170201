#include "../CSRMatrix.hpp"
#include <cassert>
#include <random>
#include <iostream>

template <class E, class F> void expectThrow(F f) {
    bool caught = false;
    try { f(); } catch (const E &) { caught = true; }
    assert(caught);
}

int main() {
    using Matrix = sjtu::CSRMatrix<int>;
    std::mt19937 rng(2621);
    for (int trial = 0; trial < 100; ++trial) {
        const size_t n = 1 + rng() % 25, m = 1 + rng() % 25;
        std::vector<std::vector<int>> dense(n, std::vector<int>(m));
        Matrix a(n, m);
        size_t stored = 0;
        std::vector<std::vector<bool>> present(n, std::vector<bool>(m));
        for (int step = 0; step < 300; ++step) {
            size_t i = rng() % n, j = rng() % m;
            int value = static_cast<int>(rng() % 11) - 5;
            a.set(i, j, value);
            dense[i][j] = value;
            if (!present[i][j]) { present[i][j] = true; ++stored; }
            assert(a.getNonZeroCount() == stored);
            assert(a.get(i, j) == value);
            assert(a.getMatrix() == dense);
        }
        Matrix b(n, m, dense);
        Matrix c(n, m, a.getNonZeroCount(), a.getIndptr(), a.getIndices(), a.getData());
        Matrix copy(c);
        assert(copy.getMatrix() == dense);
        std::vector<int> vec(m, 3);
        const auto product = a * vec;
        for (size_t i = 0; i < n; ++i) {
            int sum = 0;
            for (size_t j = 0; j < m; ++j) {
                assert(b.get(i, j) == dense[i][j]);
                sum += 3 * dense[i][j];
            }
            assert(product[i] == sum);
        }
        for (size_t l = 0; l <= n; ++l)
            for (size_t r = l; r <= n; ++r) {
                auto slice = a.getRowSlice(l, r);
                assert(slice.getRowSize() == r - l);
                assert(slice.getColSize() == m);
                assert(slice.getMatrix() == std::vector<std::vector<int>>(dense.begin() + l, dense.begin() + r));
            }
    }
    Matrix empty(0, 0);
    assert(empty.getIndptr() == std::vector<size_t>{0});
    assert(empty.getRowSlice(0, 0).getMatrix().empty());
    Matrix a(2, 3);
    expectThrow<sjtu::invalid_index>([&] { a.get(2, 0); });
    expectThrow<sjtu::invalid_index>([&] { a.set(0, 3, 1); });
    expectThrow<sjtu::invalid_index>([&] { a.getRowSlice(1, 0); });
    expectThrow<sjtu::invalid_index>([&] { a.getRowSlice(0, 3); });
    expectThrow<sjtu::size_mismatch>([&] { a * std::vector<int>(2); });
    expectThrow<sjtu::size_mismatch>([] { Matrix b(1, 2, {{1}}); });
    expectThrow<sjtu::size_mismatch>([] { Matrix b(1, 2, 1, {0, 1}, {}, {1}); });
    Matrix unsorted(1, 3, 2, {0, 2}, {2, 0}, {4, 5});
    assert(unsorted.get(0, 0) == 5);
    unsorted.set(0, 1, 6);
    assert(unsorted.getMatrix()[0] == std::vector<int>({5, 6, 4}));
    const size_t n = 100000;
    std::vector<size_t> ptr(n + 1), indices(n);
    for (size_t i = 0; i < n; ++i) { ptr[i] = i; indices[i] = i; }
    ptr[n] = n;
    Matrix large(n, n, n, ptr, indices, std::vector<int>(n, 2));
    assert((large * std::vector<int>(n, 3)) == std::vector<int>(n, 6));
    for (size_t i = 0; i < n; ++i) assert(large.get(i, i) == 2);
    std::cout << "All CSR tests passed\n";
}
