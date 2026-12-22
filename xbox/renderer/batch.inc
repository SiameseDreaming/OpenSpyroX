// Preserve array order and the existing maximum of 15 draws per BEGIN/END.
// The host tests substitute a recorder for emit_model.
typedef struct {unsigned first,count;} Slice_model;
static Slice_model slices_model[15];
static unsigned used_model,groups_model;
static void emit_model(const Slice_model *,unsigned);
static void drain_model(void){
    if(!used_model)return;
    emit_model(slices_model,used_model);
    used_model=0;
    groups_model++;
}
static unsigned queue_model(unsigned first,unsigned end){
    unsigned arrays=0;
    // Adjacent surviving ranges often meet at a chunk boundary.
    if(used_model && first<end){
        Slice_model *tail=slices_model+used_model-1;
        if(tail->first+tail->count==first && tail->count<255){
            unsigned add=end-first;
            if(add>255-tail->count)add=255-tail->count;
            tail->count+=add;first+=add;
        }
    }
    while(first<end){
        unsigned count=end-first;
        if(count>255)count=255;
        slices_model[used_model++]=(Slice_model){first,count};
        arrays++;
        first+=count;
        if(used_model==15)drain_model();
    }
    return arrays;
}
