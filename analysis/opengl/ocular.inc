// SPDX-License-Identifier: GPL-2.0-or-later
// Sample only the completed, visible framebuffer. Never expose occluded actors.
static int ocular_mode(void);
static GLuint eye_program;
static const char *eye_shader=
"#version 330 core\n"
"uniform sampler2D frame;uniform usampler2D hud;"
"uniform int vision;out vec4 color;"
"bool protectedAt(ivec2 p){return (texelFetch(hud,ivec2(p.x/8,p.y),0).r & (1u<<uint(p.x&7)))!=0u;}"
"void main(){ivec2 q=ivec2(gl_FragCoord.xy),sz=textureSize(frame,0);"
"ivec2 p=ivec2(q.x,sz.y-1-q.y);if(protectedAt(p))discard;"
"vec3 c=texelFetch(frame,q,0).rgb;float y=dot(c,vec3(.30,.59,.11));"
"if(vision==2)c=mix(vec3(.03,.13,.09),vec3(.69,1.,.78),sqrt(y));"
// Map each destination pixel centre back toward the exact centre of the frame.
// Positive coordinates avoid truncating negative half-steps toward zero.
"if(vision==3){vec2 d=gl_FragCoord.xy-vec2(sz)*.5;float r=length(d)-float(sz.y)*.19;"
"if(r>1.)discard;ivec2 src=(2*q+sz+1)/4;if(protectedAt(ivec2(src.x,sz.y-1-src.y)))discard;"
"c=texelFetch(frame,src,0).rgb;if(r> -1. || (min(abs(d.x),abs(d.y))<1. && r> -14.))c=vec3(.36,1.,.89);}"
"color=vec4(c,1.);}";
static void ocular_pass(int w,int h,int mode){
    if(!eye_program || mode<2)return;
    bind2(2,scene_copy);
    if(copy_w!=w || copy_h!=h){
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
        copy_w=w;copy_h=h;
    }
    glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,w,h);
    glUseProgram(eye_program);
    sampler(eye_program,"frame",2);sampler(eye_program,"hud",3);
    sampler(eye_program,"vision",mode);
    glDrawArrays(GL_TRIANGLES,0,3);
    glUseProgram(prog);bind2(2,tex[2]);
}
