"""Generate the synchronous mixer from the checked 249 source."""
from pathlib import Path
s=Path('host-build/unrolled_spu.inc').read_text()
def edit(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
edit('static int reverb_downsample(int ch, unsigned centre) {','''/* Odd-distance taps use only indices with the current tick's parity.
 * Mirror these 32 entries to make every 20-tap window contiguous.
 * The centre still comes from the opposite parity in guest memory. */
typedef struct {
    int in[2][64];
    short out[2][64];
} Filters254;
static int reverb_downsample(int ch, unsigned centre,const Filters254 *scratch) {
    const int *p=scratch->in[ch]+((centre-19)&63)/2;''')
edit('spu.reverb_in[(centre - d) & 63][ch]', 'p[9-k]')
edit('spu.reverb_in[(centre + d) & 63][ch]', 'p[10+k]')
edit('        unsigned d = 2 * k + 1;','')
edit('static int reverb_upsample(int ch, int on_output_frame) {','static int reverb_upsample(int ch, int on_output_frame,const Filters254 *scratch) {')
edit('    #pragma GCC unroll 20\n    for (int j = 0; j < 20; j++) {','''    const short *p=scratch->out[ch]+((t-20)&31);
    #pragma GCC unroll 20
    for (int j = 0; j < 20; j++) {''')
edit('spu.reverb_out[ch][(t - 1 - j) & 31]', 'p[19-j]')
edit('unsigned input,output;', 'unsigned input,output; Filters254 filters;')
edit('    int feed=quiet->input>=64?0:reverb_downsample(ch,n-19);','''    unsigned at=(n>>1)&31;
    Filters254 *q=&quiet->filters;
    q->in[ch][at]=q->in[ch][at+32]=ch?in_right:in_left;
    int feed=quiet->input>=64?0:reverb_downsample(ch,n-19,q);''')
edit('    spu.reverb_out[ch][spu.reverb_ticks[ch]++ & 31]=sample;', '''    unsigned dst=spu.reverb_ticks[ch]++ & 31;
    spu.reverb_out[ch][dst]=sample;
    q->out[ch][dst]=q->out[ch][dst+32]=sample;''')
edit('reverb_upsample(0, n & 1)', 'reverb_upsample(0, n & 1,q)')
edit('reverb_upsample(1, !(n & 1))', 'reverb_upsample(1, !(n & 1),q)')
edit('    Quiet249 quiet={0};','''    Quiet249 quiet;
    quiet.input=quiet.output=0;
    for(unsigned c=0;c<2;c++)for(unsigned i=0;i<32;i++){
        quiet.filters.in[c][i]=quiet.filters.in[c][i+32]=spu.reverb_in[2*i+c][c];
        quiet.filters.out[c][i]=quiet.filters.out[c][i+32]=spu.reverb_out[c][i];
    }''')
# Within one synchronous network tick, the base, cursor and enable bit
# are invariant. Reads and writes still happen in emulated tap order.
a=s.index('static unsigned reverb_address')
b=s.index('static const short reverb_taps',a)
r=s[a:b]
r=r.replace('reverb_read(', 'reverb_read(ctx,').replace('reverb_write(', 'reverb_write(ctx,').replace('reverb_address(', 'reverb_address(ctx,').replace('reverb_tap(', 'reverb_tap(ctx,')
r=r.replace('(ctx,u16 ', '(Rev254 ctx,u16 ').replace('(ctx,int ch,', '(Rev254 ctx,int ch,')
r=r.replace('unsigned base = ((unsigned)_spu_RXX->rxx.rev_work_addr << 3) & 0x7FFFF;', 'unsigned base = ctx.base;').replace('spu.reverb_cur +','ctx.cursor +').replace('!(_spu_RXX->rxx.spucnt & SPU_CTRL_MASK_REVERB_MASTER_ENABLE)','!ctx.enabled')
r=r.replace('    u16 same =', '''    Rev254 ctx={((unsigned)r->rev_work_addr<<3)&0x7ffff,spu.reverb_cur,r->spucnt&SPU_CTRL_MASK_REVERB_MASTER_ENABLE};
    u16 same =''')
r=r.replace('    return (short)(spu.ram[addr] | (spu.ram[(addr + 1) & 0x7FFFF] << 8));','''    if(addr==0x7ffff)return (short)(spu.ram[addr] | (spu.ram[0]<<8));
    short v;
    __builtin_memcpy(&v,spu.ram+addr,2);
    return v;''').replace('    spu.ram[addr] = (u8)sample;','''    if(addr!=0x7ffff){__builtin_memcpy(spu.ram+addr,&sample,2);return;}
    spu.ram[addr] = (u8)sample;''')
s=s[:a]+'typedef struct { unsigned base,cursor,enabled; } Rev254;\n'+r+s[b:]
p=Path('host-build/spu.inc')
if not p.exists() or p.read_text()!=s:p.write_text(s)
