/* SPDX-License-Identifier: MPL-2.0
 * Two independent stereo paths. BUS 2 is a short-state insert, using
 * no repeat memory. BUS 3 and 4 are the stereo master EQ and compressor. */
typedef struct {
    float amount, coeff, z[2][6], env, mix, a,b,c, phase, mod, out[2], residual[2];
    float target[3];
    int id, moving;
} Post11;
static Post11 post11[3];
static unsigned postMask32;
static void start_post11(void) {
    postMask32=0;
    for (unsigned i=0;i<3;i++) {
        Post11 *s=post11+i;
        int id=rack_t.post[i];
        if (s->id!=id) {
            float l=s->out[0]+s->residual[0],r=s->out[1]+s->residual[1];
            *s=(Post11){.id=id,.residual={l,r}};
        }
        int live=((rack_t.enabled>>i)&1) != (tk.fxGrab && tk.bus==(int)i+1);
        s->amount=live && !tk.fxOff ? .01f*rack_t.params[i][3]:0;
        if ((id && (s->amount || s->mix)) || s->residual[0] || s->residual[1])
            postMask32|=BIT_T(i);
        if (!id) continue;
        const uint8_t *p=rack_t.params[i];
        for (int j=0;j<3;j++) s->target[j]=p[j]*.01f;
        s->moving=s->mix && (s->a!=s->target[0] || s->b!=s->target[1] || s->c!=s->target[2]);
        if (!s->moving) {
            s->a=s->target[0]; s->b=s->target[1]; s->c=s->target[2];
        }
    }
}
static float channel11(Post11 *s,int ch,float x) {
    float *z=s->z[ch];
    float a=s->a,b=s->b,c=s->c;
    switch(s->id) {
    case X_COMP: return x*(.4f+1.25f*c)*(1+2.8f*a)/(1+11*a*s->env);
    case X_EQ: case X_ISO: {
        float lo=smooth11(z,x,.029f),hi=x-smooth11(z+1,x,.34f),mid=x-lo-hi;
        if (s->id==X_ISO) return 4*(a*a*lo+b*b*mid+c*c*hi);
        return (a<.5f?.16f+1.68f*a:4*a-1)*lo+(b<.5f?.16f+1.68f*b:4*b-1)*mid+
               (c<.5f?.16f+1.68f*c:4*c-1)*hi;
    }
    case X_FILTER: {
        float y=sv11(z,x,.002f+1.23f*a*a*a,1.52f-(rack_t.safe?1.1f:1.42f)*b,0);
        return y*(1+5*c)/(1+7*c*fm_fabsf(y));
    }
    case X_TREM:
        return x*(1-a*(.5f+.5f*(ch && c>=.5f ? -s->mod:s->mod)));
    case X_WARM: {
        float bias=b*.56f;
        return smooth11(z,sat11(x*(1+5*a)+bias)-sat11(bias),.014f+.95f*c*c);
    }
    case X_OD: case X_DIST: {
        float y=s->id==X_OD?.86f*sat11(x*(1+9*a)):.54f*bound_t(x*(1+30*a));
        return smooth11(z,y,.014f+.95f*b*b)*c*1.45f;
    }
    case X_PHASE: {
        float y=x+.57f*c*z[4], coeff=s->coeff;
        for (int j=0;j<4;j++) {
            float r=coeff*y+z[j];
            z[j]=quiet32(y-coeff*r);
            y=r;
        }
        z[4]=quiet32(bound_t(y));
        return y;
    }
    default: return x;
    }
}
static inline void post_frame11(float *l,float *r,float skipL,float skipR,float vol,float inv) {
    for (int i=0;i<3;i++) {
        Post11 *s=post11+i;
        if (!(postMask32 & BIT_T(i))) continue;
        float amount=s->amount;
        if (s->moving) {
            smooth11(&s->a,s->target[0],.014f);
            smooth11(&s->b,s->target[1],.014f);
            smooth11(&s->c,s->target[2],.014f);
            if (fm_fabsf(s->a-s->target[0])+fm_fabsf(s->b-s->target[1])+
                fm_fabsf(s->c-s->target[2])<.00002f) {
                s->a=s->target[0]; s->b=s->target[1]; s->c=s->target[2];
                s->moving=0;
            }
        }
        float oldL=(*l-(i==0?skipL:0))*inv,oldR=(*r-(i==0?skipR:0))*inv;
        if (s->id==X_TREM || s->id==X_PHASE)
            s->mod=osc11(&s->phase,(.08f+9*s->b*s->b)/44100.f);
        if (s->id==X_PHASE) {
            float f=.04f+.92f*(.5f+.5f*s->mod*s->a);
            s->coeff=(f-1)/(f+1);
        }
        if (s->id==X_COMP) {
            float x=fm_maxf(fm_fabsf(oldL),fm_fabsf(oldR));
            smooth11(&s->env,x,x>s->env?.001f+.11f*(1-s->b)*(1-s->b):.00042f);
        }
        float mix=smooth11(&s->mix,amount,.007f);
        if (mix<.00001f) mix=s->mix=0;
        s->out[0]=(channel11(s,0,oldL)-oldL)*mix*vol;
        s->out[1]=(channel11(s,1,oldR)-oldR)*mix*vol;
        *l+=s->out[0]+s->residual[0];
        *r+=s->out[1]+s->residual[1];
        for (int j=0;j<2;j++) {
            s->residual[j]*=.96f;
            if (fm_fabsf(s->residual[j])<.000001f) s->residual[j]=0;
        }
    }
}
