// File: pimCmd.cpp
// PIMeval Simulator - PIM Commands
// Copyright (c) 2024 University of Virginia
// This file is licensed under the MIT License.
// See the LICENSE file in the root of this repository for more details.

#include "pimCmd.h"          // for pimCmd
#include "pimSim.h"          // for pimSim
#include "pimSimConfig.h"    // for pimSimConfig
#include "pimDevice.h"       // for pimDevice
#include "pimCore.h"         // for pimCore
#include "pimResMgr.h"       // for pimResMgr
#include "libpimeval.h"      // for PimObjId
#include <cstdio>
#include <cmath>
#include <unordered_map>
#include <unordered_set>
#include <climits>
#include <cinttypes>         // for PRIu64, PRIx64
#include <chrono>
#include <cstdlib>
#include <cstring>

//! @brief  Get PIM command name from command type enum
std::string
pimCmd::getName(PimCmdEnum cmdType, const std::string& suffix)
{
  static const std::unordered_map<PimCmdEnum, std::string> cmdNames = {
    { PimCmdEnum::NOOP, "noop" },
    { PimCmdEnum::COPY_H2D, "copy_h2d" },
    { PimCmdEnum::COPY_D2H, "copy_d2h" },
    { PimCmdEnum::COPY_D2D, "copy_d2d" },
    { PimCmdEnum::COPY_O2O, "copy_o2o" },
    { PimCmdEnum::ABS, "abs" },
    { PimCmdEnum::POPCOUNT, "popcount" },
    { PimCmdEnum::SHIFT_BITS_R, "shift_bits_r" },
    { PimCmdEnum::SHIFT_BITS_L, "shift_bits_l" },
    { PimCmdEnum::BROADCAST, "broadcast" },
    { PimCmdEnum::ADD, "add" },
    { PimCmdEnum::SUB, "sub" },
    { PimCmdEnum::MUL, "mul" },
    { PimCmdEnum::SCALED_ADD, "scaled_add" },
    { PimCmdEnum::DIV, "div" },
    { PimCmdEnum::NOT, "not" },
    { PimCmdEnum::AND, "and" },
    { PimCmdEnum::OR, "or" },
    { PimCmdEnum::XOR, "xor" },
    { PimCmdEnum::XNOR, "xnor" },
    { PimCmdEnum::GT, "gt" },
    { PimCmdEnum::LT, "lt" },
    { PimCmdEnum::EQ, "eq" },
    { PimCmdEnum::NE, "ne" },
    { PimCmdEnum::MIN, "min" },
    { PimCmdEnum::MAX, "max" },
    { PimCmdEnum::ADD_SCALAR, "add_scalar" },
    { PimCmdEnum::SUB_SCALAR, "sub_scalar" },
    { PimCmdEnum::MUL_SCALAR, "mul_scalar" },
    { PimCmdEnum::DIV_SCALAR, "div_scalar" },
    { PimCmdEnum::AND_SCALAR, "and_scalar" },
    { PimCmdEnum::OR_SCALAR, "or_scalar" },
    { PimCmdEnum::XOR_SCALAR, "xor_scalar" },
    { PimCmdEnum::XNOR_SCALAR, "xnor_scalar" },
    { PimCmdEnum::GT_SCALAR, "gt_scalar" },
    { PimCmdEnum::LT_SCALAR, "lt_scalar" },
    { PimCmdEnum::EQ_SCALAR, "eq_scalar" },
    { PimCmdEnum::NE_SCALAR, "ne_scalar" },
    { PimCmdEnum::MIN_SCALAR, "min_scalar" },
    { PimCmdEnum::MAX_SCALAR, "max_scalar" },
    { PimCmdEnum::CONVERT_TYPE, "convert_type" },
    { PimCmdEnum::BIT_SLICE_EXTRACT, "bit_slice_extract" },
    { PimCmdEnum::BIT_SLICE_INSERT, "bit_slice_insert" },
    { PimCmdEnum::COND_COPY, "cond_copy" },
    { PimCmdEnum::COND_BROADCAST, "cond_broadcast" },
    { PimCmdEnum::COND_SELECT, "cond_select" },
    { PimCmdEnum::COND_SELECT_SCALAR, "cond_select_scalar" },
    { PimCmdEnum::AES_SBOX, "aes_sbox" },
    { PimCmdEnum::AES_INVERSE_SBOX, "aes_inverse_sbox" },
    { PimCmdEnum::PREFIX_SUM, "prefix_sum"},
    { PimCmdEnum::REDSUM, "redsum" },
    { PimCmdEnum::REDSUM_RANGE, "redsum_range" },
    { PimCmdEnum::REDMIN, "redmin" },
    { PimCmdEnum::REDMIN_RANGE, "redmin_range" },
    { PimCmdEnum::REDMAX, "redmax" },
    { PimCmdEnum::REDMAX_RANGE, "redmax_range" },
    { PimCmdEnum::MAC, "mac" },
    { PimCmdEnum::ROTATE_ELEM_R, "rotate_elem_r" },
    { PimCmdEnum::ROTATE_ELEM_L, "rotate_elem_l" },
    { PimCmdEnum::SHIFT_ELEM_R, "shift_elem_r" },
    { PimCmdEnum::SHIFT_ELEM_L, "shift_elem_l" },
    { PimCmdEnum::ROW_R, "row_r" },
    { PimCmdEnum::ROW_W, "row_w" },
    { PimCmdEnum::RREG_MOV, "rreg.mov" },
    { PimCmdEnum::RREG_SET, "rreg.set" },
    { PimCmdEnum::RREG_NOT, "rreg.not" },
    { PimCmdEnum::RREG_AND, "rreg.and" },
    { PimCmdEnum::RREG_OR, "rreg.or" },
    { PimCmdEnum::RREG_NAND, "rreg.nand" },
    { PimCmdEnum::RREG_NOR, "rreg.nor" },
    { PimCmdEnum::RREG_XOR, "rreg.xor" },
    { PimCmdEnum::RREG_XNOR, "rreg.xnor" },
    { PimCmdEnum::RREG_MAJ, "rreg.maj" },
    { PimCmdEnum::RREG_SEL, "rreg.sel" },
    { PimCmdEnum::RREG_ROTATE_R, "rreg.rotate_r" },
    { PimCmdEnum::RREG_ROTATE_L, "rreg.rotate_l" },
    { PimCmdEnum::ROW_AP, "row_ap" },
    { PimCmdEnum::ROW_AAP, "row_aap" },
  };
  auto it = cmdNames.find(cmdType);
  return it != cmdNames.end() ? it->second + suffix : "unknown";
}

//! @brief  pimCmd constructor
pimCmd::pimCmd(PimCmdEnum cmdType)
  : m_cmdType(cmdType)
{
  m_debugCmds = pimSim::get()->isDebug(pimSimConfig::DEBUG_CMDS);
}

//! @brief  Check if an obj ID is valid
bool
pimCmd::isValidObjId(pimResMgr* resMgr, PimObjId objId) const
{
  if (!resMgr->isValidObjId(objId)) {
    std::printf("PIM-Error: Invalid object id %d\n", objId);
    return false;
  }
  return true;
}

//! @brief  Check if two objects are associated
bool
pimCmd::isAssociated(const pimObjInfo& obj1, const pimObjInfo& obj2) const
{
  if (obj1.getAssocObjId() != obj2.getAssocObjId()) {
    std::printf("PIM-Error: Object id %d and %d are not associated\n", obj1.getObjId(), obj2.getObjId());
    return false;
  }
  return true;
}

//! @brief  Check if two objects have compatible type.
bool
pimCmd::isCompatibleType(const pimObjInfo& obj1, const pimObjInfo& obj2) const
{
  // TODO: Type conversion eg. 32-bit and 64-bit should be compatible
  if (obj1.getDataType() != obj2.getDataType()) {
    std::printf("PIM-Error: Type mismatch between object %d and %d\n", obj1.getObjId(), obj2.getObjId());
    return false;
  }
  return true;
}

//! @brief  Check if src type can be converted to dest type.
bool
pimCmd::isConvertibleType(const pimObjInfo& src, const pimObjInfo& dest) const
{
  // TODO: Type conversion
  if (src.getDataType() != dest.getDataType()) {
    std::printf("PIM-Error: Cannot convert from %s to %s\n",
        pimUtils::pimDataTypeEnumToStr(src.getDataType()).c_str(),
        pimUtils::pimDataTypeEnumToStr(dest.getDataType()).c_str());
    return false;
  }
  return true;
}

// ---------------------------------------------------------------------------
// Dispatch decision for pimCmd::computeAllRegions (Deney 5)
//
// A command is "long" when its single-thread work is worth more than waking
// workers costs (PIMEVAL_PAR_MIN_US, default 60 us). Two ways to decide:
//
//  PIMEVAL_DISPATCH=probe (default): the caller starts on the regions, times
//    them and extrapolates. Stateless: every command is decided from scratch.
//
//  PIMEVAL_DISPATCH=gshare: a branch-predictor style decision from history.
//    The command signature (command type, number of regions) plays the role
//    of the PC. A pattern history table of 2-bit saturating counters, indexed
//    by signature XOR global outcome history (gshare), predicts long/short.
//    A tagged BTB-like table remembers the cost per region of each signature
//    ("the target"): it says how many workers a long command can feed. A
//    signature that is not in the BTB yet is decided by the probe.
//
//  PIMEVAL_DISPATCH=hybrid: the probe stays the default decision and the
//    table only short-cuts it where it is sure. Each signature has one 2-bit
//    counter (no global history). After consecutive clear-cut short outcomes
//    the command is run on the caller without any timing; after consecutive
//    clear-cut long outcomes it is dispatched from region 0. Anything else,
//    and one in SAMPLE_PERIOD of the sure-short ones, goes through the probe,
//    so a long command is never run serially on the strength of a guess.
//
// The outcome that trains the tables is measured, not assumed: the time the
// caller spent on regions plus the summed busy time of the workers.
// With PIMEVAL_DISPATCH_STATS=1 every command is measured and a summary line
// goes to stderr at exit: how often the acted decision, a history-less 2-bit
// (bimodal) predictor and the gshare predictor disagreed with the outcome.
// All state is touched by the API-calling thread only, so there is no lock.
// ---------------------------------------------------------------------------
namespace {

double
envMicroseconds(const char* name, double defaultUs)
{
  const char* val = std::getenv(name);
  if (val == nullptr || *val == 0) {
    return defaultUs;
  }
  char* endPtr = nullptr;
  double us = std::strtod(val, &endPtr);
  return (endPtr == val || us < 0.0) ? defaultUs : us;
}

class dispatchPredictor
{
public:
  enum class Mode { PROBE, GSHARE, HYBRID };
  static constexpr unsigned PHT_BITS = 12;      // 4096 two-bit counters
  static constexpr unsigned BTB_BITS = 8;       // 256 tagged entries
  static constexpr unsigned HIST_BITS = 8;      // global outcome history
  static constexpr unsigned SAMPLE_PERIOD = 64; // re-measure confident entries

  struct btbEntry {
    uint32_t tag = 0;
    float nsPerRegion = 0.0f;
    uint32_t sinceSample = 0;
    uint8_t ctr = 1; // hybrid: 0 = surely short, 3 = surely long, 1/2 = ask the probe
    bool valid = false;
  };

  static dispatchPredictor& get() { static dispatchPredictor instance; return instance; }

  static uint32_t signature(uint32_t cmdType, uint32_t numRegions) {
    uint32_t sig = cmdType * 0x9E3779B1u ^ numRegions * 0x85EBCA6Bu;
    return sig ^ (sig >> 15);
  }
  uint8_t& gshareCounter(uint32_t sig) { return m_gshare[(sig ^ (m_history << (PHT_BITS - HIST_BITS))) & (PHT_SIZE - 1)]; }
  uint8_t& bimodalCounter(uint32_t sig) { return m_bimodal[sig & (PHT_SIZE - 1)]; }
  btbEntry& btb(uint32_t sig) { return m_btb[(sig >> 7) & (BTB_SIZE - 1)]; }
  void shiftHistory(bool outcome) { m_history = ((m_history << 1) | (outcome ? 1u : 0u)) & ((1u << HIST_BITS) - 1); }

  //! Train with the measured single-thread-equivalent work of one command
  void update(uint32_t sig, btbEntry& entry, uint8_t& gshareCtr, uint8_t& bimodalCtr,
              bool gsharePred, bool bimodalPred, bool wentParallel, double workNs, unsigned numRegions) {
    const bool isLong = workNs >= parMinNs;
    // Close to the threshold either choice is fine; count clear-cut misses apart
    const bool clearCut = workNs < 0.5 * parMinNs || workNs > 2.0 * parMinNs;
    ++numMeasured;
    numLong += isLong;
    if (wentParallel != isLong) { ++actedWrong; actedWrongClear += clearCut; }
    if (gsharePred != isLong) { ++gshareWrong; gshareWrongClear += clearCut; }
    if (bimodalPred != isLong) { ++bimodalWrong; bimodalWrongClear += clearCut; }
    if (isLong) {
      if (gshareCtr < 3) ++gshareCtr;
      if (bimodalCtr < 3) ++bimodalCtr;
    } else {
      if (gshareCtr > 0) --gshareCtr;
      if (bimodalCtr > 0) --bimodalCtr;
    }
    shiftHistory(isLong);
    const float sample = static_cast<float>(workNs / numRegions);
    const bool clearShort = workNs < 0.5 * parMinNs;
    const bool clearLong = workNs > 2.0 * parMinNs;
    if (!entry.valid || entry.tag != sig) {
      entry.tag = sig;
      entry.valid = true;
      entry.nsPerRegion = sample;
      entry.ctr = isLong ? 2 : 1; // one more clear-cut outcome the same way saturates it
    } else {
      entry.nsPerRegion += 0.25f * (sample - entry.nsPerRegion);
      if (clearShort) {
        if (entry.ctr > 0) --entry.ctr;
      } else if (clearLong) {
        if (entry.ctr < 3) ++entry.ctr;
      } else {
        entry.ctr = entry.ctr <= 1 ? 1 : 2; // near the threshold: not sure any more
      }
    }
    entry.sinceSample = 0;
  }

  Mode mode = Mode::PROBE;
  bool stats = false;
  double parMinNs = 60e3;  // remaining work below this is finished on the caller
  double grainNs = 20e3;   // each woken worker should get at least this much work
  uint64_t numCmds = 0, numMeasured = 0, numLong = 0, numCold = 0;
  uint64_t actedWrong = 0, actedWrongClear = 0;
  uint64_t gshareWrong = 0, gshareWrongClear = 0;
  uint64_t bimodalWrong = 0, bimodalWrongClear = 0;

private:
  static constexpr unsigned PHT_SIZE = 1u << PHT_BITS;
  static constexpr unsigned BTB_SIZE = 1u << BTB_BITS;

  dispatchPredictor() {
    parMinNs = envMicroseconds("PIMEVAL_PAR_MIN_US", 60.0) * 1e3;
    grainNs = envMicroseconds("PIMEVAL_PAR_GRAIN_US", 20.0) * 1e3;
    const char* modeStr = std::getenv("PIMEVAL_DISPATCH");
    if (modeStr != nullptr && std::strcmp(modeStr, "gshare") == 0) {
      mode = Mode::GSHARE;
    } else if (modeStr != nullptr && std::strcmp(modeStr, "hybrid") == 0) {
      mode = Mode::HYBRID;
    }
    const char* statsStr = std::getenv("PIMEVAL_DISPATCH_STATS");
    stats = statsStr != nullptr && *statsStr != 0 && *statsStr != '0';
    std::memset(m_gshare, 1, sizeof(m_gshare));   // weakly short
    std::memset(m_bimodal, 1, sizeof(m_bimodal));
  }
  ~dispatchPredictor() {
    if (stats) {
      std::fprintf(stderr, "PIM-Dispatch: mode=%s cmds=%" PRIu64 " measured=%" PRIu64 " long=%" PRIu64 " cold=%" PRIu64
          " acted_wrong=%" PRIu64 " acted_wrong_clear=%" PRIu64 " bimodal_wrong=%" PRIu64 " bimodal_wrong_clear=%" PRIu64
          " gshare_wrong=%" PRIu64 " gshare_wrong_clear=%" PRIu64 "\n",
          mode == Mode::GSHARE ? "gshare" : mode == Mode::HYBRID ? "hybrid" : "probe", numCmds, numMeasured, numLong, numCold,
          actedWrong, actedWrongClear, bimodalWrong, bimodalWrongClear, gshareWrong, gshareWrongClear);
    }
  }

  uint8_t m_gshare[PHT_SIZE];
  uint8_t m_bimodal[PHT_SIZE];
  btbEntry m_btb[BTB_SIZE];
  uint32_t m_history = 0;
};

} // namespace

//! @brief  Process all regions in MT used by derived classes
//! Short commands are finished on the calling thread without waking anyone;
//! long ones are handed to as many pool workers as the work can feed. How a
//! command is classified is described above dispatchPredictor.
bool
pimCmd::computeAllRegions(unsigned numRegions)
{
  // skip PIM computation in analysis mode
  if (pimSim::get()->isAnalysisMode()) {
    return true;
  }
  pimUtils::threadPool* pool = pimSim::get()->getThreadPool();
  if (pimSim::get()->getNumThreads() <= 1 || pool == nullptr || pool->getNumWorkers() == 0 || numRegions == 0) { // single thread
    for (unsigned i = 0; i < numRegions; ++i) {
      computeRegion(i);
    }
    return true;
  }

  using clock = std::chrono::steady_clock;
  auto elapsedNsSince = [](clock::time_point begin) {
    return std::chrono::duration<double, std::nano>(clock::now() - begin).count();
  };
  auto regionFn = [](void* ctx, unsigned idx) { static_cast<pimCmd*>(ctx)->computeRegion(idx); };

  const unsigned poolWorkers = static_cast<unsigned>(pool->getNumWorkers());
  if (m_coarseTasks) {
    // A few large tasks: one on the caller would leave the workers idle for
    // a whole task, so give them all to the pool (one task per claim).
    if (numRegions == 1) {
      computeRegion(0);
    } else {
      pool->parallelFor(0, numRegions, poolWorkers, 1, regionFn, this);
    }
    return true;
  }

  dispatchPredictor& pred = dispatchPredictor::get();
  auto workersFor = [&](double workNs) {
    unsigned numWorkers = static_cast<unsigned>(std::min<double>(workNs / pred.grainNs, static_cast<double>(poolWorkers)));
    return std::max(numWorkers, 2u);
  };

  const uint32_t sig = dispatchPredictor::signature(static_cast<uint32_t>(m_cmdType), numRegions);
  uint8_t& gshareCtr = pred.gshareCounter(sig);
  uint8_t& bimodalCtr = pred.bimodalCounter(sig);
  dispatchPredictor::btbEntry& entry = pred.btb(sig);
  const bool hit = entry.valid && entry.tag == sig;
  const bool gsharePred = gshareCtr >= 2;
  const bool bimodalPred = bimodalCtr >= 2;

  double workNs = -1.0; // measured single-thread-equivalent work; negative = not measured
  bool wentParallel = false;

  // Hybrid: take the table's word only where its counter is saturated
  bool hybridShort = false;
  bool hybridLong = false;
  if (pred.mode == dispatchPredictor::Mode::HYBRID && hit) {
    if (entry.ctr == 0 && ++entry.sinceSample < dispatchPredictor::SAMPLE_PERIOD) {
      hybridShort = true; // every SAMPLE_PERIOD-th one falls through to the probe instead
    } else if (entry.ctr == 3) {
      hybridLong = true;
    }
  }

  if (hybridShort) {
    clock::time_point timeBegin;
    if (pred.stats) {
      timeBegin = clock::now();
    }
    for (unsigned i = 0; i < numRegions; ++i) {
      computeRegion(i);
    }
    if (pred.stats) {
      workNs = elapsedNsSince(timeBegin);
    }
  } else if (hybridLong) {
    // Worker timing is two clock reads per worker, negligible on a long
    // command, so these always train the table.
    unsigned numWorkers = workersFor(static_cast<double>(entry.nsPerRegion) * numRegions);
    unsigned chunk = std::max(1u, numRegions / (numWorkers * 4));
    uint64_t busyNs = 0;
    pool->parallelFor(0, numRegions, numWorkers, chunk, regionFn, this, &busyNs);
    workNs = static_cast<double>(busyNs);
    wentParallel = true;
  } else if (pred.mode == dispatchPredictor::Mode::GSHARE && hit) {
    // Decide from history. A saturated counter is trusted without measuring,
    // except for one command in SAMPLE_PERIOD that keeps the tables honest.
    const bool confident = gshareCtr == 0 || gshareCtr == 3;
    bool measure = pred.stats || !confident;
    if (!measure && ++entry.sinceSample >= dispatchPredictor::SAMPLE_PERIOD) {
      measure = true;
    }
    if (!gsharePred) {
      clock::time_point timeBegin;
      if (measure) {
        timeBegin = clock::now();
      }
      for (unsigned i = 0; i < numRegions; ++i) {
        computeRegion(i);
      }
      if (measure) {
        workNs = elapsedNsSince(timeBegin);
      }
    } else {
      unsigned numWorkers = workersFor(static_cast<double>(entry.nsPerRegion) * numRegions);
      unsigned chunk = std::max(1u, numRegions / (numWorkers * 4));
      uint64_t busyNs = 0;
      pool->parallelFor(0, numRegions, numWorkers, chunk, regionFn, this, measure ? &busyNs : nullptr);
      if (measure) {
        workNs = static_cast<double>(busyNs);
      }
      wentParallel = true;
    }
  } else {
    // Probe: start on the caller, time it, extrapolate
    static const double trustNs = 1000.0; // a rate from less elapsed time is not trusted
    const bool wantTotal = pred.stats || pred.mode != dispatchPredictor::Mode::PROBE;
    if (!hit) {
      ++pred.numCold;
    }
    const clock::time_point timeBegin = clock::now();
    unsigned done = 0;
    unsigned batch = 1;
    while (done < numRegions) {
      unsigned stop = done + std::min(batch, numRegions - done);
      for (; done < stop; ++done) {
        computeRegion(done);
      }
      if (done == numRegions) {
        break;
      }
      double elapsedNs = elapsedNsSince(timeBegin);
      if (elapsedNs < trustNs) { // too short to measure: quadruple what has been done
        // Grow from what was measured instead of jumping ahead: regions are not
        // always uniform (e.g. the first prefix-sum block has no offset to add).
        batch = done * 3;
        continue;
      }
      unsigned remaining = numRegions - done;
      double remainingNs = elapsedNs / done * remaining;
      if (remainingNs < pred.parMinNs) { // not worth waking anyone
        batch = remaining;
        continue;
      }
      unsigned numWorkers = workersFor(remainingNs);
      unsigned chunk = std::max(1u, remaining / (numWorkers * 4));
      uint64_t busyNs = 0;
      pool->parallelFor(done, numRegions, numWorkers, chunk, regionFn, this, wantTotal ? &busyNs : nullptr);
      if (wantTotal) {
        workNs = elapsedNs + static_cast<double>(busyNs);
      }
      wentParallel = true;
      break;
    }
    if (wantTotal && !wentParallel) {
      workNs = elapsedNsSince(timeBegin);
    }
  }

  ++pred.numCmds;
  if (workNs >= 0.0) {
    pred.update(sig, entry, gshareCtr, bimodalCtr, gsharePred, bimodalPred, wentParallel, workNs, numRegions);
  } else if (pred.mode == dispatchPredictor::Mode::GSHARE) {
    pred.shiftHistory(wentParallel); // not measured: the prediction stands in for the outcome
  }
  return true;
}


//! @brief  PIM Data Copy
bool
pimCmdCopy::execute()
{
  if (!sanityCheck()) {
    return false;
  }

  // for non-functional simulation, sync src data from simulated memory
  if (pimSim::get()->getDeviceType() != PIM_FUNCTIONAL) {
    if (m_cmdType == PimCmdEnum::COPY_D2H || m_cmdType == PimCmdEnum::COPY_D2D) {
      pimObjInfo &objSrc = m_device->getResMgr()->getObjInfo(m_src);
      objSrc.syncFromSimulatedMem();
    }
  }

  if (!pimSim::get()->isAnalysisMode()) {
    if (m_cmdType == PimCmdEnum::COPY_H2D) {
      pimObjInfo &objDest = m_device->getResMgr()->getObjInfo(m_dest);
      objDest.copyFromHost(m_ptr, m_idxBegin, m_idxEnd);
    } else if (m_cmdType == PimCmdEnum::COPY_D2H) {
      const pimObjInfo &objSrc = m_device->getResMgr()->getObjInfo(m_src);
      objSrc.copyToHost(m_ptr, m_idxBegin, m_idxEnd);
    } else if (m_cmdType == PimCmdEnum::COPY_D2D) {
      const pimObjInfo &objSrc = m_device->getResMgr()->getObjInfo(m_src);
      pimObjInfo &objDest = m_device->getResMgr()->getObjInfo(m_dest);
      objSrc.copyToObj(objDest, m_idxBegin, m_idxEnd);
    } else {
      assert(0);
    }
  }

  // for non-functional simulation, sync dest data to simulated memory
  if (pimSim::get()->getDeviceType() != PIM_FUNCTIONAL) {
    if (m_cmdType == PimCmdEnum::COPY_H2D || m_cmdType == PimCmdEnum::COPY_D2D) {
      const pimObjInfo &objDest = m_device->getResMgr()->getObjInfo(m_dest);
      objDest.syncToSimulatedMem();
    }
  }

  updateStats();
  return true;
}

//! @brief  PIM Data Copy - sanity check
bool
pimCmdCopy::sanityCheck() const
{
  pimResMgr* resMgr = m_device->getResMgr();
  uint64_t numElements = 0;
  switch (m_cmdType) {
  case PimCmdEnum::COPY_H2D:
  {
    if (!m_ptr) {
      std::printf("PIM-Error: Invalid null pointer as copy source\n");
      return false;
    }
    if (!resMgr->isValidObjId(m_dest)) {
      std::printf("PIM-Error: Invalid PIM object ID %d as copy destination\n", m_dest);
      return false;
    }
    const pimObjInfo &objDest = m_device->getResMgr()->getObjInfo(m_dest);
    numElements = objDest.getNumElements();
    break;
  }
  case PimCmdEnum::COPY_D2H:
  {
    if (!resMgr->isValidObjId(m_src)) {
      std::printf("PIM-Error: Invalid PIM object ID %d as copy source\n", m_src);
      return false;
    }
    if (!m_ptr) {
      std::printf("PIM-Error: Invalid null pointer as copy destination\n");
      return false;
    }
    const pimObjInfo &objSrc = m_device->getResMgr()->getObjInfo(m_src);
    numElements = objSrc.getNumElements();
    break;
  }
  case PimCmdEnum::COPY_D2D:
  {
    if (!resMgr->isValidObjId(m_src)) {
      std::printf("PIM-Error: Invalid PIM object ID %d as copy source\n", m_src);
      return false;
    }
    if (!resMgr->isValidObjId(m_dest)) {
      std::printf("PIM-Error: Invalid PIM object ID %d as copy destination\n", m_dest);
      return false;
    }
    const pimObjInfo &objSrc = resMgr->getObjInfo(m_src);
    const pimObjInfo &objDest = resMgr->getObjInfo(m_dest);
    if (!isAssociated(objSrc, objDest)) {
      std::printf("PIM-Error: PIM object IDs %d and %d are not associated for device-to-device copying\n", m_src, m_dest);
      return false;
    }
    numElements = objSrc.getNumElements();
    break;
  }
  default:
    assert(0);
  }
  if (!m_copyFullRange) {
    if (m_idxBegin > numElements) {
      std::printf("PIM-Error: The beginning of the copy range for PIM object ID %d is greater than the number of elements\n", m_dest);
      return false;
    }
    if (m_idxEnd > numElements) {
      std::printf("PIM-Error: The end of the copy range for PIM object ID %d is greater than the number of elements\n", m_dest);
      return false;
    }
    if (m_idxEnd < m_idxBegin) {
      std::printf("PIM-Error: The end of the copy range for PIM object ID %d is less than its beginning\n", m_dest);
      return false;
    }
  }

  return true;
}

//! @brief  PIM Data Copy - update stats
bool
pimCmdCopy::updateStats() const
{
   if (m_cmdType == PimCmdEnum::COPY_H2D) {
    const pimObjInfo &objDest = m_device->getResMgr()->getObjInfo(m_dest);
    uint64_t numElements = objDest.getNumElements();
    if (!m_copyFullRange) {
      numElements = m_idxEnd - m_idxBegin;
    }
    unsigned bitsPerElement = objDest.getBitsPerElement(PimBitWidth::ACTUAL);
    pimeval::perfEnergy mPerfEnergy = pimSim::get()->getPerfEnergyModel()->getPerfEnergyForBytesTransfer(m_cmdType, numElements * bitsPerElement / 8);
    pimSim::get()->getStatsMgr()->recordCopyMainToDevice(numElements * bitsPerElement, mPerfEnergy);

    if (m_debugCmds) {
      std::printf("PIM-Cmd: Copied %" PRIu64 " elements of %u bits from host to PIM obj %d\n",
                  numElements, bitsPerElement, m_dest);
    }
  } else if (m_cmdType == PimCmdEnum::COPY_D2H) {
    const pimObjInfo &objSrc = m_device->getResMgr()->getObjInfo(m_src);
    uint64_t numElements = objSrc.getNumElements();
    if (!m_copyFullRange) {
      numElements = m_idxEnd - m_idxBegin;
    }
    unsigned bitsPerElement = objSrc.getBitsPerElement(PimBitWidth::ACTUAL);
    pimeval::perfEnergy mPerfEnergy = pimSim::get()->getPerfEnergyModel()->getPerfEnergyForBytesTransfer(m_cmdType, numElements * bitsPerElement / 8);
    pimSim::get()->getStatsMgr()->recordCopyDeviceToMain(numElements * bitsPerElement, mPerfEnergy);

    if (m_debugCmds) {
      std::printf("PIM-Cmd: Copied %" PRIu64 " elements of %u bits from PIM obj %d to host\n",
                  numElements, bitsPerElement, m_src);
    }
  } else if (m_cmdType == PimCmdEnum::COPY_D2D) {
    const pimObjInfo &objSrc = m_device->getResMgr()->getObjInfo(m_src);
    uint64_t numElements = objSrc.getNumElements();
    if (!m_copyFullRange) {
      numElements = m_idxEnd - m_idxBegin;
    }
    unsigned bitsPerElement = objSrc.getBitsPerElement(PimBitWidth::ACTUAL);
    pimeval::perfEnergy mPerfEnergy = pimSim::get()->getPerfEnergyModel()->getPerfEnergyForBytesTransfer(m_cmdType, numElements * bitsPerElement / 8);
    pimSim::get()->getStatsMgr()->recordCopyDeviceToDevice(numElements * bitsPerElement, mPerfEnergy);

    if (m_debugCmds) {
      std::printf("PIM-Cmd: Copied %" PRIu64 " elements of %u bits from PIM obj %d to PIM obj %d\n",
                  numElements, bitsPerElement, m_src, m_dest);
    }
  } else {
    assert(0);
  }
  return true;
}


//! @brief  PIM CMD: Functional 1-operand
bool
pimCmdFunc1::execute()
{
  if (m_debugCmds) {
    std::printf("PIM-Cmd: %s (obj id %d -> %d)\n", getName().c_str(), m_src, m_dest);
  }

  if (!sanityCheck()) {
    return false;
  }

  if (pimSim::get()->getDeviceType() != PIM_FUNCTIONAL) {
    pimObjInfo &objSrc = m_device->getResMgr()->getObjInfo(m_src);
    objSrc.syncFromSimulatedMem();
    if (m_cmdType == PimCmdEnum::BIT_SLICE_INSERT) {  // require dest data to be synced
      pimObjInfo &objDest = m_device->getResMgr()->getObjInfo(m_dest);
      objDest.syncFromSimulatedMem();
    }
  }

  const pimObjInfo& objSrc = m_device->getResMgr()->getObjInfo(m_src);
  unsigned numRegions = objSrc.getRegions().size();
  computeAllRegions(numRegions);

  if (pimSim::get()->getDeviceType() != PIM_FUNCTIONAL) {
    const pimObjInfo &objDest = m_device->getResMgr()->getObjInfo(m_dest);
    objDest.syncToSimulatedMem();
  }

  updateStats();
  return true;
}

//! @brief  PIM CMD: Functional 1-operand - sanity check
bool
pimCmdFunc1::sanityCheck() const
{
  pimResMgr* resMgr = m_device->getResMgr();
  if (!isValidObjId(resMgr, m_src) || !isValidObjId(resMgr, m_dest)) {
    return false;
  }
  const pimObjInfo& objSrc = resMgr->getObjInfo(m_src);
  const pimObjInfo& objDest = resMgr->getObjInfo(m_dest);
  if (!isAssociated(objSrc, objDest)) {
    return false;
  }
  if (objSrc.getDataType() == PIM_BOOL) {
    switch (m_cmdType) {
      case PimCmdEnum::NOT:
      case PimCmdEnum::CONVERT_TYPE:
      case PimCmdEnum::BIT_SLICE_EXTRACT:
      case PimCmdEnum::BIT_SLICE_INSERT:
      case PimCmdEnum::COPY_O2O:
        break;
      default:
        std::printf("PIM-Error: PIM command %s does not support PIM_BOOL type\n", getName().c_str());
        return false;
    }
  }
  // Define command specific data type rules
  switch (m_cmdType) {
    case PimCmdEnum::CONVERT_TYPE:
      break;
    case PimCmdEnum::GT_SCALAR:
    case PimCmdEnum::LT_SCALAR:
    case PimCmdEnum::EQ_SCALAR:
    case PimCmdEnum::NE_SCALAR:
      if (objDest.getDataType() != PIM_BOOL) {
        std::printf("PIM-Error: PIM command %s destination operand must be PIM_BOOL type\n", getName().c_str());
        return false;
      }
      break;
    case PimCmdEnum::BIT_SLICE_EXTRACT: // src, destBool, bitIdx
      if (objDest.getDataType() != PIM_BOOL) {
        std::printf("PIM-Error: PIM command %s destination operand must be PIM_BOOL type\n", getName().c_str());
        return false;
      }
      if (m_scalarValue >= objSrc.getBitsPerElement(PimBitWidth::SIM)) {
        std::printf("PIM-Error: PIM command %s bit index %" PRIu64 " out of range of %s type\n", getName().c_str(),
                    m_scalarValue, pimUtils::pimDataTypeEnumToStr(objSrc.getDataType()).c_str());
        return false;
      }
      break;
    case PimCmdEnum::BIT_SLICE_INSERT: // srcBool, dest, bitIdx
      if (objSrc.getDataType() != PIM_BOOL) {
        std::printf("PIM-Error: PIM command %s source operand must be PIM_BOOL type\n", getName().c_str());
        return false;
      }
      if (m_scalarValue >= objDest.getBitsPerElement(PimBitWidth::SIM)) {
        std::printf("PIM-Error: PIM command %s bit index %" PRIu64 " out of range of %s type\n", getName().c_str(),
                    m_scalarValue, pimUtils::pimDataTypeEnumToStr(objDest.getDataType()).c_str());
        return false;
      }
      break;
    case PimCmdEnum::AES_SBOX:
    case PimCmdEnum::AES_INVERSE_SBOX:
      if (objSrc.getDataType() != PIM_UINT8) {
        return false;
      }
      if (objDest.getDataType() != PIM_UINT8) {
        return false;
      }
      if (m_lut.size() != 256) {
        return false;
      }
      break;
    default:
      if (objSrc.getDataType() != objDest.getDataType()) {
        std::printf("PIM-Error: PIM command %s does not support mixed data type\n", getName().c_str());
        return false;
      }
  }
  return true;
}

// Fast-path command and type lists for pimCmdFunc1::computeRegion below.
// Commands left out fall back to the general loop: DIV_SCALAR and
// SHIFT_BITS_* have width-dependent edge cases, POPCOUNT/AES_* do not
// vectorize, and CONVERT_TYPE/BIT_SLICE_*/GT/LT/EQ/NE all require a
// destination of a different type than the source (see sanityCheck).
#define PIM_FUNC1_FAST_OPS_INT(X) \
  X(COPY_O2O) X(ADD_SCALAR) X(SUB_SCALAR) X(MUL_SCALAR) \
  X(AND_SCALAR) X(OR_SCALAR) X(XOR_SCALAR) X(XNOR_SCALAR) \
  X(MIN_SCALAR) X(MAX_SCALAR) X(NOT) X(ABS)
#define PIM_FUNC1_FAST_OPS_FP(X) \
  X(COPY_O2O) X(ADD_SCALAR) X(SUB_SCALAR) X(MUL_SCALAR) \
  X(MIN_SCALAR) X(MAX_SCALAR) X(ABS)
#define PIM_FUNC1_FAST_TYPES_INT(X) \
  X(PIM_INT8, int8_t) X(PIM_INT16, int16_t) X(PIM_INT32, int32_t) X(PIM_INT64, int64_t) \
  X(PIM_UINT8, uint8_t) X(PIM_UINT16, uint16_t) X(PIM_UINT32, uint32_t) X(PIM_UINT64, uint64_t)

// Templated, branch-free per-element compute loops intended to auto-vectorize
// for the narrow fast-path cases handled in pimCmdFunc1::computeRegion below.
// Integer arithmetic is done in the unsigned counterpart of T: the general
// loop computes in 64 bits and truncates on store, which is the same modulo
// 2^N result, but computing it in unsigned avoids signed-overflow UB.
template<typename T, PimCmdEnum OP>
static void func1LoopInt(const T* src, T* dst, unsigned n, T scalar) {
  using U = std::make_unsigned_t<T>;
  // uint8/uint16 operands promote to signed int, so their product can exceed
  // INT_MAX (UB). Multiply in unsigned int instead, as func2LoopInt does; the
  // low sizeof(T)*8 bits that survive the store are unchanged.
  using UP = std::conditional_t<(sizeof(U) < sizeof(unsigned)), unsigned, U>;
  for (unsigned j = 0; j < n; ++j) {
    T operand = src[j];
    T result;
    if constexpr (OP == PimCmdEnum::COPY_O2O) result = operand;
    else if constexpr (OP == PimCmdEnum::ADD_SCALAR) result = static_cast<T>(static_cast<U>(operand) + static_cast<U>(scalar));
    else if constexpr (OP == PimCmdEnum::SUB_SCALAR) result = static_cast<T>(static_cast<U>(operand) - static_cast<U>(scalar));
    else if constexpr (OP == PimCmdEnum::MUL_SCALAR) result = static_cast<T>(static_cast<UP>(operand) * static_cast<UP>(scalar));
    else if constexpr (OP == PimCmdEnum::AND_SCALAR) result = static_cast<T>(static_cast<U>(operand) & static_cast<U>(scalar));
    else if constexpr (OP == PimCmdEnum::OR_SCALAR) result = static_cast<T>(static_cast<U>(operand) | static_cast<U>(scalar));
    else if constexpr (OP == PimCmdEnum::XOR_SCALAR) result = static_cast<T>(static_cast<U>(operand) ^ static_cast<U>(scalar));
    else if constexpr (OP == PimCmdEnum::XNOR_SCALAR) result = static_cast<T>(~(static_cast<U>(operand) ^ static_cast<U>(scalar)));
    else if constexpr (OP == PimCmdEnum::NOT) result = static_cast<T>(~static_cast<U>(operand));
    else if constexpr (OP == PimCmdEnum::MIN_SCALAR) result = std::min(operand, scalar);
    else if constexpr (OP == PimCmdEnum::MAX_SCALAR) result = std::max(operand, scalar);
    else if constexpr (OP == PimCmdEnum::ABS) {
      if constexpr (std::is_signed_v<T>) result = (operand < 0) ? static_cast<T>(U(0) - static_cast<U>(operand)) : operand;
      else result = operand;
    }
    dst[j] = result;
  }
}

template<PimCmdEnum OP>
static void func1LoopFP(const float* src, float* dst, unsigned n, float scalar) {
  for (unsigned j = 0; j < n; ++j) {
    float operand = src[j];
    float result;
    if constexpr (OP == PimCmdEnum::COPY_O2O) result = operand;
    else if constexpr (OP == PimCmdEnum::ADD_SCALAR) result = operand + scalar;
    else if constexpr (OP == PimCmdEnum::SUB_SCALAR) result = operand - scalar;
    else if constexpr (OP == PimCmdEnum::MUL_SCALAR) result = operand * scalar;
    else if constexpr (OP == PimCmdEnum::MIN_SCALAR) result = std::min(operand, scalar);
    else if constexpr (OP == PimCmdEnum::MAX_SCALAR) result = std::max(operand, scalar);
    else if constexpr (OP == PimCmdEnum::ABS) result = (operand < 0) ? -operand : operand;
    dst[j] = result;
  }
}

// The general loop compares the operand against the scalar in 64 bits after
// sign/zero extension. Running the comparison in T only matches that if the
// scalar is representable in T, so anything wider falls back. This is checked
// per fast-path command rather than up front, because the LUT constructor of
// pimCmdFunc1 (AES_SBOX) never sets m_scalarValue.
template<typename T, PimCmdEnum OP>
static bool func1RunInt(const T* src, T* dst, unsigned n, uint64_t scalarBits) {
  if constexpr (std::is_signed_v<T>) {
    int64_t scalar64 = static_cast<int64_t>(scalarBits);
    if (static_cast<int64_t>(static_cast<T>(scalar64)) != scalar64) return false;
  } else {
    if (static_cast<uint64_t>(static_cast<T>(scalarBits)) != scalarBits) return false;
  }
  func1LoopInt<T, OP>(src, dst, n, static_cast<T>(scalarBits));
  return true;
}

template<typename T>
static bool func1FastPathInt(PimCmdEnum cmdType, const pimObjInfo& objSrc, pimObjInfo& objDest,
                             uint64_t elemIdxBegin, unsigned n, uint64_t scalarBits) {
  if (objSrc.getBytesPerElement() != sizeof(T) || objDest.getBytesPerElement() != sizeof(T)) {
    return false;
  }
  const T* src = reinterpret_cast<const T*>(objSrc.getRawDataAt(elemIdxBegin));
  T* dst = reinterpret_cast<T*>(objDest.getRawDataAt(elemIdxBegin));
  switch (cmdType) {
#define PIM_FUNC1_CASE(op) \
    case PimCmdEnum::op: return func1RunInt<T, PimCmdEnum::op>(src, dst, n, scalarBits);
    PIM_FUNC1_FAST_OPS_INT(PIM_FUNC1_CASE)
#undef PIM_FUNC1_CASE
    default: return false;
  }
}

static bool func1FastPathFP(PimCmdEnum cmdType, const pimObjInfo& objSrc, pimObjInfo& objDest,
                            uint64_t elemIdxBegin, unsigned n, uint64_t scalarBits) {
  if (objSrc.getBytesPerElement() != sizeof(float) || objDest.getBytesPerElement() != sizeof(float)) {
    return false;
  }
  const float* src = reinterpret_cast<const float*>(objSrc.getRawDataAt(elemIdxBegin));
  float* dst = reinterpret_cast<float*>(objDest.getRawDataAt(elemIdxBegin));
  float scalar = pimUtils::castBitsToType<float>(scalarBits);
  switch (cmdType) {
#define PIM_FUNC1_CASE(op) \
    case PimCmdEnum::op: func1LoopFP<PimCmdEnum::op>(src, dst, n, scalar); return true;
    PIM_FUNC1_FAST_OPS_FP(PIM_FUNC1_CASE)
#undef PIM_FUNC1_CASE
    default: return false;
  }
}

//! @brief  PIM CMD: Functional 1-operand - compute region
bool
pimCmdFunc1::computeRegion(unsigned index)
{
  const pimObjInfo& objSrc = m_device->getResMgr()->getObjInfo(m_src);
  pimObjInfo& objDest = m_device->getResMgr()->getObjInfo(m_dest);

  PimDataType dataType = objSrc.getDataType();
  unsigned bitsPerElementSrc = objSrc.getBitsPerElement(PimBitWidth::SIM);
  const pimRegion& srcRegion = objSrc.getRegions()[index];

  // perform the computation
  uint64_t elemIdxBegin = srcRegion.getElemIdxBegin();
  unsigned numElementsInRegion = srcRegion.getNumElemInRegion();

  // Fast path: dense region directly representable as T*, no ref/dual-contact
  // objects, src and dest of the same type. Everything else (PIM_BOOL,
  // mixed-type commands, ref/dual-contact objects, commands outside the
  // lists above) falls through to the general loop below unchanged.
  if (!objSrc.isRef() && !objSrc.isDualContactRef()
      && !objDest.isRef() && !objDest.isDualContactRef()
      && objDest.getDataType() == dataType) {
    bool fastPathDone = false;
    switch (dataType) {
#define PIM_FUNC1_CASE(pimType, cType) \
      case pimType: \
        fastPathDone = func1FastPathInt<cType>(m_cmdType, objSrc, objDest, elemIdxBegin, numElementsInRegion, m_scalarValue); \
        break;
      PIM_FUNC1_FAST_TYPES_INT(PIM_FUNC1_CASE)
#undef PIM_FUNC1_CASE
      case PIM_FP32:
      case PIM_FP16:
      case PIM_BF16:
      case PIM_FP8:
        fastPathDone = func1FastPathFP(m_cmdType, objSrc, objDest, elemIdxBegin, numElementsInRegion, m_scalarValue);
        break;
      default:
        break;
    }
    if (fastPathDone) {
      return true;
    }
  }

  for (unsigned j = 0; j < numElementsInRegion; ++j) {
    uint64_t elemIdx = elemIdxBegin + j;
    if (m_cmdType == PimCmdEnum::CONVERT_TYPE) {
      convertType(objSrc, objDest, elemIdx);
      continue;
    } else if (m_cmdType == PimCmdEnum::BIT_SLICE_EXTRACT) {
      bitSliceExtract(objSrc, objDest, m_scalarValue, elemIdx);
      continue;
    } else if (m_cmdType == PimCmdEnum::BIT_SLICE_INSERT) {
      bitSliceInsert(objSrc, objDest, m_scalarValue, elemIdx);
      continue;
    }
    if (pimUtils::isSigned(dataType)) {
      int64_t signedOperand = objSrc.getElementBits(elemIdx);
      int64_t result = 0;
      if(!computeResult(signedOperand, m_cmdType, (int64_t)m_scalarValue, result, bitsPerElementSrc)) return false;
      objDest.setElement(elemIdx, result);
    } else if (pimUtils::isUnsigned(dataType)) {
      uint64_t unsignedOperand = objSrc.getElementBits(elemIdx);
      uint64_t result = 0;
      if(!computeResult(unsignedOperand, m_cmdType, m_scalarValue, result, bitsPerElementSrc)) return false;
      objDest.setElement(elemIdx, result);
    } else if (pimUtils::isFP(dataType)) {
      uint64_t bits = objSrc.getElementBits(elemIdx);
      float floatOperand = pimUtils::castBitsToType<float>(bits);
      float result = 0.0;
      if(!computeResultFP(floatOperand, m_cmdType, pimUtils::castBitsToType<float>(m_scalarValue), result)) return false;
      if (objDest.getDataType() == PIM_BOOL) {
        bool resultBool = result > 0;
        objDest.setElement(elemIdx, resultBool);
      } else {
        objDest.setElement(elemIdx, result);
      }
    } else {
      assert(0); // todo: data type
    }
  }
  return true;
}

//! @brief  PIM CMD: Functional 1-operand - compute region - convert data type
bool
pimCmdFunc1::convertType(const pimObjInfo& objSrc, pimObjInfo& objDest, uint64_t elemIdx) const
{
  PimDataType dataTypeSrc = objSrc.getDataType();
  PimDataType dataTypeDest = objDest.getDataType();
  if (pimUtils::isSigned(dataTypeSrc)) {
    int64_t signedVal = objSrc.getElementBits(elemIdx);
    if (pimUtils::isSigned(dataTypeDest)) {
      int64_t result = signedVal;
      objDest.setElement(elemIdx, result);
    } else if (pimUtils::isUnsigned(dataTypeDest)) {
      uint64_t result = static_cast<uint64_t>(signedVal);
      objDest.setElement(elemIdx, result);
    } else if (pimUtils::isFP(dataTypeDest)) {
      assert(0); // todo
    }
  } else if (pimUtils::isUnsigned(dataTypeSrc)) {
    uint64_t unsignedVal = objSrc.getElementBits(elemIdx);
    if (pimUtils::isSigned(dataTypeDest)) {
      int64_t result = static_cast<int64_t>(unsignedVal);
      objDest.setElement(elemIdx, result);
    } else if (pimUtils::isUnsigned(dataTypeDest)) {
      uint64_t result = unsignedVal;
      objDest.setElement(elemIdx, result);
    } else if (pimUtils::isFP(dataTypeDest)) {
      assert(0); // todo
    }
  } else if (pimUtils::isFP(dataTypeSrc)) {
    assert(0); // todo
  }
  return true;
}

//! @brief  PIM CMD: Functional 1-operand - compute region - bit slice extract
bool
pimCmdFunc1::bitSliceExtract(const pimObjInfo& objSrc, pimObjInfo& objDestBool, uint64_t bitIdx, uint64_t elemIdx) const
{
  uint64_t src = objSrc.getElementBits(elemIdx);
  uint64_t result = (src >> bitIdx) & 1L;
  objDestBool.setElement(elemIdx, result);
  return true;
}

//! @brief  PIM CMD: Functional 1-operand - compute region - bit slice insert
bool
pimCmdFunc1::bitSliceInsert(const pimObjInfo& objSrcBool, pimObjInfo& objDest, uint64_t bitIdx, uint64_t elemIdx) const
{
  uint64_t src = objSrcBool.getElementBits(elemIdx);
  uint64_t dest = objDest.getElementBits(elemIdx);
  uint64_t result = (dest & ~(1L << bitIdx)) | (src << bitIdx);
  objDest.setElement(elemIdx, result);
  return true;
}

//! @brief  PIM CMD: Functional 1-operand - update stats
bool
pimCmdFunc1::updateStats() const
{
  // Special handling: Use dest for performance energy calculation of bit-slice insert
  bool useDestAsSrc = (m_cmdType == PimCmdEnum::BIT_SLICE_INSERT);
  const pimObjInfo& objSrc = (useDestAsSrc? m_device->getResMgr()->getObjInfo(m_dest) : m_device->getResMgr()->getObjInfo(m_src));
  const pimObjInfo& objDest = m_device->getResMgr()->getObjInfo(m_dest);
  PimDataType dataType = objSrc.getDataType();
  bool isVLayout = objSrc.isVLayout();

  pimeval::perfEnergy mPerfEnergy = pimSim::get()->getPerfEnergyModel()->getPerfEnergyForFunc1(m_cmdType, objSrc, objDest);
  pimSim::get()->getStatsMgr()->recordCmd(getName(dataType, isVLayout), mPerfEnergy);
  return true;
}

//! @brief  PIM CMD: Functional 2-operand
bool
pimCmdFunc2::execute()
{
  if (m_debugCmds) {
    std::printf("PIM-Cmd: %s (obj id %d - %d -> %d)\n", getName().c_str(), m_src1, m_src2, m_dest);
  }

  if (!sanityCheck()) {
    return false;
  }

  if (pimSim::get()->getDeviceType() != PIM_FUNCTIONAL) {
    pimObjInfo &objSrc1 = m_device->getResMgr()->getObjInfo(m_src1);
    pimObjInfo &objSrc2 = m_device->getResMgr()->getObjInfo(m_src2);
    objSrc1.syncFromSimulatedMem();
    objSrc2.syncFromSimulatedMem();
  }

  const pimObjInfo& objSrc1 = m_device->getResMgr()->getObjInfo(m_src1);
  unsigned numRegions = objSrc1.getRegions().size();
  computeAllRegions(numRegions);

  if (pimSim::get()->getDeviceType() != PIM_FUNCTIONAL) {
    const pimObjInfo &objDest = m_device->getResMgr()->getObjInfo(m_dest);
    objDest.syncToSimulatedMem();
  }

  updateStats();
  return true;
}

//! @brief  PIM CMD: Functional 2-operand - sanity check
bool
pimCmdFunc2::sanityCheck() const
{
  pimResMgr* resMgr = m_device->getResMgr();
  if (!isValidObjId(resMgr, m_src1) || !isValidObjId(resMgr, m_src2) || !isValidObjId(resMgr, m_dest)) {
    return false;
  }
  const pimObjInfo& objSrc1 = resMgr->getObjInfo(m_src1);
  const pimObjInfo& objSrc2 = resMgr->getObjInfo(m_src2);
  const pimObjInfo& objDest = resMgr->getObjInfo(m_dest);
  if (!isAssociated(objSrc1, objSrc2) || !isAssociated(objSrc1, objDest)) {
    return false;
  }
  // Define command specific data type rules
  bool isBoolSrc1Allowed = false;
  bool isBoolSrc2Allowed = false;
  bool isBoolDestRequired = false;
  bool isSrc1Src2SameType = true;
  bool isSrc1DestSameType = true;
  switch (m_cmdType) {
    case PimCmdEnum::AND:
    case PimCmdEnum::OR:
    case PimCmdEnum::XOR:
    case PimCmdEnum::XNOR:
      isBoolSrc1Allowed = true;
      isBoolSrc2Allowed = true;
      break;
    case PimCmdEnum::GT:
    case PimCmdEnum::LT:
    case PimCmdEnum::EQ:
    case PimCmdEnum::NE:
      isBoolDestRequired = true;
      isSrc1DestSameType = false;
      break;
    case PimCmdEnum::ADD:
    case PimCmdEnum::SUB:
      isBoolSrc2Allowed = true;
      isSrc1Src2SameType = false;
      if (m_cmdType == PimCmdEnum::ADD && objSrc2.getDataType() == PIM_BOOL) {
        isBoolSrc1Allowed = true;  // support pimAdd bool + bool = int
        isSrc1DestSameType = false;
      }
      // extra checks
      if ((pimUtils::isFP(objSrc1.getDataType()) || pimUtils::isFP(objDest.getDataType())) && objSrc2.getDataType() == PIM_BOOL) {
        std::printf("PIM-Error: PIM command %s does not support mixed FP and PIM_BOOL types\n", getName().c_str());
        return false;
      }
      if (objSrc1.getDataType() != objSrc2.getDataType() && objSrc2.getDataType() != PIM_BOOL) {
        std::printf("PIM-Error: PIM command %s can only support mixed data types if src2 is of PIM_BOOL type\n", getName().c_str());
        return false;
      }
      break;
    default:
      ; // pass
  }
  if (!isBoolSrc1Allowed && objSrc1.getDataType() == PIM_BOOL) {
    std::printf("PIM-Error: PIM command %s src1 cannot be of PIM_BOOL type\n", getName().c_str());
    return false;
  }
  if (!isBoolSrc2Allowed && objSrc2.getDataType() == PIM_BOOL) {
    std::printf("PIM-Error: PIM command %s src2 cannot be of PIM_BOOL type\n", getName().c_str());
    return false;
  }
  if (isBoolDestRequired && objDest.getDataType() != PIM_BOOL) {
    std::printf("PIM-Error: PIM command %s dest must be of PIM_BOOL type\n", getName().c_str());
    return false;
  }
  if (isSrc1Src2SameType && objSrc1.getDataType() != objSrc2.getDataType()) {
    std::printf("PIM-Error: PIM command %s src1 and src2 must be of same data type\n", getName().c_str());
    return false;
  }
  if (isSrc1DestSameType && objSrc1.getDataType() != objDest.getDataType()) {
    std::printf("PIM-Error: PIM command %s src1 and dest must be of same data type\n", getName().c_str());
    return false;
  }

  return true;
}

// Fast-path command and type lists for pimCmdFunc2::computeRegion below.
// Commands left out fall back to the general loop: DIV needs the
// divide-by-zero check and has no integer vector divide on NEON, and
// GT/LT/EQ/NE all require a PIM_BOOL destination, i.e. a dest type that
// differs from the sources (see sanityCheck), which the same-type gate
// below already rejects.
#define PIM_FUNC2_FAST_OPS_INT(X) \
  X(ADD) X(SUB) X(MUL) X(AND) X(OR) X(XOR) X(XNOR) \
  X(MIN) X(MAX) X(SCALED_ADD)
#define PIM_FUNC2_FAST_OPS_FP(X) \
  X(ADD) X(SUB) X(MUL) X(MIN) X(MAX) X(SCALED_ADD)
#define PIM_FUNC2_FAST_TYPES_INT(X) \
  X(PIM_INT8, int8_t) X(PIM_INT16, int16_t) X(PIM_INT32, int32_t) X(PIM_INT64, int64_t) \
  X(PIM_UINT8, uint8_t) X(PIM_UINT16, uint16_t) X(PIM_UINT32, uint32_t) X(PIM_UINT64, uint64_t)

// Templated, branch-free per-element compute loops intended to auto-vectorize
// for the narrow fast-path cases handled in pimCmdFunc2::computeRegion below.
// Integer arithmetic is done in the unsigned counterpart of T: the general
// loop computes in 64 bits and truncates on store, which is the same modulo
// 2^N result, but computing it in unsigned avoids signed-overflow UB.
template<typename T, PimCmdEnum OP>
static void func2LoopInt(const T* a, const T* b,
                         T* dst, unsigned n, T scalar) {
  using U = std::make_unsigned_t<T>;
  // Multiplication needs one more step: uint8_t/uint16_t integer-promote to
  // signed int, so a product of two of them can overflow int, which is UB
  // again. Promote to unsigned int first; the low sizeof(T)*8 bits, the only
  // ones that survive the store, are unchanged.
  using UP = std::conditional_t<(sizeof(U) < sizeof(unsigned)), unsigned, U>;
  for (unsigned j = 0; j < n; ++j) {
    T operand1 = a[j];
    T operand2 = b[j];
    T result;
    if constexpr (OP == PimCmdEnum::ADD) result = static_cast<T>(static_cast<U>(operand1) + static_cast<U>(operand2));
    else if constexpr (OP == PimCmdEnum::SUB) result = static_cast<T>(static_cast<U>(operand1) - static_cast<U>(operand2));
    else if constexpr (OP == PimCmdEnum::MUL) result = static_cast<T>(static_cast<UP>(operand1) * static_cast<UP>(operand2));
    else if constexpr (OP == PimCmdEnum::AND) result = static_cast<T>(static_cast<U>(operand1) & static_cast<U>(operand2));
    else if constexpr (OP == PimCmdEnum::OR) result = static_cast<T>(static_cast<U>(operand1) | static_cast<U>(operand2));
    else if constexpr (OP == PimCmdEnum::XOR) result = static_cast<T>(static_cast<U>(operand1) ^ static_cast<U>(operand2));
    else if constexpr (OP == PimCmdEnum::XNOR) result = static_cast<T>(~(static_cast<U>(operand1) ^ static_cast<U>(operand2)));
    else if constexpr (OP == PimCmdEnum::MIN) result = (operand1 < operand2) ? operand1 : operand2;
    else if constexpr (OP == PimCmdEnum::MAX) result = (operand1 > operand2) ? operand1 : operand2;
    else if constexpr (OP == PimCmdEnum::SCALED_ADD) result = static_cast<T>(static_cast<UP>(static_cast<UP>(operand1) * static_cast<UP>(scalar)) + static_cast<UP>(operand2));
    dst[j] = result;
  }
}

template<PimCmdEnum OP>
static void func2LoopFP(const float* a, const float* b,
                        float* dst, unsigned n, float scalar) {
  for (unsigned j = 0; j < n; ++j) {
    float operand1 = a[j];
    float operand2 = b[j];
    float result;
    if constexpr (OP == PimCmdEnum::ADD) result = operand1 + operand2;
    else if constexpr (OP == PimCmdEnum::SUB) result = operand1 - operand2;
    else if constexpr (OP == PimCmdEnum::MUL) result = operand1 * operand2;
    else if constexpr (OP == PimCmdEnum::MIN) result = (operand1 < operand2) ? operand1 : operand2;
    else if constexpr (OP == PimCmdEnum::MAX) result = (operand1 > operand2) ? operand1 : operand2;
    else if constexpr (OP == PimCmdEnum::SCALED_ADD) result = (operand1 * scalar) + operand2;
    dst[j] = result;
  }
}

// SCALED_ADD multiplies by the scalar; the general loop does that in 64 bits
// after sign/zero extension, so running it in T only matches if the scalar is
// representable in T, and anything wider falls back. The check is per
// fast-path command and not up front because the 4-argument constructor of
// pimCmdFunc2 never sets m_scalarValue: every command that does not read the
// scalar must stay on the fast path regardless of what that member holds.
template<typename T, PimCmdEnum OP>
static bool func2RunInt(const T* a, const T* b,
                        T* dst, unsigned n, uint64_t scalarBits) {
  T scalar = 0;
  if constexpr (OP == PimCmdEnum::SCALED_ADD) {
    if constexpr (std::is_signed_v<T>) {
      int64_t scalar64 = static_cast<int64_t>(scalarBits);
      if (static_cast<int64_t>(static_cast<T>(scalar64)) != scalar64) return false;
    } else {
      if (static_cast<uint64_t>(static_cast<T>(scalarBits)) != scalarBits) return false;
    }
    scalar = static_cast<T>(scalarBits);
  }
  func2LoopInt<T, OP>(a, b, dst, n, scalar);
  return true;
}

template<typename T>
static bool func2FastPathInt(PimCmdEnum cmdType, const pimObjInfo& objSrc1, const pimObjInfo& objSrc2,
                             pimObjInfo& objDest, uint64_t elemIdxBegin, unsigned n, uint64_t scalarBits) {
  if (objSrc1.getBytesPerElement() != sizeof(T) || objSrc2.getBytesPerElement() != sizeof(T)
      || objDest.getBytesPerElement() != sizeof(T)) {
    return false;
  }
  const T* a = reinterpret_cast<const T*>(objSrc1.getRawDataAt(elemIdxBegin));
  const T* b = reinterpret_cast<const T*>(objSrc2.getRawDataAt(elemIdxBegin));
  T* dst = reinterpret_cast<T*>(objDest.getRawDataAt(elemIdxBegin));
  switch (cmdType) {
#define PIM_FUNC2_CASE(op) \
    case PimCmdEnum::op: return func2RunInt<T, PimCmdEnum::op>(a, b, dst, n, scalarBits);
    PIM_FUNC2_FAST_OPS_INT(PIM_FUNC2_CASE)
#undef PIM_FUNC2_CASE
    default: return false;
  }
}

static bool func2FastPathFP(PimCmdEnum cmdType, const pimObjInfo& objSrc1, const pimObjInfo& objSrc2,
                            pimObjInfo& objDest, uint64_t elemIdxBegin, unsigned n, uint64_t scalarBits) {
  if (objSrc1.getBytesPerElement() != sizeof(float) || objSrc2.getBytesPerElement() != sizeof(float)
      || objDest.getBytesPerElement() != sizeof(float)) {
    return false;
  }
  const float* a = reinterpret_cast<const float*>(objSrc1.getRawDataAt(elemIdxBegin));
  const float* b = reinterpret_cast<const float*>(objSrc2.getRawDataAt(elemIdxBegin));
  float* dst = reinterpret_cast<float*>(objDest.getRawDataAt(elemIdxBegin));
  float scalar = pimUtils::castBitsToType<float>(scalarBits);
  switch (cmdType) {
#define PIM_FUNC2_CASE(op) \
    case PimCmdEnum::op: func2LoopFP<PimCmdEnum::op>(a, b, dst, n, scalar); return true;
    PIM_FUNC2_FAST_OPS_FP(PIM_FUNC2_CASE)
#undef PIM_FUNC2_CASE
    default: return false;
  }
}

//! @brief  PIM CMD: Functional 2-operand - compute region
bool
pimCmdFunc2::computeRegion(unsigned index)
{
  const pimObjInfo& objSrc1 = m_device->getResMgr()->getObjInfo(m_src1);
  const pimObjInfo& objSrc2 = m_device->getResMgr()->getObjInfo(m_src2);
  pimObjInfo& objDest = m_device->getResMgr()->getObjInfo(m_dest);

  PimDataType dataType = objSrc1.getDataType();

  const pimRegion& src1Region = objSrc1.getRegions()[index];

  // perform the computation
  uint64_t elemIdxBegin = src1Region.getElemIdxBegin();
  unsigned numElementsInRegion = src1Region.getNumElemInRegion();

  // Fast path: dense region directly representable as T*, no ref/dual-contact
  // objects, src1/src2/dest all of the same type. Everything else (PIM_BOOL
  // dest, mixed-type commands, ref/dual-contact objects, commands outside the
  // lists above) falls through to the general loop below unchanged.
  if (!objSrc1.isRef() && !objSrc1.isDualContactRef()
      && !objSrc2.isRef() && !objSrc2.isDualContactRef()
      && !objDest.isRef() && !objDest.isDualContactRef()
      && objSrc2.getDataType() == dataType
      && objDest.getDataType() == dataType) {
    bool fastPathDone = false;
    switch (dataType) {
#define PIM_FUNC2_CASE(pimType, cType) \
      case pimType: \
        fastPathDone = func2FastPathInt<cType>(m_cmdType, objSrc1, objSrc2, objDest, elemIdxBegin, numElementsInRegion, m_scalarValue); \
        break;
      PIM_FUNC2_FAST_TYPES_INT(PIM_FUNC2_CASE)
#undef PIM_FUNC2_CASE
      case PIM_FP32:
      case PIM_FP16:
      case PIM_BF16:
      case PIM_FP8:
        fastPathDone = func2FastPathFP(m_cmdType, objSrc1, objSrc2, objDest, elemIdxBegin, numElementsInRegion, m_scalarValue);
        break;
      default:
        break;
    }
    if (fastPathDone) {
      return true;
    }
  }

  for (unsigned j = 0; j < numElementsInRegion; ++j) {
    uint64_t elemIdx = elemIdxBegin + j;
    if (pimUtils::isSigned(dataType)) {
      uint64_t operandBits1 = objSrc1.getElementBits(elemIdx);
      uint64_t operandBits2 = objSrc2.getElementBits(elemIdx);
      int64_t operand1 = pimUtils::signExt(operandBits1, dataType);
      int64_t operand2 = pimUtils::signExt(operandBits2, dataType);
      int64_t result = 0;
      if(!computeResult(operand1, operand2, m_cmdType, (int64_t)m_scalarValue, result)) return false;
      objDest.setElement(elemIdx, result);
    } else if (pimUtils::isUnsigned(dataType)) {
      uint64_t unsignedOperand1 = objSrc1.getElementBits(elemIdx);
      uint64_t unsignedOperand2 = objSrc2.getElementBits(elemIdx);
      uint64_t result = 0;
      if(!computeResult(unsignedOperand1, unsignedOperand2, m_cmdType, m_scalarValue, result)) return false;
      objDest.setElement(elemIdx, result);
    } else if (pimUtils::isFP(dataType)) {
      uint64_t operandBits1 = objSrc1.getElementBits(elemIdx);
      uint64_t operandBits2 = objSrc2.getElementBits(elemIdx);
      float floatOperand1 = pimUtils::castBitsToType<float>(operandBits1);
      float floatOperand2 = pimUtils::castBitsToType<float>(operandBits2);
      float result = 0.0;
      if(!computeResultFP(floatOperand1, floatOperand2, m_cmdType, pimUtils::castBitsToType<float>(m_scalarValue), result)) return false;
      if (objDest.getDataType() == PIM_BOOL) {
        bool resultBool = result > 0;
        objDest.setElement(elemIdx, resultBool);
      } else {
        objDest.setElement(elemIdx, result);
      }
    } else {
      assert(0); // todo: data type
    }
  }
  return true;
}

//! @brief  PIM CMD: Functional 2-operand - update stats
bool
pimCmdFunc2::updateStats() const
{
  const pimObjInfo& objSrc1 = m_device->getResMgr()->getObjInfo(m_src1);
  const pimObjInfo& objSrc2 = m_device->getResMgr()->getObjInfo(m_src2);
  const pimObjInfo& objDest = m_device->getResMgr()->getObjInfo(m_dest);
  PimDataType dataType = objSrc1.getDataType();
  bool isVLayout = objSrc1.isVLayout();

  pimeval::perfEnergy mPerfEnergy = pimSim::get()->getPerfEnergyModel()->getPerfEnergyForFunc2(m_cmdType, objSrc1, objSrc2, objDest);
  pimSim::get()->getStatsMgr()->recordCmd(getName(dataType, isVLayout), mPerfEnergy);
  return true;
}

//! @brief  PIM CMD: Conditional Operations
bool
pimCmdCond::execute()
{
  if (m_debugCmds) {
    std::printf("PIM-Cmd: %s (obj ids: bool %d, src1 %d, src2 %d, dest %d, scalar 0x%" PRIx64 ")\n",
        getName().c_str(), m_condBool, m_src1, m_src2, m_dest, m_scalarBits);
  }

  if (!sanityCheck()) {
    return false;
  }

  if (pimSim::get()->getDeviceType() != PIM_FUNCTIONAL) {
    pimObjInfo &objBool = m_device->getResMgr()->getObjInfo(m_condBool);
    objBool.syncFromSimulatedMem();
    if (m_cmdType == PimCmdEnum::COND_COPY || m_cmdType == PimCmdEnum::COND_SELECT || m_cmdType == PimCmdEnum::COND_SELECT_SCALAR) {
      pimObjInfo &objSrc1 = m_device->getResMgr()->getObjInfo(m_src1);
      objSrc1.syncFromSimulatedMem();
    }
    if (m_cmdType == PimCmdEnum::COND_SELECT) {
      pimObjInfo &objSrc2 = m_device->getResMgr()->getObjInfo(m_src2);
      objSrc2.syncFromSimulatedMem();
    }
    if (m_cmdType == PimCmdEnum::COND_COPY || m_cmdType == PimCmdEnum::COND_BROADCAST) {  // require dest data to be synced
      pimObjInfo &objDest = m_device->getResMgr()->getObjInfo(m_dest);
      objDest.syncFromSimulatedMem();
    }
  }

  const pimObjInfo& objDest = m_device->getResMgr()->getObjInfo(m_dest);
  unsigned numRegions = objDest.getRegions().size();
  computeAllRegions(numRegions);

  if (pimSim::get()->getDeviceType() != PIM_FUNCTIONAL) {
    const pimObjInfo &objDest = m_device->getResMgr()->getObjInfo(m_dest);
    objDest.syncToSimulatedMem();
  }

  updateStats();
  return true;
}

//! @brief  PIM CMD: Conditional Operations - sanity check
bool
pimCmdCond::sanityCheck() const
{
  pimResMgr* resMgr = m_device->getResMgr();

  // common checks
  if (!isValidObjId(resMgr, m_condBool) || !isValidObjId(resMgr, m_dest)) {
    return false;
  }
  const pimObjInfo& objBool = resMgr->getObjInfo(m_condBool);
  if (objBool.getDataType() != PIM_BOOL) {
    std::printf("PIM-Error: PIM command %s condition must be PIM_BOOL type\n", getName().c_str());
    return false;
  }
  const pimObjInfo& objDest = resMgr->getObjInfo(m_dest);
  if (!isAssociated(objBool, objDest)) {
    return false;
  }

  // command specific checks
  if (m_cmdType == PimCmdEnum::COND_COPY || m_cmdType == PimCmdEnum::COND_SELECT || m_cmdType == PimCmdEnum::COND_SELECT_SCALAR) {
    if (!isValidObjId(resMgr, m_src1)) {
      return false;
    }
    const pimObjInfo& objSrc1 = resMgr->getObjInfo(m_src1);
    if (!isAssociated(objSrc1, objBool)) {
      return false;
    }
    if (objSrc1.getDataType() != objDest.getDataType()) {
      std::printf("PIM-Error: PIM command %s does not support mixed data type\n", getName().c_str());
      return false;
    }
  }
  if (m_cmdType == PimCmdEnum::COND_SELECT) {
    if (!isValidObjId(resMgr, m_src2)) {
      return false;
    }
    const pimObjInfo& objSrc2 = resMgr->getObjInfo(m_src2);
    if (!isAssociated(objSrc2, objBool)) {
      return false;
    }
    if (objSrc2.getDataType() != objDest.getDataType()) {
      std::printf("PIM-Error: PIM command %s does not support mixed data type\n", getName().c_str());
      return false;
    }
  }
  return true;
}

//! @brief  PIM CMD: Conditional Operations - compute region
bool
pimCmdCond::computeRegion(unsigned index)
{
  const pimObjInfo& objBool = m_device->getResMgr()->getObjInfo(m_condBool);
  pimObjInfo& objDest = m_device->getResMgr()->getObjInfo(m_dest);

  // perform the computation
  const pimRegion& destRegion = objDest.getRegions()[index];
  uint64_t elemIdxBegin = destRegion.getElemIdxBegin();
  unsigned numElementsInRegion = destRegion.getNumElemInRegion();
  switch (m_cmdType) {
    case PimCmdEnum::COND_COPY: {
      const pimObjInfo& objSrc1 = m_device->getResMgr()->getObjInfo(m_src1);
      for (unsigned j = 0; j < numElementsInRegion; ++j) {
        uint64_t elemIdx = elemIdxBegin + j;
        uint64_t bitsBool = objBool.getElementBits(elemIdx);
        uint64_t bitsSrc1 = objSrc1.getElementBits(elemIdx);
        uint64_t bitsDest = objDest.getElementBits(elemIdx);
        uint64_t bitsResult = bitsBool ? bitsSrc1 : bitsDest;
        objDest.setElement(elemIdx, bitsResult);
      }
      break;
    }
    case PimCmdEnum::COND_BROADCAST: {
      for (unsigned j = 0; j < numElementsInRegion; ++j) {
        uint64_t elemIdx = elemIdxBegin + j;
        uint64_t bitsBool = objBool.getElementBits(elemIdx);
        uint64_t bitsDest = objDest.getElementBits(elemIdx);
        uint64_t bitsResult = bitsBool ? m_scalarBits : bitsDest;
        objDest.setElement(elemIdx, bitsResult);
      }
      break;
    }
    case PimCmdEnum::COND_SELECT: {
      const pimObjInfo& objSrc1 = m_device->getResMgr()->getObjInfo(m_src1);
      const pimObjInfo& objSrc2 = m_device->getResMgr()->getObjInfo(m_src2);
      for (unsigned j = 0; j < numElementsInRegion; ++j) {
        uint64_t elemIdx = elemIdxBegin + j;
        uint64_t bitsBool = objBool.getElementBits(elemIdx);
        uint64_t bitsSrc1 = objSrc1.getElementBits(elemIdx);
        uint64_t bitsSrc2 = objSrc2.getElementBits(elemIdx);
        uint64_t bitsResult = bitsBool ? bitsSrc1 : bitsSrc2;
        objDest.setElement(elemIdx, bitsResult);
      }
      break;
    }
    case PimCmdEnum::COND_SELECT_SCALAR: {
      const pimObjInfo& objSrc1 = m_device->getResMgr()->getObjInfo(m_src1);
      for (unsigned j = 0; j < numElementsInRegion; ++j) {
        uint64_t elemIdx = elemIdxBegin + j;
        uint64_t bitsBool = objBool.getElementBits(elemIdx);
        uint64_t bitsSrc1 = objSrc1.getElementBits(elemIdx);
        uint64_t bitsResult = bitsBool ? bitsSrc1 : m_scalarBits;
        objDest.setElement(elemIdx, bitsResult);
      }
      break;
    }
    default:
      assert(0);
  }
  return true;
}

//! @brief  PIM CMD: Conditional Operations - update stats
bool
pimCmdCond::updateStats() const
{
  const pimObjInfo& objDest = m_device->getResMgr()->getObjInfo(m_dest);
  PimDataType dataType = objDest.getDataType();
  bool isVLayout = objDest.isVLayout();

  // Reuse func2 to calculate performance and energy
  pimeval::perfEnergy mPerfEnergy = pimSim::get()->getPerfEnergyModel()->getPerfEnergyForFunc2(m_cmdType, objDest, objDest, objDest);
  pimSim::get()->getStatsMgr()->recordCmd(getName(dataType, isVLayout), mPerfEnergy);
  return true;
}
 
//! @brief  PIM CMD: redsum non-ranged/ranged - sanity check
template <typename T> bool
pimCmdReduction<T>::sanityCheck() const
{
  pimResMgr* resMgr = m_device->getResMgr();
  if (!isValidObjId(resMgr, m_src) || !m_result) {
    return false;
  }

  uint64_t numElements = m_device->getResMgr()->getObjInfo(m_src).getNumElements();
  if (m_idxBegin > numElements) {
    std::printf("PIM-Error: The beginning of the reduction range for PIM object ID %d is greater than the number of elements\n", m_src);
    return false;
  }
  if (m_idxEnd < m_idxBegin) {
    std::printf("PIM-Error: The end index of the reduction range for PIM object ID %d is less than the start index\n", m_src);
    return false;
  }
  return true;
}

template <typename T> bool
pimCmdReduction<T>::execute()
{
  if (m_debugCmds) {
    std::printf("PIM-Cmd: %s (obj id %d)\n", getName().c_str(), m_src);
  }

  if (!sanityCheck()) {
    return false;
  }

  pimObjInfo &objSrc = m_device->getResMgr()->getObjInfo(m_src);
  if (pimSim::get()->getDeviceType() != PIM_FUNCTIONAL) {
    objSrc.syncFromSimulatedMem();
  }

  unsigned numRegions = objSrc.getRegions().size();

  // prepare per-region storage
  //reduction
  for (unsigned i = 0; i < numRegions; ++i) {
    if (m_cmdType == PimCmdEnum::REDSUM || m_cmdType == PimCmdEnum::REDSUM_RANGE) {
      m_regionResult.resize(numRegions, 0);
    } else if (m_cmdType == PimCmdEnum::REDMIN || m_cmdType == PimCmdEnum::REDMIN_RANGE) {
      m_regionResult.resize(numRegions, std::numeric_limits<T>::max());
    } else if (m_cmdType == PimCmdEnum::REDMAX || m_cmdType == PimCmdEnum::REDMAX_RANGE) {
      m_regionResult.resize(numRegions, std::numeric_limits<T>::lowest());
    }
  }

  computeAllRegions(numRegions);
  
  //reduction
  for (unsigned i = 0; i < numRegions; ++i) {
    if (m_cmdType == PimCmdEnum::REDSUM || m_cmdType == PimCmdEnum::REDSUM_RANGE) {
      if (std::is_integral_v<T> && std::is_signed_v<T>)
      {
        *static_cast<int64_t *>(m_result) += static_cast<int64_t>(m_regionResult[i]);
      }
      else if (std::is_integral_v<T> && std::is_unsigned_v<T>)
      {
        *static_cast<uint64_t *>(m_result) += static_cast<uint64_t>(m_regionResult[i]);
      }
      else
      {
        *static_cast<float *>(m_result) += static_cast<float>(m_regionResult[i]);
      }
    }
    else if (m_cmdType == PimCmdEnum::REDMIN || m_cmdType == PimCmdEnum::REDMIN_RANGE)
    {
      *static_cast<T *>(m_result) = *static_cast<T *>(m_result) > static_cast<T>(m_regionResult[i]) ? static_cast<T>(m_regionResult[i]) : *static_cast<T *>(m_result);
    }
    else if (m_cmdType == PimCmdEnum::REDMAX || m_cmdType == PimCmdEnum::REDMAX_RANGE)
    {
      *static_cast<T *>(m_result) = *static_cast<T *>(m_result) < static_cast<T>(m_regionResult[i]) ? static_cast<T>(m_regionResult[i]) : *static_cast<T *>(m_result);
    }
  }

  updateStats();
  return true;
}

// Templated, branch-free per-element reduction loop intended to auto-vectorize
// for the narrow fast-path cases handled in pimCmdReduction<T>::computeRegion
// below. Integer paths use 4 independent partial accumulators to break the
// single add/min/max dependency chain and expose instruction-level
// parallelism. The FP path uses one accumulator only: float addition is not
// associative, so splitting it would change results at the bit level.
template<typename T, PimCmdEnum OP>
static T reduceLoop(const T* src, unsigned n) {
  if constexpr (std::is_floating_point_v<T>) {
    T acc;
    if constexpr (OP == PimCmdEnum::REDSUM) acc = T(0);
    else if constexpr (OP == PimCmdEnum::REDMIN) acc = std::numeric_limits<T>::max();
    else acc = std::numeric_limits<T>::lowest();
    for (unsigned j = 0; j < n; ++j) {
      if constexpr (OP == PimCmdEnum::REDSUM) acc += src[j];
      else if constexpr (OP == PimCmdEnum::REDMIN) acc = std::min(acc, src[j]);
      else acc = std::max(acc, src[j]);
    }
    return acc;
  } else {
    // REDSUM accumulates in the unsigned counterpart of T to avoid
    // signed-overflow UB; the wrapped result is identical. REDMIN/REDMAX must
    // stay in T so the comparisons keep their signedness.
    using Acc = std::conditional_t<OP == PimCmdEnum::REDSUM, std::make_unsigned_t<T>, T>;
    Acc acc0, acc1, acc2, acc3;
    if constexpr (OP == PimCmdEnum::REDSUM) {
      acc0 = acc1 = acc2 = acc3 = Acc(0);
    } else if constexpr (OP == PimCmdEnum::REDMIN) {
      acc0 = acc1 = acc2 = acc3 = std::numeric_limits<T>::max();
    } else {
      acc0 = acc1 = acc2 = acc3 = std::numeric_limits<T>::lowest();
    }
    unsigned n4 = n - (n % 4);
    unsigned j = 0;
    for (; j < n4; j += 4) {
      if constexpr (OP == PimCmdEnum::REDSUM) {
        acc0 += static_cast<Acc>(src[j]);     acc1 += static_cast<Acc>(src[j + 1]);
        acc2 += static_cast<Acc>(src[j + 2]); acc3 += static_cast<Acc>(src[j + 3]);
      } else if constexpr (OP == PimCmdEnum::REDMIN) {
        acc0 = std::min(acc0, src[j]);     acc1 = std::min(acc1, src[j + 1]);
        acc2 = std::min(acc2, src[j + 2]); acc3 = std::min(acc3, src[j + 3]);
      } else {
        acc0 = std::max(acc0, src[j]);     acc1 = std::max(acc1, src[j + 1]);
        acc2 = std::max(acc2, src[j + 2]); acc3 = std::max(acc3, src[j + 3]);
      }
    }
    Acc acc;
    if constexpr (OP == PimCmdEnum::REDSUM) acc = static_cast<Acc>((acc0 + acc1) + (acc2 + acc3));
    else if constexpr (OP == PimCmdEnum::REDMIN) acc = std::min(std::min(acc0, acc1), std::min(acc2, acc3));
    else acc = std::max(std::max(acc0, acc1), std::max(acc2, acc3));
    for (; j < n; ++j) {
      if constexpr (OP == PimCmdEnum::REDSUM) acc += static_cast<Acc>(src[j]);
      else if constexpr (OP == PimCmdEnum::REDMIN) acc = std::min(acc, src[j]);
      else acc = std::max(acc, src[j]);
    }
    return static_cast<T>(acc);
  }
}

template <typename T> bool
pimCmdReduction<T>::computeRegion(unsigned index)
{
  const pimObjInfo& objSrc = m_device->getResMgr()->getObjInfo(m_src);
  const pimRegion& srcRegion = objSrc.getRegions()[index];
  PimDataType dataType = objSrc.getDataType();
  unsigned numElementsInRegion = srcRegion.getNumElemInRegion();
  uint64_t elemIdxBegin = srcRegion.getElemIdxBegin();

  // Fast path: dense region directly representable as T*, no ref/dual-contact
  // src object. Handles both non-ranged (m_idxBegin=0, m_idxEnd=max) and
  // ranged reduction by clipping to the overlap of this region and
  // [m_idxBegin, m_idxEnd). All other cases (ref/dual-contact objects, or T
  // not matching the on-disk element size, e.g. narrow-int REDSUM which
  // accumulates into int64_t/uint64_t) fall through to the general loop
  // below unchanged.
  if (!objSrc.isRef() && !objSrc.isDualContactRef()
      && objSrc.getBytesPerElement() == sizeof(T)) {
    uint64_t rangeStart = std::max(elemIdxBegin, m_idxBegin);
    uint64_t rangeEnd = std::min(elemIdxBegin + numElementsInRegion, m_idxEnd);
    if (rangeStart < rangeEnd) {
      const T* src = reinterpret_cast<const T*>(objSrc.getRawDataAt(rangeStart));
      unsigned n = static_cast<unsigned>(rangeEnd - rangeStart);
      switch (m_cmdType) {
        case PimCmdEnum::REDSUM:
        case PimCmdEnum::REDSUM_RANGE:
          m_regionResult[index] += reduceLoop<T, PimCmdEnum::REDSUM>(src, n);
          break;
        case PimCmdEnum::REDMIN:
        case PimCmdEnum::REDMIN_RANGE:
          m_regionResult[index] = std::min(m_regionResult[index], reduceLoop<T, PimCmdEnum::REDMIN>(src, n));
          break;
        case PimCmdEnum::REDMAX:
        case PimCmdEnum::REDMAX_RANGE:
          m_regionResult[index] = std::max(m_regionResult[index], reduceLoop<T, PimCmdEnum::REDMAX>(src, n));
          break;
        default:
          assert(0);
      }
    }
    return true;
  }

  uint64_t currIdx = elemIdxBegin;
  for (unsigned j = 0; j < numElementsInRegion && currIdx < m_idxEnd; ++j) {
    if (currIdx >= m_idxBegin) {
      uint64_t operandBits = objSrc.getElementBits(currIdx);
      bool isFP = pimUtils::isFP(dataType);
      bool isSigned = pimUtils::isSigned(dataType);
      if (!isFP)
      {
        T integerOperand;
        if (isSigned)
        {
          integerOperand = pimUtils::signExt(operandBits, dataType);
        }
        else
        {
          integerOperand = static_cast<T>(operandBits);
        }

        if (m_cmdType == PimCmdEnum::REDSUM || m_cmdType == PimCmdEnum::REDSUM_RANGE)
        {
          m_regionResult[index] += integerOperand;
        }
        else if (m_cmdType == PimCmdEnum::REDMIN || m_cmdType == PimCmdEnum::REDMIN_RANGE)
        {
          m_regionResult[index] = m_regionResult[index] > integerOperand ? integerOperand : m_regionResult[index];
        }
        else if (m_cmdType == PimCmdEnum::REDMAX || m_cmdType == PimCmdEnum::REDMAX_RANGE)
        {
          m_regionResult[index] = m_regionResult[index] < integerOperand ? integerOperand : m_regionResult[index];
        }
      }
      else if (isFP)
      {
        float floatOperand = pimUtils::castBitsToType<float>(operandBits);
        if (m_cmdType == PimCmdEnum::REDSUM || m_cmdType == PimCmdEnum::REDSUM_RANGE)
        {
          m_regionResult[index] += floatOperand;
        }
        else if (m_cmdType == PimCmdEnum::REDMIN || m_cmdType == PimCmdEnum::REDMIN_RANGE)
        {
          m_regionResult[index] = m_regionResult[index] > floatOperand ? floatOperand : m_regionResult[index];
        }
        else if (m_cmdType == PimCmdEnum::REDMAX || m_cmdType == PimCmdEnum::REDMAX_RANGE)
        {
          m_regionResult[index] = m_regionResult[index] < floatOperand ? floatOperand : m_regionResult[index];
        }
      }
      else
      {
        assert(0); // Unexpected data type
      }
    }
    currIdx += 1;
  }
  return true;
}

template <typename T> bool
pimCmdReduction<T>::updateStats() const
{
  const pimObjInfo& objSrc = m_device->getResMgr()->getObjInfo(m_src);
  PimDataType dataType = objSrc.getDataType();
  bool isVLayout = objSrc.isVLayout();

  unsigned numPass = 0;
  if (m_cmdType == PimCmdEnum::REDSUM_RANGE || m_cmdType == PimCmdEnum::REDMIN_RANGE || m_cmdType == PimCmdEnum::REDMAX_RANGE) {
    // determine numPass for ranged reduction
    std::unordered_map<PimCoreId, unsigned> activeRegionPerCore;
    uint64_t index = 0;
    for (const auto& region : objSrc.getRegions()) {
      PimCoreId coreId = region.getCoreId();
      unsigned numElementsInRegion = region.getNumElemInRegion();
      bool isActive = index < m_idxEnd && index + numElementsInRegion - 1 >= m_idxBegin;
      if (isActive) {
        activeRegionPerCore[coreId]++;
      }
      index += numElementsInRegion;
    }
    for (const auto& [coreId, count] : activeRegionPerCore) {
      if (numPass < count) {
        numPass = count;
      }
    }
  } else {
    numPass = objSrc.getMaxNumRegionsPerCore();
  }

  pimeval::perfEnergy mPerfEnergy = pimSim::get()->getPerfEnergyModel()->getPerfEnergyForReduction(m_cmdType, objSrc, numPass);
  pimSim::get()->getStatsMgr()->recordCmd(getName(dataType, isVLayout), mPerfEnergy);
  return true;
}

//! @brief  PIM CMD: broadcast a value to all elements
bool
pimCmdBroadcast::execute()
{
  if (m_debugCmds) {
    std::printf("PIM-Cmd: %s (obj id %d value %" PRIu64 ")\n", getName().c_str(), m_dest, m_signExtBits);
  }

  if (!sanityCheck()) {
    return false;
  }

  const pimObjInfo& objDest = m_device->getResMgr()->getObjInfo(m_dest);
  unsigned numRegions = objDest.getRegions().size();
  computeAllRegions(numRegions);

  if (pimSim::get()->getDeviceType() != PIM_FUNCTIONAL) {
    const pimObjInfo &objDest = m_device->getResMgr()->getObjInfo(m_dest);
    objDest.syncToSimulatedMem();
  }

  updateStats();
  return true;
}

//! @brief  PIM CMD: broadcast a value to all elements - sanity check
bool
pimCmdBroadcast::sanityCheck() const
{
  pimResMgr* resMgr = m_device->getResMgr();
  if (!isValidObjId(resMgr, m_dest)) {
    return false;
  }
  return true;
}

//! @brief  PIM CMD: broadcast a value to all elements - compute region
bool
pimCmdBroadcast::computeRegion(unsigned index)
{
  pimObjInfo& objDest = m_device->getResMgr()->getObjInfo(m_dest);
  const pimRegion& destRegion = objDest.getRegions()[index];

  uint64_t elemIdxBegin = destRegion.getElemIdxBegin();
  unsigned numElementsInRegion = destRegion.getNumElemInRegion();

  for (unsigned j = 0; j < numElementsInRegion; ++j) {
    objDest.setElement(elemIdxBegin + j, m_signExtBits);
  }
  return true;
}

//! @brief  PIM CMD: broadcast a value to all elements - update stats
bool
pimCmdBroadcast::updateStats() const
{
  const pimObjInfo& objDest = m_device->getResMgr()->getObjInfo(m_dest);
  PimDataType dataType = objDest.getDataType();
  bool isVLayout = objDest.isVLayout();

  pimeval::perfEnergy mPerfEnergy = pimSim::get()->getPerfEnergyModel()->getPerfEnergyForBroadcast(m_cmdType, objDest);
  pimSim::get()->getStatsMgr()->recordCmd(getName(dataType, isVLayout), mPerfEnergy);
  return true;
}


//! @brief  PIM CMD: rotate right/left
bool
pimCmdRotate::execute()
{
  if (m_debugCmds) {
    std::printf("PIM-Cmd: %s (obj id %d)\n", getName().c_str(), m_src);
  }

  if (!sanityCheck()) {
    return false;
  }

  if (pimSim::get()->getDeviceType() != PIM_FUNCTIONAL) {
    pimObjInfo &objSrc = m_device->getResMgr()->getObjInfo(m_src);
    objSrc.syncFromSimulatedMem();
  }

  pimObjInfo& objSrc = m_device->getResMgr()->getObjInfo(m_src);
  unsigned numRegions = objSrc.getRegions().size();
  m_regionBoundary.resize(numRegions, 0);

  computeAllRegions(numRegions);

  // handle region boundaries
  if (m_cmdType == PimCmdEnum::ROTATE_ELEM_R || m_cmdType == PimCmdEnum::SHIFT_ELEM_R) {
    for (unsigned i = 0; i < numRegions; ++i) {
      const pimRegion &srcRegion = objSrc.getRegions()[i];
      uint64_t elemIdxBegin = srcRegion.getElemIdxBegin();
      uint64_t val = 0;
      if (i == 0 && m_cmdType == PimCmdEnum::ROTATE_ELEM_R) {
        val = m_regionBoundary[numRegions - 1];
      } else if (i > 0) {
        val = m_regionBoundary[i - 1];
      }
      objSrc.setElement(elemIdxBegin, val);
    }
  } else if (m_cmdType == PimCmdEnum::ROTATE_ELEM_L || m_cmdType == PimCmdEnum::SHIFT_ELEM_L) {
    for (unsigned i = 0; i < numRegions; ++i) {
      const pimRegion &srcRegion = objSrc.getRegions()[i];
      unsigned numElementsInRegion = srcRegion.getNumElemInRegion();
      uint64_t elemIdxBegin = srcRegion.getElemIdxBegin();
      uint64_t val = 0;
      if (i == numRegions - 1 && m_cmdType == PimCmdEnum::ROTATE_ELEM_L) {
        val = m_regionBoundary[0];
      } else if (i < numRegions - 1) {
        val = m_regionBoundary[i + 1];
      }
      objSrc.setElement(elemIdxBegin + numElementsInRegion - 1, val);
    }
  } else {
    assert(0);
  }

  if (pimSim::get()->getDeviceType() != PIM_FUNCTIONAL) {
    const pimObjInfo &objSrc = m_device->getResMgr()->getObjInfo(m_src);
    objSrc.syncToSimulatedMem();
  }

  updateStats();
  return true;
}

//! @brief  PIM CMD: rotate right/left - sanity check
bool
pimCmdRotate::sanityCheck() const
{
  pimResMgr* resMgr = m_device->getResMgr();
  if (!isValidObjId(resMgr, m_src)) {
    return false;
  }
  return true;
}

//! @brief  PIM CMD: rotate right/left - compute region
bool
pimCmdRotate::computeRegion(unsigned index)
{
  pimObjInfo& objSrc = m_device->getResMgr()->getObjInfo(m_src);

  const pimRegion& srcRegion = objSrc.getRegions()[index];

  // read out values
  uint64_t elemIdxBegin = srcRegion.getElemIdxBegin();
  unsigned numElementsInRegion = srcRegion.getNumElemInRegion();
  std::vector<uint64_t> regionVector(numElementsInRegion);
  for (unsigned j = 0; j < numElementsInRegion; ++j) {
    regionVector[j] = objSrc.getElementBits(elemIdxBegin + j);
  }

  // perform rotation
  if (m_cmdType == PimCmdEnum::ROTATE_ELEM_R || m_cmdType == PimCmdEnum::SHIFT_ELEM_R) {
    m_regionBoundary[index] = regionVector[numElementsInRegion - 1];
    uint64_t carry = 0;
    for (unsigned j = 0; j < numElementsInRegion; ++j) {
      uint64_t temp = regionVector[j];
      regionVector[j] = carry;
      carry = temp;
    }
  } else if (m_cmdType == PimCmdEnum::ROTATE_ELEM_L || m_cmdType == PimCmdEnum::SHIFT_ELEM_L) {
    m_regionBoundary[index] = regionVector[0];
    uint64_t carry = 0;
    for (int j = numElementsInRegion - 1; j >= 0; --j) {
      uint64_t temp = regionVector[j];
      regionVector[j] = carry;
      carry = temp;
    }
  } else {
    assert(0);
  }

  // write back values
  for (unsigned j = 0; j < numElementsInRegion; ++j) {
    objSrc.setElement(elemIdxBegin + j, regionVector[j]);
  }
  return true;
}

//! @brief  PIM CMD: rotate right/left - update stats
bool
pimCmdRotate::updateStats() const
{
  const pimObjInfo& objSrc = m_device->getResMgr()->getObjInfo(m_src);
  PimDataType dataType = objSrc.getDataType();
  bool isVLayout = objSrc.isVLayout();

  pimeval::perfEnergy mPerfEnergy = pimSim::get()->getPerfEnergyModel()->getPerfEnergyForRotate(m_cmdType, objSrc);
  pimSim::get()->getStatsMgr()->recordCmd(getName(dataType, isVLayout), mPerfEnergy);
  return true;
}

//! @brief  PIM CMD: prefix sum - sanity check
bool
pimCmdPrefixSum::sanityCheck() const
{
  pimResMgr* resMgr = m_device->getResMgr();
  if (!isValidObjId(resMgr, m_src) || !isValidObjId(resMgr, m_dst)) {
    return false;
  }

  if (!(isAssociated(resMgr->getObjInfo(m_src), resMgr->getObjInfo(m_dst)))) {
    return false;
  }
  return true;
}

bool
pimCmdPrefixSum::execute()
{
  if (m_debugCmds) {
    std::printf("PIM-Cmd: %s (obj id %d)\n", getName().c_str(), m_src);
  }

  if (!sanityCheck()) {
    return false;
  }

  if (pimSim::get()->isAnalysisMode()) {
    updateStats();
    return true;
  }

  pimObjInfo &objSrc = m_device->getResMgr()->getObjInfo(m_src);
  pimObjInfo &objDst = m_device->getResMgr()->getObjInfo(m_dst);
  if (pimSim::get()->getDeviceType() != PIM_FUNCTIONAL) {
    objSrc.syncFromSimulatedMem();
  }

  unsigned numRegions = objSrc.getRegions().size();
  PimDataType dataType = objSrc.getDataType();
  m_integerScan = (pimUtils::isSigned(dataType) || pimUtils::isUnsigned(dataType))
      && dataType == objDst.getDataType() && !objSrc.isRef() && !objDst.isRef();
  // numThreads includes the caller. With at most one worker, use one pass.
  // Keep floating point and mixed/reference objects in their original order.
  if (m_integerScan && numRegions > 1 && pimSim::get()->getNumThreads() > 2) {
    // Amortize queue/worker allocation overhead for short regions without
    // changing the shared pool. A few tasks per worker allow load balancing.
    unsigned numTasks = std::min<uint64_t>(numRegions, 4ULL * (pimSim::get()->getNumThreads() - 1));
    m_regionsPerTask = 1 + (numRegions - 1) / numTasks;
    numTasks = 1 + (numRegions - 1) / m_regionsPerTask;
    m_blockOffsets.assign(numTasks, 0);
    m_coarseTasks = true; // each task is a block of many regions
    m_phase = Phase::LocalScan;
    computeAllRegions(numTasks);
    // The short scan of block totals runs on the caller (a single task).
    m_phase = Phase::BlockOffsets;
    computeAllRegions(1);
    m_phase = Phase::AddOffsets;
    computeAllRegions(numTasks);
    m_coarseTasks = false;
  } else {
    m_phase = Phase::Serial;
    computeAllRegions(1);
  }

  if (pimSim::get()->getDeviceType() != PIM_FUNCTIONAL) {
    objDst.syncToSimulatedMem();
  }
  updateStats();
  return true;
}

bool
pimCmdPrefixSum::computeRegion(unsigned index)
{
  if (m_phase == Phase::BlockOffsets) {
    assert(index == 0);
    uint64_t sum = 0;
    for (auto& total : m_blockOffsets) {
      uint64_t next = sum + total;
      total = sum;
      sum = next;
    }
    return true;
  }
  const pimObjInfo& objSrc = m_device->getResMgr()->getObjInfo(m_src);
  pimObjInfo& objDst = m_device->getResMgr()->getObjInfo(m_dst);
  PimDataType dataType = objSrc.getDataType();

  if (m_integerScan) {
    const bool serial = m_phase == Phase::Serial;
    uint64_t begin = 0, end = objSrc.getNumElements();
    if (!serial) {
      const auto& regions = objSrc.getRegions();
      size_t first = size_t(index) * m_regionsPerTask;
      size_t last = std::min(first + m_regionsPerTask, regions.size()) - 1;
      begin = regions[first].getElemIdxBegin();
      end = regions[last].getElemIdxEnd();
    }
    if (m_phase == Phase::AddOffsets) {
      uint64_t offset = m_blockOffsets[index];
      if (offset != 0) {
        for (uint64_t j = begin; j < end; ++j) {
          objDst.setElementBits(j, objDst.getElementBits(j) + offset);
        }
      }
    } else {
      // Unsigned arithmetic gives modular integer sums without signed
      // overflow. Storing truncates to the destination's element width.
      // Read each input before writing so src == dst is safe as well.
      uint64_t sum = 0;
      for (uint64_t j = begin; j < end; ++j) {
        sum += objSrc.getElementBits(j);
        objDst.setElementBits(j, sum);
      }
      if (!serial) {
        m_blockOffsets[index] = sum;
      }
    }
    return true;
  }

  // Floating point retains the original left-to-right additions (including
  // the first-element assignment); mixed types and references use this path.
  for (uint64_t j = 0; j < objSrc.getNumElements(); ++j) {
      if (pimUtils::isSigned(dataType)) {
      uint64_t srcOperandBits = objSrc.getElementBits(j);
      if (j == 0) objDst.setElement(j, pimUtils::signExt(srcOperandBits, dataType));
      else
      {
        uint64_t dstOperandBits = objDst.getElementBits(j-1);
        int64_t operand1 = pimUtils::signExt(srcOperandBits, dataType);
        int64_t operand2 = pimUtils::signExt(dstOperandBits, dataType);
        int64_t result = operand1 + operand2;
        objDst.setElement(j, result);
      }
    } else if (pimUtils::isUnsigned(dataType)) {
      uint64_t unsignedOperand1 = objSrc.getElementBits(j);
      if (j == 0) objDst.setElement(j, unsignedOperand1);
      else {
        uint64_t unsignedOperand2 = objDst.getElementBits(j-1);
        uint64_t result = unsignedOperand1 + unsignedOperand2;
        objDst.setElement(j, result);
      }
    } else if (pimUtils::isFP(dataType)) {
      uint64_t operandBits1 = objSrc.getElementBits(j);
      float floatOperand1 = pimUtils::castBitsToType<float>(operandBits1);
      if (j == 0) objDst.setElement(j, floatOperand1);
      else {
        uint64_t operandBits2 = objDst.getElementBits(j-1);
        float floatOperand2 = pimUtils::castBitsToType<float>(operandBits2);
        float result = floatOperand1 + floatOperand2;
        objDst.setElement(j, result);
      }
    } else {
      assert(0); // todo: data type
    }
  }
  return true;
}

bool
pimCmdPrefixSum::updateStats() const
{
  const pimObjInfo& objSrc = m_device->getResMgr()->getObjInfo(m_src);
  PimDataType dataType = objSrc.getDataType();
  bool isVLayout = objSrc.isVLayout();
  pimeval::perfEnergy mPerfEnergy = pimSim::get()->getPerfEnergyModel()->getPerfEnergyForPrefixSum(m_cmdType, objSrc);
  pimSim::get()->getStatsMgr()->recordCmd(getName(dataType, isVLayout), mPerfEnergy);
  return true;
}

//! @brief  PIM CMD: MAC - sanity check
template <typename T> bool
pimCmdMAC<T>::sanityCheck() const
{
  pimResMgr* resMgr = m_device->getResMgr();
  if (m_device->getSimTarget() != PIM_DEVICE_AIM) {
    std::printf("PIM-Error: PIM CMD %s is only supported on AiM.\n", getName().c_str());
    return false;
  }

  if (!isValidObjId(resMgr, m_src1) || !isValidObjId(resMgr, m_src2)) {
    return false;
  }

  if (!m_device->getResMgr()->getObjInfo(m_src2).isBuffer()) {
    std::printf("PIM-Error: PIM CMD %s requires source object %d to be buffers\n", getName().c_str(), m_src2);
    return false;
  }

  if (m_device->getResMgr()->getObjInfo(m_src1).getDataType() != m_device->getResMgr()->getObjInfo(m_src2).getDataType()) {
    std::printf("PIM-Error: PIM command %s does not support mixed data types.\n", getName().c_str());
    return false;
  }

  return true;
}

template <typename T> bool
pimCmdMAC<T>::execute()
{
  if (m_debugCmds) {
    std::printf("PIM-Cmd: %s (obj id %d and obj id %d)\n", getName().c_str(), m_src1, m_src2);
  }

  if (!sanityCheck()) {
    return false;
  }

  pimObjInfo &objSrc1 = m_device->getResMgr()->getObjInfo(m_src1);
  pimObjInfo &objSrc2 = m_device->getResMgr()->getObjInfo(m_src2);
  if (pimSim::get()->getDeviceType() != PIM_FUNCTIONAL) {
    objSrc1.syncFromSimulatedMem();
    objSrc2.syncFromSimulatedMem();
  }

  unsigned numRegions = objSrc1.getRegions().size();
  for (unsigned i = 0; i < numRegions; ++i) {
    m_regionResult.resize(numRegions, 0);
  }
  computeAllRegions(numRegions);
  
  //reduction
  for (unsigned i = 0; i < numRegions; ++i) {
    if (std::is_integral_v<T> && std::is_signed_v<T>)
    {
      switch (objSrc1.getDataType())
      {
      case PIM_INT8:
        static_cast<int8_t *>(m_dest)[objSrc1.getRegions()[i].getCoreId()] += static_cast<int8_t>(m_regionResult[i]);
        break;
      case PIM_INT16:
        static_cast<int16_t *>(m_dest)[objSrc1.getRegions()[i].getCoreId()] += static_cast<int16_t>(m_regionResult[i]);
        break;
      case PIM_INT32:
        static_cast<int32_t *>(m_dest)[objSrc1.getRegions()[i].getCoreId()] += static_cast<int32_t>(m_regionResult[i]);
        break;
      case PIM_INT64:
        static_cast<int64_t *>(m_dest)[objSrc1.getRegions()[i].getCoreId()] += static_cast<int64_t>(m_regionResult[i]);
        break;
      default:
        break;
      }
    }
    else if (std::is_integral_v<T> && std::is_unsigned_v<T>)
    {
      switch (objSrc1.getDataType())
      {
      case PIM_UINT8:
        static_cast<int8_t *>(m_dest)[objSrc1.getRegions()[i].getCoreId()] += static_cast<int8_t>(m_regionResult[i]);
        break;
      case PIM_UINT16:
        static_cast<int16_t *>(m_dest)[objSrc1.getRegions()[i].getCoreId()] += static_cast<int16_t>(m_regionResult[i]);
        break;
      case PIM_UINT32:
        static_cast<int32_t *>(m_dest)[objSrc1.getRegions()[i].getCoreId()] += static_cast<int32_t>(m_regionResult[i]);
        break;
      case PIM_UINT64:
        static_cast<int64_t *>(m_dest)[objSrc1.getRegions()[i].getCoreId()] += static_cast<int64_t>(m_regionResult[i]);
        break;
      default:
        break;
      }
    }
    else
    {
      static_cast<float *>(m_dest)[objSrc1.getRegions()[i].getCoreId()] += static_cast<float>(m_regionResult[i]);
    }
  }
  updateStats();
  return true;
}

// Templated, branch-free per-element MAC (dot-product) loops intended to
// auto-vectorize for the narrow fast-path cases handled in
// pimCmdMAC<T>::computeRegion below. Integer paths use 4 independent partial
// accumulators to break the single multiply-add dependency chain and expose
// instruction-level parallelism; the FP path uses one accumulator only,
// since float addition is not associative and splitting it would change
// results at the bit level (same rule as the reduction fast path above).
template<typename T>
static T macLoopInt(const T* a, const T* b, unsigned n) {
  // Accumulate in the unsigned counterpart of T: the general loop multiplies
  // and accumulates in 64 bits and truncates on store into a T accumulator,
  // which is the same modulo 2^N result, but computing it in unsigned avoids
  // signed-overflow UB.
  using U = std::make_unsigned_t<T>;
  // 8/16-bit operands promote to signed int, so a 16-bit product can exceed
  // INT_MAX (UB). Multiply in unsigned int instead; the low bits are unchanged.
  using UP = std::conditional_t<(sizeof(U) < sizeof(unsigned)), unsigned, U>;
  U acc0 = U(0), acc1 = U(0), acc2 = U(0), acc3 = U(0);
  unsigned n4 = n - (n % 4);
  unsigned j = 0;
  for (; j < n4; j += 4) {
    acc0 += static_cast<U>(static_cast<UP>(a[j]) * static_cast<UP>(b[j]));
    acc1 += static_cast<U>(static_cast<UP>(a[j + 1]) * static_cast<UP>(b[j + 1]));
    acc2 += static_cast<U>(static_cast<UP>(a[j + 2]) * static_cast<UP>(b[j + 2]));
    acc3 += static_cast<U>(static_cast<UP>(a[j + 3]) * static_cast<UP>(b[j + 3]));
  }
  U acc = static_cast<U>((acc0 + acc1) + (acc2 + acc3));
  for (; j < n; ++j) acc += static_cast<U>(static_cast<UP>(a[j]) * static_cast<UP>(b[j]));
  return static_cast<T>(acc);
}

template<typename T>
static T macLoopFP(const T* a, const T* b, unsigned n) {
  T acc = T(0);
  for (unsigned j = 0; j < n; ++j) acc += a[j] * b[j];
  return acc;
}

template <typename T> bool
pimCmdMAC<T>::computeRegion(unsigned index)
{
  //TODO: Make it parallel
  const pimObjInfo& objSrc1 = m_device->getResMgr()->getObjInfo(m_src1);
  const pimObjInfo& objSrc2 = m_device->getResMgr()->getObjInfo(m_src2);

  const pimRegion& src1Region = objSrc1.getRegions()[index];
  PimDataType dataType = objSrc1.getDataType();
  uint64_t elemIdxBegin = src1Region.getElemIdxBegin();
  unsigned numElementsInRegion = src1Region.getNumElemInRegion();

  // Fast path: dense region directly representable as T*, no ref/dual-contact
  // objects. Note: src2 is a reusable "buffer" object, and the existing
  // scalar code below indexes it locally (buffer[j]) for signed types but
  // globally (buffer[elemIdxBegin + j]) for unsigned/FP types -- an existing
  // asymmetry in this file. It is reproduced here exactly (not "fixed") to
  // preserve semantics; tests/test-buffer exercises the signed/local case.
  bool typeMatchesT;
  if constexpr (std::is_floating_point_v<T>) typeMatchesT = pimUtils::isFP(dataType);
  else if constexpr (std::is_signed_v<T>) typeMatchesT = pimUtils::isSigned(dataType);
  else typeMatchesT = pimUtils::isUnsigned(dataType);

  if (!objSrc1.isRef() && !objSrc1.isDualContactRef()
      && !objSrc2.isRef() && !objSrc2.isDualContactRef()
      && objSrc1.getBytesPerElement() == sizeof(T)
      && objSrc2.getBytesPerElement() == sizeof(T)
      && typeMatchesT) {
    const T* a = reinterpret_cast<const T*>(objSrc1.getRawDataAt(elemIdxBegin));
    if constexpr (std::is_floating_point_v<T>) {
      const T* b = reinterpret_cast<const T*>(objSrc2.getRawDataAt(elemIdxBegin));
      m_regionResult[index] += macLoopFP<T>(a, b, numElementsInRegion);
    } else if constexpr (std::is_signed_v<T>) {
      const T* b = reinterpret_cast<const T*>(objSrc2.getRawDataAt(0));
      m_regionResult[index] += macLoopInt<T>(a, b, numElementsInRegion);
    } else {
      const T* b = reinterpret_cast<const T*>(objSrc2.getRawDataAt(elemIdxBegin));
      m_regionResult[index] += macLoopInt<T>(a, b, numElementsInRegion);
    }
    return true;
  }

  for (uint64_t j = 0; j < numElementsInRegion; ++j) {
    uint64_t elemIdx = elemIdxBegin + j;
    if (pimUtils::isSigned(dataType)) {
      uint64_t operandBits1 = objSrc1.getElementBits(elemIdx);
      uint64_t operandBits2 = objSrc2.getElementBits(j);
      int64_t operand1 = pimUtils::signExt(operandBits1, dataType);
      int64_t operand2 = pimUtils::signExt(operandBits2, dataType);
      m_regionResult[index] += operand1 * operand2;
    } else if (pimUtils::isUnsigned(dataType)) {
      uint64_t unsignedOperand1 = objSrc1.getElementBits(elemIdx);
      uint64_t unsignedOperand2 = objSrc2.getElementBits(elemIdx);
      m_regionResult[index] += unsignedOperand1 * unsignedOperand2;
    } else if (pimUtils::isFP(dataType)) {
      uint64_t operandBits1 = objSrc1.getElementBits(elemIdx);
      uint64_t operandBits2 = objSrc2.getElementBits(elemIdx);
      float floatOperand1 = pimUtils::castBitsToType<float>(operandBits1);
      float floatOperand2 = pimUtils::castBitsToType<float>(operandBits2);
      m_regionResult[index] += floatOperand1 * floatOperand2;
    } else {
      assert(0); // todo: data type
    }
  }
  return true;
}

template <typename T> bool
pimCmdMAC<T>::updateStats() const
{
  const pimObjInfo& objSrc = m_device->getResMgr()->getObjInfo(m_src1);
  PimDataType dataType = objSrc.getDataType();
  bool isVLayout = objSrc.isVLayout();
  pimeval::perfEnergy mPerfEnergy = pimSim::get()->getPerfEnergyModel()->getPerfEnergyForMac(m_cmdType, objSrc);
  pimSim::get()->getStatsMgr()->recordCmd(getName(dataType, isVLayout), mPerfEnergy);
  return true;
}

//! @brief  Pim CMD: BitSIMD-V: Read a row to SA
bool
pimCmdReadRowToSa::execute()
{
  if (m_debugCmds) {
    std::printf("PIM-MicroOp: BitSIMD-V ReadRowToSa (obj id %d ofst %u)\n", m_objId, m_ofst);
  }

  pimResMgr* resMgr = m_device->getResMgr();
  const pimObjInfo& objSrc = resMgr->getObjInfo(m_objId);
  for (unsigned i = 0; i < objSrc.getRegions().size(); ++i) {
    const pimRegion& srcRegion = objSrc.getRegions()[i];
    if (m_ofst >= srcRegion.getNumAllocRows()) {
      std::printf("PIM-Error: Row offset %u out of range [0, %u)\n", m_ofst, srcRegion.getNumAllocRows());
      return false;
    }
    PimCoreId coreId = srcRegion.getCoreId();
    m_device->getCore(coreId).readRow(srcRegion.getRowIdx() + m_ofst);
  }

  // Update stats
  pimeval::perfEnergy prfEnrgy;
  pimSim::get()->getStatsMgr()->recordCmd(getName(), prfEnrgy);
  return true;
}

//! @brief  Pim CMD: BitSIMD-V: Write SA to a row
bool
pimCmdWriteSaToRow::execute()
{
  if (m_debugCmds) {
    std::printf("PIM-MicroOp: BitSIMD-V WriteSaToRow (obj id %d ofst %u)\n", m_objId, m_ofst);
  }

  pimResMgr* resMgr = m_device->getResMgr();
  const pimObjInfo& objSrc = resMgr->getObjInfo(m_objId);
  for (unsigned i = 0; i < objSrc.getRegions().size(); ++i) {
    const pimRegion& srcRegion = objSrc.getRegions()[i];
    if (m_ofst >= srcRegion.getNumAllocRows()) {
      std::printf("PIM-Error: Row offset %u out of range [0, %u)\n", m_ofst, srcRegion.getNumAllocRows());
      return false;
    }
    PimCoreId coreId = srcRegion.getCoreId();
    m_device->getCore(coreId).writeRow(srcRegion.getRowIdx() + m_ofst);
  }

  // Update stats
  pimeval::perfEnergy prfEnrgy;
  pimSim::get()->getStatsMgr()->recordCmd(getName(), prfEnrgy);
  return true;
}

//! @brief  Pim CMD: BitSIMD-V: Row reg operations
bool
pimCmdRRegOp::execute()
{
  if (m_debugCmds) {
    std::printf("PIM-MicroOp: BitSIMD-V %s (obj-id %d dest-reg %d src-reg %d %d %d val %d)\n",
                getName().c_str(), m_objId, m_dest, m_src1, m_src2, m_src3, m_val);
  }

  pimResMgr* resMgr = m_device->getResMgr();
  const pimObjInfo& refObj = resMgr->getObjInfo(m_objId);
  for (unsigned i = 0; i < refObj.getRegions().size(); ++i) {
    const pimRegion& refRegion = refObj.getRegions()[i];
    PimCoreId coreId = refRegion.getCoreId();
    for (unsigned j = 0; j < m_device->getNumCols(); j++) {
      switch (m_cmdType) {
      case PimCmdEnum::RREG_MOV:
      {
        m_device->getCore(coreId).getRowReg(m_dest)[j] = m_device->getCore(coreId).getRowReg(m_src1)[j];
        break;
      }
      case PimCmdEnum::RREG_SET:
      {
        m_device->getCore(coreId).getRowReg(m_dest)[j] = m_val;
        break;
      }
      case PimCmdEnum::RREG_NOT:
      {
        bool src = m_device->getCore(coreId).getRowReg(m_src1)[j];
        m_device->getCore(coreId).getRowReg(m_dest)[j] = !src;
        break;
      }
      case PimCmdEnum::RREG_AND:
      {
        bool src1 = m_device->getCore(coreId).getRowReg(m_src1)[j];
        bool src2 = m_device->getCore(coreId).getRowReg(m_src2)[j];
        m_device->getCore(coreId).getRowReg(m_dest)[j] = (src1 & src2);
        break;
      }
      case PimCmdEnum::RREG_OR:
      {
        bool src1 = m_device->getCore(coreId).getRowReg(m_src1)[j];
        bool src2 = m_device->getCore(coreId).getRowReg(m_src2)[j];
        m_device->getCore(coreId).getRowReg(m_dest)[j] = src1 | src2;
        break;
      }
      case PimCmdEnum::RREG_NAND:
      {
        bool src1 = m_device->getCore(coreId).getRowReg(m_src1)[j];
        bool src2 = m_device->getCore(coreId).getRowReg(m_src2)[j];
        m_device->getCore(coreId).getRowReg(m_dest)[j] = !(src1 & src2);
        break;
      }
      case PimCmdEnum::RREG_NOR:
      {
        bool src1 = m_device->getCore(coreId).getRowReg(m_src1)[j];
        bool src2 = m_device->getCore(coreId).getRowReg(m_src2)[j];
        m_device->getCore(coreId).getRowReg(m_dest)[j] = !(src1 | src2);
        break;
      }
      case PimCmdEnum::RREG_XOR:
      {
        bool src1 = m_device->getCore(coreId).getRowReg(m_src1)[j];
        bool src2 = m_device->getCore(coreId).getRowReg(m_src2)[j];
        m_device->getCore(coreId).getRowReg(m_dest)[j] = src1 ^ src2;
        break;
      }
      case PimCmdEnum::RREG_XNOR:
      {
        bool src1 = m_device->getCore(coreId).getRowReg(m_src1)[j];
        bool src2 = m_device->getCore(coreId).getRowReg(m_src2)[j];
        m_device->getCore(coreId).getRowReg(m_dest)[j] = !(src1 ^ src2);
        break;
      }
      case PimCmdEnum::RREG_MAJ:
      {
        bool src1 = m_device->getCore(coreId).getRowReg(m_src1)[j];
        bool src2 = m_device->getCore(coreId).getRowReg(m_src2)[j];
        bool src3 = m_device->getCore(coreId).getRowReg(m_src3)[j];
        m_device->getCore(coreId).getRowReg(m_dest)[j] =
            ((src1 & src2) || (src1 & src3) || (src2 & src3));
        break;
      }
      case PimCmdEnum::RREG_SEL:
      {
        bool cond = m_device->getCore(coreId).getRowReg(m_src1)[j];
        bool src2 = m_device->getCore(coreId).getRowReg(m_src2)[j];
        bool src3 = m_device->getCore(coreId).getRowReg(m_src3)[j];
        m_device->getCore(coreId).getRowReg(m_dest)[j] = (cond ? src2 : src3);
        break;
      }
      default:
        std::printf("PIM-Error: Unexpected cmd type %d\n", static_cast<int>(m_cmdType));
        assert(0);
      }
    }
  }

  // Update stats
  pimeval::perfEnergy prfEnrgy;
  pimSim::get()->getStatsMgr()->recordCmd(getName(), prfEnrgy);
  return true;
}


//! @brief  Pim CMD: BitSIMD-V: row reg rotate right/left by one step
bool
pimCmdRRegRotate::execute()
{
  if (m_debugCmds) {
    std::printf("PIM-MicroOp: BitSIMD-V %s (obj-id %d src-reg %d)\n", getName().c_str(), m_objId, m_dest);
  }

  pimResMgr* resMgr = m_device->getResMgr();
  const pimObjInfo& objSrc = resMgr->getObjInfo(m_objId);
  if (m_cmdType == PimCmdEnum::RREG_ROTATE_R) {  // Right Rotate
    bool prevVal = 0;
    for (unsigned i = 0; i < objSrc.getRegions().size(); ++i) {
      const pimRegion &srcRegion = objSrc.getRegions()[i];
      PimCoreId coreId = srcRegion.getCoreId();
      for (unsigned j = 0; j < srcRegion.getNumAllocCols(); ++j) {
        unsigned colIdx = srcRegion.getColIdx() + j;
        bool tmp = m_device->getCore(coreId).getRowReg(m_dest)[colIdx];
        m_device->getCore(coreId).getRowReg(m_dest)[colIdx] = prevVal;
        prevVal = tmp;
      }
    }
    // write the last val to the first place
    const pimRegion &firstRegion = objSrc.getRegions().front();
    PimCoreId firstCoreId = firstRegion.getCoreId();
    unsigned firstColIdx = firstRegion.getColIdx();
    m_device->getCore(firstCoreId).getRowReg(m_dest)[firstColIdx] = prevVal;
  } else if (m_cmdType == PimCmdEnum::RREG_ROTATE_L) {  // Left Rotate
    bool prevVal = 0;
    for (unsigned i = objSrc.getRegions().size(); i > 0; --i) {
      const pimRegion &srcRegion = objSrc.getRegions()[i - 1];
      PimCoreId coreId = srcRegion.getCoreId();
      for (unsigned j = srcRegion.getNumAllocCols(); j > 0; --j) {
        unsigned colIdx = srcRegion.getColIdx() + j - 1;
        bool tmp = m_device->getCore(coreId).getRowReg(m_dest)[colIdx];
        m_device->getCore(coreId).getRowReg(m_dest)[colIdx] = prevVal;
        prevVal = tmp;
      }
    }
    // write the first val to the last place
    const pimRegion &lastRegion = objSrc.getRegions().back();
    PimCoreId lastCoreId = lastRegion.getCoreId();
    unsigned lastColIdx = lastRegion.getColIdx() + lastRegion.getNumAllocCols() - 1;
    m_device->getCore(lastCoreId).getRowReg(m_dest)[lastColIdx] = prevVal;
  }

  // Update stats
  pimeval::perfEnergy prfEnrgy;
  pimSim::get()->getStatsMgr()->recordCmd(getName(), prfEnrgy);
  return true;
}

//! @brief  Pim CMD: SIMDRAM: Analog based multi-row AP and AAP
bool
pimCmdAnalogAAP::execute()
{
  if (m_debugCmds) {
    printDebugInfo();
  }

  if (m_srcRows.empty()) {
    return false;
  }

  pimResMgr* resMgr = m_device->getResMgr();
  const pimObjInfo& objSrc = resMgr->getObjInfo(m_srcRows[0].first);

  // 1st activate: compute majority
  std::unordered_set<unsigned> visitedRows;
  for (unsigned i = 0; i < objSrc.getRegions().size(); ++i) {
    const pimRegion& srcRegion = objSrc.getRegions()[i];
    PimCoreId coreId = srcRegion.getCoreId();
    pimCore &core = m_device->getCore(coreId);

    std::vector<std::pair<unsigned, bool>> rowIdxs;
    for (const auto& objOfst : m_srcRows) {
      if (!isValidObjId(resMgr, objOfst.first)) {
        return false;
      }
      const pimObjInfo& obj = resMgr->getObjInfo(objOfst.first);
      if (!isAssociated(objSrc, obj)) {
        return false;
      }
      unsigned ofst = objOfst.second;
      unsigned idx = obj.getRegions()[i].getRowIdx() + ofst;
      bool isDCCN = obj.isDualContactRef();
      rowIdxs.emplace_back(idx, isDCCN);
      if (i == 0) { // sanity check
        if (visitedRows.find(idx) == visitedRows.end()) {
          visitedRows.insert(idx);
        } else {
          std::printf("PIM-Error: Cannot access same src row multiple times during AP/AAP\n");
          return false;
        }
      }
    }
    core.readMultiRows(rowIdxs);
  }

  // 2nd activate: write multiple rows
  if (!m_destRows.empty()) {
    for (unsigned i = 0; i < objSrc.getRegions().size(); ++i) {
      const pimRegion& srcRegion = objSrc.getRegions()[i];
      PimCoreId coreId = srcRegion.getCoreId();
      pimCore &core = m_device->getCore(coreId);

      std::vector<std::pair<unsigned, bool>> rowIdxs;
      for (const auto& objOfst : m_destRows) {
        if (!isValidObjId(resMgr, objOfst.first)) {
          return false;
        }
        const pimObjInfo& obj = resMgr->getObjInfo(objOfst.first);
        if (!isAssociated(objSrc, obj)) {
          return false;
        }
        unsigned ofst = objOfst.second;
        unsigned idx = obj.getRegions()[i].getRowIdx() + ofst;
        bool isDCCN = obj.isDualContactRef();
        rowIdxs.emplace_back(idx, isDCCN);
        if (i == 0) { // sanity check
          if (visitedRows.find(idx) == visitedRows.end()) {
            visitedRows.insert(idx);
          } else {
            std::printf("PIM-Error: Cannot access same src/dest row multiple times during AP/AAP\n");
            return false;
          }
        }
      }
      core.writeMultiRows(rowIdxs);
    }
  }

  // Update stats
  std::string cmdName = getName();
  cmdName += "@" + std::to_string(m_srcRows.size()) + "," + std::to_string(m_destRows.size());
  pimeval::perfEnergy prfEnrgy;
  pimSim::get()->getStatsMgr()->recordCmd(cmdName, prfEnrgy);
  return true;
}

//! @brief  Pim CMD: SIMDRAM: AP/AAP debug info
void
pimCmdAnalogAAP::printDebugInfo() const
{
  std::string msg;
  for (const auto &kv : m_srcRows) {
    msg += " " + std::to_string(kv.first) + "[" + std::to_string(kv.second) + "]";
  }
  if (!m_destRows.empty()) {
    msg += " ->";
  }
  for (const auto &kv : m_destRows) {
    msg += " " + std::to_string(kv.first) + "[" + std::to_string(kv.second) + "]";
  }
  std::printf("PIM-MicroOp: %s (#src = %lu, #dest = %lu, rows =%s)\n",
              getName().c_str(), m_srcRows.size(), m_destRows.size(), msg.c_str());
}

template class pimCmdReduction<int8_t>;
template class pimCmdReduction<int16_t>;
template class pimCmdReduction<int32_t>;
template class pimCmdReduction<int64_t>;
template class pimCmdReduction<uint8_t>;
template class pimCmdReduction<uint16_t>;
template class pimCmdReduction<uint32_t>;
template class pimCmdReduction<uint64_t>;
template class pimCmdReduction<float>;

template class pimCmdMAC<int8_t>;
template class pimCmdMAC<int16_t>;
template class pimCmdMAC<int32_t>;
template class pimCmdMAC<int64_t>;
template class pimCmdMAC<uint8_t>;
template class pimCmdMAC<uint16_t>;
template class pimCmdMAC<uint32_t>;
template class pimCmdMAC<uint64_t>;
template class pimCmdMAC<float>;
