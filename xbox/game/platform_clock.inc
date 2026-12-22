/* ReadRootCounter2 takes the low 16 bits of the host microsecond clock
 * for the file tag. Preserve the import's unsigned 32-bit wrap. */
u32 w2c_host_now_us(struct w2c_host *host){
    (void)host;
    return (u32)(xbox_timing_read_tsc()/733u);
}
