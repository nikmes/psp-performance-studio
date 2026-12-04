#include "pspstudio/analysis/usb.hpp"

namespace pspstudio::analysis {

TransferBudget transfer_budget(std::uint64_t bytes, double mib_per_second) {
  TransferBudget budget;
  if (mib_per_second <= 0.0) {
    return budget;
  }
  const double bytes_per_second = mib_per_second * 1024.0 * 1024.0;
  budget.transfer_ms = static_cast<double>(bytes) / bytes_per_second * 1000.0;
  budget.percent_of_frame = budget.transfer_ms / TransferBudget::kFrameMs * 100.0;
  return budget;
}

}  // namespace pspstudio::analysis
