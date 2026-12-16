#version 450
layout(location=0) in vec4 bone;
layout(location=1) in vec4 weight;
layout(set=0,binding=0,std430) buffer Result { vec4 value[]; } result;
void main(){result.value[gl_VertexIndex*2]=bone;result.value[gl_VertexIndex*2+1]=weight;gl_Position=vec4(0,0,0,1);}