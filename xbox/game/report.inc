/* Parked worker only. No slot or profile writes. */
static int saveCampaign_campaign(void){
    extern unsigned creditMask_travel,travelDraws_travel[2],travelMid_travel[2];
    FILE *native=fopen("D:\\Native.txt","wb");
    int auxiliary=summary_check(&campaignState);
    if(native){
        auxiliary &= 0 < fprintf(native,"run=%u credits_mask=%x\n",runId_run,creditMask_travel);
        for(unsigned i=0;i<2;i++){
            const SkyReject_alpha *r=&rejects_alpha[i];
            auxiliary &= 0 < fprintf(native,"%s attempted=%u prepared=%u accepted=%u fallback=%u draws=%u mid=%u disabled=%u mismatch=%u unavailable=%u busy=%u address=%u rotation=%u\n",
                i?"balloon":"level",attempted_travel[i],prepared_travel[i],accepted_travel[i],fallback_travel[i],
                travelDraws_travel[i],travelMid_travel[i],r->disabled,r->mismatch,r->unavailable,
                r->busy,r->address,r->rotation);
        }
        auxiliary &= fclose(native)==0;
    }else auxiliary=0;
    const Campaign_campaign *p=&campaignState;
    FILE *f=fopen(p->late?"D:\\Final.csv":"D:\\Campaign.csv","wb");
    if(!f)return 0;
    int ok=fputs("run,assisted,level,visited,returned,rides,flights,bosses,endings,credits,ticks,last_level,state,save_enabled,commits,done,error_line\n",f)>=0;
    for(unsigned i=0;ok && i<35;i++)
        ok=fprintf(f,"%u,1,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
            runId_run,destination_live(i),p->visited[i],p->completed[i],p->rides,p->flights,
            p->bosses,p->endings,p->credits,p->ticks,p->level,p->state,save_enabled_live,
            commits_live,p->done,p->error)>=0;
    return fclose(f)==0 && ok && auxiliary;
}
