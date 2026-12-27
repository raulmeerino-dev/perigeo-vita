#ifndef AUDIO_H
#define AUDIO_H
enum { SO_MOVER, SO_ACEPTAR, SO_VOLVER, SO_NO, SO_SEPARA, SO_ENCIENDE, SO_PARA, SO_EXPLOTA, SO_CIENCIA, SO_CONTRATO, SO_INVESTIGA, SO_PIEZA, SO_ALARMA, SO_TREN, SO_ONDA, SO_DATO };
void sonido(int id);
/* 0..1; aire: densidad relativa (en el vacío solo se oye la vibración de la cabina) */
void audio_vuelo(float motor, float aire, int solido, float viento);
void audio_musica(int cual); /* 0 silencio, 1 base, 2 espacio, 3 operaciones, 4 entrada, 5 exploración */
extern volatile float audio_volumen;
#endif
