// Edge-case regression test for the vectorized fast paths (Func1, Func2,
// Reduction; MAC only on AiM, see below).
//
// It uses only the public API, so the same source builds against upstream
// libpimeval and against the optimized one. Two checks run per case:
//  1. Host reference: integer element-wise results must equal the value
//     computed on the host with modulo-2^N (wrap-around) semantics, which is
//     what the generic loop does (64-bit compute, truncate on store).
//  2. Cross-version: every case prints a hash of the exact output bytes.
//     Diffing this output between upstream and the optimized build shows
//     bit-level equality, including FP special values and reductions.
//
// Covered: all 8 integer types and FP32; boundary values (MIN, MAX, 0, +-1,
// MIN+1, MAX-1, NaN, +-inf, -0, denormals); lengths that are not multiples
// of the SIMD width, and lengths spanning many regions; in-place and aliased
// operands (dst=src1, dst=src2, src1=src2, src1=src2=dst).
#include "libpimeval.h"
#include <cassert>
#include <cinttypes>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <type_traits>
#include <vector>

static unsigned g_cases = 0, g_hostChecked = 0, g_hostFail = 0;

static uint64_t fnv(const void* p, size_t n) {
  const unsigned char* c = static_cast<const unsigned char*>(p);
  uint64_t h = 1469598103934665603ULL;
  for (size_t i = 0; i < n; ++i) { h ^= c[i]; h *= 1099511628211ULL; }
  return h;
}

static uint64_t g_lcg = 20261109;
static uint64_t rnd() { g_lcg = g_lcg * 6364136223846793005ULL + 1442695040888963407ULL; return g_lcg >> 11; }

template<typename T> struct TypeOf;
template<> struct TypeOf<int8_t>   { static constexpr PimDataType v = PIM_INT8;   static constexpr const char* n = "int8"; };
template<> struct TypeOf<int16_t>  { static constexpr PimDataType v = PIM_INT16;  static constexpr const char* n = "int16"; };
template<> struct TypeOf<int32_t>  { static constexpr PimDataType v = PIM_INT32;  static constexpr const char* n = "int32"; };
template<> struct TypeOf<int64_t>  { static constexpr PimDataType v = PIM_INT64;  static constexpr const char* n = "int64"; };
template<> struct TypeOf<uint8_t>  { static constexpr PimDataType v = PIM_UINT8;  static constexpr const char* n = "uint8"; };
template<> struct TypeOf<uint16_t> { static constexpr PimDataType v = PIM_UINT16; static constexpr const char* n = "uint16"; };
template<> struct TypeOf<uint32_t> { static constexpr PimDataType v = PIM_UINT32; static constexpr const char* n = "uint32"; };
template<> struct TypeOf<uint64_t> { static constexpr PimDataType v = PIM_UINT64; static constexpr const char* n = "uint64"; };
template<> struct TypeOf<float>    { static constexpr PimDataType v = PIM_FP32;   static constexpr const char* n = "fp32"; };

// Boundary values interleaved with pseudo-random ones.
template<typename T>
static std::vector<T> makeData(size_t n, unsigned salt) {
  std::vector<T> v(n);
  std::vector<T> edge;
  if constexpr (std::is_floating_point_v<T>) {
    edge = {T(0), -T(0), T(1), T(-1), std::numeric_limits<T>::max(), std::numeric_limits<T>::lowest(),
            std::numeric_limits<T>::infinity(), -std::numeric_limits<T>::infinity(),
            std::numeric_limits<T>::quiet_NaN(), std::numeric_limits<T>::denorm_min(),
            std::numeric_limits<T>::min(), T(1.5), T(-2.75), T(1e30), T(-1e-30)};
  } else {
    using L = std::numeric_limits<T>;
    edge = {L::min(), L::max(), T(0), T(1), T(-1), T(L::min() + 1), T(L::max() - 1),
            T(L::max() / 2 + 1), T(2), T(3)};
  }
  for (size_t i = 0; i < n; ++i) {
    size_t k = i + salt;
    if (k % 3 != 2) {
      v[i] = edge[(k * 7 + salt) % edge.size()];
    } else if constexpr (std::is_floating_point_v<T>) {
      v[i] = T(int64_t(rnd() % 2000001) - 1000000) / T(997);
    } else {
      uint64_t r = rnd() ^ (rnd() << 32);
      std::memcpy(&v[i], &r, sizeof(T));
    }
  }
  return v;
}

// Host reference: wrap-around semantics for integers.
template<typename T>
static bool refBinary(const std::string& op, T a, T b, uint64_t scalar, T& r) {
  if constexpr (std::is_floating_point_v<T>) {
    return false;  // FP: cross-version check only
  } else {
    using U = std::make_unsigned_t<T>;
    U ua = static_cast<U>(a), ub = static_cast<U>(b), us = static_cast<U>(scalar);
    uint64_t A = ua, B = ub, S = us;
    if (op == "add") r = static_cast<T>(static_cast<U>(A + B));
    else if (op == "sub") r = static_cast<T>(static_cast<U>(A - B));
    else if (op == "mul") r = static_cast<T>(static_cast<U>(A * B));
    else if (op == "and") r = static_cast<T>(ua & ub);
    else if (op == "or") r = static_cast<T>(ua | ub);
    else if (op == "xor") r = static_cast<T>(ua ^ ub);
    else if (op == "xnor") r = static_cast<T>(static_cast<U>(~(ua ^ ub)));
    else if (op == "min") r = a < b ? a : b;
    else if (op == "max") r = a > b ? a : b;
    else if (op == "scaledadd") r = static_cast<T>(static_cast<U>(A * S + B));
    else return false;
    return true;
  }
}

template<typename T>
static bool refScalar(const std::string& op, T a, uint64_t scalar, T& r) {
  if constexpr (std::is_floating_point_v<T>) {
    return false;  // FP: cross-version check only
  } else {
    using U = std::make_unsigned_t<T>;
    T s = static_cast<T>(static_cast<U>(scalar));
    uint64_t A = static_cast<U>(a), S = static_cast<U>(scalar);
    if (op == "addS") r = static_cast<T>(static_cast<U>(A + S));
    else if (op == "subS") r = static_cast<T>(static_cast<U>(A - S));
    else if (op == "mulS") r = static_cast<T>(static_cast<U>(A * S));
    else if (op == "andS") r = static_cast<T>(static_cast<U>(A & S));
    else if (op == "orS") r = static_cast<T>(static_cast<U>(A | S));
    else if (op == "xorS") r = static_cast<T>(static_cast<U>(A ^ S));
    else if (op == "xnorS") r = static_cast<T>(static_cast<U>(~(A ^ S)));
    else if (op == "minS") r = a < s ? a : s;
    else if (op == "maxS") r = a > s ? a : s;
    else return false;
    return true;
  }
}

static PimStatus callBinary(const std::string& op, PimObjId a, PimObjId b, PimObjId d, uint64_t s) {
  if (op == "add") return pimAdd(a, b, d);
  if (op == "sub") return pimSub(a, b, d);
  if (op == "mul") return pimMul(a, b, d);
  if (op == "and") return pimAnd(a, b, d);
  if (op == "or") return pimOr(a, b, d);
  if (op == "xor") return pimXor(a, b, d);
  if (op == "xnor") return pimXnor(a, b, d);
  if (op == "min") return pimMin(a, b, d);
  if (op == "max") return pimMax(a, b, d);
  if (op == "scaledadd") return pimScaledAdd(a, b, d, s);
  return PIM_ERROR;
}

static PimStatus callScalar(const std::string& op, PimObjId a, PimObjId d, uint64_t s) {
  if (op == "addS") return pimAddScalar(a, d, s);
  if (op == "subS") return pimSubScalar(a, d, s);
  if (op == "mulS") return pimMulScalar(a, d, s);
  if (op == "andS") return pimAndScalar(a, d, s);
  if (op == "orS") return pimOrScalar(a, d, s);
  if (op == "xorS") return pimXorScalar(a, d, s);
  if (op == "xnorS") return pimXnorScalar(a, d, s);
  if (op == "minS") return pimMinScalar(a, d, s);
  if (op == "maxS") return pimMaxScalar(a, d, s);
  return PIM_ERROR;
}

template<typename T>
static uint64_t scalarBits(T v) {
  if constexpr (std::is_floating_point_v<T>) {
    uint32_t u; std::memcpy(&u, &v, 4); return u;
  } else if constexpr (std::is_signed_v<T>) {
    return static_cast<uint64_t>(static_cast<int64_t>(v));
  } else {
    return static_cast<uint64_t>(v);
  }
}

template<typename T>
static void report(const char* kind, const std::string& op, const char* mode, size_t n, uint64_t sc,
                   const std::vector<T>& out, PimStatus st) {
  ++g_cases;
  std::printf("%s %s %s n=%zu mode=%s s=%016" PRIx64 " status=%d hash=%016" PRIx64 "\n",
              kind, TypeOf<T>::n, op.c_str(), n, mode, sc, int(st), fnv(out.data(), out.size() * sizeof(T)));
}

template<typename T>
static void hostCheck(const char* what, const std::vector<T>& out, const std::vector<T>& expect) {
  if constexpr (!std::is_floating_point_v<T>) {
    ++g_hostChecked;
    if (std::memcmp(out.data(), expect.data(), out.size() * sizeof(T)) != 0) {
      ++g_hostFail;
      std::printf("HOSTFAIL %s %s\n", TypeOf<T>::n, what);
    }
  }
}

template<typename T>
static void runType(const std::vector<size_t>& lengths) {
  const PimDataType dt = TypeOf<T>::v;
  const bool fp = std::is_floating_point_v<T>;
  std::vector<std::string> binOps = fp ? std::vector<std::string>{"add", "sub", "mul", "min", "max", "scaledadd"}
                                       : std::vector<std::string>{"add", "sub", "mul", "and", "or", "xor", "xnor", "min", "max", "scaledadd"};
  std::vector<std::string> sclOps = fp ? std::vector<std::string>{"addS", "subS", "mulS", "minS", "maxS"}
                                       : std::vector<std::string>{"addS", "subS", "mulS", "andS", "orS", "xorS", "xnorS", "minS", "maxS"};
  std::vector<T> scalars;
  if constexpr (fp) scalars = {T(-1.5), T(3)};
  else scalars = {std::numeric_limits<T>::max(), std::numeric_limits<T>::min(), T(-1), T(3)};

  for (size_t n : lengths) {
    const std::vector<T> A = makeData<T>(n, 1), B = makeData<T>(n, 5);
    PimObjId a = pimAlloc(PIM_ALLOC_AUTO, n, dt);
    PimObjId b = pimAllocAssociated(a, dt);
    PimObjId d = pimAllocAssociated(a, dt);
    assert(a >= 0 && b >= 0 && d >= 0);
    std::vector<T> out(n);

    // Element-wise binary ops under every aliasing pattern.
    for (const std::string& op : binOps) {
      for (T sv : (op == "scaledadd" ? scalars : std::vector<T>{T(0)})) {
        uint64_t s = scalarBits(sv);
        const char* modes[] = {"separate", "dst=src1", "dst=src2", "src1=src2", "all-same"};
        for (const char* mode : modes) {
          pimCopyHostToDevice((void*)A.data(), a);
          pimCopyHostToDevice((void*)B.data(), b);
          PimObjId x = a, y = b, z = d;
          std::string m = mode;
          if (m == "dst=src1") z = a;
          else if (m == "dst=src2") z = b;
          else if (m == "src1=src2") y = a;
          else if (m == "all-same") { y = a; z = a; }
          PimStatus st = callBinary(op, x, y, z, s);
          std::fill(out.begin(), out.end(), T(0));
          pimCopyDeviceToHost(z, out.data());
          report("bin", op, mode, n, s, out, st);
          if (st == PIM_OK) {
            const std::vector<T>& Y = (y == a) ? A : B;
            std::vector<T> expect(n);
            bool have = true;
            for (size_t i = 0; i < n && have; ++i) have = refBinary<T>(op, A[i], Y[i], s, expect[i]);
            if (have) hostCheck((op + " " + mode + " n=" + std::to_string(n) + " s=" + std::to_string(s)).c_str(), out, expect);
          }
        }
      }
    }

    // Scalar ops, separate and in place.
    for (const std::string& op : sclOps) {
      for (T sv : scalars) {
        uint64_t s = scalarBits(sv);
        for (const char* mode : {"separate", "in-place"}) {
          pimCopyHostToDevice((void*)A.data(), a);
          PimObjId z = std::string(mode) == "in-place" ? a : d;
          PimStatus st = callScalar(op, a, z, s);
          std::fill(out.begin(), out.end(), T(0));
          pimCopyDeviceToHost(z, out.data());
          report("scl", op, mode, n, s, out, st);
          if (st == PIM_OK) {
            std::vector<T> expect(n);
            bool have = true;
            for (size_t i = 0; i < n && have; ++i) have = refScalar<T>(op, A[i], s, expect[i]);
            if (have) hostCheck((op + " " + mode + " n=" + std::to_string(n) + " s=" + std::to_string(s)).c_str(), out, expect);
          }
        }
      }
    }

    // Reductions (full and ranged). Output buffers are zeroed and
    // hashed in full so any difference in the written bytes shows up.
    pimCopyHostToDevice((void*)A.data(), a);
    pimCopyHostToDevice((void*)B.data(), b);
    std::vector<std::pair<uint64_t, uint64_t>> ranges = {{0, 0}};
    if (n > 4) ranges.push_back({1, n - 2});
    for (auto rg : ranges) {
      unsigned char buf[16];
      std::string tag = "[" + std::to_string(rg.first) + "," + std::to_string(rg.second) + ")";
      std::memset(buf, 0, sizeof(buf)); PimStatus st = pimRedSum(a, buf, rg.first, rg.second);
      std::printf("red %s redsum n=%zu range=%s status=%d hash=%016" PRIx64 "\n", TypeOf<T>::n, n, tag.c_str(), int(st), fnv(buf, 16)); ++g_cases;
      std::memset(buf, 0, sizeof(buf)); st = pimRedMin(a, buf, rg.first, rg.second);
      std::printf("red %s redmin n=%zu range=%s status=%d hash=%016" PRIx64 "\n", TypeOf<T>::n, n, tag.c_str(), int(st), fnv(buf, 16)); ++g_cases;
      std::memset(buf, 0, sizeof(buf)); st = pimRedMax(a, buf, rg.first, rg.second);
      std::printf("red %s redmax n=%zu range=%s status=%d hash=%016" PRIx64 "\n", TypeOf<T>::n, n, tag.c_str(), int(st), fnv(buf, 16)); ++g_cases;
    }
    // MAC is not tested here: pimMAC only runs on PIM_DEVICE_AIM with a
    // buffer object as src2, and returns an error on this functional device.

    pimFree(a); pimFree(b); pimFree(d);
  }
}

int main() {
  // Small functional device so that larger lengths span many regions.
  PimStatus status = pimCreateDevice(PIM_FUNCTIONAL, 1, 1, 16, 8192, 1024);
  assert(status == PIM_OK);
  // 1..63: not multiples of the 16-lane SIMD width; 1000/4099: remainders;
  // 70001: spans many regions with a ragged last region.
  std::vector<size_t> lengths = {1, 3, 17, 63, 1000, 4099, 70001};
  runType<int8_t>(lengths);
  runType<int16_t>(lengths);
  runType<int32_t>(lengths);
  runType<int64_t>(lengths);
  runType<uint8_t>(lengths);
  runType<uint16_t>(lengths);
  runType<uint32_t>(lengths);
  runType<uint64_t>(lengths);
  runType<float>(lengths);
  pimDeleteDevice();
  std::printf("SUMMARY cases=%u host_checked=%u host_fail=%u\n", g_cases, g_hostChecked, g_hostFail);
  return g_hostFail == 0 ? 0 : 1;
}
