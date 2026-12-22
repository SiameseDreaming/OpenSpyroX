#define w2c_host_fopen x_wrapped_original_fopen
#define w2c_host_fclose x_wrapped_original_fclose
#define w2c_host_fread x_wrapped_original_fread
#define w2c_host_fseek x_wrapped_original_fseek
#define w2c_host_ftell x_wrapped_original_ftell
#include "platform_sectors.inc"
#include "platform_fileio.c"
#undef w2c_host_fopen
#undef w2c_host_fclose
#undef w2c_host_fread
#undef w2c_host_fseek
#undef w2c_host_ftell
uint32_t w2c_host_fopen(struct w2c_host *h,uint32_t path,uint32_t mode){
    uint64_t t=xbox_timing_read_tsc();uint32_t r=x_wrapped_original_fopen(h,path,mode);
    if(r<MAX_OPEN_FILES)disc_buffer_live(open_files[r],last_path);
    xbox_wrapped_profiler_add(X_wrapped_FILE_IO,xbox_timing_read_tsc()-t);return r;
}
uint32_t w2c_host_fclose(struct w2c_host *h,uint32_t fd){
    uint64_t t=xbox_timing_read_tsc();uint32_t r=x_wrapped_original_fclose(h,fd);
    xbox_wrapped_profiler_add(X_wrapped_FILE_IO,xbox_timing_read_tsc()-t);return r;
}
uint32_t w2c_host_fread(struct w2c_host *h,uint32_t dst,uint32_t len,uint32_t fd){
    uint64_t t=xbox_timing_read_tsc();
    /* Count a hit only when the whole sector is already in PDCLib.
     * No stream state is changed by this observation. */
    int cached=0;
    if(len==2352 && fd<MAX_OPEN_FILES && !cursors_live[fd].active && open_files[fd]){
        FILE *f=open_files[fd];
        cached=f->bufidx<=f->bufend && len<=f->bufend-f->bufidx;
    }
    uint32_t r=x_wrapped_original_fread(h,dst,len,fd);
    uint64_t elapsed=xbox_timing_read_tsc()-t;
    if(len==2352 && r==len){++requests_live;hits_live+=cached;}
    read_time_live(len,elapsed);
    xbox_wrapped_profiler_add(X_wrapped_FILE_IO,elapsed);return r;
}
uint32_t w2c_host_fseek(struct w2c_host *h,uint32_t fd,uint32_t off,uint32_t whence){
    uint64_t t=xbox_timing_read_tsc();uint32_t r=x_wrapped_original_fseek(h,fd,off,whence);
    xbox_wrapped_profiler_add(X_wrapped_FILE_IO,xbox_timing_read_tsc()-t);return r;
}
uint32_t w2c_host_ftell(struct w2c_host *h,uint32_t fd){
    uint64_t t=xbox_timing_read_tsc();uint32_t r=x_wrapped_original_ftell(h,fd);
    xbox_wrapped_profiler_add(X_wrapped_FILE_IO,xbox_timing_read_tsc()-t);return r;
}
