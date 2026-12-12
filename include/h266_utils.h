/*
 *  SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
 *  SPDX-License-Identifier: BSD-3-Clause
 */

#pragma once

#include <stdint.h>
#include <stdio.h>

#include <vector>

namespace h266nal {

// A class for unclassified utilities.
class H266Utils {
 public:
  static int ReadFile(const char* filename, std::vector<uint8_t>& buffer);
};

}  // namespace h266nal
