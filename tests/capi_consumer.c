/*
 * capi_consumer - uses only the public C header, compiled as C11.
 *
 * Proves the boundary is usable from C: values on the committed fixtures must
 * match the numbers the CLI reports, capacities truncate with a reported count,
 * and the live session walks live -> stale -> stopped with an injected clock.
 * Any mismatch exits non-zero.
 */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "pspstudio/capi/pspstudio.h"

static int failures = 0;

static void check(int condition, const char* what) {
  if (!condition) {
    printf("FAIL %s\n", what);
    ++failures;
  } else {
    printf("ok %s\n", what);
  }
}

static void check_u32(uint32_t actual, uint32_t expected, const char* what) {
  if (actual != expected) {
    printf("FAIL %s: got %u expected %u\n", what, actual, expected);
    ++failures;
  } else {
    printf("ok %s = %u\n", what, actual);
  }
}

int main(int argc, char** argv) {
  if (argc != 6) {
    fprintf(stderr, "usage: %s <frames> <counters> <memory> <bench_dir> <baseline_dir>\n", argv[0]);
    return 2;
  }

  check(psp_capi_version() == (int)PSPSTUDIO_CAPI_VERSION, "capi version");

  /* Frames */
  psp_frames_view* frames = NULL;
  char err[256] = {0};
  check(psp_frames_view_open(argv[1], &frames, err, sizeof(err)) == PSP_OK, "frames open");
  if (frames != NULL) {
    psp_frames_summary summary;
    memset(&summary, 0, sizeof(summary));
    summary.size = sizeof(summary);
    summary.version = PSPSTUDIO_CAPI_VERSION;
    check(psp_frames_view_read(frames, &summary) == PSP_OK, "frames read");
    check_u32(summary.iterations, 3, "frames iterations");
    check_u32(summary.p50_us, 35, "frames p50");
    check_u32(summary.p99_us, 36, "frames p99");
    check_u32(summary.uninstrumented, 0, "frames uninstrumented");

    psp_frames_summary too_small;
    memset(&too_small, 0, sizeof(too_small));
    too_small.size = sizeof(uint32_t) * 2;
    too_small.version = PSPSTUDIO_CAPI_VERSION;
    check(psp_frames_view_read(frames, &too_small) == PSP_ERR_CAPACITY, "frames short struct");
    psp_frames_view_free(frames);
  }

  /* Errors */
  psp_frames_view* missing = NULL;
  err[0] = '\0';
  check(psp_frames_view_open("/nonexistent/frames.txt", &missing, err, sizeof(err)) ==
            PSP_ERR_PATH,
        "missing file is an error");
  check(err[0] != '\0', "missing file has a message");
  check(missing == NULL, "missing file leaves view null");

  /* Counts */
  psp_counts_view* counts = NULL;
  err[0] = '\0';
  check(psp_counts_view_open(argv[2], &counts, err, sizeof(err)) == PSP_OK, "counts open");
  if (counts != NULL) {
    psp_counts_row rows[2];
    memset(rows, 0, sizeof(rows));
    for (int i = 0; i < 2; ++i) {
      rows[i].size = sizeof(psp_counts_row);
      rows[i].version = PSPSTUDIO_CAPI_VERSION;
    }
    uint32_t total = 0, written = 0, truncated = 0;
    check(psp_counts_view_read(counts, rows, 2, &total, &written, &truncated) == PSP_OK,
          "counts read");
    check_u32(total, 2, "counts total");
    check_u32(written, 2, "counts written");
    check(strcmp(rows[0].name, "hot_loop") == 0, "counts rank 1 name");
    check(rows[0].calls == 10 && rows[0].ticks_us == 1000, "counts rank 1 values");
    check(strcmp(rows[1].name, "light_loop") == 0, "counts rank 2 name");

    psp_counts_row one;
    memset(&one, 0, sizeof(one));
    one.size = sizeof(one);
    one.version = PSPSTUDIO_CAPI_VERSION;
    check(psp_counts_view_read(counts, &one, 1, &total, &written, NULL) == PSP_ERR_CAPACITY,
          "counts short capacity reports capacity");
    check_u32(total, 2, "counts total with capacity 1");
    check_u32(written, 1, "counts written with capacity 1");
    psp_counts_view_free(counts);
  }

  /* Memory */
  psp_memory_view* memory = NULL;
  err[0] = '\0';
  check(psp_memory_view_open(argv[3], &memory, err, sizeof(err)) == PSP_OK, "memory open");
  if (memory != NULL) {
    psp_memory_summary summary;
    memset(&summary, 0, sizeof(summary));
    summary.size = sizeof(summary);
    summary.version = PSPSTUDIO_CAPI_VERSION;
    check(psp_memory_view_read(memory, &summary) == PSP_OK, "memory read");
    check(summary.free_before == 786432, "memory free_before");
    check(summary.largest_ok == 524288, "memory largest_ok");
    check(summary.edram_ge_size == 2097152, "memory ge edram");
    check(strcmp(summary.edram_me, "not_exposed") == 0, "memory me not exposed");
    psp_memory_view_free(memory);
  }

  /* Benchmarks */
  psp_bench_view* bench = NULL;
  err[0] = '\0';
  check(psp_bench_view_open(argv[4], argv[5], &bench, err, sizeof(err)) == PSP_OK, "bench open");
  if (bench != NULL) {
    psp_bench_row rows[4];
    memset(rows, 0, sizeof(rows));
    for (int i = 0; i < 4; ++i) {
      rows[i].size = sizeof(psp_bench_row);
      rows[i].version = PSPSTUDIO_CAPI_VERSION;
    }
    uint32_t total = 0, written = 0;
    const int status = psp_bench_view_read(bench, rows, 4, &total, &written);
    check(status == PSP_OK, "bench read");
    check(total >= 1 && written >= 1, "bench has a row");
    int found = 0;
    for (uint32_t i = 0; i < written; ++i) {
      if (strcmp(rows[i].bench, "B01") == 0 && strcmp(rows[i].adapter, "native") == 0) {
        found = 1;
        check(rows[i].verdict == PSP_BENCH_PASS, "bench B01 verdict pass");
        check(rows[i].delta_percent == 0, "bench B01 delta 0");
      }
    }
    check(found, "bench B01 native present");
    psp_bench_view_free(bench);
  }

  /* Live session with an injected clock */
  char dir_template[] = "/tmp/pspstudio-capi-XXXXXX";
  char* dir = mkdtemp(dir_template);
  check(dir != NULL, "temp directory");
  if (dir != NULL) {
    char trace[256];
    snprintf(trace, sizeof(trace), "%s/live.psptrace", dir);
    psp_live_session* session = NULL;
    err[0] = '\0';
    check(psp_live_create(dir, trace, &session, err, sizeof(err)) == PSP_OK, "live create");
    if (session != NULL) {
      psp_live_status status;
      memset(&status, 0, sizeof(status));
      status.size = sizeof(status);
      status.version = PSPSTUDIO_CAPI_VERSION;
      check(psp_live_poll(session, 1000, &status) == PSP_OK, "live poll");
      check(status.state == PSP_LIVE_LIVE, "live state at start");
      check(psp_live_poll(session, 3000, &status) == PSP_OK, "live poll later");
      check(status.state == PSP_LIVE_STALE, "live state stale without frames");
      check(psp_live_stop(session, err, sizeof(err)) == PSP_OK, "live stop");
      check(psp_live_poll(session, 4000, &status) == PSP_OK, "live poll after stop");
      check(status.state == PSP_LIVE_STOPPED, "live state stopped");
      psp_live_free(session);
    }
    remove(trace);
    rmdir(dir);
  }

  psp_live_session* bad = NULL;
  err[0] = '\0';
  check(psp_live_create("/nonexistent/pspstudio/dir", "/tmp/x.psptrace", &bad, err, sizeof(err)) ==
            PSP_ERR_PATH,
        "live missing directory is an error");
  check(bad == NULL, "live failure leaves session null");

  if (failures == 0) {
    printf("capi consumer: ok\n");
  } else {
    printf("capi consumer: %d failure(s)\n", failures);
  }
  return failures == 0 ? 0 : 1;
}
