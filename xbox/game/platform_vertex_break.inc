/* Issue once after binding the freshly written arrays and before DRAW_ARRAYS.
 * The CPU write fence, GPU idle check and vertex cache break are separate. */
static void vertex_break_live(unsigned page){
    uint32_t *p=pb_begin();
    p=pb_push1(p,NV097_BREAK_VERTEX_BUFFER_CACHE,0u);
    pb_end(p);
    submitted_live|=1u<<page;
    ++x_live_breaks;
}
