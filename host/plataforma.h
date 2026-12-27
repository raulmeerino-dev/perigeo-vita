/* Ejemplo de montaje para las pruebas. No se entrega como plano al jugador. */
static Plano plataforma_prueba(void)
{
    Pila p={.nombre="Bastión",.n=10};
    int eje[]={P_NARIZ,P_MIRLO,P_S3,P_S3,P_CHISPA,P_SEPS,P_S3,P_S3,P_S2,P_YUNQUE};
    for (int i=0;i<p.n;i++) p.h[i].p=eje[i];
    p.h[1].lat[1]=P_ANT+1; p.h[1].nlat[1]=1;
    p.h[2].lat[0]=P_AZOR+1; p.h[2].nlat[0]=2;
    p.h[2].lat[1]=P_SOLAR+1; p.h[2].nlat[1]=2;
    p.h[3].lat[0]=P_AZOR+1; p.h[3].nlat[0]=2;
    p.h[3].lat[1]=P_BAT+1; p.h[3].nlat[1]=1;
    p.h[7].lat[0]=P_LTRU+1; p.h[7].nlat[0]=2;
    p.h[8].lat[0]=P_ALETA+1; p.h[8].nlat[0]=4;
    Plano q; plano_de_pila(&q,&p); return q;
}
