// RUN: rm -rf %t
// RUN: split-file %s %t

// RUN: %clang_cc1 -std=c++20 -emit-header-unit -xc++-user-header %t/hu.h \
// RUN:   -I%t -o %t/hu.pcm
// RUN: llvm-bcanalyzer --dump --disable-histogram %t/hu.pcm \
// RUN:   | FileCheck %s --check-prefix=SLOC-INFO

// RUN: %clang_cc1 -std=c++20 -emit-module-interface %t/M.cppm \
// RUN:   -o %t/M.pcm
// RUN: llvm-bcanalyzer --dump --disable-histogram %t/M.pcm \
// RUN:   | FileCheck %s --check-prefix=SLOC-INFO

// RUN: %clang_cc1 -std=c++20 -emit-header-unit -xc++-user-header %t/hu1-dedup.h \
// RUN:   -I%t -Wno-experimental-header-units -o %t/hu1-dedup.pcm
// RUN: %clang_cc1 -std=c++20 -emit-header-unit -xc++-user-header %t/hu2-dedup.h \
// RUN:   -I%t -Wno-experimental-header-units -o %t/hu2-dedup.pcm
// RUN: %clang_cc1 -std=c++20 %t/use-dedup.cpp -I%t \
// RUN:   -fmodule-file=%t/hu1-dedup.pcm -fmodule-file=%t/hu2-dedup.pcm \
// RUN:   -Wno-experimental-header-units -fsyntax-only -print-stats 2>&1 \
// RUN:   | FileCheck %s --check-prefix=NO-DEDUP-STATS
// RUN: %clang_cc1 -std=c++20 %t/use-dedup.cpp -I%t \
// RUN:   -fmodule-file=%t/hu1-dedup.pcm -fmodule-file=%t/hu2-dedup.pcm \
// RUN:   -Wno-experimental-header-units -fsyntax-only -print-stats \
// RUN:   -fdeduplicate-module-source-locations 2>&1 \
// RUN:   | FileCheck %s --check-prefix=DEDUP-STATS

// SLOC-INFO: <SLOC_ENTRY_DEDUP_INFO
// SLOC-INFO-NEXT: <SOURCE_LOCATION_OFFSETS

// NO-DEDUP-STATS: 8 loaded SLocEntries allocated
// DEDUP-STATS: 7 loaded SLocEntries allocated

//--- shared.h
#define SHARED_VALUE 1
int shared;

//--- hu.h
#include "shared.h"
int hu;

//--- M.cppm
export module M;
export int f();

//--- shared-dedup.h
#define DEDUP_SHARED_VALUE 20

//--- hu1-dedup.h
#include "shared-dedup.h"
#define DEDUP_HU1_VALUE 1

//--- hu2-dedup.h
#include "shared-dedup.h"
#define DEDUP_HU2_VALUE 2

//--- use-dedup.cpp
import "hu1-dedup.h";
import "hu2-dedup.h";
static_assert(DEDUP_SHARED_VALUE + DEDUP_HU1_VALUE + DEDUP_HU2_VALUE == 23);
