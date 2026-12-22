/* Keep indices relative to the currently bound half-page. Switch only
 * between complete triangle lists, with all three attributes together. */
enum { WINDOW_window=49152 };
_Static_assert(WINDOW_window%6==0 && WINDOW_window*2==X_capture_MAX_VERTICES,"vertex windows");
static unsigned bound_window,page_window;
static void select_window(unsigned first){
    unsigned base=first<WINDOW_window?0:WINDOW_window;
    if(base==bound_window)return;
    attrib(0u,2u,active_vertices[base].position);
    attrib(3u,3u,active_vertices[base].color);
    attrib(9u,3u,active_vertices[base].uv);
    flush_words_live();
    vertex_break_live(page_window);
    bound_window=base;
}
static unsigned draw_range(unsigned first,unsigned end){
    unsigned arrays=0;
    while(first<end){
        select_window(first);
        unsigned stop=end<bound_window+WINDOW_window?end:bound_window+WINDOW_window;
        arrays+=draw_local_window(first-bound_window,stop-bound_window);
        first=stop;
    }
    return arrays;
}
static int pair_live(unsigned first,unsigned end,unsigned abr){
    if(first>=end || (first<WINDOW_window && end>WINDOW_window))return 0;
    select_window(first);
    return pair_local_window(first-bound_window,end-bound_window,abr);
}
