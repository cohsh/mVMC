/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A read of device memory takes hundreds of cycles. A lane that uses each
 * value before it issues the next read spends most of its time waiting.
 * Evaluate a group of independent terms first and then use them one at a
 * time in the original order, so that no rounding of an ordered sum
 * changes. No term may depend on the use of another term of its group. */
#ifndef MVMC_CUDA_BURST_H
#define MVMC_CUDA_BURST_H
#ifdef __CUDACC__
enum { CudaBurst = 4 };

/* One variable per term keeps every value in a register. The compiler can
 * place an indexed array in the local memory of the lane instead, where
 * each store waits for its value and the terms are read one by one again. */
template <class Value, int Count>
struct CudaGroup {
  Value head;
  CudaGroup<Value, Count-1> tail;
  /* Change every variable. An index past the end repeats the first one. */
  template <class Change>
  __device__ __forceinline__ void each(int first, int i, int end, int step, const Change &change) {
    change(i < end ? i : first, head);
    tail.each(first, i + step, end, step, change);
  }
  template <class Use>
  __device__ __forceinline__ void drain(int i, int end, int step, const Use &use) const {
    if (i >= end) return;
    use(i, head);
    tail.drain(i + step, end, step, use);
  }
  /* Combine every variable with a common factor and one of another group. */
  template <class Add>
  __device__ __forceinline__ void add(Value scale, const CudaGroup &term, const Add &sum) {
    head = sum(scale, term.head, head);
    tail.add(scale, term.tail, sum);
  }
};

template <class Value>
struct CudaGroup<Value, 0> {
  template <class Change>
  __device__ __forceinline__ void each(int, int, int, int, const Change &) {}
  template <class Use>
  __device__ __forceinline__ void drain(int, int, int, const Use &) const {}
  template <class Add>
  __device__ __forceinline__ void add(Value, const CudaGroup &, const Add &) {}
};

/* Locate every term of a group, then read all of them. The place can come
 * from device memory as well. */
template <class Locate, class Read, class Use>
static __device__ __forceinline__ void cudaRelay(int first, int end, int step,
                                                 Locate locate, Read read, Use use) {
  typedef decltype(locate(first)) Place;
  struct Term { Place place; decltype(read(first, Place())) value; };
  for (int i = first; i < end; i += CudaBurst*step) {
    CudaGroup<Term, CudaBurst> group;
    group.each(i, i, end, step, [&](int k, Term &term) { term.place = locate(k); });
    group.each(i, i, end, step, [&](int k, Term &term) { term.value = read(k, term.place); });
    group.drain(i, end, step, [&](int k, const Term &term) { use(k, term.place, term.value); });
  }
}

template <class Read, class Use>
static __device__ __forceinline__ void cudaBurst(int first, int end, int step, Read read, Use use) {
  typedef decltype(read(first)) Value;
  cudaRelay(first, end, step, [](int) { return 0; }, [&](int i, int) { return read(i); },
            [&](int i, int, const Value &value) { use(i, value); });
}

/* Visit every entry of a block once. Neighboring lanes hold neighboring
 * indices along the contiguous direction, and each lane reads ahead
 * across it. Lanes beyond the last complete set stay idle. */
template <class Read, class Use>
static __device__ __forceinline__ void cudaBlock(int contiguous, int first, int end,
                                                 Read read, Use use) {
  const int lanes = blockDim.x, span = contiguous < lanes ? contiguous : lanes;
  const int team = threadIdx.x / span, teams = lanes / span;
  if (team >= teams) return;
  for (int i = threadIdx.x % span; i < contiguous; i += span)
    cudaBurst(first + team, end, teams, [&](int j) { return read(i, j); },
              [&](int j, const decltype(read(i, first)) &value) { use(i, j, value); });
}

/* Add count products of a column vector and a row vector to an n by n array.
 * The vectors lie in shared memory, whose bandwidth limits the block. A
 * lane keeps a few rows and columns of the array in registers and reads
 * their factors once per product. The columns of neighboring lanes are
 * neighbors, so that a warp reads and writes complete lines. */
enum { CudaTileRows = 4, CudaTileCols = 4 };
template <class Add>
static __device__ __forceinline__ void cudaOuter(double *base, const double *left, const double *right,
                                                 int n, int count, const Add &sum) {
  typedef CudaGroup<double, CudaTileCols> Line;
  const int across = (n + CudaTileCols - 1) / CudaTileCols, down = (n + CudaTileRows - 1) / CudaTileRows;
  for (int k = threadIdx.x; k < across*down; k += blockDim.x) {
    const int row = k / across * CudaTileRows, col = k % across;
    CudaGroup<Line, CudaTileRows> tile;
    tile.each(row, row, n, 1, [&](int i, Line &line) {
      line.each(col, col, n, across, [&](int j, double &value) { value = base[(size_t)i*n + j]; });
    });
    for (int l = 0; l < count; ++l) {
      Line factors;
      factors.each(col, col, n, across, [&](int j, double &factor) { factor = right[(size_t)l*n + j]; });
      tile.each(row, row, n, 1, [&](int i, Line &line) { line.add(left[(size_t)l*n + i], factors, sum); });
    }
    tile.drain(row, n, 1, [&](int i, const Line &line) {
      line.drain(col, n, across, [&](int j, double value) { base[(size_t)i*n + j] = value; });
    });
  }
}

/* The two orientations of one updated entry. */
struct CudaPair { double first, second; };
#endif
#endif
