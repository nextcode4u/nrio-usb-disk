// Run the USB callbacks through the integrated driver with a simulated NAND page.
#include <assert.h>
#include "../source/msc.c"
#include "nand/checked_read.h"
#include "ftl/ftl.h"

static u32 page[512], io[513];
static u8 spare[64], mapping[64], written[1024], sense, asc;
static unsigned failures, reads, writes;
static int fail_sector = -1;
static bool write_error;

bool tud_msc_set_sense(u8 lun,u8 key,u8 additional,u8 qualifier) {
    assert(!lun && !qualifier);
    sense=key;
    asc=additional;
    return true;
}
void ui_toggle_blink_activity(void) {}
void ui_toggle_blink_write_activity(void) {}
bool nrio_ftl_init(u32 mode) {
    assert(!mode);
    nrio_logical_block_map=mapping;
    nrio_pending_logical_block=255;
    nrio_cached_logical_page=UINT32_MAX;
    nrio_page_in_block_mask=127;
    nrio_sectors_per_block_shift=7;
    nrio_sector_capacity=8;
    nrio_bus_fault=0;
    return true;
}
void nrio_load_zone(void) { assert(false); }
u8 nrio_find_free_block(void) { assert(false); return 0; }
void nrio_select_physical_page(u32 block,u32 row) { assert(!block && !row); }
void nrio_page_operation(u32 op) {
    if (op==NRIO_PAGE_READ_SPARE) {
        memcpy(nrio_spare,spare,64);
        return;
    }
    assert(op==NRIO_PAGE_READ_RAW_SECTOR);
    ++reads;
    memcpy(nrio_read_buffer,page+128*nrio_sector_in_page,512);
    if (failures) { --failures; nrio_read_buffer[0]^=3; }
    if (nrio_sector_in_page == fail_sector) nrio_read_buffer[0]^=3;
}
int nrio_write_sector_with_mapping(void) {
    if (write_error) return 9;
    assert(writes<2);
    memcpy(written+512*writes++,nrio_write_buffer,512);
    return 0;
}
int main(void) {
    u8 *buf=(u8 *)io+1;
    for (unsigned i=0;i<512;i++) page[i]=i*0x7123ef83u;
    for (unsigned i=0;i<128;i++) page[i]=0;
    u8 *boot=(u8 *)page;
    boot[0]=0xeb; boot[12]=2; boot[13]=1; boot[14]=1; boot[16]=1;
    boot[17]=16; boot[19]=4; boot[22]=1;
    memcpy(boot+54,"FAT12   ",8);
    boot[510]=0x55; boot[511]=0xaa;
    memset(spare,255,sizeof spare);
    for (unsigned i=0;i<4;i++)
        for (unsigned j=4;j<=12;j+=4)
            nrio_fifo_ecc((u8 *)(page+128*i),spare+16*i+j);
    boot[19]=9;
    nrio_fifo_ecc(boot,spare+4);
    memcpy(spare+8,spare+4,3);
    memcpy(spare+12,spare+4,3);
    assert(!msc_dldi_initialize() && !nrio_sector_capacity);
    boot[19]=4;
    for (unsigned j=4;j<=12;j+=4) nrio_fifo_ecc(boot,spare+j);
    failures=3;
    assert(!msc_dldi_initialize());
    fail_sector=3;
    assert(!msc_dldi_initialize() && !nrio_sector_capacity);
    fail_sector=-1;
    reads=0;
    assert(msc_dldi_initialize() && nrio_browser_ecc);
    u32 count;
    u16 size;
    tud_msc_capacity_cb(0,&count,&size);
    assert(count==4 && size==512 && reads==2);
    for (unsigned i=0;i<4096;i++) {
        u32 bit=1u<<(i%32);
        page[i/32]^=bit;
        assert(tud_msc_read10_cb(0,0,0,buf,512)==512);
        page[i/32]^=bit;
        assert(!memcmp(buf,page,512));
    }
    assert(nrio_reads.corrected==4096);
    failures=2;
    assert(tud_msc_read10_cb(0,0,0,buf,2048)==2048 && !memcmp(buf,page,2048));
    assert(nrio_reads.retries==2);
    assert(tud_msc_write10_cb(0,2,0,buf,1024)==1024 && writes==2 && !memcmp(buf,written,1024));
    assert(tud_msc_write10_cb(0,3,0,buf,1024)==-1 && asc==0x21 && writes==2);
    assert(tud_msc_read10_cb(0,UINT32_MAX,0,buf,512)==-1 && asc==0x21);
    assert(tud_msc_read10_cb(0,0,1,buf,512)==-1 && asc==0x24);
    assert(tud_msc_write10_cb(0,0,0,buf,511)==-1 && writes==2);
    write_error=true;
    assert(tud_msc_write10_cb(0,0,0,buf,512)==-1 && sense==3 && asc==0x0c);
    failures=3;
    assert(tud_msc_read10_cb(0,0,0,buf,512)==-1 && sense==3 && asc==0x11);
    assert(!tud_msc_test_unit_ready_cb(0) && !nrio_sector_capacity);
    assert(msc_dldi_initialize());
    assert(tud_msc_start_stop_cb(0,0,false,true));
    assert(!tud_msc_is_writable_cb(0) && !tud_msc_test_unit_ready_cb(0));
    assert(tud_msc_write10_cb(0,0,0,buf,512)==-1 && asc==0x3a);
    assert(tud_msc_read10_cb(0,0,0,buf,512)==-1 && asc==0x3a);
    // Present an MBR with one volume at LBA 1. Keep sector 3 as the last LBA.
    memcpy(boot+512,boot,512);
    boot[512+17]=0;
    boot[512+19]=3;
    for (unsigned i=0;i<128;i++) page[i]=0;
    boot[450]=1; boot[454]=1; boot[458]=3; boot[510]=0x55; boot[511]=0xaa;
    for (unsigned i=0;i<2;i++)
        for (unsigned j=4;j<=12;j+=4)
            nrio_fifo_ecc(boot+512*i,spare+16*i+j);
    assert(msc_dldi_initialize() && msc_find_block_count()==4);
    boot[458]=2;
    for (unsigned j=4;j<=12;j+=4) nrio_fifo_ecc(boot,spare+j);
    assert(!msc_dldi_initialize() && !msc_find_block_count());
    boot[458]=8;
    for (unsigned j=4;j<=12;j+=4) nrio_fifo_ecc(boot,spare+j);
    assert(!msc_dldi_initialize() && !msc_find_block_count());
    puts("PASS FAT, unreadable last sector, MBR, oversized volume and partition bounds");
    puts("PASS NRIO USB: 4096 single-bit corrections, retries, unaligned transfers, bounds, faults and eject");
}
