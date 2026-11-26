#ifndef CSR_MATRIX_HPP
#define CSR_MATRIX_HPP

#include <vector>
#include <exception>

namespace sjtu {
using std::size_t;

class size_mismatch : public std::exception {
public:
    const char *what() const noexcept override { return "Size mismatch"; }
};

class invalid_index : public std::exception {
public:
    const char *what() const noexcept override { return "Index out of range"; }
};

template <typename T>
class CSRMatrix {
private:
    size_t rows_, cols_;
    std::vector<size_t> indptr_, indices_;
    std::vector<T> data_;
    bool sorted_ = true;

    size_t locate(size_t i, size_t j) const {
        size_t first = indptr_[i], last = indptr_[i + 1];
        if (!sorted_) {
            while (first < last && indices_[first] != j) ++first;
            return first;
        }
        while (first < last) {
            const size_t mid = first + (last - first) / 2;
            if (indices_[mid] < j) first = mid + 1;
            else last = mid;
        }
        return first;
    }

    void checkIndex(size_t i, size_t j) const {
        if (i >= rows_ || j >= cols_) throw invalid_index();
    }

public:
    CSRMatrix &operator=(const CSRMatrix &) = delete;
    CSRMatrix &operator=(CSRMatrix &&) = delete;

    CSRMatrix(size_t n, size_t m)
        : rows_(n), cols_(m), indptr_(n + 1, 0) {}

    CSRMatrix(size_t n, size_t m, size_t count,
              const std::vector<size_t> &indptr,
              const std::vector<size_t> &indices,
              const std::vector<T> &data)
        : rows_(n), cols_(m) {
        if (indptr.size() != n + 1 || indices.size() != count ||
            data.size() != count) throw size_mismatch();
        if (indptr[0] != 0 || indptr[n] != count) throw size_mismatch();
        for (size_t i = 0; i < n; ++i) {
            if (indptr[i] > indptr[i + 1] || indptr[i + 1] > count)
                throw size_mismatch();
            for (size_t p = indptr[i]; p < indptr[i + 1]; ++p) {
                if (indices[p] >= m) throw invalid_index();
                if (p > indptr[i] && indices[p - 1] >= indices[p])
                    sorted_ = false;
            }
        }
        indptr_ = indptr;
        indices_ = indices;
        data_ = data;
    }

    CSRMatrix(const CSRMatrix &) = default;
    CSRMatrix(CSRMatrix &&) = default;

    CSRMatrix(size_t n, size_t m, const std::vector<std::vector<T>> &data)
        : rows_(n), cols_(m), indptr_(n + 1, 0) {
        if (data.size() != n) throw size_mismatch();
        for (size_t i = 0; i < n; ++i) {
            if (data[i].size() != m) throw size_mismatch();
            for (size_t j = 0; j < m; ++j) {
                if (data[i][j] != T()) {
                    indices_.push_back(j);
                    data_.push_back(data[i][j]);
                }
            }
            indptr_[i + 1] = data_.size();
        }
    }

    ~CSRMatrix() = default;
    size_t getRowSize() const { return rows_; }
    size_t getColSize() const { return cols_; }
    size_t getNonZeroCount() const { return data_.size(); }

    T get(size_t i, size_t j) const {
        checkIndex(i, j);
        const size_t p = locate(i, j);
        return p < indptr_[i + 1] && indices_[p] == j ? data_[p] : T();
    }

    void set(size_t i, size_t j, const T &value) {
        checkIndex(i, j);
        const size_t p = locate(i, j);
        if (p < indptr_[i + 1] && indices_[p] == j) {
            data_[p] = value;
            return;
        }
        // Insert values first so value may safely refer to an existing element.
        data_.insert(data_.begin() + p, value);
        indices_.insert(indices_.begin() + p, j);
        for (size_t row = i + 1; row <= rows_; ++row) ++indptr_[row];
    }

    const std::vector<size_t> &getIndptr() const { return indptr_; }
    const std::vector<size_t> &getIndices() const { return indices_; }
    const std::vector<T> &getData() const { return data_; }

    std::vector<std::vector<T>> getMatrix() const {
        std::vector<std::vector<T>> result(rows_, std::vector<T>(cols_));
        for (size_t i = 0; i < rows_; ++i)
            for (size_t p = indptr_[i]; p < indptr_[i + 1]; ++p)
                result[i][indices_[p]] = data_[p];
        return result;
    }

    std::vector<T> operator*(const std::vector<T> &vec) const {
        if (vec.size() != cols_) throw size_mismatch();
        std::vector<T> result(rows_);
        for (size_t i = 0; i < rows_; ++i)
            for (size_t p = indptr_[i]; p < indptr_[i + 1]; ++p)
                result[i] += data_[p] * vec[indices_[p]];
        return result;
    }

    CSRMatrix getRowSlice(size_t l, size_t r) const {
        if (l > r || r > rows_) throw invalid_index();
        CSRMatrix result(r - l, cols_);
        const size_t start = indptr_[l], end = indptr_[r];
        for (size_t i = l; i <= r; ++i)
            result.indptr_[i - l] = indptr_[i] - start;
        result.indices_.assign(indices_.begin() + start, indices_.begin() + end);
        result.data_.assign(data_.begin() + start, data_.begin() + end);
        result.sorted_ = sorted_;
        return result;
    }
};
}
#endif
