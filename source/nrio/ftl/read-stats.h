#pragma once
#include <stdint.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
// Counters cover one mount of the integrated NRIO driver.
struct nrio_read_stats {
    uint32_t checked, corrected, code_bits, retries, failed;
};
extern struct nrio_read_stats nrio_reads;
extern bool nrio_browser_ecc;
#ifdef __cplusplus
}
#endif
