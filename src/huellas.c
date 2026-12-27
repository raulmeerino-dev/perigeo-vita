/* El relieve y el radar leen el mismo registro de impactos, incluso
   después de cargar un vuelo o retroceder en el tiempo. */
#include "campana.h"

void marcar_impacto(int c,V3 r,double t)
{
    if (c<=0 || c>=NCUERPOS || c==VENDAVAL || len(r)<1) return;
    V3 n=a_fijo(c,norm(r),t);
    /* La explanada del centro tiene colisión propia. */
    if ((c==BRISA && len(sub(n,base_dir))*cuerpos[c].radio<1100) || es_agua(c,n)) return;
    for (int i=0;i<pa.nhuellas;i++) {
        Huella *q=pa.huella+i;
        if (q->cuerpo==c && len(sub(n,q->centro))*cuerpos[c].radio<26) {
            if (q->impactos<5) q->impactos++;
            return;
        }
    }
    if (pa.nhuellas==NHUELLAS) {
        memmove(pa.huella,pa.huella+1,(NHUELLAS-1)*sizeof(Huella)); pa.nhuellas--;
    }
    pa.huella[pa.nhuellas++]=(Huella){n,c,1};
}
double relieve_impacto(int c,V3 n,float *carbon,float *lava)
{
    double h=0;
    for (int i=0;i<pa.nhuellas;i++) {
        const Huella *q=pa.huella+i;
        if (q->cuerpo!=c) continue;
        V3 d=sub(n,q->centro);
        double radio=18+8*q->impactos,u=dot(d,d)*cuerpos[c].radio*cuerpos[c].radio/(radio*radio);
        if (u>=1) continue;
        float r=sqrt(u),borde=1-fabsf(r-.74f)/.26f;
        h+=radio*(.042*fmaxf(0,borde)-.18*(1-suave(0,.74f,r)));
        if (carbon) *carbon=fmaxf(*carbon,1-suave(.56,.98,r));
        if (lava && q->impactos>=3) *lava=fmaxf(*lava,1-suave(.17,.43,r));
    }
    return h;
}
