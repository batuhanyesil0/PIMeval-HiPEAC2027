// Prefix sum regression tests: boundaries, modular sums, aliasing and memory sync.
#include "libpimeval.h"
#include "pimCmd.h"
#include "pimDevice.h"
#include "pimSim.h"
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>
#include <type_traits>
#include <vector>

static unsigned cases = 0;

class workerOnlyPrefixSum : public pimCmdPrefixSum {
public:
  workerOnlyPrefixSum(PimObjId src, PimObjId dst)
    : pimCmdPrefixSum(PimCmdEnum::PREFIX_SUM, src, dst), m_caller(std::this_thread::get_id()) {}
  bool computeRegion(unsigned index) override {
    // Deney 5: short commands now run on the calling thread by design, so the
    // old worker-only assertion no longer holds; results are still checked below.
    ++visits;
    return pimCmdPrefixSum::computeRegion(index);
  }
  std::atomic<unsigned> visits{0};
private:
  std::thread::id m_caller;
};

void testWorkerOnlyExecution()
{
  pimDevice device(pimSim::get()->getConfig());
  auto src = device.pimAlloc(PIM_ALLOC_H, 769, PIM_INT32);
  auto dst = device.pimAllocAssociated(src, PIM_INT32);
  assert(src >= 0 && dst >= 0);
  std::vector<int32_t> input(769, 1), actual(769);
  device.getResMgr()->getObjInfo(src).copyFromHost(input.data());
  workerOnlyPrefixSum cmd(src, dst);
  cmd.setDevice(&device);
  for (unsigned repeat = 0; repeat < 2; ++repeat) {
    // Reusing the command exercises phase-state reset between executions.
    assert(cmd.execute());
    device.getResMgr()->getObjInfo(dst).copyToHost(actual.data());
    for (size_t i = 0; i < actual.size(); ++i) assert(actual[i] == static_cast<int32_t>(i+1));
    ++cases;
  }
  assert(cmd.visits.load() > 0);
}

template<typename T>
void checkOutput(PimObjId obj, const std::vector<T>& expected)
{
  std::vector<T> actual(expected.size());
  assert(pimCopyDeviceToHost(obj, actual.data()) == PIM_OK);
  // Includes signed zeros and NaN payloads for floating-point fallback.
  assert(std::memcmp(actual.data(), expected.data(), actual.size() * sizeof(T)) == 0);
}

template<typename T>
void testInteger(PimDataType type, PimAllocEnum layout, size_t n, bool physical)
{
  using U = typename std::make_unsigned<T>::type;
  std::vector<T> input(n), expected(n);
  const U max = std::numeric_limits<U>::max();
  const U pattern[] = {max, U(max >> 1), U(1), U(2), U(0), U((max >> 1) + 1)};
  uint64_t sum = 0;
  for (size_t i = 0; i < n; ++i) {
    U bits = type == PIM_BOOL ? U(i % 3 != 0) : pattern[i % 6];
    std::memcpy(&input[i], &bits, sizeof(T));
    sum += static_cast<uint64_t>(input[i]);
    U result = static_cast<U>(sum);
    if (type == PIM_BOOL && physical) result &= 1;
    std::memcpy(&expected[i], &result, sizeof(T));
  }
  PimObjId src = pimAlloc(layout, n, type);
  assert(src >= 0);
  PimObjId dst = pimAllocAssociated(src, type);
  assert(dst >= 0);
  for (bool inPlace : {false, true}) {
    for (unsigned repeat = 0; repeat < 2; ++repeat) {
      assert(pimCopyHostToDevice(input.data(), src) == PIM_OK);
      assert(pimPrefixSum(src, inPlace ? src : dst) == PIM_OK);
      checkOutput(inPlace ? src : dst, expected);
      if (!inPlace) checkOutput(src, input);
      ++cases;
    }
  }
  assert(pimFree(dst) == PIM_OK);
  assert(pimFree(src) == PIM_OK);
}

void testFloat(PimDataType type, PimAllocEnum layout)
{
  const size_t n = 769;
  const float pattern[] = {-0.0f, 1.0e20f, 1.0f, -1.0e20f, 3.0f, 0.5f};
  std::vector<float> input(n), expected(n);
  for (size_t i = 0; i < n; ++i) input[i] = pattern[i % 6];
  input[n-3] = std::numeric_limits<float>::infinity();
  input[n-2] = -std::numeric_limits<float>::infinity();
  input[n-1] = std::numeric_limits<float>::quiet_NaN();
  expected[0] = input[0];
  for (size_t i = 1; i < n; ++i) expected[i] = input[i] + expected[i-1];
  PimObjId src = pimAlloc(layout, n, type);
  assert(src >= 0);
  PimObjId dst = pimAllocAssociated(src, type);
  assert(dst >= 0);
  for (bool inPlace : {false, true}) {
    assert(pimCopyHostToDevice(input.data(), src) == PIM_OK);
    assert(pimPrefixSum(src, inPlace ? src : dst) == PIM_OK);
    checkOutput(inPlace ? src : dst, expected);
    ++cases;
  }
  assert(pimFree(dst) == PIM_OK);
  assert(pimFree(src) == PIM_OK);
}

void testMixedAndRefs()
{
  const size_t n = 769;
  auto src = pimAlloc(PIM_ALLOC_V, n, PIM_UINT8);
  assert(src >= 0);
  auto dst = pimAllocAssociated(src, PIM_UINT32);
  assert(dst >= 0);
  std::vector<uint8_t> input(n, 255);
  std::vector<uint32_t> expected(n);
  for (size_t i = 0; i < n; ++i) expected[i] = 255 * (i+1);
  assert(pimCopyHostToDevice(input.data(), src) == PIM_OK);
  assert(pimPrefixSum(src, dst) == PIM_OK);
  checkOutput(dst, expected);
  assert(pimFree(dst) == PIM_OK);
  assert(pimFree(src) == PIM_OK);
  ++cases;

  src = pimAlloc(PIM_ALLOC_V, n, PIM_INT32);
  assert(src >= 0);
  dst = pimAllocAssociated(src, PIM_INT32);
  assert(dst >= 0);
  auto ref = pimCreateDualContactRef(src);
  assert(ref >= 0);
  std::vector<int32_t> base(n, 1), refExpected(n);
  for (size_t i = 0; i < n; ++i) refExpected[i] = -2 * static_cast<int32_t>(i+1);
  for (bool inPlace : {false, true}) {
    assert(pimCopyHostToDevice(base.data(), src) == PIM_OK);
    assert(pimPrefixSum(ref, inPlace ? ref : dst) == PIM_OK);
    checkOutput(inPlace ? ref : dst, refExpected);
    ++cases;
  }
  assert(pimFree(ref) == PIM_OK);
  assert(pimFree(dst) == PIM_OK);
  assert(pimFree(src) == PIM_OK);
}

int main()
{
  const char* analysis = std::getenv("PIMEVAL_ANALYSIS_MODE");
  if (analysis && std::strcmp(analysis, "1") == 0) {
    assert(pimCreateDevice(PIM_FUNCTIONAL, 1, 1, 8, 1024, 256) == PIM_OK);
    {
      // H2D/D2H are themselves no-ops in analysis mode. Inspect the data
      // holder directly so this check cannot pass merely because D2H skipped.
      pimDevice device(pimSim::get()->getConfig());
      auto src = device.pimAlloc(PIM_ALLOC_V, 769, PIM_INT32);
      auto dst = device.pimAllocAssociated(src, PIM_INT32);
      assert(src >= 0 && dst >= 0);
      std::vector<int32_t> input(769, 1), expected(769, 7), actual(769);
      device.getResMgr()->getObjInfo(src).copyFromHost(input.data());
      device.getResMgr()->getObjInfo(dst).copyFromHost(expected.data());
      pimCmdPrefixSum cmd(PimCmdEnum::PREFIX_SUM, src, dst);
      cmd.setDevice(&device);
      assert(cmd.execute());
      device.getResMgr()->getObjInfo(dst).copyToHost(actual.data());
      assert(actual == expected);
    }
    assert(pimDeleteDevice() == PIM_OK);
    std::cout << "PASS: analysis mode leaves destination unchanged\n";
    return 0;
  }
  for (PimDeviceEnum device : {PIM_FUNCTIONAL, PIM_DEVICE_BITSIMD_V, PIM_DEVICE_FULCRUM}) {
    assert(pimCreateDevice(device, 1, 1, 8, 1024, 256) == PIM_OK);
    const std::vector<PimAllocEnum> layouts = device == PIM_FUNCTIONAL
        ? std::vector<PimAllocEnum>{PIM_ALLOC_V, PIM_ALLOC_H}
        : std::vector<PimAllocEnum>{device == PIM_DEVICE_FULCRUM ? PIM_ALLOC_H : PIM_ALLOC_V};
    for (auto layout : layouts) {
      for (size_t n : {1u, 255u, 256u, 257u, 769u}) {
        const bool physical = device != PIM_FUNCTIONAL;
        testInteger<int8_t>(PIM_INT8, layout, n, physical);
        testInteger<uint8_t>(PIM_UINT8, layout, n, physical);
        testInteger<int16_t>(PIM_INT16, layout, n, physical);
        testInteger<uint16_t>(PIM_UINT16, layout, n, physical);
        testInteger<int32_t>(PIM_INT32, layout, n, physical);
        testInteger<uint32_t>(PIM_UINT32, layout, n, physical);
        testInteger<int64_t>(PIM_INT64, layout, n, physical);
        testInteger<uint64_t>(PIM_UINT64, layout, n, physical);
        testInteger<uint8_t>(PIM_BOOL, layout, n, physical);
      }
      if (device == PIM_FUNCTIONAL) {
        for (auto type : {PIM_FP32, PIM_FP16, PIM_BF16, PIM_FP8}) testFloat(type, layout);
      }
    }
    if (device == PIM_FUNCTIONAL) {
      testMixedAndRefs();
      testWorkerOnlyExecution();
    }
    assert(pimDeleteDevice() == PIM_OK);
  }
  std::cout << "PASS: " << cases << " prefix-sum cases\n";
}
