
/* Explicit VM argument, no callbacks installed during normal gameplay. */
void target_campaign(void *vm,unsigned type){w2c_spyro_TallyFlightTarget(vm,type);}
void portal_campaign(void *vm,unsigned region){w2c_spyro_DispatchSpyroTriggerEvent(vm,region,0);}
