#pragma once
typedef struct {
    unsigned frame,guest,ms,worker,atlas,decode,vertices,patches,textured,runs,
             batches,free_pages,waits,busy,submit,submissions,errors,texels;
    Scene s;
} LabRow;
