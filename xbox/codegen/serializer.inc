/* Same translated serializer used by the in-game save menu. */
void encode_qa(void *vm,unsigned dst){w2c_spyro_BuildSaveGameBuffer(vm,dst);}
unsigned decode_qa(void *vm,unsigned src){return w2c_spyro_ApplySaveGameBuffer(vm,src);}
