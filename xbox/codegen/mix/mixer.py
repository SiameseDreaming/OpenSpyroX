def optimize(s):
    def edit(a,b):
        nonlocal s
        assert s.count(a)==1,a
        s=s.replace(a,b)
    edit('static void reverb_tick(int in_left, int in_right, int out[2]) {','''/* Local to this pull. Only skip a filter once every slot in its
 * history has been overwritten with zeros. Never skip network updates. */
typedef struct {unsigned input,output;} Quiet249;
static void reverb_tick(int in_left, int in_right, int out[2], Quiet249 *quiet) {''')
    edit('''    spu.reverb_out[ch][spu.reverb_ticks[ch]++ & 31] =
        reverb_network(ch, reverb_downsample(ch, n - 19));''','''    quiet->input=(in_left || in_right)?0:quiet->input+1;
    int feed=quiet->input>=64?0:reverb_downsample(ch,n-19);
    short sample=reverb_network(ch,feed);
    spu.reverb_out[ch][spu.reverb_ticks[ch]++ & 31]=sample;
    quiet->output=sample?0:quiet->output+1;''')
    edit('    out[0] = reverb_upsample', '''    if(quiet->output>=64){out[0]=out[1]=0;return;}
    out[0] = reverb_upsample''')
    edit('const unsigned char *indices,unsigned count) {','const unsigned char *indices,unsigned count,Quiet249 *quiet) {')
    edit('clamp16(reverb_input_right >> 1), reverb_output);','clamp16(reverb_input_right >> 1), reverb_output,quiet);')
    edit('    unsigned char indices[24];','    Quiet249 quiet={0};\n    unsigned char indices[24];')
    edit('spu_tick(&out[i * 2],indices,count);','spu_tick(&out[i * 2],indices,count,&quiet);')
    edit('static void spu_tick(short* out,const unsigned char *indices,','''/* Voice registers are guest memory. During a synchronous pull the
 * guest only updates volumex and capture state. Keep the deactivation
 * check per sample and preserve ascending voice order. */
typedef struct {short left,right; unsigned char voice,send; unsigned short pitch;} Voice249;
static void spu_tick(short* out,const Voice249 *indices,''')
    edit('int v=indices[j];','int v=indices[j].voice;')
    edit('spu_voice_step(&spu.voice[v], rxx->voice[v].pitch, spu.ram)', 'spu_voice_step(&spu.voice[v], indices[j].pitch, spu.ram)')
    for side in ('left','right'):
        edit('spu_volume(rxx->voice[v].volume.'+side+', 0)','indices[j].'+side)
    edit('''if ((v < 16 && (rxx->rev_mode[0] & (1u << v))) ||
                (v >= 16 && (rxx->rev_mode[1] & (1u << (v - 16)))))''','if (indices[j].send)')
    edit('unsigned char indices[24];unsigned count=0;for(unsigned v=0;v<24;v++)if(spu.voice[v].active)indices[count++]=v;', '''Voice249 indices[24];
    unsigned count=0;
    for(unsigned v=0;v<24;v++)if(spu.voice[v].active){
        volatile SPU_RXX *r=&_spu_RXX->rxx;
        indices[count++]=(Voice249){
            spu_volume(r->voice[v].volume.left,0),
            spu_volume(r->voice[v].volume.right,0),v,
            (r->rev_mode[v>>4]>>(v&15))&1,r->voice[v].pitch};
    }''')
    return s
