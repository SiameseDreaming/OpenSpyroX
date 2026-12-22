/* Within a single draw loop, consecutive pb_push calls can share a pbkit
 * block. A helper emits at most 34 dwords (a transparency pair or 15 draw
 * arrays plus BEGIN/END). Submit before another helper could exceed 128.
 * No staging copy, reordering or reads from write-combined memory. */
static uint32_t *start_words_live,*end_words_live;
static inline void flush_words_live(void){
    if(start_words_live){
        pb_end(end_words_live);
        start_words_live=end_words_live=NULL;
    }
}
static inline uint32_t *begin_words_live(void){
    if(!start_words_live)start_words_live=end_words_live=pb_begin();
    return end_words_live;
}
static inline void end_block_live(uint32_t *end){
    end_words_live=end;
    if(end-start_words_live>128-34)flush_words_live();
}
// pb_begin returns the current PUT address until pb_end publishes a block.
// Native passes alternate direct state changes with the small batched writers.
static inline uint32_t *beginDirectSubmission(void){
    flush_words_live();
    return pb_begin();
}
