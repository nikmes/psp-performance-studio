#include <doctest/doctest.h>

#include <string>
#include <vector>

#include "options.hpp"
#include "result.hpp"
#include "sha256.hpp"

namespace {

using pspstudio::usbmark::RunResult;
using pspstudio::usbmark::Summary;

const char* kSample = R"(result=ok
direction=read
block_bytes=65536
total_bytes=4194304
bytes_moved=3670016
blocks=64
samples=56
elapsed_us=113969
mib_per_s=30.710
min_us=1980
p50_us=2027
p95_us=2210
p99_us=2280
max_us=2400
errors=0
sequence_gaps=0
short_ios=0
warmup_applied=1
done=1
)";

RunResult make_run(double mib, bool ok = true) {
  RunResult run;
  run.ok = ok;
  run.mib_per_s = mib;
  run.elapsed_us = 1000;
  run.bytes_moved = 1024;
  return run;
}

}  // namespace

TEST_CASE("a probe result file parses field by field") {
  RunResult run;
  std::string error;
  REQUIRE(pspstudio::usbmark::parse_result(kSample, run, error));
  CHECK(run.ok);
  CHECK(run.bytes_moved == 3670016);
  CHECK(run.blocks == 64);
  CHECK(run.samples == 56);
  CHECK(run.elapsed_us == 113969);
  CHECK(run.mib_per_s > 30.7);
  CHECK(run.p50_us == 2027);
  CHECK(run.p99_us == 2280);
  CHECK(run.warmup_applied);
}

TEST_CASE("a failed result keeps its reason") {
  RunResult run;
  std::string error;
  const std::string text = "result=fail\nreason=alloc\nblock_bytes=1048576\nfree_mem_start=720896\n";
  REQUIRE(pspstudio::usbmark::parse_result(text, run, error));
  CHECK_FALSE(run.ok);
  CHECK(run.fail_reason == "alloc");
}

TEST_CASE("text without a result line is rejected, not guessed") {
  RunResult run;
  std::string error;
  CHECK_FALSE(pspstudio::usbmark::parse_result("abc=1\n", run, error));
  CHECK_FALSE(error.empty());
}

TEST_CASE("an ok result with no bytes is rejected") {
  RunResult run;
  std::string error;
  CHECK_FALSE(
      pspstudio::usbmark::parse_result("result=ok\nelapsed_us=0\nbytes_moved=0\n", run, error));
}

TEST_CASE("the summary uses the median of run medians and its spread") {
  std::vector<RunResult> runs = {make_run(30.0), make_run(30.6), make_run(30.3)};
  const Summary summary = pspstudio::usbmark::summarize(runs);
  CHECK(summary.usable_runs == 3);
  CHECK(summary.median_mib_s == doctest::Approx(30.3));
  CHECK(summary.spread_pct < 5.0);
  CHECK(summary.publishable);
}

TEST_CASE("fewer than three runs are not publishable") {
  std::vector<RunResult> runs = {make_run(30.0), make_run(30.1)};
  CHECK_FALSE(pspstudio::usbmark::summarize(runs).publishable);
}

TEST_CASE("a spread above five percent is not publishable") {
  std::vector<RunResult> runs = {make_run(26.0), make_run(30.0), make_run(26.1)};
  const Summary summary = pspstudio::usbmark::summarize(runs);
  CHECK(summary.spread_pct > 5.0);
  CHECK_FALSE(summary.publishable);
}

TEST_CASE("failed runs are excluded from the median") {
  std::vector<RunResult> runs = {make_run(30.0), make_run(0.0, false), make_run(30.2),
                                 make_run(30.1)};
  const Summary summary = pspstudio::usbmark::summarize(runs);
  CHECK(summary.usable_runs == 3);
  CHECK(summary.median_mib_s == doctest::Approx(30.1));
}

TEST_CASE("the pattern matches what the probe verifies") {
  const std::string bytes = pspstudio::usbmark::pattern_bytes(300);
  REQUIRE(bytes.size() == 300);
  for (std::size_t i = 0; i < bytes.size(); ++i) {
    CHECK(static_cast<unsigned char>(bytes[i]) == ((i * 31u + 7u) & 0xFFu));
  }
}

TEST_CASE("sha256 matches the published vectors") {
  using pspstudio::usbmark::sha256_hex;
  CHECK(sha256_hex("") ==
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
  CHECK(sha256_hex("abc") ==
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
  CHECK(sha256_hex(std::string(55, 'a')) ==
        "9f4390f8d30c2dd92ec9f095b65e2b9ae9b0a925a5258e241c9f1e910f734318");
  CHECK(sha256_hex(std::string(64, 'a')) ==
        "ffe054fe7ae0cb6dc65c3af9b61d5209f439851db43d0ba5997337df154668eb");
  CHECK(sha256_hex(std::string(65, 'a')) ==
        "635361c48bb9eab14198e76ea8ab7f1a41685d6ad62aa9146d301d4f17eb0ae0");
}

TEST_CASE("the JSON document carries the contract fields") {
  std::vector<RunResult> runs = {make_run(30.0), make_run(30.2), make_run(30.1)};
  for (std::size_t i = 0; i < runs.size(); ++i) {
    runs[i].index = static_cast<int>(i) + 1;
  }
  pspstudio::usbmark::Options options;
  options.device = "psp-street";
  options.port = 10000;
  options.block_bytes = 65536;
  options.repeats = 3;

  pspstudio::usbmark::Environment environment;
  environment.probe_sha256 = "deadbeef";
  environment.bridge_root = "/tmp/root";
  environment.host_os = "Linux test";
  environment.started_utc = "2026-11-28T00:00:00Z";

  const std::string json =
      pspstudio::usbmark::to_json(options, runs, pspstudio::usbmark::summarize(runs),
                                  environment);
  CHECK(json.find("\"schema_version\": 1") != std::string::npos);
  CHECK(json.find("\"label\": \"psp-street\"") != std::string::npos);
  CHECK(json.find("\"probe_sha256\": \"deadbeef\"") != std::string::npos);
  CHECK(json.find("\"block_bytes\": 65536") != std::string::npos);
  CHECK(json.find("\"mib_per_s_median\"") != std::string::npos);
  CHECK(json.find("\"publishable\": true") != std::string::npos);
  CHECK(json.find("\"index\": 3") != std::string::npos);
}
