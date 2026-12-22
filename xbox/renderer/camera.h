#pragma once
// Accept a world-space basis from either the viewer or a parked game camera.
// Columns of the source basis are not assumed to have zero roll.
typedef struct {float eye[3],right[3],down[3],forward[3],fx,fy;} Camera_model;
static void projection_model(const Camera_model *view,int sky,float matrix[5][4]){
    memset(matrix,0,5*4*sizeof(float));
    for(unsigned i=0;i<3;i++){
        matrix[2][i]=view->forward[i];
        matrix[0][i]=view->right[i]*view->fx+320*matrix[2][i];
        matrix[1][i]=view->down[i]*view->fy+240*matrix[2][i];
        if(!sky)for(unsigned row=0;row<3;row++)matrix[row][3]-=view->eye[i]*matrix[row][i];
    }
    for(unsigned i=0;i<4;i++)matrix[3][i]=(matrix[2][i]-(i==3?Near_terrain:0))*16777215.f;
    matrix[4][0]=1;
}
