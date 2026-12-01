#pragma once

#include <stdio.h>

struct MPRData;

void write_header(const struct MPRData* mpr_data, FILE* output_file);