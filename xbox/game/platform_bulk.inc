#include "native_copy.h"
/* Match the shim's copy only for aligned, disjoint RAM/primitive to module
 * spans. Anything else continues through the original checked word loop. */
int bulk_live(unsigned src,unsigned dst,unsigned pos,unsigned words){
    if(trial_live!=BULK_live || !words || words>255 || pos>65534 || words>65534-pos ||
       ((src|dst)&3) || dst!=SPYRO_MODULE_BASE+720064u+pos*4)return 0;
    unsigned bytes=words*4;
    unsigned limit=src>=XBOX_primitive_PRIM_BASE?XBOX_primitive_PRIM_END:0x80000000u+SPYRO_RAM_SIZE;
    if(src<0x80000000u || src>=limit || bytes+4>limit-src ||
       !xbox_memory_guest_valid(src+4,bytes) || !xbox_memory_guest_valid(dst+8,bytes))return 0;
    uint8_t *from=xbox_memory_guest_checked(src+4,bytes);
    uint8_t *to=xbox_memory_guest_checked(dst+8,bytes);
    if(!from || !to)return 0;
    uintptr_t a=(uintptr_t)from,b=(uintptr_t)to;
    if((a>b?a-b:b-a)<bytes)return 0;
    memcpy(to,from,bytes);
    ++cost_live.bulk;cost_live.words+=words;
    return 1;
}

#include "native_spans.h"
#include "native_packet_size.h"
#include "native_prim.h"
/* Match shim_mask_poly_tpages on a bounded, already copied payload.
 * Unknown commands terminate masking. Leave incomplete polygons intact. */
static void mask_live(uint8_t *data,unsigned n){
    for(unsigned i=0;i<n;){
        unsigned op=data[i*4+3];
        if((op&0xe0)==0x20){
            unsigned verts=3+((op>>3)&1),tex=(op>>2)&1,gouraud=(op>>4)&1;
            unsigned words=1+verts*(1+tex)+gouraud*(verts-1);
            if(words>n-i)return;
            if(tex)data[(i+4+gouraud)*4+3]&=1;
            i+=words;
        }else if(!op || (op>=0xe1 && op<=0xe6))++i;
        else return;
    }
}
/* A chain cannot park or change owners. Validate each backing arena once.
 * If a test or unusual attachment aliases the destination, retain the
 * checked per-record overlap check. No guest addresses are cached. */
typedef struct {
    uint8_t *ram,*prim;
    unsigned disjoint,records,bulk,words;
} Chain_live;
static inline int separate_live(uint8_t *src,unsigned bytes,uint8_t *dst){
    uintptr_t a=(uintptr_t)src,b=(uintptr_t)dst;
    return a>=b?a-b>=262144u:b-a>=bytes;
}
static inline Chain_live bind_chain_live(SpyroMemory *m,uint8_t *ot){
    Chain_live c={0};
    if(m && ot && trial_live==BULK_live){
        c.ram=m->ram;
        if(x_live_prim_owner==m)c.prim=x_live_prim_buffer;
        c.disjoint=(!c.ram || separate_live(c.ram,SPYRO_RAM_SIZE,ot)) &&
                   (!c.prim || separate_live(c.prim,XBOX_primitive_PRIM_BYTES,ot));
    }
    return c;
}
#include "../renderer/packet.inc"
static inline int copy_record_live(Chain_live *c,uint8_t *ot,unsigned base_live,
                            unsigned src,unsigned last,unsigned pos,unsigned *out,int standalone){
    if((src&3u) || pos>65534u || (!pos?last!=UINT32_MAX:last>=pos-1))return 0;
    unsigned off=src-XBOX_primitive_PRIM_BASE,available;
    uint8_t *from;
    if(off<=XBOX_primitive_PRIM_BYTES-4 && c->prim){
        available=XBOX_primitive_PRIM_BYTES-off;
        from=c->prim+off;
    }else{
        off=src-0x80000000u;
        if(off>SPYRO_RAM_SIZE-4 || !c->ram)return 0;
        available=SPYRO_RAM_SIZE-off;
        from=c->ram+off;
    }
    unsigned tag;
    __builtin_memcpy(&tag,from,4);
    unsigned words=tag>>24,bytes=4*(words+1);
    if(bytes>available || words>65534-pos)return 0;
    if(!c->disjoint && !separate_live(from,bytes,ot))return 0;
    uint8_t *dst=ot+pos*4;
    unsigned address=base_live+720064u+pos*4,end=0xffffff;
#ifdef X_live_SUBPIXEL
    /* A whole terrain span can be tagged without searching the model,
     * portal and effect maps. Preserve sprite and sky precedence. */
    Precision_live *p=&precision_live;
    if(!standalone && pos && p->ready && p->base && address==p->base+4*pos &&
       src>=p->first && src<p->end && bytes<=p->end-src &&
       (src<p->motion.sprite_lo || src>=p->motion.sprite_hi) &&
       (src<p->motion.sky_lo || src>=p->motion.sky_hi) &&
       (words==12 || words==9 || words==6 || words==8)){
        uint8_t *to=p->ot+pos+2;
        if(words==12)__builtin_memset(to,TERRAIN_live,12);
        else if(words==9)__builtin_memset(to,TERRAIN_live,9);
        else if(words==6)__builtin_memset(to,TERRAIN_live,6);
        else __builtin_memset(to,TERRAIN_live,8);
    }else precision_tag_live(src,address,pos,words);
    unsigned code_dual=words?from[7]:0;
    tagPacket_dual(src,pos,words,words>=4 && (code_dual&0xe0)==0x20 &&
                 wire_words_live[code_dual]==words);
#endif
    if(pos)__builtin_memcpy(ot+last*4,&address,4);
    if(standalone)__builtin_memcpy(dst,&end,4);
    __builtin_memcpy(dst+4,&words,4);
    if(words){
        /* The common single polygon needs just one texture-page mask.
         * Compound and unknown payloads retain the complete walker. */
        unsigned op=from[7];
        /* Dense world runs are mostly GT4, GT3 or G3. Handle their
         * complete wire lengths directly, including the STP variants. */
        unsigned polygon=op&0xfdu;
        if(words==12 && polygon==0x3c){
            block_resident(dst+8,from+4,48);
            dst[31]&=1;
        }else if(words==9 && polygon==0x34){
            block_resident(dst+8,from+4,36);
            dst[31]&=1;
        }else if(words==6 && polygon==0x30){
            block_resident(dst+8,from+4,24);
        }else{
            switch(words){
            case 4: block_resident(dst+8,from+4,16);break;
            case 5: block_resident(dst+8,from+4,20);break;
            case 7: block_resident(dst+8,from+4,28);break;
            case 8: block_resident(dst+8,from+4,32);break;
            case 6: block_resident(dst+8,from+4,24);break;
            case 9: block_resident(dst+8,from+4,36);break;
            case 12:block_resident(dst+8,from+4,48);break;
            default:words_resident(dst+8,from+4,words);break;
            }
            if((op&0xe0)==0x20 && wire_words_live[op]==words){
                if(op&4)dst[8+4*(4+(op>>4&1))+3]&=1;
            }else mask_live(dst+8,words);
        }
        ++c->bulk;
        c->words+=words;
    }
    *out=tag;
    ++c->records;
    return 1;
}

static inline void finish_chain_live(const Chain_live *c){
    cost_live.records+=c->records;cost_live.bulk+=c->bulk;cost_live.words+=c->words;
}
#ifndef X_live_LEAN
static inline int copy_tag_live(SpyroMemory *owner,uint8_t *ot,unsigned base_live,
                            unsigned src,unsigned last,unsigned pos,unsigned *out){
    if(!out)return 0;
    Chain_live c=bind_chain_live(owner,ot);
    int ok=copy_record_live(&c,ot,base_live,src,last,pos,out,1);
    finish_chain_live(&c);
    return ok;
}
#endif
/* The non-yielding part of Shim_DrawOTag can bind the destination once.
 * A rejected tag, including a full destination, returns all loop locals
 * at exactly that tag. The translated code handles flushes and traps. */
int chain_live(unsigned base,unsigned *src,unsigned *last,unsigned *pos,unsigned *steps,unsigned *tag){
    uint8_t *ot=span_live(base,720064,65536*4);
    Chain_live c=bind_chain_live(x_direct_memory,ot);
    unsigned a=*src,l=*last,n=*pos,i=*steps,t=0;
    int done=0;
#ifdef X_live_SUBPIXEL
    /* Hoist the proof for a complete terrain allocation. Each tag still
     * proves alignment and both payload spans before the first write.
     * The first tag installs the precision base via the general copier. */
    Precision_live *p=&precision_live;
    const unsigned first=p->first,extent=p->end-first;
    int terrain=c.disjoint && c.prim && p->ready && first>=XBOX_primitive_PRIM_BASE &&
        base+720064u && (!n || (p->base==base+720064u && l<n-1)) && extent>=52 &&
        first<p->end && p->end<=XBOX_primitive_PRIM_END &&
        (p->motion.sky_hi<=first || p->motion.sky_lo>=p->end) &&
        (p->motion.sprite_hi<=first || p->motion.sprite_lo>=p->end);
#endif
    while(i<=1048575u){
#ifdef X_live_SUBPIXEL
        if(terrain && n-1u<65534-12 && !(a&3) && a-first<=extent-52){
            const uint8_t *from=c.prim+(a-XBOX_primitive_PRIM_BASE);
            unsigned tag;
            __builtin_memcpy(&tag,from,4);
            unsigned words=tag>>24,op=from[7]&0xfdu;
            uint8_t *dst=ot+4*n;
            /* Share the first 32 bytes of GT3 and GT4 payloads. Do not
             * put an opcode-table read on its linked-list dependency. */
            if((words==12 && op==0x3c) || (words==9 && op==0x34)){
                unsigned link=base+720064u+4*n;
                __builtin_memcpy(ot+4*l,&link,4);
                __builtin_memcpy(dst+4,&words,4);
                block_resident(dst+8,from+4,32);
                dst[31]&=1;
                if(words==12){
                    block_resident(dst+40,from+36,16);
                    __builtin_memset(p->ot+n+2,TERRAIN_live,12);
                }else{
                    block_resident(dst+40,from+36,4);
                    __builtin_memset(p->ot+n+2,TERRAIN_live,9);
                }
                ++c.records;++c.bulk;c.words+=words;t=tag;
                goto accepted_project;
            }
            /* Mask the texture page only for an exact single polygon.
             * The shim also accepts FT3 (24h) through mask_live. */
            static const uint8_t length_project[256]={
                [0x20]=4,[0x24]=7,[0x28]=5,[0x2c]=9,
                [0x30]=6,[0x34]=9,[0x38]=8
            };
            if(words && words==length_project[op]){
                unsigned link=base+720064u+4*n;
                __builtin_memcpy(ot+4*l,&link,4);
                __builtin_memcpy(dst+4,&words,4);
                uint8_t *layer=p->ot+n+2;
#define COPY_project(N) do { block_resident(dst+8,from+4,4*(N)); __builtin_memset(layer,TERRAIN_live,N); } while(0)
                if(words==9){COPY_project(9);dst[op==0x34?31:27]&=1;}
                else if(words==6){COPY_project(6);}
                else if(words==8){COPY_project(8);}
                else if(words==4){COPY_project(4);}
                else if(words==5){COPY_project(5);}
                else {COPY_project(7);dst[27]&=1;}
#undef COPY_project
                ++c.records;++c.bulk;c.words+=words;t=tag;
                goto accepted_project;
            }
        }
#endif
        if(!copy_record_live(&c,ot,base,a,l,n,&t,0))break;
#ifdef X_live_SUBPIXEL
accepted_project:
#endif
        if((t&0xffffffu)==0xffffffu || i==1048575u){
            *tag=t;done=1;break;
        }
        a=0x80000000u|(t&0xffffffu);
        ++i;l=n;n+=2+(t>>24);
    }
    /* An accepted record links its predecessor. Nothing can consume
     * the output inside this loop, so write just one end marker. On a
     * rejected next tag, l is the last successful destination. */
    if(c.records){
        unsigned end=0xffffffu;
        __builtin_memcpy(ot+(done?n:l)*4,&end,4);
    }
    finish_chain_live(&c);
    *src=a;*last=l;*pos=n;*steps=i;
    return done;
}

