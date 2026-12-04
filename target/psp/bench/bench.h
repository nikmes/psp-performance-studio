#pragma once

typedef struct {
  const char* id;
  int frames;
  int uses_gu;
  unsigned int expected_draws;     /* per frame, 0 when nothing is drawn */
  unsigned int expected_vertices;  /* per frame */
  unsigned int expected_teximages; /* per frame, uploaded in setup is excluded */
  void (*setup)(void);
  void (*frame)(int index);
} Bench;

const Bench* bench_by_id(const char* id);
