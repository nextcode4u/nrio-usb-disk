#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
t=$(mktemp -d)
trap 'rm -rf "$t"' EXIT
mkdir -p "$t/nds/arm9"
touch "$t/nds/card.h" "$t/nds/arm9/dldi.h" "$t/nds/disc_io.h"
cat >"$t/nds.h" <<'H'
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
#define DTCM_BSS
#define ITCM_CODE
#define DTCM_DATA
#define ALIGN(n) __attribute__((aligned(n)))
#define CARD_DATA_READY (1u<<23)
#define CARD_BUSY (1u<<31)
extern volatile u32 REG_ROMCTRL, REG_CARD_DATA_RD;
#define FEATURE_MEDIUM_CANREAD 1
#define FEATURE_MEDIUM_CANWRITE 2
#define FEATURE_SLOT_NDS 32
#define BUS_OWNER_ARM9 0
#define sysSetCardOwner(x) ((void)(x))
typedef struct {
    u32 ioType,features;
    bool (*startup)(void),(*isInserted)(void);
    bool (*readSectors)(u32,u32,void *);
    bool (*writeSectors)(u32,u32,const void *);
    bool (*clearStatus)(void),(*shutdown)(void);
} DISC_INTERFACE;
H
cat >"$t/tusb.h" <<'H'
#pragma once
enum { SCSI_SENSE_NOT_READY=2, SCSI_SENSE_MEDIUM_ERROR=3, SCSI_SENSE_ILLEGAL_REQUEST=5,
       SCSI_SENSE_DATA_PROTECT=7, TUD_MSC_RET_ERROR=-1 };
typedef struct { u8 header[8],vendor_id[8],product_id[16],product_rev[4]; } scsi_inquiry_resp_t;
bool tud_msc_set_sense(u8,u8,u8,u8);
H
# Keep the mock sector buffers in the driver's 32-bit address space.
cc -std=gnu11 -O2 -Wall -Wextra -Werror -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast \
   -ffunction-sections -Wl,--gc-sections -no-pie -DNRIO_ONLY -I"$t" -Isource -Isource/nrio \
   tests/usb-io.c source/nrio/volume.c source/nrio/io_nrio.itcm.c source/nrio/ftl/sector_io.c \
   source/nrio/ftl/sector_read.c source/nrio/ftl/state.c source/nrio/card/fifo.c \
   source/nrio/nand/ecc.c source/nrio/nand/util.c -o "$t/test"
"$t/test"
